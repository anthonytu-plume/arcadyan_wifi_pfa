/*
 * wlc_modesw.c -- .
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
 * $Id: wlc_modesw.c 880647 2026-10-15 09:07:44Z $
 */

#include <wlc_cfg.h>
#include <typedefs.h>
#include <bcmdefs.h>
#include <osl.h>
#include <bcmutils.h>
#include <siutils.h>
#include <wlioctl.h>
#include <d11.h>
#include <wlc_bsscfg.h>
#include <wlc.h>
#include <wlc_mbss.h>
#include <wlc_event_utils.h>
#include <bcmwifi_channels.h>
#include <wlc_modesw.h>
#include <wlc_pcb.h>
#include <wlc_scb.h>
#include <wl_export.h>
#include <wlc_bmac.h>
#include <bcmendian.h>
#include <wlc_stf.h>
#include <wlc_ap.h>
#include <wlc_ap_slim.h>
#include <wlc_scan.h>
#include <wlc_tx.h>
#include <wlc_txs.h>
#include <phy_cache_api.h>
#include <phy_chanmgr_api.h>
#include <phy_calmgr_api.h>
#include <wlc_dfs.h>
#include <wlc_assoc.h>
#include <wlc_scb_ratesel.h>
#include <wlc_vht.h>
#ifdef WLCSA
#include <wlc_csa.h>
#endif
#include <wlc_chsw_timecal.h>

#include <wlc_txcfg.h>
#include <wlc_mutx.h>

#ifdef WL_AIR_IQ
#include <wlc_airiq.h>
#endif

#ifdef WL_ULMU
#include <wlc_ulmu.h>
#endif /* WL_ULMU */
#include <wlc_txbf.h>

enum msw_oper_mode_states {
	MSW_NOT_PENDING = 0,
	MSW_UPGRADE_PENDING = 1,
	MSW_DOWNGRADE_PENDING = 2,
	MSW_UP_AF_WAIT_ACK = 3,
	MSW_DN_AF_WAIT_ACK = 4,
	MSW_DN_DEFERRED = 5,
	MSW_UP_DEFERRED = 6,
	MSW_DN_PERFORM = 7,
	MSW_UP_PERFORM = 8,
	MSW_WAIT_DRAIN = 9,
	MSW_AP_DN_WAIT_DTIM = 10,
	MSW_AP_MSCH_DN_DEFFERRED = 11, /* 4 new states to handle
					* delay due to MSCH
					*/
	MSW_AP_MSCH_UP_DEFFERRED = 12,
	MSW_AP_MSCH_DN_PERFORM = 13,
	MSW_AP_MSCH_UP_PERFORM = 14,
	MSW_FAILED = 15
};

/* iovar table */
enum {
	IOV_DUMP_DYN_BWSW = 1,
	IOV_OMN_MASTER = 2,		/**< Operation Mode Notification */
	IOV_MODESW_OPER_MODE = 3,	/**< operating mode change */
	IOV_MODESW_LAST
};

static const struct {
	uint state;
	char name[40];
} opmode_st_names[] = {
	{MSW_NOT_PENDING, "MSW_NOT_PENDING"},
	{MSW_UPGRADE_PENDING, "MSW_UPGRADE_PENDING"},
	{MSW_DOWNGRADE_PENDING, "MSW_DOWNGRADE_PENDING"},
	{MSW_UP_AF_WAIT_ACK, "MSW_UP_AF_WAIT_ACK"},
	{MSW_DN_AF_WAIT_ACK, "MSW_DN_AF_WAIT_ACK"},
	{MSW_DN_DEFERRED, "MSW_DN_DEFERRED"},
	{MSW_UP_DEFERRED, "MSW_UP_DEFERRED"},
	{MSW_DN_PERFORM, "MSW_DN_PERFORM"},
	{MSW_UP_PERFORM, "MSW_UP_PERFORM"},
	{MSW_WAIT_DRAIN, "MSW_WAIT_DRAIN"},
	{MSW_AP_DN_WAIT_DTIM, "MSW_AP_DN_WAIT_DTIM"},
	{MSW_AP_MSCH_DN_DEFFERRED, "MSW_AP_MSCH_DN_DEFFERRED"},
	{MSW_AP_MSCH_UP_DEFFERRED, "MSW_AP_MSCH_UP_DEFFERRED"},
	{MSW_AP_MSCH_DN_PERFORM, "MSW_AP_MSCH_DN_PERFORM"},
	{MSW_AP_MSCH_UP_PERFORM, "MSW_AP_MSCH_UP_PERFORM"},
	{MSW_FAILED, "MSW_FAILED"}
};

/* TODO:WL11BE:MODESW does this file have to be modified to support BW=320 ? */

/* Action Frame retry limit init */
#define ACTION_FRAME_RETRY_LIMIT	1

/* After nss/bw upgrade to original capability,  stop publishing OMN's after these many DTIMs  */
#define MODESW_DISABLE_OMN_DTIMS	5

#define CTRL_FLAGS_HAS(flags, bit)	((uint32)(flags) & (bit))

/* Extend VHT_ENAB to per-BSS */
#define MODESW_BSS_VHT_ENAB(wlc, cfg) \
	(VHT_ENAB_BAND((wlc)->pub, \
	(wlc)->bandstate[CHSPEC_BANDUNIT((cfg)->current_bss->chanspec)]->bandtype) && \
	!((cfg)->flags & WLC_BSSCFG_VHT_DISABLE))

/* Threshold for recovery of mode switch (ms) */
#define MODESW_RECOVERY_THRESHOLD 1500

static int
wlc_modesw_doiovar(void *handle, uint32 actionid,
	void *params, uint plen, void *arg, uint alen, uint vsize, struct wlc_if *wlcif);

static const bcm_iovar_t modesw_iovars[] = {
#if defined(BCMDBG)
	{"dump_modesw_dyn_bwsw", IOV_DUMP_DYN_BWSW,
	(IOVF_GET_UP), 0, IOVT_BUFFER, WLC_IOCTL_MAXLEN},
#endif
	{"omn_master", IOV_OMN_MASTER, 0, 0, IOVT_BUFFER, 0},
#ifdef WL11AC
	{"oper_mode", IOV_MODESW_OPER_MODE, 0, 0, IOVT_UINT16, 0},
#endif /* WL11AC */
	{NULL, 0, 0, 0, 0, 0}
};

typedef struct wlc_modesw_ctx {
	wlc_modesw_info_t *modesw_info;
	uint16		connID;
	wlc_bsscfg_t *cfg;
	int status;
	uint8 oper_mode;
	int signal;
	uint8 notif;
} wlc_modesw_cb_ctx_t;

/* Private cubby struct for ModeSW */
typedef struct {
	uint8 oper_mode_new;
	uint8 oper_mode_old;
	uint8 state;
	uint8 opmode_disable_dtim_cnt; /* OMN is disabled after these many DTIMs */
	uint16 action_sendout_counter; /* count of sent out action frames */
	chanspec_t max_opermode_chanspec;  /* Oper mode channel chanspec */
	chanspec_t new_chanspec;
	bcm_timer_t *oper_mode_timer;
	wlc_modesw_cb_ctx_t *timer_ctx;
	uint32 ctrl_flags;	/* control some overrides, eg: used for pseudo operation */
	uint32 start_time;
	bool inited;
	bool is_csa_lock;
	int resume; /* flag to handle minimal bw_switch changes
		     * for other interfaces after primary interface
		     * phy change is already done
		     */
	uint32 prev_TBTT;
} modesw_bsscfg_cubby_t;

/* SCB Cubby for modesw */
typedef struct {
	uint8 modesw_retry_counter;
} modesw_scb_cubby_t;

/* basic modesw are added in wlc structure having cubby handle */
struct wlc_modesw_info {
	wlc_info_t *wlc;
	uint16 cfgh;		/* bsscfg cubby handle */
	uint16 scb_sec_h;	/* scb cubby handle */
	bcm_notif_h modesw_notif_hdl;
	wl_omnm_mod_t omnm_mod; /* module that is the current OMN master */
	uint32 omnm_expiry;	/* watchdog tick at which current OMN master lock expires */
};
enum {
	MODESW_TIMER_NULL = 0,
	MODESW_TIMER_AP_BACKOFF_EXP,
	MODESW_TIMER_COMPLETE_DOWNGRADE,
	MODESW_TIMER_EXEC_CALLBACKS
};

/* bsscfg specific info access accessor */
#define MODESW_BSSCFG_CUBBY(modesw, cfg) \
	((modesw_bsscfg_cubby_t *)BSSCFG_CUBBY((cfg), (modesw)->cfgh))

#define MODESW_SCB_CUBBY(modesw, scb) \
	((modesw_scb_cubby_t *)SCB_SECCUBBY((scb), (modesw)->scb_sec_h))

static void wlc_modesw_msch_cb_handle(wlc_bsscfg_t *cfg);

/* Remove ModeSW context */
static int wlc_modesw_bss_init(void *ctx, wlc_bsscfg_t *cfg);
static void wlc_modesw_bss_deinit(void *ctx, wlc_bsscfg_t *cfg);

static void wlc_modesw_perform_upgrade_downgrade(wlc_modesw_info_t *modesw_info,
	wlc_bsscfg_t *bsscfg);

static void wlc_modesw_oper_mode_timer(bcm_timer_t *timer);

static int wlc_modesw_change_sta_oper_mode(wlc_modesw_info_t *modesw_info, wlc_bsscfg_t *bsscfg,
	uint8 oper_mode, uint8 enabled);

static chanspec_t wlc_modesw_find_downgrade_chanspec(wlc_info_t *wlc, wlc_bsscfg_t *cfg,
	uint8 oper_mode_new, uint8 oper_mode_old);

static chanspec_t wlc_modesw_find_upgrade_chanspec(wlc_modesw_info_t *modesw_info,
	wlc_bsscfg_t *cfg, uint8 oper_mode_new, uint8 oper_mode_old);

static bool wlc_modesw_change_ap_oper_mode(wlc_modesw_info_t *modesw_info, wlc_bsscfg_t *bsscfg,
	uint8 oper_mode, uint8 enabled);

static void wlc_modesw_ap_upd_bcn_act(wlc_modesw_info_t *modesw_info,
	wlc_bsscfg_t *bsscfg, uint8 state);

static int wlc_modesw_send_action_frame_request(wlc_modesw_info_t *modesw_info,
	wlc_bsscfg_t *bsscfg, const struct ether_addr *ea, uint8 oper_mode_new);

static void wlc_modesw_ap_send_action_frames(wlc_modesw_info_t *modesw_info, wlc_bsscfg_t *bsscfg);

static bool wlc_modesw_process_action_frame_status(wlc_info_t *wlc, wlc_bsscfg_t *bsscfg,
	struct scb *scb, uint txstatus);

static void wlc_modesw_scb_state_upd_cb(void *ctx, scb_state_upd_data_t *notif_data);
static void wlc_modesw_process_recovery(wlc_modesw_info_t *modesw_info, wlc_bsscfg_t *cfg);
static watchdog_result_t wlc_modesw_watchdog(void *context);

static void wlc_modesw_update_opermode(wlc_modesw_info_t *modesw,
		chanspec_t chspec, wlc_bsscfg_t *cfg);
static void wlc_modesw_bsscfg_opmode_upd_cb(void *ctx, bsscfg_state_upd_data_t *evt);
static void wlc_modesw_chansw_opmode_upd_cb(void *arg, wlc_chansw_notif_data_t *data);

static void wlc_modesw_dealloc_context(wlc_modesw_info_t *modesw_info, wlc_bsscfg_t *cfg);

static int wlc_modesw_opmode_pending(wlc_modesw_info_t *modesw_info, wlc_bsscfg_t *cfg);

static int wlc_modesw_oper_mode_complete(wlc_modesw_info_t *modesw_info,
	wlc_bsscfg_t* cfg, int status, int signal);

static int wlc_modesw_alloc_context(wlc_modesw_info_t *modesw_info, wlc_bsscfg_t *cfg);

static void wlc_modesw_ctrl_hdl_all_cfgs(wlc_modesw_info_t *modesw_info,
		wlc_bsscfg_t *cfg, enum notif_events signal);

static void wlc_modesw_restore_defaults(void *ctx, wlc_bsscfg_t *bsscfg, bool isup);

static void wlc_modesw_notify_cleanup(wlc_modesw_info_t* modesw_info, wlc_bsscfg_t* bsscfg);

static void wlc_modesw_notif_cb_notif(wlc_modesw_info_t *modeswinfo, wlc_bsscfg_t *cfg, int status,
	uint8 oper_mode, uint8 oper_mode_old, int signal);

static int wlc_modesw_omn_master(wlc_modesw_info_t *modesw_info, void *in, int in_len,
	void *out, int out_len);
static void wlc_modesw_resume_opmode_change(wlc_modesw_info_t *modesw_info, wlc_bsscfg_t *cfg);

#if defined(BCMDBG)
static int wlc_modesw_dyn_bwsw_dump(wlc_modesw_info_t *modesw_info, void *input, int buf_len,
	void *output);
#endif

/* This includes the auto generated ROM IOCTL/IOVAR patch handler C source file (if auto patching is
 * enabled). It must be included after the prototypes and declarations above (since the generated
 * source file may reference private constants, types, variables, and functions).
 */
#include <wlc_patch.h>

/* ModeSW attach Function to Register Module and reserve cubby Structure */
wlc_modesw_info_t *
BCMATTACHFN(wlc_modesw_attach)(wlc_info_t *wlc)
{
	wlc_modesw_info_t *modesw_info;
	bcm_notif_module_t *notif;

	if (!(modesw_info = (wlc_modesw_info_t *)MALLOCZ(wlc->osh, sizeof(wlc_modesw_info_t)))) {
		WL_ERROR(("wl%d: %s: out of memory, malloced %d bytes\n",
		          wlc->pub->unit, __FUNCTION__, MALLOCED(wlc->osh)));
		return NULL;
	}
	modesw_info->wlc = wlc;

	/* reserve the bsscfg cubby for any bss specific private data */
	if (wlc_bsscfg_cubby_reserve(wlc, sizeof(modesw_bsscfg_cubby_t), 0, &modesw_info->cfgh,
		NULL, wlc_modesw_bss_init, wlc_modesw_bss_deinit, NULL, modesw_info)) {
		WL_ERROR(("wl%d: %s: wlc_bsscfg_cubby_reserve failed\n",
			wlc->pub->unit, __FUNCTION__));
		goto err;
	}

	/* reserve cubby in the scb container for per-scb private data */
	if (wlc_scb_cubby_reserve(wlc, 0, sizeof(modesw_scb_cubby_t), NULL, &modesw_info->scb_sec_h,
		NULL, NULL, NULL, modesw_info)) {
		WL_ERROR(("wl%d: %s: wlc_scb_cubby_reserve failed\n",
			wlc->pub->unit, __FUNCTION__));
		goto err;
	}

	/* register module */
	if (wlc_module_register(wlc->pub, modesw_iovars, "modesw", modesw_info, wlc_modesw_doiovar,
		NULL, NULL, NULL)) {
		WL_ERROR(("wl%d: auth wlc_module_register() failed\n", wlc->pub->unit));
		goto err;
	}
	wlc_watchdog_add(wlc, wlc_modesw_watchdog, modesw_info);

	/* create notification list update. */
	notif = wlc->notif;
	ASSERT(notif != NULL);
	if (bcm_notif_create_list(notif, &modesw_info->modesw_notif_hdl) != BCME_OK) {
		WL_ERROR(("wl%d: %s: modesw_info bcm_notif_create_list() failed\n",
			wlc->pub->unit, __FUNCTION__));
		goto err;
	}

	/* Add client callback to the scb state notification list */
	if ((wlc_scb_state_upd_register(wlc, wlc_modesw_scb_state_upd_cb,
		modesw_info)) != BCME_OK) {
		WL_ERROR(("wl%d: %s: unable to register callback %p\n",
			wlc->pub->unit, __FUNCTION__,
			OSL_OBFUSCATE_BUF(wlc_modesw_scb_state_upd_cb)));
		goto err;
	}

	if ((wlc_bsscfg_state_upd_register(wlc,
			wlc_modesw_bsscfg_opmode_upd_cb, modesw_info)) != BCME_OK) {
		WL_ERROR(("wl%d: %s: wlc_bsscfg_state_upd_register failed\n",
		          wlc->pub->unit, __FUNCTION__));
			goto err;
	}

	if ((wlc_chansw_notif_register(wlc,
			wlc_modesw_chansw_opmode_upd_cb, wlc)) != BCME_OK) {
		WL_ERROR(("wl%d: %s: wlc_chansw_notif_register failed.",
		          wlc->pub->unit, __FUNCTION__));
		goto err;
	}

	wlc->pub->_modesw = TRUE;

	return modesw_info;
err:
	MODULE_DETACH(modesw_info, wlc_modesw_detach);
	return NULL;
}

/* Detach modesw Module from system */
void
BCMATTACHFN(wlc_modesw_detach)(wlc_modesw_info_t *modesw_info)
{
	wlc_info_t *wlc = NULL;
	if (!modesw_info)
		return;

	wlc = modesw_info->wlc;
	WL_TRACE(("wl%d: wlc_modesw_detach\n", wlc->pub->unit));
	wlc_module_unregister(wlc->pub, "modesw", modesw_info);

	if (modesw_info->modesw_notif_hdl != NULL) {
		WL_MODE_SWITCH(("REMOVING NOTIFICATION LIST\n"));
		bcm_notif_delete_list(&modesw_info->modesw_notif_hdl);
	}

	/* Remove client callback for the scb state notification list */
	wlc_scb_state_upd_unregister(wlc, wlc_modesw_scb_state_upd_cb, modesw_info);

	if ((wlc_bsscfg_state_upd_unregister(wlc,
			wlc_modesw_bsscfg_opmode_upd_cb, modesw_info)) != BCME_OK) {
		WL_ERROR(("wl%d: %s: wlc_bsscfg_state_upd_unregister failed\n",
		          wlc->pub->unit, __FUNCTION__));
	}

	if ((wlc_chansw_notif_unregister(wlc,
			wlc_modesw_chansw_opmode_upd_cb, wlc)) != BCME_OK) {
		WL_ERROR(("wl%d: %s: wlc_chansw_notif_unregister() failed\n",
				wlc->pub->unit, __FUNCTION__));
	}

	MFREE(wlc->osh, modesw_info, sizeof(wlc_modesw_info_t));
}

/** Operation Mode Notification. Send event WLC_E_OMN_MASTER */
static void
wlc_modesw_send_omnm_event(wlc_modesw_info_t *mswi)
{
	wlc_info_t *wlc = mswi->wlc;
	wl_event_omnm_t ev;

	ev.ver = (uint16) WLC_E_OMNM_VER;
	ev.len = (uint16) sizeof(ev);
	ev.mod = (uint16) mswi->omnm_mod;
	ev.lock_life = (uint16) ((mswi->omnm_expiry > wlc->pub->now) ?
		(mswi->omnm_expiry - wlc->pub->now) : (0));

	wlc_bss_mac_event(wlc, wlc->primary_bsscfg, WLC_E_OMN_MASTER, NULL, 0,
			0, 0, &ev, ev.len);
	WL_INFORM(("wl%d: %s: sending event WLC_E_OMN_MASTER/%d with mod=%d\n",
			wlc->pub->unit, __FUNCTION__, WLC_E_OMN_MASTER, ev.mod));
}

/**
 * Operation Mode Notification.
 * Call this from IOV or other modules to set a OMN master before requesting mode-switch.
 * Contract: Participating modules must check return status before issuing mode switch requests.
 *
 * @param[inout] mswi   mode switch info context
 * @param[in]    mod    index of module to be set as master
 * @param[in]    flags  see flags in wl_omnm_info_t
 * @return
 *	BCME_OK		if successful
 *	BCME_BUSY	if other modules are holding locks
 *	BCME_BADARG	if input arguments are wrong
 *	and other negative values to indicate other errors
 */
int
wlc_modesw_omn_master_set(wlc_modesw_info_t *mswi, wl_omnm_mod_t mod, uint16 flags)
{
	wlc_info_t *wlc;
	int ret = BCME_OK;

	if (!mswi) {
		return BCME_BADARG;
	}

	wlc = mswi->wlc;

	WL_INFORM(("wl%d: %s: called with mod=%d, flags=0x%04x\n",
			wlc->pub->unit, __FUNCTION__, mod, flags));

	if (mod <= WL_OMNM_MOD_NONE || mod >= WL_OMNM_MOD_LAST) {
		WL_MODE_SWITCH(("wl%d: %s: invalid mod=%d\n",
				wlc->pub->unit, __FUNCTION__, mod));
		return BCME_BADARG;
	}

	if (mswi->omnm_mod != mod && mswi->omnm_expiry > wlc->pub->now) { /* other master locked  */
		if (mswi->omnm_mod < mod) {
			ret = BCME_BUSY;
			WL_MODE_SWITCH(("wl%d: %s: ret=%d better ranking mod has the lock\n",
					wlc->pub->unit, __FUNCTION__, mod));
			return BCME_BUSY; /* better ranking module is holding the lock */
		}
		if (mswi->omnm_mod && mswi->omnm_mod > mod && (flags & WL_OMNM_FLAG_SKIP) != 0) {
			ret = BCME_BUSY; /* skip taking lock from lower rank module as requested */
			WL_MODE_SWITCH(("wl%d: %s: ret=%d skip taking lock for mod %d from lower "
					"rank mod %d as requested by flags 0x%04x\n",
					wlc->pub->unit, __FUNCTION__, ret, mod,
					mswi->omnm_mod, flags));
			return ret;
		}

		/* let current master unlock/abort cleanly before a different module is locked */
		switch (mswi->omnm_mod) {
			case WL_OMNM_MOD_ZDFS:
				/* other modules may not abort this at present */
				break;
			case WL_OMNM_MOD_AIRIQ:
#ifdef WL_AIR_IQ
				if ((ret = wlc_airiq_scan_abort(wlc->airiq, TRUE)) != BCME_OK) {
					WL_MODE_SWITCH(("wl%d: %s: ret=%d failed to abort airiq\n",
							wlc->pub->unit, __FUNCTION__, mod));
					return ret;
				}
#endif /* WL_AIR_IQ */
				break;
			default:
				return BCME_UNSUPPORTED;
		}
	}

	mswi->omnm_mod = mod; /* update current master */
	mswi->omnm_expiry = wlc->pub->now + WL_OMNM_LOCK_SECONDS; /* lock expiry */

	WL_INFORM(("wl%d: %s: set mod=%d as master with expiry after %d secs at "
			"tick# %d (where now = %d ticks)\n",
			wlc->pub->unit, __FUNCTION__, mod, WL_OMNM_LOCK_SECONDS,
			mswi->omnm_expiry, wlc->pub->now));

	wlc_modesw_send_omnm_event(mswi);

	return ret;
}

/** Operation Mode Notification. Fill OMN master state into structure */
int
wlc_modesw_omn_master_get(wlc_modesw_info_t *mswi, wl_omnm_info_t *omnm_out)
{
	wlc_info_t *wlc;
	const int omnm_sz = sizeof(*omnm_out);

	if (!mswi) {
		return BCME_ERROR;
	}

	wlc = mswi->wlc;

	if (!omnm_out) {
		WL_MODE_SWITCH(("wl%d: %s: NULL pointer omnm_out=%p\n",
				wlc->pub->unit, __FUNCTION__, omnm_out));
		return BCME_ERROR;
	}

	memset(omnm_out, 0, omnm_sz);

	omnm_out->ver = (uint16) WL_OMNM_VER;
	omnm_out->len = (uint16) omnm_sz;
	omnm_out->mod = (uint16) mswi->omnm_mod;
	omnm_out->lock_life = (uint16) ((mswi->omnm_expiry > wlc->pub->now) ?
			(mswi->omnm_expiry - wlc->pub->now) : (0));

	WL_MODE_SWITCH(("wl%d: %s [ver: %d, len: %d, act: %d, flags: %d, mod: %d, lock_life: %d]\n",
			wlc->pub->unit, __FUNCTION__, omnm_out->ver, omnm_out->len, omnm_out->act,
			omnm_out->flags, omnm_out->mod, omnm_out->lock_life));

	return BCME_OK;
}

/** Operation Mode Notification */
int
wlc_modesw_omn_master_clear(wlc_modesw_info_t *mswi, wl_omnm_mod_t mod)
{
	wlc_info_t *wlc = mswi->wlc;

	if (mod != mswi->omnm_mod) {
		WL_MODE_SWITCH(("wl%d: %s: requested mod %d is not current master %d\n",
				wlc->pub->unit, __FUNCTION__, mod, mswi->omnm_mod));
		return BCME_BADARG;
	}

	WL_MODE_SWITCH(("wl%d: %s: clearing lock of mod %d\n",
			wlc->pub->unit, __FUNCTION__, mod));
	mswi->omnm_mod = WL_OMNM_MOD_NONE;
	mswi->omnm_expiry = wlc->pub->now;

	return BCME_OK;
}

/** Operation Mode Notification */
static int
wlc_modesw_omn_master(wlc_modesw_info_t *mswi, void *in, int in_len,
	void *out, int out_len)
{
	wlc_info_t *wlc = mswi->wlc;
	wl_omnm_info_t *omnm_in = (wl_omnm_info_t *)in, omnm_zero = {0};
	const int omnm_sz = sizeof(*omnm_in);
	int ret = BCME_OK;

	BCM_REFERENCE(wlc); /* used only if logs are compiled in */
	/* in absence of input, treat it as an attempt to GET */
	if (!in || in_len < omnm_sz || (in_len >= omnm_sz &&
			!memcmp(omnm_in, &omnm_zero, sizeof(omnm_zero)))) {
		WL_MODE_SWITCH(("wl%d: %s: no explicit input (in=%p, in_len=%d); going to get\n",
				wlc->pub->unit, __FUNCTION__, in, in_len));
		goto OMNM_GET;
	}

	WL_MODE_SWITCH(("wl%d: %s [ver: %d, len: %d, act: %d, flags: %d, mod: %d, lock_life: %d]\n",
			wlc->pub->unit, __FUNCTION__, omnm_in->ver, omnm_in->len, omnm_in->act,
			omnm_in->flags, omnm_in->mod, omnm_in->lock_life));

	if (omnm_in->ver != WL_OMNM_VER) {
		WL_MODE_SWITCH(("wl%d: %s: version %d unknown; expected %d\n",
				wlc->pub->unit, __FUNCTION__, omnm_in->ver, WL_OMNM_VER));
		return BCME_VERSION;
	}

	if (omnm_in->len < omnm_sz) {
		WL_MODE_SWITCH(("wl%d: %s: len %d < expected %d\n",
				wlc->pub->unit, __FUNCTION__, omnm_in->len, omnm_sz));
		return BCME_BUFTOOSHORT;
	}

	if (omnm_in->act == WL_OMNM_ACT_GET) {
		goto OMNM_GET;
	}

	if (omnm_in->act == WL_OMNM_ACT_CLEAR) {
		(void) wlc_modesw_omn_master_clear(mswi, omnm_in->mod);
		goto OMNM_GET;
	}

	if (omnm_in->act == WL_OMNM_ACT_SET) {
		if ((ret = wlc_modesw_omn_master_set(mswi, omnm_in->mod, omnm_in->flags))
				!= BCME_OK) {
			WL_MODE_SWITCH(("wl%d: %s: failed to set ret=%d\n",
					wlc->pub->unit, __FUNCTION__, ret));
			return ret;
		}
	}

OMNM_GET:
	if (!out || out_len < omnm_sz) {
		WL_MODE_SWITCH(("wl%d: %s: output null or small out:%p, out_len:%d\n",
				wlc->pub->unit, __FUNCTION__, out, out_len));
		return BCME_BUFTOOSHORT;
	}

	return wlc_modesw_omn_master_get(mswi, (wl_omnm_info_t *)out);
}

#if defined(BCMDBG)
static int
wlc_modesw_dyn_bwsw_dump(wlc_modesw_info_t *modesw_info, void *input, int buf_len, void *output)
{
	wlc_info_t *wlc = modesw_info->wlc;
	wlc_bsscfg_t *cfg;
	int idx;
	modesw_bsscfg_cubby_t *pmodesw_bsscfg = NULL;
	struct bcmstrbuf b;
	char *buf_ptr;

	buf_ptr = (char *) output;

	bcm_binit(&b, buf_ptr, buf_len);

	bcm_bprintf(&b, "Dump Details :\n");

	FOREACH_AS_BSS(wlc, idx, cfg) {
		pmodesw_bsscfg = MODESW_BSSCFG_CUBBY(modesw_info, cfg);

		bcm_bprintf(&b, "\n\nInterface ID=%d\n", cfg->ID);
		bcm_bprintf(&b, "Modesw State=%d\n", pmodesw_bsscfg->state);
		bcm_bprintf(&b, "New Chanspec=%x\n", pmodesw_bsscfg->new_chanspec);
		bcm_bprintf(&b, "Max Opermode Chanspec =%x\n",
			pmodesw_bsscfg->max_opermode_chanspec);
		bcm_bprintf(&b, "Action Sendout Counter = %d\n",
			pmodesw_bsscfg->action_sendout_counter);
		bcm_bprintf(&b, "Old Oper mode = %x\n", pmodesw_bsscfg->oper_mode_old);
		bcm_bprintf(&b, "New oper mode = %x\n", pmodesw_bsscfg->oper_mode_new);
	}
	return 0;
}
#endif

/* Iovar functionality if any should be added in this function */
static int
wlc_modesw_doiovar(void *handle, uint32 actionid,
	void *p, uint plen, void *a, uint alen, uint vsize, struct wlc_if *wlcif)
{
	int32 *ret_int_ptr;
	wlc_modesw_info_t *modesw = (wlc_modesw_info_t *)handle;
	int32 int_val = 0;
	int err = BCME_OK;
	bool bool_val;
	wlc_info_t *wlc = modesw->wlc;
	wlc_bsscfg_t *bsscfg = wlc_bsscfg_find_by_wlcif(wlc, wlcif);

	BCM_REFERENCE(bsscfg);
	ASSERT(bsscfg != NULL);

	/* convenience int ptr for 4-byte gets (requires int aligned arg) */
	ret_int_ptr = (int32 *)a;
	BCM_REFERENCE(ret_int_ptr);
	if (plen >= (int)sizeof(int_val))
		bcopy(p, &int_val, sizeof(int_val));

	bool_val = (int_val != 0) ? TRUE : FALSE;
	BCM_REFERENCE(bool_val);

	switch (actionid) {
#if defined(BCMDBG)
		case IOV_GVAL(IOV_DUMP_DYN_BWSW) :
			err = wlc_modesw_dyn_bwsw_dump(modesw, p, alen, a);
			break;
#endif
	case IOV_SVAL(IOV_OMN_MASTER) :
	case IOV_GVAL(IOV_OMN_MASTER) :
		err = wlc_modesw_omn_master(modesw, p, plen, a, alen);
		break;
#ifdef WL11AC
	case IOV_GVAL(IOV_MODESW_OPER_MODE):
	{
		uint8 oper_mode, op_rxstreams = wlc->stf->op_rxstreams;
		chanspec_t chspec = (bsscfg->associated) ? bsscfg->current_bss->chanspec :
			wlc->default_bss->chanspec;

#ifdef RXCHAIN_PWRSAVE
		if (wlc->ap && wlc_ap_in_rxchain_power_save(wlc)) {
			uint8 rxchain = wlc_rxchain_pwrsave_get_rxchain(wlc);
			op_rxstreams = WLC_BITSCNT(rxchain);
		}
#endif /* RXCHAIN_PWRSAVE */

		oper_mode = wlc_modesw_derive_opermode(wlc->modesw,
				chspec, bsscfg,
				op_rxstreams);

		if (oper_mode != bsscfg->oper_mode) {
			WL_ERROR(("wl%d: %s: oper_mode mismatch cur:0x%02x calc:0x%02x\n",
					wlc->pub->unit, __FUNCTION__,
					bsscfg->oper_mode, oper_mode));
			err = BCME_ERROR;
			break;
		}

		*ret_int_ptr = ((bsscfg->oper_mode_enabled & 0xff) << 8) |
			bsscfg->oper_mode;
		break;
	}

	case IOV_SVAL(IOV_MODESW_OPER_MODE):
	{
		if (WLC_MODESW_ENAB(wlc->pub)) {
			bool enabled = (int_val & 0xff00) >> 8;
			uint8 oper_mode = int_val & 0xff;
			wlc_bsscfg_t *cfg = NULL;
			int idx;

			if (wlc_modesw_is_req_valid(wlc->modesw, bsscfg) != TRUE) {
				err = BCME_BUSY;
				break;
			}
			if (DOT11_OPER_MODE_RXNSS_TYPE(oper_mode)) {
				/* we don't support nss type 1 for now */
				err = BCME_BADARG;
				break;
			}

#ifdef RXCHAIN_PWRSAVE
			/* If AP is currently in rxchain power save, come out of it */
			if (wlc->ap && wlc_ap_in_rxchain_power_save(wlc)) {
				wlc_reset_rxchain_pwrsave_mode(wlc);
			}
#endif /* RXCHAIN_PWRSAVE */

			FOREACH_BSS(wlc, idx, cfg) {
				WL_MODE_SWITCH(("cfg:%d %s modesw_entry\n",
					cfg->_idx, __FUNCTION__));
				err = wlc_modesw_handle_oper_mode_notif_request(wlc->modesw,
					cfg, oper_mode, enabled, 0);
			}
		} else {
			err = BCME_UNSUPPORTED;
		}
		break;
	}
#endif /* WL11AC */
	default:
		err = BCME_UNSUPPORTED;
	}

	return err;
}

static int
wlc_modesw_bss_init(void *ctx, wlc_bsscfg_t *cfg)
{
	wlc_modesw_info_t *modesw_info = (wlc_modesw_info_t *)ctx;
	modesw_bsscfg_cubby_t *modesw = MODESW_BSSCFG_CUBBY(modesw_info, cfg);

	modesw->inited = TRUE;

	return BCME_OK;
}

/* Toss ModeSW context */
static void
wlc_modesw_bss_deinit(void *ctx, wlc_bsscfg_t *cfg)
{
	wlc_modesw_info_t *modesw_info = (wlc_modesw_info_t *)ctx;
	modesw_bsscfg_cubby_t *modesw = MODESW_BSSCFG_CUBBY(modesw_info, cfg);
	wlc_info_t *wlc = modesw_info->wlc;
	modesw_bsscfg_cubby_t *ipmode_cfg;
	wlc_bsscfg_t* icfg;
	int idx;

	wlc_modesw_dealloc_context(modesw_info, cfg);

	/* Check if this cfg is the only cfg pending for opmode change ? */
	FOREACH_AS_BSS(wlc, idx, icfg) {
		ipmode_cfg = MODESW_BSSCFG_CUBBY(modesw_info, icfg);
		if (icfg != cfg && ipmode_cfg && (ipmode_cfg->state != MSW_NOT_PENDING)) {
			WL_MODE_SWITCH(("wl%d: Opmode change pending for cfg = %d..\n",
				WLCWLUNIT(wlc), icfg->_idx));
			return;
		}
	}
	wlc_user_wake_upd(wlc, WLC_USER_WAKE_REQ_VHT, FALSE);

	modesw->inited = FALSE;

	return;
}

static void
wlc_modesw_process_ap_backoff_expiry(wlc_modesw_info_t *modesw, wlc_bsscfg_t *bsscfg)
{
	wlc_info_t *wlc = (wlc_info_t *)modesw->wlc;
	modesw_bsscfg_cubby_t *pmodesw_bsscfg = NULL;

	WL_MODE_SWITCH(("%s wl%d: AP downgrade timer expired...Perform the downgrade of AP.\n",
		__FUNCTION__, WLCWLUNIT(wlc)));

	pmodesw_bsscfg = MODESW_BSSCFG_CUBBY(wlc->modesw, bsscfg);

	if (pmodesw_bsscfg->action_sendout_counter == 0) {
		WL_MODE_SWITCH(("wl%d: All acks received.... starting downgrade\n",
			WLCWLUNIT(wlc)));
	} else {
		WL_MODE_SWITCH(("wl%d: Acks pending, but downgrading as timer expired\n",
			WLCWLUNIT(wlc)));
	}
	/* For prot obss we drain beforehand */
	if (CTRL_FLAGS_HAS(pmodesw_bsscfg->ctrl_flags, MODESW_CTRL_AP_ACT_FRAMES)) {
		wlc_modesw_perform_upgrade_downgrade(wlc->modesw, bsscfg);
	} else {
		/* Non prot obss cases we drain at this point */
		if (TXPKTPENDTOT(wlc) == 0) {
			wlc_modesw_change_state(wlc->modesw, bsscfg, MSW_DN_PERFORM);
			wlc_modesw_perform_upgrade_downgrade(wlc->modesw, bsscfg);
		} else {
			WLC_BLOCK_DATAFIFO_SET(wlc, DATA_BLOCK_TXCHAIN);
			wlc_modesw_change_state(wlc->modesw, bsscfg, MSW_WAIT_DRAIN);
		}
	}
}

static void
wlc_modesw_complete_downgrade_callback(wlc_modesw_info_t *modesw, wlc_bsscfg_t *bsscfg)
{
	wlc_info_t *wlc = (wlc_info_t *)modesw->wlc;
	modesw_bsscfg_cubby_t *pmodesw_bsscfg = NULL;
	uint8 new_rxnss, old_rxnss;

	WL_MODE_SWITCH(("%s wl%d: AP downgrade timer expired...Perform the downgrade of AP.\n",
		__FUNCTION__, WLCWLUNIT(wlc)));

	pmodesw_bsscfg = MODESW_BSSCFG_CUBBY(wlc->modesw, bsscfg);
	if (BSSCFG_STA(bsscfg) && pmodesw_bsscfg->state == MSW_WAIT_DRAIN) {
		wlc_modesw_change_state(modesw, bsscfg, MSW_DN_PERFORM);
		wlc_modesw_resume_opmode_change(modesw, bsscfg);
	} else if (BSSCFG_AP(bsscfg) && (pmodesw_bsscfg->state == MSW_WAIT_DRAIN)) {

		new_rxnss = DOT11_OPER_MODE_RXNSS(pmodesw_bsscfg->oper_mode_new);
		old_rxnss = DOT11_OPER_MODE_RXNSS(pmodesw_bsscfg->oper_mode_old);
		if (CTRL_FLAGS_HAS(pmodesw_bsscfg->ctrl_flags, MODESW_CTRL_AP_ACT_FRAMES) &&
			(new_rxnss == old_rxnss)) {
			/* For prot obss cases, we transit from wait_drain
			 * to downgrade_pending after drain
			 */
			wlc_modesw_change_state(modesw, bsscfg, MSW_DOWNGRADE_PENDING);
			wlc_modesw_change_ap_oper_mode(modesw, bsscfg,
				pmodesw_bsscfg->oper_mode_new, TRUE);
		} else {
			wlc_modesw_change_state(modesw, bsscfg, MSW_DN_PERFORM);
			/* Call actual HW change */
			wlc_modesw_perform_upgrade_downgrade(modesw, bsscfg);
		}
	}
}

/* These functions register/unregister a callback that wlc_modesw_notif_cb_notif may invoke. */
int
wlc_modesw_notif_cb_register(wlc_modesw_info_t *modeswinfo, wlc_modesw_notif_cb_fn_t cb,
		void *arg)
{
	bcm_notif_h hdl = modeswinfo->modesw_notif_hdl;
	return bcm_notif_add_interest(hdl, (bcm_notif_client_callback)cb, arg);
}

int
wlc_modesw_notif_cb_unregister(wlc_modesw_info_t *modeswinfo, wlc_modesw_notif_cb_fn_t cb,
		void *arg)
{
	bcm_notif_h hdl = modeswinfo->modesw_notif_hdl;
	return bcm_notif_remove_interest(hdl, (bcm_notif_client_callback)cb, arg);
}

static void
wlc_modesw_notif_cb_notif(wlc_modesw_info_t *modeswinfo, wlc_bsscfg_t *cfg, int status,
	uint8 oper_mode, uint8 oper_mode_old, int signal)
{
	wlc_modesw_notif_cb_data_t notif_data;
	bcm_notif_h hdl = modeswinfo->modesw_notif_hdl;

	notif_data.cfg = cfg;
	notif_data.opmode = oper_mode;
	notif_data.opmode_old = oper_mode_old;
	notif_data.status = status;
	notif_data.signal = signal;
	bcm_notif_signal(hdl, &notif_data);
	return;
}

void
wlc_modesw_ap_bwchange_notif(wlc_bsscfg_t *cfg)
{
	wlc_info_t *wlc;
	modesw_bsscfg_cubby_t *pmodesw_bsscfg;
	if (cfg) {
		wlc = cfg->wlc;
	} else {
		/* The request has been cancelled, ignore the Clbk */
		return;
	}
	pmodesw_bsscfg = MODESW_BSSCFG_CUBBY(wlc->modesw, cfg);
	if (pmodesw_bsscfg == NULL) {
		ASSERT(0);
	}
	if (pmodesw_bsscfg->state == MSW_AP_MSCH_DN_PERFORM) {
		wlc_modesw_change_state(wlc->modesw, cfg, MSW_DN_PERFORM);
		wlc_modesw_notif_cb_notif(wlc->modesw, cfg, BCME_OK,
			pmodesw_bsscfg->oper_mode_new, pmodesw_bsscfg->oper_mode_old,
			MODESW_PHY_DN_COMPLETE);
	} else if (pmodesw_bsscfg->state == MSW_AP_MSCH_UP_PERFORM) {
		wlc_modesw_change_state(wlc->modesw, cfg, MSW_UP_PERFORM);
		if (!CTRL_FLAGS_HAS(pmodesw_bsscfg->ctrl_flags,
				MODESW_CTRL_HANDLE_ALL_CFGS)) {
			wlc_modesw_notif_cb_notif(wlc->modesw, cfg, BCME_OK,
				pmodesw_bsscfg->oper_mode_new,
				pmodesw_bsscfg->oper_mode_old,
				MODESW_PHY_UP_COMPLETE);
		}
	}
	wlc_scb_ratesel_init_bss(wlc, cfg);
	if (PHYMODE(wlc) != PHYMODE_BGDFS) {
		wlc_phy_cal_perical(WLC_PI(wlc), PHY_PERICAL_PHYMODE_SWITCH);
	}
	WL_MODE_SWITCH(("cfg:%d %s msch_cb_handle called\n",
		cfg->_idx, __FUNCTION__));
	wlc_modesw_msch_cb_handle(cfg);
}

void
wlc_modesw_msch_cb_handle(wlc_bsscfg_t *cfg)
{
	wlc_info_t *wlc;
	modesw_bsscfg_cubby_t *pmodesw_bsscfg;
	modesw_bsscfg_cubby_t *ipmode_cfg;
	wlc_bsscfg_t* icfg;
	uint8 new_rxnss, old_rxnss;
	uint8 new_bw, old_bw, new160, old160;
	int idx;
	if (cfg) {
		wlc = cfg->wlc;
	} else {
		return;
	}
	pmodesw_bsscfg = MODESW_BSSCFG_CUBBY(wlc->modesw, cfg);
	if (pmodesw_bsscfg == NULL) {
		ASSERT(0);
	}
	new_rxnss = DOT11_OPER_MODE_RXNSS(pmodesw_bsscfg->oper_mode_new);
	old_rxnss = DOT11_OPER_MODE_RXNSS(pmodesw_bsscfg->oper_mode_old);
	new_bw = DOT11_OPER_MODE_CHANNEL_WIDTH(pmodesw_bsscfg->oper_mode_new);
	old_bw = DOT11_OPER_MODE_CHANNEL_WIDTH(pmodesw_bsscfg->oper_mode_old);
	new160 = DOT11_OPER_MODE_160_8080(pmodesw_bsscfg->oper_mode_new);
	old160 = DOT11_OPER_MODE_160_8080(pmodesw_bsscfg->oper_mode_old);
	WL_MODE_SWITCH(("cfg:%d afterUpdBW:nc:%x,wlccs:%x,bsscs:%x\n",
		cfg->_idx,
		pmodesw_bsscfg->new_chanspec, wlc->chanspec,
		cfg->current_bss->chanspec));
	/* update oper_mode */
	cfg->oper_mode = wlc_modesw_derive_opermode(wlc->modesw,
		cfg->current_bss->chanspec, cfg,
		wlc->stf->op_rxstreams);
	/* open blocked chains as channel change is done */
	if (wlc->block_datafifo & DATA_BLOCK_TXCHAIN) {
		WLC_BLOCK_DATAFIFO_CLEAR(wlc, DATA_BLOCK_TXCHAIN);
	}
	if (!wlc_modesw_is_downgrade(wlc, cfg, pmodesw_bsscfg->oper_mode_old,
			pmodesw_bsscfg->oper_mode_new)) {
		/* BW upgrade */
		if (pmodesw_bsscfg->resume) {
			pmodesw_bsscfg->resume = FALSE;
		}
		wlc_modesw_notif_cb_notif(wlc->modesw, cfg,
			BCME_OK, pmodesw_bsscfg->oper_mode_new,
			pmodesw_bsscfg->oper_mode_old, MODESW_PHY_UP_COMPLETE);

		if (!CTRL_FLAGS_HAS(pmodesw_bsscfg->ctrl_flags,
				(MODESW_CTRL_DN_SILENT_DNGRADE |
				MODESW_CTRL_UP_SILENT_UPGRADE))) {
			wlc_modesw_ap_upd_bcn_act(wlc->modesw, cfg, pmodesw_bsscfg->state);
		}

		if ((old_rxnss != new_rxnss) || (new_bw != old_bw) || (new160 != old160)) {
			if (old_rxnss != new_rxnss) {
				WL_MODE_SWITCH(("cfg:%d RXNSS change\n", cfg->_idx));
			} else if (new_bw != old_bw) {
				WL_MODE_SWITCH(("cfg:%d BW_SWITCH\n", cfg->_idx));
			} else if (new160 != old160) {
				WL_MODE_SWITCH(("cfg:%d DYN_160\n", cfg->_idx));
			}
			WL_MODE_SWITCH(("cfg:%d nc:%x,wlccs:%x,bsscs:%x\n",
				cfg->_idx,
				pmodesw_bsscfg->new_chanspec, wlc->chanspec,
				cfg->current_bss->chanspec));
			wlc_modesw_oper_mode_complete(wlc->modesw, cfg,
				BCME_OK, MODESW_UP_AP_COMPLETE);
		}
#ifdef WL_AIR_IQ
		/* oper_mode_enable must be explicitly disabled since 2.4GHz
		 * oper mode will be 0 after upgade case.
		 */
		if (CHSPEC_IS2G(pmodesw_bsscfg->new_chanspec)) {
			cfg->oper_mode_enabled = FALSE;
		}
#endif /* WL_AIR_IQ */
		if (pmodesw_bsscfg->state == MSW_UPGRADE_PENDING) {
			wlc_modesw_change_state(wlc->modesw, cfg, MSW_NOT_PENDING);
		}
	} else {
		/* BW downgrade */
		if (pmodesw_bsscfg->resume) {
			pmodesw_bsscfg->resume = FALSE;
		}
		if (CTRL_FLAGS_HAS(pmodesw_bsscfg->ctrl_flags, (MODESW_CTRL_DN_SILENT_DNGRADE))) {
			wlc_modesw_notif_cb_notif(wlc->modesw, cfg, BCME_OK,
				cfg->oper_mode, pmodesw_bsscfg->oper_mode_old,
				MODESW_DN_AP_COMPLETE);
			wlc_modesw_change_state(wlc->modesw, cfg, MSW_NOT_PENDING);
			if (pmodesw_bsscfg->state == MSW_UPGRADE_PENDING) {
				wlc_modesw_change_state(wlc->modesw, cfg, MSW_NOT_PENDING);
			}
		} else {
			/* Update beacons and probe responses to reflect the update in bandwidth
			*/
			if (!CTRL_FLAGS_HAS(pmodesw_bsscfg->ctrl_flags,
					(MODESW_CTRL_DN_SILENT_DNGRADE |
					MODESW_CTRL_UP_SILENT_UPGRADE))) {
				wlc_mbss_update_beacon(wlc, cfg);
			}

			wlc_modesw_change_state(wlc->modesw, cfg, MSW_NOT_PENDING);
			WL_MODE_SWITCH(("\nwl%d: Sending signal = MODESW_DN_AP_COMPLETE\n",
				WLCWLUNIT(wlc)));
			wlc_modesw_notif_cb_notif(wlc->modesw, cfg, BCME_OK,
				cfg->oper_mode, pmodesw_bsscfg->oper_mode_old,
				MODESW_DN_AP_COMPLETE);
			WL_MODE_SWITCH(("cfg:%d  MODESW downgrade nc:%x,wlccs:%x,bsscs:%x\n",
					cfg->_idx,
					pmodesw_bsscfg->new_chanspec, wlc->chanspec,
					cfg->current_bss->chanspec));
			if (wlc_modesw_oper_mode_complete(wlc->modesw, cfg,
					BCME_OK, MODESW_DN_AP_COMPLETE) == BCME_NOTREADY) {
				WL_MODE_SWITCH(("wl%d: Resume others (cfg %d)\n",
					WLCWLUNIT(wlc), cfg->_idx));
				FOREACH_AS_BSS(wlc, idx, icfg) {
					ipmode_cfg = MODESW_BSSCFG_CUBBY(
						wlc->modesw, icfg);
					if ((icfg != cfg) && ipmode_cfg &&
						(ipmode_cfg->state == MSW_DN_DEFERRED)) {
						ipmode_cfg->state = MSW_DN_PERFORM;
						wlc_modesw_resume_opmode_change(
							wlc->modesw, icfg);
					}
				}
				if (CTRL_FLAGS_HAS(pmodesw_bsscfg->ctrl_flags,
						MODESW_CTRL_HANDLE_ALL_CFGS)) {
					/* This flag signifies that a per bsscfg
					 * callback is needed. eg:for Dynamic
					 * BWSW we need a callback for every
					 * bsscfg to indicate that PHY UP is
					 * done.
					 */
					wlc_modesw_notif_cb_notif(wlc->modesw, cfg,
						BCME_OK, cfg->oper_mode,
						pmodesw_bsscfg->oper_mode_old,
						MODESW_DN_AP_COMPLETE);
				}
			}

		}
	}
}

bool
wlc_modesw_is_connection_vht(wlc_info_t *wlc, wlc_bsscfg_t *bsscfg)
{
	struct scb *scb = NULL;
	if ((BSSCFG_IBSS(bsscfg)) || (BSSCFG_AP(bsscfg))) {
		/* AP or IBSS case */
		return (MODESW_BSS_VHT_ENAB(wlc, bsscfg)) ? TRUE : FALSE;
	} else {
		/* non ibss case */
		scb = wlc_scbfindband(wlc, bsscfg, &bsscfg->BSSID,
			CHSPEC_BANDUNIT(bsscfg->current_bss->chanspec));
		if (scb && SCB_VHT_CAP(scb))
			return TRUE;
		return FALSE;
	}
}

bool
wlc_modesw_is_connection_ht(wlc_info_t *wlc, wlc_bsscfg_t *bsscfg)
{
	struct scb *scb = NULL;
	if (BSSCFG_IBSS(bsscfg) || (BSSCFG_AP(bsscfg))) {
		/* AP or IBSS case */
		return (BSS_N_ENAB(wlc, bsscfg)) ? TRUE : FALSE;
	} else {
		/* non ibss case */
		scb = wlc_scbfindband(wlc, bsscfg, &bsscfg->BSSID,
			CHSPEC_BANDUNIT(bsscfg->current_bss->chanspec));
		if (scb && SCB_HT_CAP(scb))
			return TRUE;
		if (scb && SCB_VHT_CAP(scb))
			return TRUE;
		return FALSE;
	}
}

/* Interface Function to set Opermode Channel Spec Variable */
void
wlc_modesw_set_max_chanspec(wlc_modesw_info_t *modesw_info, wlc_bsscfg_t *cfg,
	chanspec_t chanspec)
{
	modesw_bsscfg_cubby_t *pmodesw_bsscfg = MODESW_BSSCFG_CUBBY(modesw_info, cfg);

	pmodesw_bsscfg->max_opermode_chanspec = chanspec;
}

bool
wlc_modesw_is_req_valid(wlc_modesw_info_t *modesw_info, wlc_bsscfg_t *cfg)
{
	bool valid_req = FALSE;
	modesw_bsscfg_cubby_t *pmodesw_bsscfg = MODESW_BSSCFG_CUBBY(modesw_info, cfg);
	if (pmodesw_bsscfg->state == MSW_NOT_PENDING)
		valid_req = TRUE;
	/* return  the TRUE/ FALSE */
	else
		valid_req = FALSE;

	return valid_req;
}

/**
 * This function is to check if we can disable OMN (Operation Mode Notification). Once oper_mode
 * is enabled, we can disable it if we already operating in MAX NSS and BW.
 *
 * @return  TRUE if OMN can be disabled.
 */
static bool
wlc_modesw_opmode_be_disabled(wlc_info_t *wlc, wlc_bsscfg_t *cfg)
{
	modesw_bsscfg_cubby_t *pmodesw_bsscfg = MODESW_BSSCFG_CUBBY(wlc->modesw, cfg);
	chanspec_t max_oper_chspec = pmodesw_bsscfg->max_opermode_chanspec;
	chanspec_t cur_chspec = cfg->current_bss->chanspec;
	uint8 max_nss, cur_nss = DOT11_OPER_MODE_RXNSS(cfg->oper_mode);
	uint16 cap_mcsmap;

	cap_mcsmap = wlc_vht_get_rx_mcsmap(wlc->vhti);
	max_nss = VHT_MAX_SS_SUPPORTED(cap_mcsmap);

	/* Unless operating at Full NSS/Max BW, disable OMN */
	if ((max_nss == cur_nss) &&
		CHSPEC_BW(max_oper_chspec) == CHSPEC_BW(cur_chspec) &&
		(pmodesw_bsscfg->state == MSW_NOT_PENDING)) {
#ifdef BCMDBG
		WL_MODE_SWITCH(("wl%d: max_oper_chspec 0x%x cur_chspec 0x%x cap_mcsmap 0x%x "
				"cur_nss %d max nss %d\n", WLCWLUNIT(wlc),
				max_oper_chspec, cur_chspec, cap_mcsmap, cur_nss, max_nss));
#endif /* BCMDBG */
		return TRUE;
	}

	return FALSE;
}

/* Handles the TBTT interrupt for AP. Required to process
 * the AP downgrade procedure, which is waiting for DTIM
 * beacon to go out before perform actual downgrade of link
 */
void
wlc_modesw_bss_tbtt(wlc_modesw_info_t *modesw_info, wlc_bsscfg_t *cfg)
{
	wlc_info_t *wlc = modesw_info->wlc;
	modesw_bsscfg_cubby_t *pmodesw_bsscfg = MODESW_BSSCFG_CUBBY(modesw_info, cfg);
	uint32 cur_TBTT;

	BCM_REFERENCE(wlc);
	if (!BSSCFG_AP(cfg) || !pmodesw_bsscfg) {
		return;
	}

	if (!cfg->oper_mode_enabled) {
		return;
	}

	cur_TBTT = OSL_SYSUPTIME();
	/* Avoid tbtt if next TBTT occurs within 50ms */
	if ((cur_TBTT - pmodesw_bsscfg->prev_TBTT) < (cfg->current_bss->beacon_period / 2)) {
		WL_MODE_SWITCH(("wl%d.%d %s Avoid duplicate TBTT cur_TBTT 0x%x prev_TBTT 0x%x\n",
			WLCWLUNIT(wlc), WLC_BSSCFG_IDX(cfg), __FUNCTION__,
			cur_TBTT, pmodesw_bsscfg->prev_TBTT));
		return;
	}
	pmodesw_bsscfg->prev_TBTT = cur_TBTT;

	if ((pmodesw_bsscfg->state == MSW_AP_DN_WAIT_DTIM) &&
		!CTRL_FLAGS_HAS(pmodesw_bsscfg->ctrl_flags, MODESW_CTRL_DN_SILENT_DNGRADE)) {
		/* sanity checks */
		if (wlc_modesw_alloc_context(modesw_info, cfg) != BCME_OK) {
			/* Downgrade can not be completed. Change the mode switch state
			 * so that a next attempt could be tried by upper layer
			 */
			wlc_modesw_change_state(modesw_info, cfg, MSW_NOT_PENDING);
			return;
		}

		/* AP downgrade is pending */
		/* If it is the TBTT for DTIM then start the non-periodic timer */
#ifdef AP
		if (!wlc_ap_getdtim_count(wlc, cfg)) {
			ASSERT(pmodesw_bsscfg->oper_mode_timer != NULL);

			WL_MODE_SWITCH(("TBTT Timer set....\n"));
			WL_MODE_SWITCH(("DTIM Tbtt..Start timer for %d msec\n",
				(wlc->pre_tbtt_us + 1000) / 1000));
			ASSERT(pmodesw_bsscfg->timer_ctx->notif == 0);
			pmodesw_bsscfg->timer_ctx->notif = MODESW_TIMER_AP_BACKOFF_EXP;
			if (pmodesw_bsscfg->oper_mode_timer != NULL) {
				timer_start_ms(pmodesw_bsscfg->oper_mode_timer,
					(wlc->pre_tbtt_us + 1000) / 1000, FALSE);
			}
		}
#endif /* AP */
		return;
	}

	/* This is to stop publishing OMN's (Operation Mode Notification) after a few DTIMs on
	 * upgrade. After BGDFS NSS upgrade, OMN's will be published only for few DTIM's.
	 */
	if (wlc_modesw_opmode_be_disabled(wlc, cfg)) {
		uint32 val;

		wlc_bmac_copyfrom_objmem(wlc->hw, (S_DOT11_DTIMCOUNT << 2),
				&val, sizeof(val), OBJADDR_SCR_SEL);
		if (!val) {
			if (!(pmodesw_bsscfg->opmode_disable_dtim_cnt--)) {
				cfg->oper_mode_enabled = FALSE;
				pmodesw_bsscfg->opmode_disable_dtim_cnt = MODESW_DISABLE_OMN_DTIMS;
				wlc_mbss_update_beacon(wlc, cfg);
				WL_MODE_SWITCH(("wl%d: OMN disabled after %d DTIMs\n",
						WLCWLUNIT(wlc),	MODESW_DISABLE_OMN_DTIMS));
			}
		}
	}
}

/* This function changes the state of the cfg to new_state */
void
wlc_modesw_change_state(wlc_modesw_info_t *modesw_info, wlc_bsscfg_t *cfg, int8 new_state)
{
	modesw_bsscfg_cubby_t *pmodesw_bsscfg = NULL;
	pmodesw_bsscfg = MODESW_BSSCFG_CUBBY(modesw_info, cfg);
	if (!pmodesw_bsscfg->inited)
		return;
	if (pmodesw_bsscfg->state != new_state) {
		WL_MODE_SWITCH(("wl%d: cfg = %d MODESW STATE Transition: %s -> %s\n",
			WLCWLUNIT(modesw_info->wlc), cfg->_idx,
			opmode_st_names[pmodesw_bsscfg->state].name,
			opmode_st_names[new_state].name));
		pmodesw_bsscfg->state = new_state;
		/* Take new timestamp for new state transition. */
		pmodesw_bsscfg->start_time = OSL_SYSUPTIME();
	}
	return;
}

/* This function allocates the opmode context which is retained till
 * the opmode is disabled
 */
static int
wlc_modesw_alloc_context(wlc_modesw_info_t *modesw_info, wlc_bsscfg_t *cfg)
{
	wlc_info_t *wlc = modesw_info->wlc;
	modesw_bsscfg_cubby_t *pmodesw_bsscfg = MODESW_BSSCFG_CUBBY(modesw_info, cfg);
	if (pmodesw_bsscfg->timer_ctx == NULL) {
		/* Modesw context is not initialized */
		if (!(pmodesw_bsscfg->timer_ctx =
			(wlc_modesw_cb_ctx_t *)MALLOCZ(wlc->osh,
			sizeof(wlc_modesw_cb_ctx_t)))) {
			WL_ERROR(("wl%d: %s: out of mem, malloced %d bytes\n",
				wlc->pub->unit, __FUNCTION__, MALLOCED(wlc->osh)));
			return BCME_ERROR;
		}
		pmodesw_bsscfg->timer_ctx->connID = cfg->ID;
		pmodesw_bsscfg->timer_ctx->modesw_info = modesw_info;
		pmodesw_bsscfg->timer_ctx->cfg = cfg;

		WL_MODE_SWITCH(("Initializing timer ...alloc mem\n"));
		/* Initialize the timer */
		pmodesw_bsscfg->oper_mode_timer = timer_create(wlc->osh,
			wlc_modesw_oper_mode_timer, pmodesw_bsscfg->timer_ctx);

		if (pmodesw_bsscfg->oper_mode_timer == NULL) {
			WL_ERROR(("Timer alloc failed\n"));
			MFREE(wlc->osh, pmodesw_bsscfg->timer_ctx,
					sizeof(wlc_modesw_cb_ctx_t));
			return BCME_ERROR;
		}
	}
	return BCME_OK;
}

/* This function de-allocates the opmode context when the opmode
 * is disabled
 */
static void
wlc_modesw_dealloc_context(wlc_modesw_info_t *modesw_info, wlc_bsscfg_t *cfg)
{
	wlc_info_t *wlc = modesw_info->wlc;
	modesw_bsscfg_cubby_t *pmodesw_bsscfg = MODESW_BSSCFG_CUBBY(modesw_info, cfg);
	if (pmodesw_bsscfg->inited) {
		if (pmodesw_bsscfg->oper_mode_timer != NULL) {
			timer_destroy(pmodesw_bsscfg->oper_mode_timer);
			pmodesw_bsscfg->oper_mode_timer = NULL;
		}
		if (pmodesw_bsscfg->timer_ctx != NULL) {
			MFREE(wlc->osh, pmodesw_bsscfg->timer_ctx,
				sizeof(wlc_modesw_cb_ctx_t));
			pmodesw_bsscfg->timer_ctx = NULL;
		}
	}
}

/** Operation Mode Notification */
static void
wlc_modesw_apsta_send_omn_action_frame(wlc_modesw_info_t *modesw_info, wlc_bsscfg_t *bsscfg,
	const struct ether_addr *ea, uint8 oper_mode_new) {
	struct scb *scb = NULL;
	void *p;
	uint8 *pbody;
	uint body_len;
	struct dot11_action_vht_oper_mode *ahdr;
	wlc_info_t *wlc = modesw_info->wlc;

	ASSERT(bsscfg != NULL);

	scb = wlc_scbfindband(wlc, bsscfg, ea,
		CHSPEC_BANDUNIT(bsscfg->current_bss->chanspec));
	if (scb == NULL) {
		WL_ERROR(("wl%d.%d: Inside %s scb not found\n",
			wlc->pub->unit, WLC_BSSCFG_IDX(bsscfg), __FUNCTION__));
		return;
	}
	if (wlc_modesw_is_connection_vht(wlc, bsscfg) &&
			SCB_OPER_MODE_NOTIF_CAP(scb)) {
		body_len = sizeof(struct dot11_action_vht_oper_mode);
		p = wlc_frame_get_action(wlc, ea, &bsscfg->cur_etheraddr,
			&bsscfg->BSSID, body_len, &pbody, DOT11_ACTION_NOTIFICATION);
		if (p == NULL) {
			WL_ERROR(("wl%d.%d: %s Unable to allocate the mgmt frame\n",
				wlc->pub->unit, WLC_BSSCFG_IDX(bsscfg), __FUNCTION__));
			return;
		}

		WL_MODE_SWITCH(("wl%d.%d: %s Sending Oper Mode Action Frame oper_mode 0x%x..\n",
			WLCWLUNIT(wlc), WLC_BSSCFG_IDX(bsscfg), __FUNCTION__, oper_mode_new));
		ahdr = (struct dot11_action_vht_oper_mode *)pbody;
		ahdr->category = DOT11_ACTION_CAT_VHT;
		ahdr->action = DOT11_VHT_ACTION_OPER_MODE_NOTIF;
		ahdr->mode = oper_mode_new;

		wlc_sendmgmt(wlc, p, scb);
	}
}

static void
wlc_modesw_perform_upgrade_downgrade(wlc_modesw_info_t *modesw_info,
	wlc_bsscfg_t * bsscfg)
{
	wlc_info_t *wlc = modesw_info->wlc;
	uint8 rxnss, old_rxnss, chains = 0, i;
	modesw_bsscfg_cubby_t *pmodesw_bsscfg = NULL;
	bool nss_change;
	int err = 0;
	uint8 oper_mode_new;

	ASSERT(modesw_info);
	ASSERT(bsscfg);
	pmodesw_bsscfg = MODESW_BSSCFG_CUBBY(modesw_info, bsscfg);
	ASSERT(pmodesw_bsscfg->inited);
	ASSERT((pmodesw_bsscfg->state != MSW_NOT_PENDING));
	rxnss = DOT11_OPER_MODE_RXNSS(pmodesw_bsscfg->oper_mode_new);
	old_rxnss = DOT11_OPER_MODE_RXNSS(pmodesw_bsscfg->oper_mode_old);
	nss_change = (rxnss != old_rxnss) ? TRUE:FALSE;
	oper_mode_new = pmodesw_bsscfg->oper_mode_new;

	if (APSTA_ENAB(wlc->pub) && BSSCFG_STA(wlc->primary_bsscfg)) {
		/* Send OMN Action Frame to RootAP */
		WL_MODE_SWITCH(("wl%d.%d: %s APSTA MODESW: SendingAction\n",
			WLCWLUNIT(wlc), WLC_BSSCFG_IDX(bsscfg), __FUNCTION__));
		/* send action frame */
		wlc_modesw_apsta_send_omn_action_frame(wlc->modesw, wlc->primary_bsscfg,
			&(wlc->primary_bsscfg->BSSID), oper_mode_new);
	}

	WL_MODE_SWITCH(("wl%d.cfg-%d: %s new_chspec %x old_chspec %x wlc_chspec %x"
		" new_rxnss %x old_rxnss %x\n", WLCWLUNIT(wlc), bsscfg->_idx,
		__FUNCTION__, pmodesw_bsscfg->new_chanspec, bsscfg->current_bss->chanspec,
		wlc->chanspec, rxnss, wlc->stf->op_rxstreams));

	/* Invalidate the ctx before cals are triggered */
	wlc_phy_invalidate_chanctx(WLC_PI(wlc), bsscfg->current_bss->chanspec);

	if (pmodesw_bsscfg->state == MSW_UP_PERFORM) {
		wlc_modesw_notif_cb_notif(modesw_info, bsscfg, BCME_OK,
				pmodesw_bsscfg->oper_mode_new, pmodesw_bsscfg->oper_mode_old,
				MODESW_PHY_UP_START);
	}

	/* Perform the NSS change if there is any change required in no of Rx streams */
	/* Perform the NSS change if there is any change required in no of Rx streams */
	if (nss_change) {
		/* Construct the Rx/Tx chains based on Rx streams */
		for (i = 0; i < rxnss; i++) {
			chains |= (1 << i);
		}
		/* Perform the change of Tx chain first, as it waits for
		 * all the Tx packets to flush out. Change of Rx chain
		 * involves sending out the MIMOOPS action frame, which
		 * can cause postponement of the Tx chain changes
		 * due to pending action frame in Tx FIFO.
		 */
		err = wlc_stf_set_optxrxstreams(wlc, rxnss);
		if (err != BCME_OK) {
			WL_ERROR(("wl%d: %d error in setting Op RxTxchains %d\n",
				WLCWLUNIT(wlc), err, rxnss));
			return;
		}
		/* update HT mcs rates based on number of chains */
#ifdef WL_PER_VAP_CONFIG_RATESET
		if (wlc->per_vap_config_rateset != 0) {
			int idx;
			wlc_bsscfg_t *cfg;
			/* Do not change other elements in rateset except HT mcs rates */
			FOREACH_AS_BSS(wlc, idx, cfg) {
				wlc_rateset_ht_mcs_build(&wlc->bsscfg[idx]->current_bss->rateset,
						wlc->stf->op_rxstreams);
				wlc_rateset_filter(&wlc->bsscfg[idx]->current_bss->rateset,
					&wlc->bsscfg[idx]->current_bss->rateset, FALSE,
					WLC_RATES_CCK_OFDM, RATE_MASK_FULL,
					wlc_get_mcsallow(wlc, NULL));
			}
		}
#endif /* WL_PER_VAP_CONFIG_RATESET */
		/* we need to take care of wlc_rate_init for every scb here */
		wlc_scb_ratesel_init_all(wlc);
		if (pmodesw_bsscfg->state == MSW_DN_PERFORM) {
			wlc_modesw_notif_cb_notif(modesw_info, bsscfg, BCME_OK,
				pmodesw_bsscfg->oper_mode_new,
				pmodesw_bsscfg->oper_mode_old,
				MODESW_PHY_DN_COMPLETE);
		}

		if (!CTRL_FLAGS_HAS(pmodesw_bsscfg->ctrl_flags,
				MODESW_CTRL_HANDLE_ALL_CFGS)) {
			if (pmodesw_bsscfg->state == MSW_UP_PERFORM) {
				wlc_modesw_notif_cb_notif(modesw_info, bsscfg, BCME_OK,
					pmodesw_bsscfg->oper_mode_new,
					pmodesw_bsscfg->oper_mode_old,
					MODESW_PHY_UP_COMPLETE);
			}
		}
		wlc_scb_ratesel_init_bss(wlc, bsscfg);
		if (PHYMODE(wlc) != PHYMODE_BGDFS) {
			wlc_phy_cal_perical(WLC_PI(wlc), PHY_PERICAL_PHYMODE_SWITCH);
		}
		WL_MODE_SWITCH(("cfg:%d %s msch_cb_handle called\n",
			bsscfg->_idx, __FUNCTION__));
		wlc_modesw_msch_cb_handle(bsscfg);
	} else if (BSSCFG_AP(bsscfg)) {
		/* Perform the bandwidth switch if the current chanspec
		 * is not matching with requested chanspec in the operating
		 * mode notification
		 */
		int idx;
		wlc_bsscfg_t* icfg;
		modesw_bsscfg_cubby_t *ipmode_cfg = NULL;
		wlc_ap_timeslot_unregister(bsscfg);
		bsscfg->target_bss->chanspec = pmodesw_bsscfg->new_chanspec;

		if (pmodesw_bsscfg->state == MSW_AP_DN_WAIT_DTIM) {
			wlc_modesw_change_state(modesw_info, bsscfg, MSW_AP_MSCH_DN_DEFFERRED);
			FOREACH_AS_BSS(wlc, idx, icfg) {
				if (bsscfg != icfg) {
					ipmode_cfg = MODESW_BSSCFG_CUBBY(modesw_info, icfg);
					if (BSSCFG_AP(icfg) && ipmode_cfg->inited) {
						if (ipmode_cfg->state != MSW_AP_MSCH_DN_DEFFERRED) {
							return;
						}
					}
				}
			}
		} else if (pmodesw_bsscfg->state == MSW_UP_PERFORM) {
			wlc_modesw_change_state(modesw_info, bsscfg, MSW_AP_MSCH_UP_DEFFERRED);
			FOREACH_AS_BSS(wlc, idx, icfg) {
				if (bsscfg != icfg) {
					ipmode_cfg = MODESW_BSSCFG_CUBBY(modesw_info, icfg);
					if (BSSCFG_AP(icfg) && ipmode_cfg->inited) {
						if (ipmode_cfg->state != MSW_AP_MSCH_UP_DEFFERRED) {
							return;
						}
					}
				}
			}
		}
		/* states synchronised  across different bsscfgs */
		WL_MODE_SWITCH(("wl%d.%d %s: Registering all cfg's with MSCH for chanspec 0x%04x\n",
			WLCWLUNIT(wlc), WLC_BSSCFG_IDX(bsscfg), __FUNCTION__,
			bsscfg->target_bss->chanspec));

		FOREACH_AS_BSS(wlc, idx, icfg) {
			if (BSSCFG_AP(icfg)) {
				if (pmodesw_bsscfg->state == MSW_AP_MSCH_DN_DEFFERRED) {
					wlc_modesw_change_state(modesw_info, icfg,
						MSW_AP_MSCH_DN_PERFORM);
				} else if (pmodesw_bsscfg->state == MSW_AP_MSCH_UP_DEFFERRED) {
					wlc_modesw_change_state(modesw_info, icfg,
						MSW_AP_MSCH_UP_PERFORM);
				}
				wlc_ap_timeslot_register(icfg, CHANSW_UPDBW);
			}
		}
	} else {
		/* handles non-NSS and non-AP BW changes --like STA etc */
		/* For STA, perform the bandwidth switch if the current chanspec
		 * is not matching with requested chanspec in the operating
		 * mode notification
		 */
		wlc_update_bandwidth(wlc, bsscfg, pmodesw_bsscfg->new_chanspec);
		if (pmodesw_bsscfg->state == MSW_DN_PERFORM) {
			wlc_modesw_notif_cb_notif(modesw_info, bsscfg, BCME_OK,
				pmodesw_bsscfg->oper_mode_new,
				pmodesw_bsscfg->oper_mode_old,
				MODESW_PHY_DN_COMPLETE);
		}

		if (!CTRL_FLAGS_HAS(pmodesw_bsscfg->ctrl_flags,
				MODESW_CTRL_HANDLE_ALL_CFGS)) {
			if (pmodesw_bsscfg->state == MSW_UP_PERFORM) {
				wlc_modesw_notif_cb_notif(modesw_info, bsscfg, BCME_OK,
					pmodesw_bsscfg->oper_mode_new,
					pmodesw_bsscfg->oper_mode_old,
					MODESW_PHY_UP_COMPLETE);
			}
		}
		wlc_scb_ratesel_init_bss(wlc, bsscfg);
		WL_MODE_SWITCH(("cfg:%d %s msch_cb_handle called\n",
			bsscfg->_idx, __FUNCTION__));
		wlc_modesw_msch_cb_handle(bsscfg);
	}
}

/* Updates beacon and probe response with New bandwidth
* Sents action frames only during normal Upgrade
*/
static void
wlc_modesw_ap_upd_bcn_act(wlc_modesw_info_t *modesw_info, wlc_bsscfg_t *bsscfg, uint8 state)
{
	wlc_info_t *wlc = modesw_info->wlc;
	modesw_bsscfg_cubby_t *pmodesw_bsscfg = MODESW_BSSCFG_CUBBY(modesw_info, bsscfg);
	ASSERT(BSSCFG_AP(bsscfg) || BSSCFG_IBSS(bsscfg));

	if (CTRL_FLAGS_HAS(pmodesw_bsscfg->ctrl_flags, MODESW_CTRL_AP_ACT_FRAMES)) {
		wlc_modesw_ap_send_action_frames(wlc->modesw, bsscfg);
	} else if (pmodesw_bsscfg->state == MSW_DOWNGRADE_PENDING) {
		wlc_modesw_change_state(modesw_info, bsscfg, MSW_AP_DN_WAIT_DTIM);
	}

	wlc_mbss_update_beacon(wlc, bsscfg);
}

/* This function resumes the STA/AP downgrade for each bsscfg.
 * This is required if the downgrade was postponed due to pending
 * packets in the Tx FIFO
 */
void
wlc_modesw_bsscfg_complete_downgrade(wlc_modesw_info_t *modesw_info)
{
	wlc_info_t *wlc = modesw_info->wlc;
	modesw_bsscfg_cubby_t *pmodesw_bsscfg;
	wlc_bsscfg_t *icfg;
	uint8 i = 0;
	FOREACH_AS_BSS(wlc, i, icfg) {
		pmodesw_bsscfg = MODESW_BSSCFG_CUBBY(modesw_info, icfg);
		if (!pmodesw_bsscfg->inited)
			continue;
		/* Avoid when in MSW_AP_DN_WAIT_DTIM state(for new beacons) and let the
		 * previous timer in wlc_modesw_bss_tbtt gets expire.
		 */
		if (pmodesw_bsscfg->state != MSW_NOT_PENDING &&
				pmodesw_bsscfg->state != MSW_AP_DN_WAIT_DTIM) {
			/* DOWNGRADE timer is already assigned and running
			 * for this cfg. So proceed with next cfg.
			 */
			if (pmodesw_bsscfg->timer_ctx->notif
				== MODESW_TIMER_COMPLETE_DOWNGRADE) {
				continue;
			}
			ASSERT(pmodesw_bsscfg->timer_ctx->notif == 0);
			pmodesw_bsscfg->timer_ctx->notif = MODESW_TIMER_COMPLETE_DOWNGRADE;

			/* block the data fifo till the downgrade is complete */
			WLC_BLOCK_DATAFIFO_SET(wlc, DATA_BLOCK_TXCHAIN);

			timer_start_ms(pmodesw_bsscfg->oper_mode_timer, 0, FALSE);
		}
	}
}

/* In MBSS case, during BW downgrade, this function is called by the Nth CFG */
/* This also invokes the registerd callbacks via timer */
/* For BW upgrade, each CFG will individually call this function and also */
/* invoke the callback directly rather than via timer. */
static int
wlc_modesw_oper_mode_complete(wlc_modesw_info_t *modesw_info, wlc_bsscfg_t* cfg, int status,
	int signal)
{
	wlc_info_t *wlc = modesw_info->wlc;
	modesw_bsscfg_cubby_t *pmodesw_bsscfg, *ipmode_cfg;
	wlc_bsscfg_t* icfg;
	int idx;

	pmodesw_bsscfg = MODESW_BSSCFG_CUBBY(modesw_info, cfg);

	/* Stop the expiry timer */
	WL_MODE_SWITCH(("wl%d: Called opmode complete for cfg = %d status = %d signal = %d\n",
		WLCWLUNIT(wlc), cfg->_idx, status, signal));

	if (pmodesw_bsscfg->oper_mode_timer != NULL) {
		timer_stop(pmodesw_bsscfg->oper_mode_timer);
	}

	/* Derive oper_mode only during bw downgrade */
	if (signal == MODESW_DN_AP_COMPLETE) {
		if (cfg->associated || cfg->up) {
			cfg->oper_mode = wlc_modesw_derive_opermode(modesw_info,
					cfg->current_bss->chanspec, cfg, wlc->stf->op_rxstreams);
		}
	}

	if (status) {
		WL_MODE_SWITCH(("wl%d:%d Opmode change failed..\n",
			WLCWLUNIT(wlc), cfg->_idx));
	}

	WL_MODE_SWITCH(("wl%d: Opmode change complete for cfg %d...Check Others\n",
		WLCWLUNIT(wlc), cfg->_idx));

	FOREACH_AS_BSS(wlc, idx, icfg) {
		ipmode_cfg = MODESW_BSSCFG_CUBBY(modesw_info, icfg);
		if (ipmode_cfg->inited && (ipmode_cfg->state != MSW_NOT_PENDING) &&
			(ipmode_cfg->state != MSW_FAILED) &&
			(icfg != cfg)) {
			WL_MODE_SWITCH(("wl%d: Opmode change pending for cfg = %d..\n",
				WLCWLUNIT(wlc), icfg->_idx));
			if (status) {
				wlc_modesw_change_state(modesw_info, cfg, MSW_FAILED);
			} else {
				wlc_modesw_change_state(modesw_info, cfg, MSW_NOT_PENDING);
			}
			pmodesw_bsscfg->start_time = 0;
			return BCME_NOTREADY;
		}
	}
	WL_MODE_SWITCH(("wl%d: ALL cfgs are DONE (says cfg %d)\n",
		WLCWLUNIT(wlc), cfg->_idx));

	WL_MODE_SWITCH(("wl%d: Complete opmode change for cfg %d\n",
		WLCWLUNIT(wlc), cfg->_idx));
	wlc_user_wake_upd(wlc, WLC_USER_WAKE_REQ_VHT, FALSE);
	/* Update the modesw structure */
	pmodesw_bsscfg->timer_ctx->status = status;
	pmodesw_bsscfg->timer_ctx->oper_mode = cfg->oper_mode;
	pmodesw_bsscfg->timer_ctx->signal = signal;
	/* Unblock data fifo */
	if (wlc->block_datafifo & DATA_BLOCK_TXCHAIN) {
		WLC_BLOCK_DATAFIFO_CLEAR(wlc, DATA_BLOCK_TXCHAIN);
	}

	if (status) {
		wlc_modesw_change_state(wlc->modesw, cfg, MSW_FAILED);
	} else {
		wlc_modesw_change_state(wlc->modesw, cfg, MSW_NOT_PENDING);
	}
	if (CTRL_FLAGS_HAS(pmodesw_bsscfg->ctrl_flags,
			MODESW_CTRL_HANDLE_ALL_CFGS)) {
		FOREACH_AS_BSS(wlc, idx, icfg) {
			/* Call the registered callbacks */
			wlc_modesw_ctrl_hdl_all_cfgs(modesw_info, icfg,
					signal);
		}
	} else {
		wlc_modesw_notif_cb_notif(modesw_info, cfg, status,
			cfg->oper_mode, pmodesw_bsscfg->oper_mode_old, signal);

	}
	return BCME_OK;
}

/* Timer handler for
 * AP downgrade
 * BSSCFG clone
 * Opermode complete
 */
void
wlc_modesw_oper_mode_timer(bcm_timer_t *timer)
{
	wlc_modesw_cb_ctx_t *ctx = (wlc_modesw_cb_ctx_t*)timer_get_context(timer);
	wlc_info_t *wlc = (wlc_info_t *)ctx->modesw_info->wlc;
	wlc_bsscfg_t *bsscfg = wlc_bsscfg_find_by_ID(wlc, ctx->connID);
	modesw_bsscfg_cubby_t *pmodesw_bsscfg = NULL;
	uint8 notif = ctx->notif;

	/* in case bsscfg is freed before this callback is invoked */
	if (bsscfg == NULL) {
		WL_ERROR(("wl%d: %s: unable to find bsscfg by ID %p\n",
		          wlc->pub->unit, __FUNCTION__, OSL_OBFUSCATE_BUF(ctx)));
		return;
	}

	pmodesw_bsscfg = MODESW_BSSCFG_CUBBY(wlc->modesw, bsscfg);

	/* Reset notif state */
	ctx->notif = MODESW_TIMER_NULL;
	switch (notif) {
		case MODESW_TIMER_EXEC_CALLBACKS:
		{
			/* Unblock data fifo */
			if (wlc->block_datafifo & DATA_BLOCK_TXCHAIN) {
				WLC_BLOCK_DATAFIFO_CLEAR(wlc, DATA_BLOCK_TXCHAIN);
			}

			if (ctx->status) {
				wlc_modesw_change_state(wlc->modesw, ctx->cfg, MSW_FAILED);
			} else {
				wlc_modesw_change_state(wlc->modesw, ctx->cfg, MSW_NOT_PENDING);
			}
			if (CTRL_FLAGS_HAS(pmodesw_bsscfg->ctrl_flags,
				MODESW_CTRL_HANDLE_ALL_CFGS)) {
				int idx;
				wlc_bsscfg_t *icfg;
				FOREACH_AS_BSS(wlc, idx, icfg) {
					/* Call the registered callbacks */
					wlc_modesw_ctrl_hdl_all_cfgs(ctx->modesw_info, icfg,
						ctx->signal);
				}
			} else {
				wlc_modesw_notif_cb_notif(ctx->modesw_info, ctx->cfg, ctx->status,
					ctx->oper_mode, pmodesw_bsscfg->oper_mode_old, ctx->signal);

			}
			break;
		}
		case MODESW_TIMER_AP_BACKOFF_EXP:
			wlc_modesw_process_ap_backoff_expiry(wlc->modesw, bsscfg);
			break;
		case MODESW_TIMER_COMPLETE_DOWNGRADE:
			wlc_modesw_complete_downgrade_callback(wlc->modesw, bsscfg);
			break;
		default:
			WL_MODE_SWITCH(("Unknown scheduler for %s\n", __FUNCTION__));
			ASSERT(0);
			break;
	}
	return;
}

/* This function is responsible to understand the bandwidth
 * of the given operating mode and return the corresponding
 * bandwidth using chanpsec values. This is used to compare
 * the bandwidth of the operating mode and the chanspec
 */
uint16 wlc_modesw_get_bw_from_opermode(uint8 oper_mode, chanspec_t chspec)
{
	uint32 opermode_bw_chspec_map[] = {
		WL_CHANSPEC_BW_20,
		WL_CHANSPEC_BW_40,
		WL_CHANSPEC_BW_80,
		WL_CHANSPEC_BW_160
	};
	uint16 bw = DOT11_OPER_MODE_CHANNEL_WIDTH(oper_mode);
	uint8 bw160_8080 = DOT11_OPER_MODE_160_8080(oper_mode);

	bw = opermode_bw_chspec_map[bw];
	/* Based on VHT Op IE derived chanspec, differentiate between 80+80 and 160 */
	if (bw == WL_CHANSPEC_BW_80 && bw160_8080) {
		bw = CHSPEC_BW(chspec);
	}

	return bw;
}

static int
wlc_modesw_opmode_pending(wlc_modesw_info_t *modesw_info, wlc_bsscfg_t *cfg)
{
	modesw_bsscfg_cubby_t *pmodesw_bsscfg = NULL;
	uint8 state;
	pmodesw_bsscfg = MODESW_BSSCFG_CUBBY(modesw_info, cfg);
	state = pmodesw_bsscfg->state;

	if ((state != MSW_DN_PERFORM) &&
	    (state !=	MSW_UP_PERFORM) &&
	    (state != MSW_DN_DEFERRED) &&
	    (state != MSW_UP_DEFERRED) &&
	    (state != MSW_UP_AF_WAIT_ACK) &&
	    (state !=	MSW_NOT_PENDING)) {
			return BCME_NOTREADY;
		}
	return BCME_OK;
}

/* This function handles the pending downgrade after the Tx packets are sent out */
static void
wlc_modesw_resume_opmode_change(wlc_modesw_info_t *modesw_info, wlc_bsscfg_t *bsscfg)
{
	wlc_info_t *wlc = modesw_info->wlc;
	modesw_bsscfg_cubby_t *pmodesw_bsscfg = NULL;
#if defined(BCMDBG)
	modesw_bsscfg_cubby_t *ipmode_cfg = NULL;
#endif
	int idx;
	wlc_bsscfg_t* icfg;
	pmodesw_bsscfg = MODESW_BSSCFG_CUBBY(modesw_info, bsscfg);

	if (!pmodesw_bsscfg->inited || (pmodesw_bsscfg->state == MSW_NOT_PENDING)) {
		return;
	}
	WL_MODE_SWITCH(("wl%d: Resuming opmode for cfg = %d with state = %s\n",
		WLCWLUNIT(wlc), bsscfg->_idx, opmode_st_names[pmodesw_bsscfg->state].name));

	/* Check if other cfg's are done before any HW change */
	FOREACH_AS_BSS(wlc, idx, icfg) {
#if defined(BCMDBG)
		ipmode_cfg = MODESW_BSSCFG_CUBBY(modesw_info, icfg);
#endif
		if ((icfg != bsscfg) && wlc_modesw_opmode_pending(modesw_info, icfg)) {
#if defined(BCMDBG)
			WL_MODE_SWITCH(("wl%d: Opmode pending for cfg = %d"
				" with state = %s..Deferring cfg %d\n",
				WLCWLUNIT(wlc), icfg->_idx, ipmode_cfg ?
				opmode_st_names[ipmode_cfg->state].name : "",
				bsscfg->_idx));
#endif
			if (pmodesw_bsscfg->state == MSW_DN_PERFORM) {
				wlc_modesw_change_state(modesw_info, bsscfg, MSW_DN_DEFERRED);
			} else if (pmodesw_bsscfg->state == MSW_UP_PERFORM) {
				wlc_modesw_change_state(modesw_info, bsscfg, MSW_UP_DEFERRED);
			}
			return;
		}
	}
	/* Call actual HW change */
	pmodesw_bsscfg->resume = TRUE;
	wlc_modesw_perform_upgrade_downgrade(modesw_info, bsscfg);
	return;
}

/* Returns TRUE if the new operating mode settings are lower than
 * the existing operating mode.
 */
bool
wlc_modesw_is_downgrade(wlc_info_t *wlc, wlc_bsscfg_t *bsscfg,
	uint8 oper_mode_old, uint8 oper_mode_new)
{
	uint8 old_bw, new_bw, old_nss, new_nss, old160, new160;
	old_bw = DOT11_OPER_MODE_CHANNEL_WIDTH(oper_mode_old);
	new_bw = DOT11_OPER_MODE_CHANNEL_WIDTH(oper_mode_new);
	old_nss = DOT11_OPER_MODE_RXNSS(oper_mode_old);
	new_nss = DOT11_OPER_MODE_RXNSS(oper_mode_new);
	old160 = DOT11_OPER_MODE_160_8080(oper_mode_old);
	new160 = DOT11_OPER_MODE_160_8080(oper_mode_new);

	if (new_nss < old_nss)
		return TRUE;
	if (new_bw < old_bw)
		return TRUE;
	if (new160 < old160)
		return TRUE;
	return FALSE;
}

/* Handles STA Upgrade and Downgrade process
 */
static int
wlc_modesw_change_sta_oper_mode(wlc_modesw_info_t *modesw_info, wlc_bsscfg_t *bsscfg,
	uint8 oper_mode, uint8 enabled)
{
	wlc_info_t * wlc = modesw_info->wlc;
	struct scb *scb = NULL;
	modesw_bsscfg_cubby_t *pmodesw_bsscfg = MODESW_BSSCFG_CUBBY(modesw_info, bsscfg);
	ASSERT(bsscfg->associated);

	if (oper_mode == bsscfg->oper_mode) {
		WL_MODE_SWITCH(("No change in mode required. Returning...\n"));
		return BCME_OK;
	}

	if (wlc_modesw_is_connection_vht(wlc, bsscfg)) {
		WL_MODE_SWITCH(("VHT case\n"));
		scb = wlc_scbfindband(wlc, bsscfg, &bsscfg->BSSID,
			CHSPEC_BANDUNIT(bsscfg->current_bss->chanspec));

		bsscfg->oper_mode_enabled = enabled;

		if (oper_mode == bsscfg->oper_mode) {
			WL_MODE_SWITCH(("No change in mode required. Returning...\n"));
			return BCME_OK;
		}
		if (!enabled && scb) {
			scb->flags3 &= ~(SCB3_OPER_MODE_NOTIF);
			WL_MODE_SWITCH(("Op mode notif disable request enable = %d\n", enabled));
		}
	}
	pmodesw_bsscfg->start_time = OSL_SYSUPTIME();
	pmodesw_bsscfg->oper_mode_new = oper_mode;
	pmodesw_bsscfg->oper_mode_old = bsscfg->oper_mode;

	if (enabled) {
		wlc_user_wake_upd(wlc, WLC_USER_WAKE_REQ_VHT, TRUE);
		/* Downgrade */
		if (wlc_modesw_is_downgrade(wlc, bsscfg, bsscfg->oper_mode, oper_mode)) {
			wlc_modesw_change_state(modesw_info, bsscfg, MSW_DOWNGRADE_PENDING);
			pmodesw_bsscfg->new_chanspec =
				wlc_modesw_find_downgrade_chanspec(wlc,
					bsscfg, oper_mode, bsscfg->oper_mode);
			if (!CTRL_FLAGS_HAS(pmodesw_bsscfg->ctrl_flags,
					MODESW_CTRL_DN_SILENT_DNGRADE)) {
				WL_MODE_SWITCH(("modesw:DN:sendingAction\n"));
				/* send action frame */
				wlc_modesw_send_action_frame_request(wlc->modesw, bsscfg,
					&bsscfg->BSSID, oper_mode);
			} else {
				/* eg: case: obss pseudo upgrade is done for stats collection,
				* but based on that we see that obss is still active. So this
				* path will come on downgrade. So, downgrade without
				* sending action frame.
				*/
				WL_MODE_SWITCH(("modesw:DN:silentDN\n"));
				/* Directly perform downgrade without PM transitions */
				wlc_modesw_change_state(modesw_info, bsscfg, MSW_DN_PERFORM);
				wlc_modesw_resume_opmode_change(modesw_info, bsscfg);
			}
		} else {
			/* Upgrade */
			uint8 new_rxnss, old_rxnss;

			wlc_modesw_change_state(modesw_info, bsscfg, MSW_UPGRADE_PENDING);
			pmodesw_bsscfg->new_chanspec = wlc_modesw_find_upgrade_chanspec(modesw_info,
				bsscfg, oper_mode, bsscfg->oper_mode);
			new_rxnss = DOT11_OPER_MODE_RXNSS(pmodesw_bsscfg->oper_mode_new);
			old_rxnss = DOT11_OPER_MODE_RXNSS(pmodesw_bsscfg->oper_mode_old);
			if (pmodesw_bsscfg->new_chanspec == bsscfg->current_bss->chanspec &&
					(new_rxnss == old_rxnss)) {
				WL_MODE_SWITCH(("===========> No upgrade is possible\n"));
				wlc_modesw_change_state(modesw_info, bsscfg, MSW_NOT_PENDING);
				wlc_user_wake_upd(wlc, WLC_USER_WAKE_REQ_VHT, FALSE);
				/* Upgrade failed. inform functions of this failure */
				return BCME_BADOPTION;
			}

			WL_MODE_SWITCH((" Upgrading Started\n"));
			/* Directly perform upgrade without PM transitions */
			wlc_modesw_change_state(modesw_info, bsscfg, MSW_UP_PERFORM);
			wlc_modesw_resume_opmode_change(modesw_info, bsscfg);
		}
	} else {
		bsscfg->oper_mode = oper_mode;
	}
	return BCME_OK;
}

/* Returns the new chanpsec value which could be used to downgrade
 * the bsscfg.
 */
chanspec_t
wlc_modesw_find_downgrade_chanspec(wlc_info_t *wlc, wlc_bsscfg_t *cfg, uint8 oper_mode_new,
	uint8 oper_mode_old)
{
	chanspec_t ret_chspec = 0, curr_chspec;
	uint8 new_bw, old_bw, new160, old160;
	curr_chspec = cfg->current_bss->chanspec;
	new_bw = DOT11_OPER_MODE_CHANNEL_WIDTH(oper_mode_new);
	old_bw = DOT11_OPER_MODE_CHANNEL_WIDTH(oper_mode_old);
	new160 = DOT11_OPER_MODE_160_8080(oper_mode_new);
	old160 = DOT11_OPER_MODE_160_8080(oper_mode_old);

	if (old_bw <= new_bw && new160 == old160)
		return curr_chspec;

	if (new160 == DOT11_OPER_MODE_1608080MHZ) {
		ASSERT(FALSE);
	}
	else if (new_bw == DOT11_OPER_MODE_80MHZ)
		ret_chspec = wf_chspec_primary80_chspec(curr_chspec);
	else if (new_bw == DOT11_OPER_MODE_40MHZ)
		ret_chspec = wf_chspec_primary40_chspec(curr_chspec);
	else if (new_bw == DOT11_OPER_MODE_20MHZ)
		ret_chspec = wf_chspec_primary20_chspec(curr_chspec);
	return ret_chspec;
}

/* Returns the new chanpsec value which could be used to upgrade
 * the bsscfg.
 */
chanspec_t
wlc_modesw_find_upgrade_chanspec(wlc_modesw_info_t *modesw_info, wlc_bsscfg_t *cfg,
uint8 oper_mode_new, uint8 oper_mode_old)
{
	chanspec_t curr_chspec, def_chspec;
	uint8 new_bw, old_bw, def_bw, def_opermode, isnew_bw160;
	modesw_bsscfg_cubby_t *pmodesw_bsscfg = MODESW_BSSCFG_CUBBY(modesw_info, cfg);

	def_chspec = pmodesw_bsscfg->max_opermode_chanspec;
	def_opermode = wlc_modesw_derive_opermode(modesw_info, def_chspec, cfg,
		modesw_info->wlc->stf->op_rxstreams);

	new_bw = DOT11_OPER_MODE_CHANNEL_WIDTH(oper_mode_new);
	old_bw = DOT11_OPER_MODE_CHANNEL_WIDTH(oper_mode_old);
	def_bw = DOT11_OPER_MODE_CHANNEL_WIDTH(def_opermode);
	curr_chspec = cfg->current_bss->chanspec;
	isnew_bw160 = DOT11_OPER_MODE_160_8080(oper_mode_new);

	WL_MODE_SWITCH(("wl%d: Current bw = %x chspec = %x new_bw = %x orig_bw = %x "
			"def_chspec 0x%x new160 %d\n", WLCWLUNIT(modesw_info->wlc), old_bw,
			curr_chspec, new_bw, def_bw, def_chspec, isnew_bw160));

	if (!isnew_bw160) {
		/* Compare if the channel is different in max_opermode_chanspec
		 * which is required to avoid an upgrade to a different channel
		 */
		if ((old_bw >= new_bw) || (old_bw >= def_bw)) {
			return curr_chspec;
		}

		if (new_bw == DOT11_OPER_MODE_80MHZ) {
			if (CHSPEC_IS160(def_chspec))
				return wf_chspec_primary80_chspec(def_chspec);
		} else if (new_bw == DOT11_OPER_MODE_40MHZ) {
			if (CHSPEC_IS160(def_chspec))
				return wf_chspec_primary40_chspec(
						wf_chspec_primary80_chspec(def_chspec));
			else if (CHSPEC_IS80(def_chspec)) {
				return wf_chspec_primary40_chspec(def_chspec);
			}
		} else if (new_bw == DOT11_OPER_MODE_20MHZ) {
			ASSERT(FALSE);
		}
	}
	return def_chspec;

}

/* Function to override the current chspec for normal dngrade */
void
wlc_modesw_dynbw_tx_bw_override(wlc_modesw_info_t *modesw_info,
	wlc_bsscfg_t *bsscfg, uint32 *rspec_bw)
{
	modesw_bsscfg_cubby_t *pmodesw_bsscfg = NULL;
	chanspec_t override_chspec;

	ASSERT(bsscfg != NULL);
	pmodesw_bsscfg = MODESW_BSSCFG_CUBBY(modesw_info, bsscfg);
	ASSERT(pmodesw_bsscfg->inited);

	if (pmodesw_bsscfg->state != MSW_DOWNGRADE_PENDING) {
		return;
	}
	override_chspec = wlc_modesw_find_downgrade_chanspec(modesw_info->wlc, bsscfg,
		pmodesw_bsscfg->oper_mode_new, pmodesw_bsscfg->oper_mode_old);
	*rspec_bw = CHSPECBW_TO_RSPECBW(CHSPEC_BW(override_chspec));
	WL_MODE_SWITCH((" Sending out at overriden rspec bw = %x\n", *rspec_bw));
}

/* Sents Action frame Request to all the STA's Connected to AP
 */
void
wlc_modesw_ap_send_action_frames(wlc_modesw_info_t *modesw_info, wlc_bsscfg_t *bsscfg)
{
	wlc_info_t *wlc = modesw_info->wlc;
	modesw_bsscfg_cubby_t *pmodesw_bsscfg = NULL;
	struct scb_iter scbiter;
	struct scb *scb;

	pmodesw_bsscfg = MODESW_BSSCFG_CUBBY(modesw_info, bsscfg);
	pmodesw_bsscfg->action_sendout_counter = 0;
	FOREACH_BSS_SCB(wlc->scbstate, &scbiter, bsscfg, scb) {
		/* Sent Action frame only for Associated STA's */
		if (scb->state & ASSOCIATED) {
			pmodesw_bsscfg->action_sendout_counter++;
			WL_MODE_SWITCH(("Sending out frame no = %d\n",
				pmodesw_bsscfg->action_sendout_counter));
			wlc_modesw_send_action_frame_request(modesw_info, scb->bsscfg,
				&scb->ea, pmodesw_bsscfg->oper_mode_new);
		}
	}
	if ((pmodesw_bsscfg->state == MSW_DOWNGRADE_PENDING) &&
		(pmodesw_bsscfg->action_sendout_counter == 0)) {
		wlc_modesw_change_state(modesw_info, bsscfg, MSW_AP_DN_WAIT_DTIM);
	}
}

/* Handles AP Upgrade and Downgrade process
 */
static bool
wlc_modesw_change_ap_oper_mode(wlc_modesw_info_t *modesw_info, wlc_bsscfg_t *bsscfg,
	uint8 oper_mode, uint8 enabled)
{
	wlc_info_t * wlc = modesw_info->wlc;
	modesw_bsscfg_cubby_t *pmodesw_bsscfg = NULL;
	uint32 ctrl_flags;
	uint8 new_rxnss, old_rxnss;

	pmodesw_bsscfg = MODESW_BSSCFG_CUBBY(modesw_info, bsscfg);

	if (bsscfg->oper_mode == oper_mode &&
		bsscfg->oper_mode_enabled == enabled)
		return FALSE;

	bsscfg->oper_mode_enabled = enabled;

	if (!enabled) {
		return TRUE;
	}
	pmodesw_bsscfg->oper_mode_old = bsscfg->oper_mode;
	pmodesw_bsscfg->oper_mode_new = oper_mode;
	new_rxnss = DOT11_OPER_MODE_RXNSS(pmodesw_bsscfg->oper_mode_new);
	old_rxnss = DOT11_OPER_MODE_RXNSS(pmodesw_bsscfg->oper_mode_old);

	/* Upgrade */
	if (!wlc_modesw_is_downgrade(wlc, bsscfg, bsscfg->oper_mode, oper_mode)) {
		WL_MODE_SWITCH(("wl%d.%d: AP upgrade\n", WLCWLUNIT(wlc), WLC_BSSCFG_IDX(bsscfg)));
		pmodesw_bsscfg->new_chanspec = wlc_modesw_find_upgrade_chanspec(modesw_info,
			bsscfg, oper_mode, bsscfg->oper_mode);

		WL_MODE_SWITCH(("wl%d.%d: Got the new chanspec as %x bw = %x\n",
			WLCWLUNIT(wlc), WLC_BSSCFG_IDX(bsscfg),
			pmodesw_bsscfg->new_chanspec,
			CHSPEC_BW(pmodesw_bsscfg->new_chanspec)));

		wlc_modesw_change_state(modesw_info, bsscfg, MSW_UPGRADE_PENDING);
		/* Update current oper mode to reflect upgraded bw */
		bsscfg->oper_mode = oper_mode;
		ctrl_flags = pmodesw_bsscfg->ctrl_flags;
		if (!CTRL_FLAGS_HAS(ctrl_flags, (MODESW_CTRL_UP_SILENT_UPGRADE))) {
			/* Transition to this state for non-obss dyn bw cases */
			wlc_modesw_change_state(modesw_info, bsscfg, MSW_UP_PERFORM);
		}
		wlc_modesw_perform_upgrade_downgrade(modesw_info, bsscfg);
	} else {
	/* Downgrade */
		WL_MODE_SWITCH(("wl%d.%d: AP Downgrade Case\n", WLCWLUNIT(wlc),
				WLC_BSSCFG_IDX(bsscfg)));
		pmodesw_bsscfg->new_chanspec = wlc_modesw_find_downgrade_chanspec(wlc, bsscfg,
			oper_mode, bsscfg->oper_mode);
		if (!pmodesw_bsscfg->new_chanspec)
			return FALSE;
		WL_MODE_SWITCH(("wl%d: Got the new chanspec as %x bw = %x\n",
			WLCWLUNIT(wlc),
			pmodesw_bsscfg->new_chanspec,
			CHSPEC_BW(pmodesw_bsscfg->new_chanspec)));
		if (pmodesw_bsscfg->state == MSW_DOWNGRADE_PENDING) {
			/*
			 * For OBSS_DBS we wait for packets to drain and comeback here
			 * due to drain complete or after 2 secs due to Watchdog.
			 * In either case we UNBLOCK TX and just go ahead with BW_switch.
			 */
			WL_MODE_SWITCH(("wl%d:Entering %s again\n", WLCWLUNIT(wlc), __FUNCTION__));
			if (TXPKTPENDTOT(wlc) != 0) {
				WL_MODE_SWITCH(("wl%d:%s Drain not successful, Interference HIGH\n",
					WLCWLUNIT(wlc), __FUNCTION__));
			}
			if (wlc->block_datafifo & DATA_BLOCK_TXCHAIN) {
				/* Unblock and measure time at drain end */
				WLC_BLOCK_DATAFIFO_CLEAR(wlc, DATA_BLOCK_TXCHAIN);
			}
		} else {
			wlc_modesw_change_state(modesw_info, bsscfg, MSW_DOWNGRADE_PENDING);

			if (CTRL_FLAGS_HAS(pmodesw_bsscfg->ctrl_flags, MODESW_CTRL_AP_ACT_FRAMES) &&
				(new_rxnss == old_rxnss)) {
				/* For prot obss we do the drain before sending out action frames */
				if (TXPKTPENDTOT(wlc) != 0) {
					WLC_BLOCK_DATAFIFO_SET(wlc, DATA_BLOCK_TXCHAIN);
					wlc_modesw_change_state(wlc->modesw,
						bsscfg, MSW_WAIT_DRAIN);
					return TRUE;
				}
				if (wlc->block_datafifo & DATA_BLOCK_TXCHAIN) {
					/* Unblock and measure time at drain end */
					WLC_BLOCK_DATAFIFO_CLEAR(wlc, DATA_BLOCK_TXCHAIN);
				}
			}
		}
		/* Update current oper mode to reflect downgraded bw */
		bsscfg->oper_mode = oper_mode;
		if (!CTRL_FLAGS_HAS(pmodesw_bsscfg->ctrl_flags, MODESW_CTRL_DN_SILENT_DNGRADE)) {
			WL_MODE_SWITCH(("wl%d: Proper downgrade to %x\n",
				WLCWLUNIT(wlc), pmodesw_bsscfg->new_chanspec));
			wlc_modesw_ap_upd_bcn_act(modesw_info, bsscfg, pmodesw_bsscfg->state);
		} else {
			WL_MODE_SWITCH(("wl%d: Pseudo downgrade to %x\n",
				WLCWLUNIT(wlc), pmodesw_bsscfg->new_chanspec));

			wlc_modesw_perform_upgrade_downgrade(modesw_info, bsscfg);
		}
	}

	return TRUE;
}

/* Handles AP and STA case bandwidth Separately
 */
int
wlc_modesw_handle_oper_mode_notif_request(wlc_modesw_info_t *modesw_info,
	wlc_bsscfg_t *bsscfg, uint8 oper_mode, uint8 enabled, uint32 ctrl_flags)
{
	wlc_info_t *wlc = modesw_info->wlc;
	modesw_bsscfg_cubby_t *pmodesw_bsscfg;
	uint8 old_oper_mode;
	uint8 old_bw, new_bw, old_nss, new_nss, old160, new160;
	int err = BCME_OK;

	if (!bsscfg)
		return BCME_NOMEM;

	pmodesw_bsscfg = MODESW_BSSCFG_CUBBY(modesw_info, bsscfg);

	if ((wlc_modesw_is_connection_vht(wlc, bsscfg)) &&
		(!MODESW_BSS_VHT_ENAB(wlc, bsscfg))) {
		return BCME_UNSUPPORTED;
	}

	if (SCAN_IN_PROGRESS(wlc->scan)) {
		/* Abort any SCAN in progress */
		WL_MODE_SWITCH(("wl%d.%d: MODESW Aborting the SCAN\n", WLCWLUNIT(wlc),
			WLC_BSSCFG_IDX(bsscfg)));
		wlc_scan_abort(wlc->scan, WLC_E_STATUS_ABORT);
	}

	if (!bsscfg->oper_mode_enabled) {
		old_oper_mode = wlc_modesw_derive_opermode(wlc->modesw,
			bsscfg->current_bss->chanspec, bsscfg,
			wlc->stf->op_rxstreams);
	} else {
		old_oper_mode = bsscfg->oper_mode;
	}

	old_bw = DOT11_OPER_MODE_CHANNEL_WIDTH(old_oper_mode);
	new_bw = DOT11_OPER_MODE_CHANNEL_WIDTH(oper_mode);
	old_nss = DOT11_OPER_MODE_RXNSS(old_oper_mode);
	new_nss = DOT11_OPER_MODE_RXNSS(oper_mode);
	old160 = DOT11_OPER_MODE_160_8080(old_oper_mode);
	new160 = DOT11_OPER_MODE_160_8080(oper_mode);

	if (MODE_SWITCH_IN_PROGRESS(wlc->modesw)) {
		WL_MODE_SWITCH(("wl%d: bsscfg->oper_mode_enabled re-entry %d\n",
			WLCWLUNIT(wlc), bsscfg->oper_mode_enabled));
	}

	/* For now we only support either an upgrade of  Nss/BW, or a downgrade
	 * of Nss/BW, not a combination of up/downgrade. Code currently handles
	 * an upgrade by changing the operation mode immediately and waiting for
	 * annoucing the capability, and handles a downgrade by announcing the
	 * lower capability, waiting for peers to act on the notification, then changing
	 * the operating mode. Handling a split up/downgrade would involve more
	 * code to change part of our operational mode immediatly, and part after
	 * a delay. Some hardware may not be able to support the intermmediate
	 * mode. The split up/downgrade is not an important use case, so avoiding
	 * the code complication.
	 */

	/* Skip handling of a combined upgrade/downgrade of Nss and BW */
	if (((new_bw < old_bw) && (new_nss > old_nss)) ||
			((new_bw > old_bw) && (new_nss < old_nss)) ||
			((new_nss != old_nss) && (old160 != new160)) ||
			(new_bw > DOT11_OPER_MODE_80MHZ)) {
		WL_MODE_SWITCH(("wl%d: Rejecting new bw: %d, old bw: %d; new nss: %d, old nss: %d "
				"old160: %d new160: %d\n", WLCWLUNIT(wlc), new_bw, old_bw,
				new_nss, old_nss, old160, new160));
		return BCME_BADARG;
	}

	if ((pmodesw_bsscfg->state != MSW_NOT_PENDING) &&
		(pmodesw_bsscfg->state != MSW_FAILED))
		return BCME_NOTREADY;

	WL_MODE_SWITCH(("wl%d.%d: Processing new bw: %d, old bw: %d; new nss: %d, old nss: %d "
			"old160: %d new160: %d\n", WLCWLUNIT(wlc), WLC_BSSCFG_IDX(bsscfg),
			new_bw, old_bw, new_nss, old_nss, old160, new160));

	pmodesw_bsscfg->ctrl_flags = ctrl_flags;

	if (BSSCFG_AP(bsscfg) || BSSCFG_IBSS(bsscfg)) {
		/* Initialize the AP operating mode if UP */
		WL_MODE_SWITCH(("wl%d.%d AP CASE\n", WLCWLUNIT(wlc), WLC_BSSCFG_IDX(bsscfg)));
		if ((enabled && !bsscfg->oper_mode_enabled && bsscfg->up) ||
				(enabled && pmodesw_bsscfg->timer_ctx == NULL)) {
			pmodesw_bsscfg->max_opermode_chanspec =
				bsscfg->current_bss->chanspec;
			bsscfg->oper_mode_enabled = enabled;
			/* Initialize the oper_mode */
			bsscfg->oper_mode =
				wlc_modesw_derive_opermode(modesw_info,
				bsscfg->current_bss->chanspec, bsscfg, wlc->stf->op_rxstreams);
			if (wlc_modesw_alloc_context(modesw_info, bsscfg) != BCME_OK) {
				return BCME_NOMEM;
			}
		}
		if (bsscfg->up) {
			wlc_modesw_change_ap_oper_mode(modesw_info, bsscfg, oper_mode,
				enabled);
		} else {
			bsscfg->oper_mode = oper_mode;
			bsscfg->oper_mode_enabled = enabled;
		}
	}

	if (BSSCFG_INFRA_STA(bsscfg)) {
		if (WLC_BSS_ASSOC_NOT_ROAM(bsscfg)) {
			struct scb *scb = NULL;

			scb = wlc_scbfindband(wlc, bsscfg, &bsscfg->BSSID,
				CHSPEC_BANDUNIT(bsscfg->current_bss->chanspec));
			if (scb) {
				BCM_REFERENCE(scb);
				/* for VHT AP, if oper mode is not supported, throw error
				* and continue with other means of mode switch
				* (MIMOPS, CH WIDTH etc)
				*/
				if (wlc_modesw_is_connection_vht(wlc, bsscfg) &&
					!(SCB_OPER_MODE_NOTIF_CAP(scb))) {
					WL_ERROR(("wl%d: No capability for opermode switch in"
						"VHT AP....Unexpected..\n", WLCWLUNIT(wlc)));
				}
			}

			if (enabled && !bsscfg->oper_mode_enabled) {
				bsscfg->oper_mode_enabled = enabled;
				bsscfg->oper_mode =
					wlc_modesw_derive_opermode(wlc->modesw,
					bsscfg->current_bss->chanspec, bsscfg,
					wlc->stf->op_rxstreams);
			}
			err = wlc_modesw_change_sta_oper_mode(modesw_info, bsscfg,
				oper_mode, enabled);
		} else {
			bsscfg->oper_mode = oper_mode;
			bsscfg->oper_mode_enabled = enabled;
		}
	}

	if (!enabled) {
		bsscfg->oper_mode = (uint8)FALSE;
		return TRUE;
	}
	return err;
}

/**
 * The VHT Operating Mode Notification element is used to notify STAs that the transmitting STA is
 * changing one or more of its operating channel width, the maximum number of spatial streams it
 * can receive, and its LDPC receive preference.
 *
 * Pass chanspec to get respective VHT oper mode notification bandwidth (DOT11_OPER_MODE_*)
 */
uint8
wlc_modesw_get_oper_bw(chanspec_t chanspec)
{
	uint16 ch_bw = CHSPEC_BW(chanspec);

	switch (ch_bw) {
		case WL_CHANSPEC_BW_320:
			return DOT11_OPER_MODE_80MHZ;
		case WL_CHANSPEC_BW_160:
			return DOT11_OPER_MODE_80MHZ;
		case WL_CHANSPEC_BW_80:
			return DOT11_OPER_MODE_80MHZ;
		case WL_CHANSPEC_BW_40:
			return DOT11_OPER_MODE_40MHZ;
		case WL_CHANSPEC_BW_20:
			return DOT11_OPER_MODE_20MHZ;
		default: /* other unhandled cases */
			ASSERT(FALSE);
	}

	return DOT11_OPER_MODE_20MHZ;
}

/* Prepares the operating mode field based upon the
 * bandwidth specified in the given chanspec and rx streams
 * configured for the WLC.
 */
uint8
wlc_modesw_derive_opermode(wlc_modesw_info_t *modesw_info, chanspec_t chanspec,
	wlc_bsscfg_t *bsscfg, uint8 rxstreams)
{
	wlc_info_t *wlc = modesw_info->wlc;
	uint8 bw = DOT11_OPER_MODE_20MHZ, rxnss = 0, rxnss_type, oper_mode, bw160 = 0;

	bw = wlc_modesw_get_oper_bw(chanspec);
	rxnss_type = FALSE; /* Currently only type 0 is supported */
	rxnss =  MIN(rxstreams, VHT_CAP_MCS_MAP_NSS_MAX);

	if (CHSPEC_IS160(chanspec)) {
		bw160 = TRUE;
	}

	if (wlc_modesw_is_connection_vht(wlc, bsscfg)) {
		oper_mode = DOT11_D8_OPER_MODE(rxnss_type, rxnss, FALSE, bw160, bw);
#if defined(WL_AIR_IQ)
	} else if (wlc_airiq_phymode_3p1(wlc)) {
		/* Air-IQ 3+1 mode unrestricted by VHT configuration, or
		 * 2.4 GHz band limitations
		 */
		oper_mode = DOT11_D8_OPER_MODE(rxnss_type, rxnss, FALSE, bw160, bw);
#endif /* WL_AIR_IQ */
	} else {
		oper_mode = DOT11_D8_OPER_MODE(rxnss_type, rxnss, FALSE, FALSE, bw);
	}

	return oper_mode;
}

/* This function will check the txstatus value for the Action frame request.
* If ACK not Received,Call Action Frame Request again and Return FALSE -> no cb_ctx will happen
* If retry limit  exceeded,Send disassoc Reuest and return TRUE so that we can clear the scb cb_ctx
* If ACK Received properly,return TRUE so that we can clear the scb cb_ctx
*/
static bool
wlc_modesw_process_action_frame_status(wlc_info_t *wlc, wlc_bsscfg_t *bsscfg, struct scb *scb,
uint txstatus)
{
	modesw_scb_cubby_t *pmodesw_scb;
	modesw_bsscfg_cubby_t *pmodesw_bsscfg, *ipmode_cfg;
	wlc_bsscfg_t *icfg;
	int idx;

	pmodesw_bsscfg = MODESW_BSSCFG_CUBBY(wlc->modesw, bsscfg);

	ASSERT(scb != NULL);
	pmodesw_scb = MODESW_SCB_CUBBY(wlc->modesw, scb);

	if (BSSCFG_AP(bsscfg)) {
		WL_MODE_SWITCH(("Value of sendout counter = %d\n",
			pmodesw_bsscfg->action_sendout_counter));
		pmodesw_bsscfg->action_sendout_counter--;
	}

	if (txstatus & TX_STATUS_ACK_RCV) {
		WL_ERROR(("wl%d: cfg = %d Action Frame Ack received\n",
			WLCWLUNIT(wlc), bsscfg->_idx));
		 /* Reset the Retry counter if ACK is received properly */
		 pmodesw_scb->modesw_retry_counter = 0;
	}
	else if ((txstatus & TX_STATUS_MASK) == TX_STATUS_NO_ACK)
	{
		WL_ERROR(("ACK NOT RECEIVED... retrying....%d\n",
			pmodesw_scb->modesw_retry_counter+1));
		if (pmodesw_scb->modesw_retry_counter <=
			ACTION_FRAME_RETRY_LIMIT) {
			pmodesw_scb->modesw_retry_counter++;
			/* Increment the sendout counter only for AP case */
			if (BSSCFG_AP(bsscfg))
			pmodesw_bsscfg->action_sendout_counter++;
			/* Send Action frame again */
			wlc_modesw_send_action_frame_request(wlc->modesw,
			scb->bsscfg, &scb->ea,
			pmodesw_bsscfg->oper_mode_new);
			return FALSE;
		} else {
			/* Retry limit Exceeded */
			pmodesw_scb->modesw_retry_counter = 0;
			/* Disassoc the non-acking recipient
			* For STA and PSTAs, they'll roam and reassoc back
			*/
			if (CTRL_FLAGS_HAS(pmodesw_bsscfg->ctrl_flags,
					MODESW_CTRL_NO_ACK_DISASSOC)) {
				wlc_senddisassoc(wlc, bsscfg, scb, &scb->ea,
					&bsscfg->BSSID, &bsscfg->cur_etheraddr,
					DOT11_RC_INACTIVITY);
			}
			if ((BSSCFG_STA(bsscfg)) &&
				(wlc_modesw_oper_mode_complete(wlc->modesw, bsscfg, BCME_ERROR,
				MODESW_ACTION_FAILURE) == BCME_NOTREADY)) {
			WL_MODE_SWITCH(("wl%d: Resume others (cfg %d)\n",
				WLCWLUNIT(wlc), bsscfg->_idx));
			FOREACH_AS_BSS(wlc, idx, icfg) {
				ipmode_cfg = MODESW_BSSCFG_CUBBY(wlc->modesw, icfg);
				if ((icfg != bsscfg) && ipmode_cfg->inited &&
					(ipmode_cfg->state == MSW_DN_DEFERRED)) {
					ipmode_cfg->state = MSW_DN_PERFORM;
					wlc_modesw_resume_opmode_change(wlc->modesw, icfg);
				}
			}
			wlc_modesw_ctrl_hdl_all_cfgs(wlc->modesw, bsscfg,
				MODESW_ACTION_FAILURE);
			}
		}
	}
	return TRUE;
}

/* Receives the Frame Acknowledgement and Retries till ACK received Properly
 * and Updates PM States Properly
 */
static void
wlc_modesw_send_action_frame_complete(wlc_info_t *wlc, uint txstatus, void *arg, void *pkt)
{
	wlc_bsscfg_t *bsscfg;
	struct scb *scb;
	modesw_bsscfg_cubby_t *pmodesw_bsscfg;

	WL_MODE_SWITCH(("wlc_modesw_send_action_frame_complete called\n"));

	scb = WLPKTTAGSCBGET(wlc, pkt);
	/* make sure the scb still exists */
	if (scb == NULL) {
		WL_ERROR(("wl%d: %s: unable to find scb from the pkt %p\n",
			wlc->pub->unit, __FUNCTION__, OSL_OBFUSCATE_BUF(pkt)));
		wlc_user_wake_upd(wlc, WLC_USER_WAKE_REQ_VHT, FALSE);
		return;
	}
	bsscfg = SCB_BSSCFG(scb);
	if (scb->mark & (SCB_DEL_IN_PROG | SCB_MARK_TO_DEL)) {
		WL_MODE_SWITCH(("wl%d: cfg %d scb->mark(%x) DEL_IN_PROG | MARK_TO_DEL set\n",
			WLCWLUNIT(wlc), bsscfg->_idx,
			(scb->mark & (SCB_DEL_IN_PROG | SCB_MARK_TO_DEL))));
		return;
	}

	pmodesw_bsscfg = MODESW_BSSCFG_CUBBY(wlc->modesw, bsscfg);
	/* Make sure that we have oper mode change pending for this cfg.
	* It may happen that we clear the oper mode context for this cfg
	* due to timeout.
	*/
	if (!pmodesw_bsscfg || ((pmodesw_bsscfg->state != MSW_DN_AF_WAIT_ACK) &&
		(pmodesw_bsscfg->state != MSW_UP_AF_WAIT_ACK))) {
		return;
	}

	/* If txststus indicates free without try (status 0) then do not retry, it can result in
	 * recursion.
	 */
	if (txstatus == 0) {
		WL_ERROR(("wl%d: %s: tx status indicates no transmission, FAIL\n",
			wlc->pub->unit, __FUNCTION__));
		return;
	}
	/* Retry Action frame sending upto RETRY LIMIT if ACK not received for STA and AP case */
	if (wlc_modesw_process_action_frame_status(wlc, bsscfg, scb, txstatus) == TRUE) {
		/* Upgrade or Downgrade the Bandwidth only for STA case -
		* This will be called only if ACK is successfully received or Retry Limit exceeded
		*/
	}
	/* For Upgrade Case : After all ACKs are received - set state as  MODESW_UP_AP_COMPLETE */
	if (pmodesw_bsscfg->action_sendout_counter == 0 && (BSSCFG_AP(bsscfg)) &&
		pmodesw_bsscfg->state == MSW_UP_AF_WAIT_ACK) {
		wlc_modesw_oper_mode_complete(wlc->modesw, bsscfg, BCME_OK, MODESW_UP_AP_COMPLETE);
	}
}

/* Return the current state of the modesw module for given bsscfg */
bool
wlc_modesw_opmode_ie_reqd(wlc_modesw_info_t *modesw_info, wlc_bsscfg_t *bsscfg)
{
	modesw_bsscfg_cubby_t *pmodesw_bsscfg = NULL;
	wlc_info_t *wlc = modesw_info->wlc;
	uint8 ret = FALSE, narrow_nss = FALSE;

	ASSERT(bsscfg != NULL);

	pmodesw_bsscfg = MODESW_BSSCFG_CUBBY(modesw_info, bsscfg);
	narrow_nss = (((uint)(DOT11_OPER_MODE_RXNSS(bsscfg->oper_mode)))
		< WLC_BITSCNT(wlc->stf->hw_rxchain_cap_bmp));

	if ((bsscfg->oper_mode_enabled) &&
		(narrow_nss || (pmodesw_bsscfg->state == MSW_UP_PERFORM))) {
		ret = TRUE;
	}
	return ret;
}

/* Prepare and send the operating mode notification action frame
 * Registers a callback to handle the acknowledgement
 */
static int
wlc_modesw_send_action_frame_request(wlc_modesw_info_t *modesw_info, wlc_bsscfg_t *bsscfg,
	const struct ether_addr *ea, uint8 oper_mode_new) {
	struct scb *scb = NULL;
	void *p;
	uint8 *pbody;
	uint body_len;
	struct dot11_action_vht_oper_mode *ahdr;
	struct dot11_action_ht_ch_width *ht_hdr;
	struct dot11_action_ht_mimops *ht_mimops_hdr;
	wlc_info_t *wlc = modesw_info->wlc;
	modesw_scb_cubby_t *pmodesw_scb;
	modesw_bsscfg_cubby_t *pmodesw_bsscfg = NULL;
	wlc_pkttag_t* pkttag;
	int error;

	ASSERT(bsscfg != NULL);
	pmodesw_bsscfg = MODESW_BSSCFG_CUBBY(modesw_info, bsscfg);

	scb = wlc_scbfindband(wlc, bsscfg, ea,
		CHSPEC_BANDUNIT(bsscfg->current_bss->chanspec));

	/* If STA disassoc during this time, return */
	if (scb == NULL) {
		WL_ERROR(("Inside %s scb not found\n", __FUNCTION__));
		return BCME_OK;
	}

	if (scb->mark & (SCB_DEL_IN_PROG | SCB_MARK_TO_DEL)) {
		WL_MODE_SWITCH(("wl%d: cfg %d scb->mark(%x) DEL_IN_PROG | MARK_TO_DEL set\n",
			WLCWLUNIT(wlc), bsscfg->_idx,
			(scb->mark & (SCB_DEL_IN_PROG | SCB_MARK_TO_DEL))));
		return BCME_OK;
	}
	/* Legacy Peer */
	if (!wlc_modesw_is_connection_vht(wlc, bsscfg) &&
	    !wlc_modesw_is_connection_ht(wlc, bsscfg)) {
		/* Legacy Peer. Skip action frame stage */
		pmodesw_bsscfg->oper_mode_new = oper_mode_new;
		if (wlc_modesw_is_downgrade(wlc, bsscfg,
		    pmodesw_bsscfg->oper_mode_old, oper_mode_new)) {
			wlc_modesw_change_state(modesw_info, bsscfg, MSW_DN_AF_WAIT_ACK);
		} else {
			wlc_modesw_change_state(modesw_info, bsscfg, MSW_UP_AF_WAIT_ACK);
		}
		return BCME_OK;
	}

	if (wlc_modesw_is_connection_vht(wlc, bsscfg))
		body_len = sizeof(struct dot11_action_vht_oper_mode);
	else
		body_len = sizeof(struct dot11_action_ht_ch_width);

	p = wlc_frame_get_action(wlc, ea, &bsscfg->cur_etheraddr,
		&bsscfg->BSSID, body_len, &pbody, DOT11_ACTION_NOTIFICATION);
	if (p == NULL) {
		WL_ERROR(("Unable to allocate the mgmt frame\n"));
		return BCME_NOMEM;
	}

	/* Avoid NULL frame for this pkt in PM2 */
	pkttag = WLPKTTAG(p);
	pkttag->flags3 |= WLF3_NO_PMCHANGE;

	if (SCB_OPER_MODE_NOTIF_CAP(scb) &&
		wlc_modesw_is_connection_vht(wlc, bsscfg)) {
		WL_MODE_SWITCH(("wl%d: cfg %d Send Oper Mode Action Frame..\n", WLCWLUNIT(wlc),
			bsscfg->_idx));
		ahdr = (struct dot11_action_vht_oper_mode *)pbody;
		ahdr->category = DOT11_ACTION_CAT_VHT;
		ahdr->action = DOT11_VHT_ACTION_OPER_MODE_NOTIF;
		ahdr->mode = oper_mode_new;
	} else if (wlc_modesw_is_connection_vht(wlc, bsscfg) ||
			wlc_modesw_is_connection_ht(wlc, bsscfg)) {
		if (DOT11_OPER_MODE_RXNSS(pmodesw_bsscfg->oper_mode_old)
			!= DOT11_OPER_MODE_RXNSS(pmodesw_bsscfg->oper_mode_new)) {
			WL_MODE_SWITCH(("wl%d: cfg %d Send MIMO PS Action Frame..\n",
				WLCWLUNIT(wlc), bsscfg->_idx));
			/* NSS change needs MIMOPS action frame */
			ht_mimops_hdr = (struct dot11_action_ht_mimops *)pbody;
			ht_mimops_hdr->category = DOT11_ACTION_CAT_HT;
			ht_mimops_hdr->action = DOT11_ACTION_ID_HT_MIMO_PS;
			if (wlc_modesw_is_downgrade(wlc, bsscfg, bsscfg->oper_mode,
				oper_mode_new)) {
				ht_mimops_hdr->control = SM_PWRSAVE_ENABLE;
			} else {
				ht_mimops_hdr->control = 0;
			}
		} else {
			ht_hdr = (struct dot11_action_ht_ch_width *) pbody;
			ht_hdr->category = DOT11_ACTION_CAT_HT;
			ht_hdr->action = DOT11_ACTION_ID_HT_CH_WIDTH;
			ht_hdr->ch_width = DOT11_OPER_MODE_CHANNEL_WIDTH(oper_mode_new);
		}
	}
	pmodesw_bsscfg->oper_mode_new = oper_mode_new;

	pmodesw_scb = MODESW_SCB_CUBBY(wlc->modesw, scb);
	pmodesw_scb->modesw_retry_counter = 0;

	error = wlc_pcb_fn_register(wlc->pcb, wlc_modesw_send_action_frame_complete,
		(void*)pmodesw_scb, p);
	if (error != BCME_OK) {
		PKTFREE(wlc->osh, p, TRUE);
		return error;
	}

	wlc_sendmgmt(wlc, p, scb);
	WL_MODE_SWITCH(("Registering the action frame callback in state %s for cfg %d\n",
		opmode_st_names[pmodesw_bsscfg->state].name, bsscfg->_idx));
	if (wlc_modesw_is_downgrade(wlc, bsscfg, pmodesw_bsscfg->oper_mode_old,
		oper_mode_new)) {
		wlc_modesw_change_state(modesw_info, bsscfg, MSW_DN_AF_WAIT_ACK);
	} else {
		wlc_modesw_change_state(modesw_info, bsscfg, MSW_UP_AF_WAIT_ACK);
	}
	return BCME_OK;
}

/* Function finds the New Bandwidth depending on the Switch Type
*	bw is an IN/OUT parameter
*/
static int
wlc_modesw_get_next_bw(uint8 *bw, uint8 switch_type, uint8 max_bw)
{
	uint8 new_bw = 0;

	if (switch_type == BW_SWITCH_TYPE_DNGRADE) {
		if (*bw == DOT11_OPER_MODE_20MHZ)
			return BCME_ERROR;

		new_bw = *bw - 1;
	} else if (switch_type == BW_SWITCH_TYPE_UPGRADE) {
		new_bw = *bw + 1;
	}
	WL_MODE_SWITCH(("%s:cur:%d,max:%d,new:%d\n", __FUNCTION__, *bw, max_bw, new_bw));
	if (new_bw > max_bw)
		return BCME_ERROR;

	*bw = new_bw;

	return BCME_OK;
}

/* This function mainly identifies whether the connection is VHT or HT
*   and calls the Notify Request function to switch the Bandwidth
*/
int
wlc_modesw_bw_switch(wlc_modesw_info_t *modesw_info,
	chanspec_t chanspec, uint8 switch_type, wlc_bsscfg_t *cfg, uint32 ctrl_flags)
{
	int iov_oper_mode = 0;
	uint8 oper_mode = 0;
	uint8 max_bw = 0, bw = 0, bw160_8080 = 0;
	int err = BCME_OK;
	bool enabled = TRUE;
	modesw_bsscfg_cubby_t *pmodesw_bsscfg =	MODESW_BSSCFG_CUBBY(modesw_info, cfg);

	if (wlc_modesw_is_req_valid(modesw_info, cfg) != TRUE) {
		return BCME_BUSY;
	}

	pmodesw_bsscfg->ctrl_flags = ctrl_flags;
	/* send ONLY action frame now */
	if (CTRL_FLAGS_HAS(ctrl_flags, MODESW_CTRL_UP_ACTION_FRAMES_ONLY)) {
		wlc_modesw_change_state(modesw_info, cfg, MSW_UPGRADE_PENDING);
		if (BSSCFG_STA(cfg)) {
			return wlc_modesw_send_action_frame_request(modesw_info, cfg,
				&cfg->BSSID, pmodesw_bsscfg->oper_mode_new);
		} else {
			wlc_modesw_ap_upd_bcn_act(modesw_info, cfg,
				pmodesw_bsscfg->state);
			if (pmodesw_bsscfg->action_sendout_counter == 0) {
				wlc_modesw_oper_mode_complete(modesw_info, cfg, BCME_OK,
					MODESW_UP_AP_COMPLETE);
			}
			return BCME_OK;
		}
	}
	iov_oper_mode = cfg->oper_mode & 0xff;
	if (wlc_modesw_is_connection_vht(modesw_info->wlc, cfg)) {
		if (WL_BW_CAP_160MHZ(modesw_info->wlc->band->bw_cap)) {
			max_bw = WL_BW_160MHZ;
		} else {
			max_bw = WL_BW_80MHZ;
		}
	} else {
		max_bw = WL_BW_40MHZ;
	}
	if (!cfg->oper_mode_enabled) {
		/* if not enabled, based on current bw, set values. TBD:
		* nss not taken care
		*/
		oper_mode = wlc_modesw_derive_opermode(modesw_info,
			chanspec, cfg, modesw_info->wlc->stf->op_rxstreams);
	} else {
		oper_mode = cfg->oper_mode;
	}
	bw = DOT11_OPER_MODE_CHANNEL_WIDTH(oper_mode);
	bw160_8080 = DOT11_OPER_MODE_160_8080(oper_mode);
	if (bw160_8080) {
		/* Bandwidth conversion from
		 * IEEE 802.11 REVmc D8.0/802.11-2016 of spec draft
		 */
		bw = WL_BW_160MHZ;
		bw160_8080 = 0;
	}
	if ((err = wlc_modesw_get_next_bw(&bw, switch_type, max_bw)) ==
		BCME_OK) {
		if (wlc_modesw_is_connection_vht(modesw_info->wlc, cfg)) {
			if (bw == WL_BW_160MHZ) {
				/* Bandwidth conversion to
				 * IEEE 802.11 REVmc D8.0/802.11-2016 of spec draft
				 */
				bw = WL_BW_80MHZ;
				bw160_8080 = DOT11_OPER_MODE_1608080MHZ;
			}
			iov_oper_mode = DOT11_D8_OPER_MODE(0, DOT11_OPER_MODE_RXNSS(oper_mode),
					0, bw160_8080, bw);
			WL_MODE_SWITCH(("%s:conVHT:%x\n", __FUNCTION__, iov_oper_mode));
		} else {
			iov_oper_mode = bw;
			WL_MODE_SWITCH(("%s:conHT: %x\n", __FUNCTION__, iov_oper_mode));
		}
		if (wlc_modesw_is_req_valid(modesw_info, cfg) != TRUE)
			return BCME_BUSY;
		err = wlc_modesw_handle_oper_mode_notif_request(modesw_info, cfg,
			(uint8)iov_oper_mode, enabled, ctrl_flags);
	} else {
		WL_MODE_SWITCH(("wl%d: %s: error\n", WLCWLUNIT(modesw_info->wlc),  __FUNCTION__));
	}
	return err;
}

/* Function restores all modesw variables and states to
* default values
*/
static void
wlc_modesw_restore_defaults(void *ctx, wlc_bsscfg_t *bsscfg, bool isup)
{
	wlc_modesw_info_t *modesw_info = (wlc_modesw_info_t *)ctx;
	modesw_bsscfg_cubby_t *pmodesw_bsscfg = MODESW_BSSCFG_CUBBY(modesw_info, bsscfg);
	if (!pmodesw_bsscfg->inited)
		return;
	WL_MODE_SWITCH(("wl%d: Restore defaults for cfg %d up = %d\n",
			WLCWLUNIT(modesw_info->wlc), bsscfg->_idx, isup));
	if ((pmodesw_bsscfg->state != MSW_NOT_PENDING) &&
		(pmodesw_bsscfg->state != MSW_FAILED) &&
		(!isup)) {
		WL_MODE_SWITCH(("wl%d: Notify cleanup for cfg %d state = %d\n",
			WLCWLUNIT(modesw_info->wlc), bsscfg->_idx, pmodesw_bsscfg->state));
		wlc_modesw_notify_cleanup(modesw_info, bsscfg);
	}
	pmodesw_bsscfg->state = MSW_NOT_PENDING;
	pmodesw_bsscfg->oper_mode_new = 0;
	pmodesw_bsscfg->oper_mode_old = 0;

}

/* Function to reset the oper mode
 */
static void
wlc_modesw_reset_opmode(void *ctx, wlc_bsscfg_t *bsscfg)
{
	wlc_modesw_info_t *modesw_info = (wlc_modesw_info_t *)ctx;
	wlc_info_t *wlc = modesw_info->wlc;
	modesw_bsscfg_cubby_t *pmodesw_bsscfg = MODESW_BSSCFG_CUBBY(modesw_info, bsscfg);

#ifdef WL_AIR_IQ
	if (wlc_airiq_phymode_3p1(wlc)) {
		WL_AIRIQ(("wl%d: %s: Aborting Air-IQ scan\n", WLCWLUNIT(wlc),
			__FUNCTION__));
		wlc_airiq_scan_abort(wlc->airiq, TRUE);
	}
#endif /* WL_AIR_IQ */

	bsscfg->oper_mode_enabled = FALSE;

	bsscfg->oper_mode = wlc_modesw_derive_opermode(modesw_info, wlc->default_bss->chanspec,
			bsscfg, wlc->stf->op_rxstreams);

	pmodesw_bsscfg->opmode_disable_dtim_cnt = MODESW_DISABLE_OMN_DTIMS;

	WL_MODE_SWITCH(("wl%d: %s oper_mode 0x%x op_mode_enabled %d max_opmode_chspec 0x%x\n",
			WLCWLUNIT(wlc), __FUNCTION__, bsscfg->oper_mode, bsscfg->oper_mode_enabled,
			pmodesw_bsscfg->max_opermode_chanspec));

}

/* Notify cleanup of mode switching for this CFG */
static void
wlc_modesw_notify_cleanup(wlc_modesw_info_t* modesw_info, wlc_bsscfg_t* bsscfg)
{
	wlc_info_t *wlc = modesw_info->wlc;
	wlc_bsscfg_t *icfg = NULL;
	modesw_bsscfg_cubby_t *ipmode_cfg = NULL;
	int idx = 0;
	if (wlc_modesw_oper_mode_complete(modesw_info, bsscfg,
			BCME_OK, MODESW_CLEANUP) == BCME_NOTREADY) {
		WL_MODE_SWITCH(("wl%d: Resume others (cfg %d)\n",
			WLCWLUNIT(wlc), bsscfg->_idx));
		FOREACH_AS_BSS(wlc, idx, icfg) {
			ipmode_cfg = MODESW_BSSCFG_CUBBY(modesw_info, icfg);
			if ((icfg != bsscfg) && ipmode_cfg->inited &&
				(ipmode_cfg->state == MSW_DN_DEFERRED)) {
				ipmode_cfg->state = MSW_DN_PERFORM;
				if (BSSCFG_STA(icfg)) {
					wlc_modesw_resume_opmode_change(modesw_info, icfg);
				}
			}
		}
	}
}

/* Callback from CSA. This Function will reset
* the bsscfg variables on channel change.
*/
#ifdef WLCSA
void
wlc_modesw_csa_notif(wlc_info_t *wlc, int signal, wlc_bsscfg_t *cfg)
{
	wlc_modesw_info_t *modesw_info = wlc->modesw;
	modesw_bsscfg_cubby_t *pmodesw_bsscfg;

	pmodesw_bsscfg = MODESW_BSSCFG_CUBBY(modesw_info, cfg);
	ASSERT(pmodesw_bsscfg->inited);

	if ((signal == CSA_CHANNEL_CHANGE_START_INFRA) && (!pmodesw_bsscfg->is_csa_lock)) {
		WL_MODE_SWITCH(("%s:Got CSA info. resetting modesw\n", __FUNCTION__));
		pmodesw_bsscfg->is_csa_lock = TRUE;
		wlc_modesw_restore_defaults(modesw_info, cfg, FALSE);
		wlc_modesw_reset_opmode(modesw_info, cfg);

	} else if (signal == CSA_CHANNEL_CHANGE_END) {
		pmodesw_bsscfg->is_csa_lock = FALSE;
	}
}
#endif /* WLCSA */

/* bsscfg_updown cb is deprecated and replaced with bsscfg_state_upd cb.
 * The registered cb is invoked for change in the mentioned bsscfg
 * states: ENABLE/DISABLE/UP/DOWN. This cb is also invoked when PHY
 * chanspec change is caused(Ex: oper_mode BW down/upgrade).For wl down/up,
 * MODESW states are restored to default and oper_mode is reset.
 */
static void
wlc_modesw_bsscfg_opmode_upd_cb(void *ctx, bsscfg_state_upd_data_t *evt)
{
	wlc_modesw_info_t *modesw_info = NULL;
	wlc_bsscfg_t *cfg = evt->cfg;
	bool old_en, old_up, new_en, new_up;

	ASSERT(cfg != NULL);
	ASSERT(ctx != NULL);

	modesw_info = (wlc_modesw_info_t *)ctx;
	BCM_REFERENCE(modesw_info);

	old_en = evt->old_enable;
	old_up = evt->old_up;
	new_en = cfg->enable;
	new_up = cfg->up;

	WL_MODE_SWITCH(("wl%d.%d: %s: old_enable %d, old_up %d, new_enable %d, new_up %d\n",
			WLCWLUNIT(modesw_info->wlc), WLC_BSSCFG_IDX(cfg), __FUNCTION__,
			old_en, old_up, new_en, new_up));

	/*  bsscfg is disabled */
	if (new_en == FALSE) {
		WL_MODE_SWITCH(("wl%d.%d.%s: bsscfg disabled.return\n",
				WLCWLUNIT(modesw_info->wlc), WLC_BSSCFG_IDX(cfg), __FUNCTION__));
		return;
	}

	/* oper_mode BW down/upgrade does not change bsscfg states but effects PHY chspec
	 * change which invokes this cb. Since, bsscfg states reamin same, do nothing and return.
	 */
	if (old_en == new_en && old_up == new_up) {
		WL_MODE_SWITCH(("wl%d.%d.%s: No change in bsscfg state.return\n",
				WLCWLUNIT(modesw_info->wlc), WLC_BSSCFG_IDX(cfg), __FUNCTION__));
		return;
	}

	/* Restore MODESW states and reset oper_mode for wl down/up */
	wlc_modesw_restore_defaults(ctx, evt->cfg, evt->cfg->up);
	wlc_modesw_reset_opmode(ctx, evt->cfg);
}

/* Callback to update oper_mode on channel switch */
static void
wlc_modesw_update_opermode(wlc_modesw_info_t *modesw_info, chanspec_t chspec,
	wlc_bsscfg_t *cfg)
{
	wlc_info_t *wlc = (wlc_info_t *)modesw_info->wlc;
	wlc_stf_info_t *stf = wlc->stf;

	cfg->oper_mode = wlc_modesw_derive_opermode(modesw_info, chspec, cfg, stf->op_rxstreams);

	if (!BSSCFG_AP(cfg)) {
		/* For STA oper_mode is NOT Enabled */
		cfg->oper_mode_enabled = FALSE;
	}
}

/* Callback to update oper_mode on channel switch */
/* For BW downgrade, update the oper_mode value for all */
/* the CFG's.On BW upgrade, update oper_mode of only the */
/* first up CFG(in MBSS case) or Primary CFG.During BW up */
/* each CFG will update its oper_mode individually. */
static void
wlc_modesw_chansw_opmode_upd_cb(void *arg, wlc_chansw_notif_data_t *data)
{
	wlc_info_t *wlc = (wlc_info_t *)arg;
	chanspec_t new_chspec = data->new_chanspec;
	chanspec_t old_chspec = data->old_chanspec;
	wlc_bsscfg_t *icfg;
	int idx;

	/* Opermode not needed when excursion in progress */
	if (wlc_excursion_active(wlc)) {
		return;
	}

	WL_MODE_SWITCH(("wl%d: %s, old_cs %x, new_cs %x home_chanspec 0x%x\n",
			WLCWLUNIT(wlc), __FUNCTION__, old_chspec, new_chspec,
			wlc->home_chanspec));

	if (CHSPEC_BW_LT(new_chspec, CHSPEC_BW(old_chspec))) { /* BW downgrade */
		WL_MODE_SWITCH(("BW Downgrade\n"));
		/* For BW downgrade, update opmode for all BSS, based on chanspec and streams */
		FOREACH_BSS(wlc, idx, icfg) {
			wlc_modesw_update_opermode(wlc->modesw, new_chspec, icfg);
		}
	} else {
		WL_MODE_SWITCH(("BW Upgrade\n"));
		FOR_ALL_UP_BSS(wlc, idx, icfg) {
			break; // break at the first UP cfg
		}
		if (icfg == NULL) {
			icfg = wlc->primary_bsscfg;
		}
		/* For BW upgrade on chansw, update opmode of only the first UP cfg */
		wlc_modesw_update_opermode(wlc->modesw, new_chspec, icfg);
	}
}

static void wlc_modesw_ctrl_hdl_all_cfgs(wlc_modesw_info_t *modesw_info,
		wlc_bsscfg_t *cfg, enum notif_events signal)
{
	modesw_bsscfg_cubby_t *pmodesw_bsscfg;
	pmodesw_bsscfg = MODESW_BSSCFG_CUBBY(modesw_info, cfg);

	if (!pmodesw_bsscfg->inited)
		return;

	if (CTRL_FLAGS_HAS(pmodesw_bsscfg->ctrl_flags,
			MODESW_CTRL_HANDLE_ALL_CFGS)) {
		/* This flag signifies that a per bsscfg
		* callback is needed. eg:for Dynamic
		* BWSW we need a callback for every
		* bsscfg to indicate that PHY UP is
		* done.
		*/
		wlc_modesw_notif_cb_notif(modesw_info, cfg, BCME_OK,
			cfg->oper_mode, pmodesw_bsscfg->oper_mode_old, signal);
	}
}

bool
wlc_modesw_in_progress(wlc_modesw_info_t *modesw_info)
{
	wlc_info_t *wlc;
	modesw_bsscfg_cubby_t *pmodesw_bsscfg = NULL;
	wlc_bsscfg_t *icfg;
	int idx;
	uint8 msw_pend = FALSE;
	if (!modesw_info)
		return msw_pend;
	wlc = modesw_info->wlc;
	for (idx = 0; idx < WLC_MAXBSSCFG; idx++) {
		icfg = wlc->bsscfg[idx];
		if (!icfg) {
			continue;
		}
		pmodesw_bsscfg = MODESW_BSSCFG_CUBBY(wlc->modesw, icfg);
		if (pmodesw_bsscfg->inited && pmodesw_bsscfg->state != MSW_NOT_PENDING &&
			pmodesw_bsscfg->state != MSW_FAILED)
			msw_pend = TRUE;
	}
	return msw_pend;
}

/* To keep track of STAs which get associated or disassociated */
static void
wlc_modesw_scb_state_upd_cb(void *ctx, scb_state_upd_data_t *notif_data)
{
	wlc_modesw_info_t *modesw_info = (wlc_modesw_info_t*)ctx;
	wlc_bsscfg_t *bsscfg;
	struct scb *scb;
	uint8 oldstate = notif_data->oldstate;

	scb = notif_data->scb;
	bsscfg = scb->bsscfg;

	/* Check if the state transited SCB is internal.
	 * In that case we have to do nothing, just return back
	 */
	if (SCB_INTERNAL(scb))
		return;

	/* Check to see if we are a Soft-AP/GO and the state transited SCB
	 * is a non BRCM as well as a legacy STA
	 */
	if (BSSCFG_STA(bsscfg)) {
		/* Decrement the count if state transition is from
		 * associated -> unassociated
		 */
		if (((oldstate & ASSOCIATED) && !SCB_ASSOCIATED(scb)) ||
			((oldstate & AUTHENTICATED) && !SCB_AUTHENTICATED(scb))) {
			WL_MODE_SWITCH(("wl%d: cfg %d Deauth Done. Clear MODESW Context",
				WLCWLUNIT(bsscfg->wlc), bsscfg->_idx));
			wlc_modesw_restore_defaults(modesw_info, bsscfg, FALSE);
		}
	}
}

/* Recover the mode switch module whenever pkt response
* is delayed.
*/
static void
wlc_modesw_process_recovery(wlc_modesw_info_t *modesw_info, wlc_bsscfg_t *cfg)
{
	wlc_info_t *wlc;
	modesw_bsscfg_cubby_t *pmodesw_bsscfg;
	uint32 current_time;

	if (!cfg || !modesw_info)
		return;

	wlc =  modesw_info->wlc;
	pmodesw_bsscfg = MODESW_BSSCFG_CUBBY(modesw_info, cfg);

	/* Make sure that we have oper mode change pending for this cfg.
	* It may happen that we clear the oper mode context for this cfg.
	*/
	if (!pmodesw_bsscfg->inited || (pmodesw_bsscfg->state == MSW_NOT_PENDING) ||
		(pmodesw_bsscfg->state == MSW_FAILED) || (!pmodesw_bsscfg->start_time)) {
		return;
	}

	current_time = OSL_SYSUPTIME();

	if ((current_time - pmodesw_bsscfg->start_time) > MODESW_RECOVERY_THRESHOLD) {
		WL_ERROR(("wl%d: cfg %d Needs Recovery state = %s time = %d msec\n", WLCWLUNIT(wlc),
			cfg->_idx, opmode_st_names[pmodesw_bsscfg->state].name,
			(current_time - pmodesw_bsscfg->start_time)));

		switch (pmodesw_bsscfg->state) {
			case MSW_DN_AF_WAIT_ACK:
				break;
			case MSW_UP_AF_WAIT_ACK:
				WL_MODE_SWITCH(("wl%d: send_count = %d, IS_AP = %d, state = %s\n",
					wlc->pub->unit,
					pmodesw_bsscfg->action_sendout_counter,
					BSSCFG_AP(cfg),
					opmode_st_names[pmodesw_bsscfg->state].name));
				if (BSSCFG_AP(cfg)) {
					pmodesw_bsscfg->action_sendout_counter = 0;
					wlc_modesw_oper_mode_complete(wlc->modesw, cfg,
						BCME_OK, MODESW_UP_AP_COMPLETE);
				}
				break;
			case MSW_WAIT_DRAIN:
				wlc_modesw_bsscfg_complete_downgrade(wlc->modesw);
				break;
		}
		/* Take new timestamp for recovery. */
		pmodesw_bsscfg->start_time = current_time;
	}
	return;
}

static watchdog_result_t
wlc_modesw_watchdog(void *context)
{
	wlc_modesw_info_t *modesw_info = (wlc_modesw_info_t *)context;
	uint idx;
	wlc_bsscfg_t *icfg;

	FOREACH_AS_BSS(modesw_info->wlc, idx, icfg) {
		wlc_modesw_process_recovery(modesw_info, icfg);
	}

	return WATCHDOG_RESULT_OK;
}
