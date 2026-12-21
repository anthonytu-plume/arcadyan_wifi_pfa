/*
 * PASN authentication specific code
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
 * $Id: wlc_pasn.c 879153 2026-09-16 16:38:49Z $
 */

#include "pasn_auth.h"
#include <pasn_pvt.h>
#include <bcmendian.h>
#include <wlc_channel.h>
#include <wlc_bmac.h>

struct wlc_pasn_info {
	wlc_info_t		*wlc;
	pasn_cmn_info_t		*pasn_info;
	bool			pwr_on;
	uint8			pad[3];
#ifdef PASN_NOT_YET
	wlc_pasn_nan_data_t	nan_notif_data;
#endif /* PASN_NOT_YET */
};

/* iovar table */
enum {
	IOV_PASN = 0
};

static const bcm_iovar_t pasn_iovars[] = {
	{"pasn", IOV_PASN, 0, 0, IOVT_BUFFER, 0},
	{NULL, 0, 0, 0, 0, 0}
};

static uint16 pasn_default_group_list[WL_PASN_MAX_CC_GROUP] = {19, 20, 21, 0, 0, 0};
#define PASN_DEFAULT_GROUP_LEN	3u
#define PASN_DEFAULT_EVENT_MASK	\
	(BCM_BIT(WL_PASN_EVENT_DONE) |	\
	BCM_BIT(WL_PASN_EVENT_CREATED) |	\
	BCM_BIT(WL_PASN_EVENT_COME_BACK) |	\
	BCM_BIT(WL_PASN_EVENT_DESTROYED))

static int wlc_pasn_doiovar(void *hdl, uint32 actionid, void *p, uint plen, void *a,
	uint alen, uint vsize, struct wlc_if *wlcif);
static void pasn_free_ext_data_hdl(wlc_pasn_info_t *pasn);
static void wlc_pasn_scb_update_cb(void *ctx, scb_state_upd_data_t *data);
static void pasn_bsscfg_state_upd(void *ctx, bsscfg_state_upd_data_t *evt_data);
/* PMKSA status change callback function */
#ifdef PASN_NOT_YET
static void pasn_pmkid_upd(void *arg, pmkid_notif_data_t *notif_data);
#endif /* PASN_NOT_YET */
#ifdef PASN_SUPPORT_NAN
static void pasn_nan_state_upd(void *ctx, void *data);
#endif /* PASN_SUPPORT_NAN */

#ifdef PASN_NOT_YET
static int
wlc_pasn_ext_data_handler(void *cb_ctx,
		const wlc_pasn_ext_data_req_info_t *req_info);
#endif /* PASN_NOT_YET */
/** @brief PASN module attach
 *
 * @param[in] *wlc pointer to pasn common info
 * @return pointer to pasn info.
 */
wlc_pasn_info_t *
BCMATTACHFN(wlc_pasn_attach)(wlc_info_t *wlc)
{
	wlc_pasn_info_t *pasn = NULL;
	pasn_cmn_info_t *pasn_info = NULL;
	int err = BCME_OK;

	ASSERT(wlc != NULL);

	if ((pasn = (wlc_pasn_info_t *)MALLOCZ(wlc->osh, sizeof(*pasn))) == NULL) {
		WL_PASN_ERR(("wl%d: wlc_pasn_attach: out of memory for wlc_pasn_info_t, "
				"malloced %d bytes\n", wlc->pub->unit, MALLOCED(wlc->osh)));
		goto fail;
	}

	pasn->wlc = wlc;

#ifdef PASN_NOT_YET
	/* OBJECT REGISTRY: check if shared key has value already stored */
	pasn->pasn_info = pasn_info =
		(pasn_cmn_info_t *)obj_registry_get(wlc->objr, OBJR_PASN_CMN_INFO);

	if (pasn_info != NULL) {
		goto skip_init;
	}
#endif /* PASN_NOT_YET */

	/* allocate private module info */
	if ((pasn->pasn_info = pasn_info =
		(pasn_cmn_info_t *)MALLOCZ(wlc->osh, sizeof(*pasn_info))) == NULL) {
		WL_PASN_ERR(("wl%d: wlc_pasn_attach: out of memory for pasn_cmn_info_t, "
				"malloced %d bytes\n", wlc->pub->unit, MALLOCED(wlc->osh)));
		goto fail;
	}
	pasn_info->policy = WL_PASN_POLICY_ALLOW_NO_PMKSA | WL_PASN_POLICY_USE_PMKSA |
		WL_PASN_POLICY_SETUP_PMKSA;
	pasn_info->auth_num_retries = PASN_AUTH_RETRY_MAX;
	pasn_info->max_num_hdls = PASN_MAX_NUM_DATA_HDLS;
	pasn_info->max_num_sessions = PASN_MAX_SESSIONS;
	pasn_info->event_mask = PASN_DEFAULT_EVENT_MASK;
	if ((pasn_info->session_info = (pasn_session_info_t **)MALLOCZ(wlc->osh,
		sizeof(pasn_session_info_t *) * pasn_info->max_num_sessions)) == NULL) {
		WL_PASN_ERR(("wl%d: wlc_pasn_attach: out of memory for session_info, "
				"malloced %d bytes\n", wlc->pub->unit, MALLOCED(wlc->osh)));
		goto fail;
	}

	if ((pasn_info->ext_data_hdl = (pasn_ext_data_handler_t **)MALLOCZ(wlc->osh,
		sizeof(pasn_ext_data_handler_t *) * pasn_info->max_num_hdls)) == NULL) {
		WL_PASN_ERR(("wl%d: wlc_pasn_attach: out of memory for hdl_list, "
				"malloced %d bytes\n", wlc->pub->unit, MALLOCED(wlc->osh)));
		goto fail;
	}
	if ((pasn_info->iov_digest = (pasn_iov_digest_t *)MALLOCZ(wlc->osh,
		sizeof(pasn_iov_digest_t))) == NULL) {
		WL_PASN_ERR(("wl%d: wlc_pasn_attach: out of memory for iov_digest, "
				"malloced %d bytes\n", wlc->pub->unit, MALLOCED(wlc->osh)));
		goto fail;
	}
	pasn_info->auth_timeout_ms = PASN_AUTH_TIMEOUT_MS;
	pasn_info->key_lifetime_ms = PASN_KEY_LIFETIME_MS;
	pasn_info->key_idle_sec = PASN_KEY_IDLE_TIME_SEC;
	err = memcpy_s(&pasn_info->cc_group_list[0], sizeof(pasn_info->cc_group_list),
		&pasn_default_group_list[0], sizeof(pasn_default_group_list));
	if (err != BCME_OK) {
		WL_PASN_ERR(("wl%d: wlc_pasn_attach: init group list"
			" failed with status %d\n", wlc->pub->unit, err));
		goto fail;
	}
	pasn_info->num_groups = PASN_DEFAULT_GROUP_LEN;

	/* pasn notifier handle. */
	err = bcm_notif_create_list(wlc->notif, &pasn_info->notif_hdl);
	if (err != BCME_OK) {
		WL_PASN_ERR(("wl%d: wlc_pasn_attach: bcm_notif_create_list()"
			" failed with status %d\n", wlc->pub->unit, err));
		goto fail;
	}

	err = pasn_iov_attach(wlc, pasn_info);
	if (err != BCME_OK) {
		WL_PASN_ERR(("wl%d: wlc_pasn_attach: pasn_iov_attach()"
			" failed with status %d\n", wlc->pub->unit, err));
		goto fail;
	}
#ifdef PASN_NOT_YET
	err = pasn_auth_attach(wlc, pasn_info);
	if (err != BCME_OK) {
		WL_PASN_ERR(("wl%d: wlc_pasn_attach: pasn_auth_attach()"
			" failed with status %d\n", wlc->pub->unit, err));
		goto fail;
	}
#endif /* PASN_NOT_YET */

	err = wlc_module_register(wlc->pub, pasn_iovars, "pasn", (void *)pasn,
		wlc_pasn_doiovar, NULL, NULL, NULL);
	if (err != BCME_OK) {
		WL_PASN_ERR(("wl%d: wlc_pasn_attach: wlc_module_register()"
			" failed with status %d\n", wlc->pub->unit, err));
		goto fail;
	}
	/* bss state update */
	err = wlc_bsscfg_state_upd_register(wlc, pasn_bsscfg_state_upd, (void *)pasn);
	if (err != BCME_OK) {
		WL_PASN_ERR(("wl%d: wlc_pasn_attach: wlc_bsscfg_updown_register failed"
			" with status %d\n", wlc->pub->unit, err));
		goto fail;
	}

	/* register scb state change callback */
	err = wlc_scb_state_upd_register(wlc, (scb_state_upd_cb_t)wlc_pasn_scb_update_cb,
			(void *)pasn);
	if (err != BCME_OK) {
		WL_PASN_ERR(("wl%d: wlc_pasn_attach: wlc_scb_state_upd_register"
			" failed with status %d\n", wlc->pub->unit, err));
		goto fail;
	}
#ifdef PASN_NOT_YET
	/* Register notification to get notified when PMKSA expired */
	err = wlc_pmkid_notif_register(wlc, pasn_pmkid_upd, (void *)pasn);
	if (err != BCME_OK) {
		WL_PASN_ERR(("wl%d: wlc_pasn_attach: wlc_pmkid_notif_register"
			" failed with status %d\n", wlc->pub->unit, err));
		goto fail;
	}
#endif /* PASN_NOT_YET */
	wlc->pub->cmn->_pasn = TRUE;

#ifdef WL_PASN
	wlc_pasn_ext_data_handler_register(pasn, RSN_AKM_PASN, wlc,
			wlc_pasn_ext_data_handler);
#endif /* WL_PASN */
	return pasn;

fail:
	MODULE_DETACH(pasn, wlc_pasn_detach);
	return NULL;
}

/** @brief PASN module deattach
 *
 * @param[in] *pasn pointer to pasn info
 * @return NULL.
 */
void
BCMATTACHFN(wlc_pasn_detach)(wlc_pasn_info_t *pasn)
{
	wlc_info_t *wlc = NULL;
	pasn_cmn_info_t *pasn_info = NULL;

	if (pasn == NULL) {
		goto done;
	}

	wlc = pasn->wlc;
	ASSERT(wlc);

	wlc->pub->cmn->_pasn = FALSE;

	if (pasn->pasn_info == NULL) {
		MFREE(wlc->osh, pasn, sizeof(*pasn));
		goto done;
	}

	{
		pasn_info = pasn->pasn_info;
		if (pasn_info->iov_parse_ctx) {
			(void)bcm_iov_free_parse_context(&pasn_info->iov_parse_ctx,
				(bcm_iov_free_t)pasn_free_mem);
		}
		if (pasn_info->notif_hdl) {
			bcm_notif_delete_list(&pasn_info->notif_hdl);
			pasn_info->notif_hdl = NULL;
		}
		if (pasn_info->ier_hdl) {
			wlc_ier_destroy_registry(pasn_info->ier_hdl);
		}
		pasn_free_ext_data_hdl(pasn);
		pasn_session_delete_all(wlc, pasn_info, NULL, WL_PASN_E_STOP_ON_REQUEST);
		if (pasn_info->session_info != NULL) {
			MFREE(wlc->osh, pasn_info->session_info,
				sizeof(pasn_session_info_t *) * pasn_info->max_num_sessions);
		}
		if (pasn_info->iov_digest != NULL) {
			MFREE(wlc->osh, pasn_info->iov_digest, sizeof(*pasn_info->iov_digest));
		}
		MFREE(wlc->osh, pasn_info, sizeof(*pasn_info));
		pasn->pasn_info = NULL;
	}
#ifdef PASN_NOT_YET
	(void)wlc_pmkid_notif_unregister(wlc, pasn_pmkid_upd, (void *)pasn);
#endif /* PASN_NOT_YET */
	(void)wlc_scb_state_upd_unregister(wlc, (scb_state_upd_cb_t)wlc_pasn_scb_update_cb,
		(void*)pasn);
	(void)wlc_bsscfg_state_upd_unregister(wlc, pasn_bsscfg_state_upd, (void *)pasn);
	(void)wlc_module_unregister(wlc->pub, "pasn", pasn);
#if defined(PASN_SUPPORT_NAN) & !defined(NAN_NEW_NOTIF)
	wlc_nan_st_notif_unregister(wlc->nan, BCM_FUNC_PTR((nan_st_notif_fn_t)pasn_nan_state_upd),
		(void *)pasn);
#endif /* PASN_SUPPORT_NAN */

	MFREE(wlc->osh, pasn, sizeof(*pasn));
done:
	return;
}

/** @brief [External] Check if pasn is enabled on any bsscfg
 *
 * @param[in] *pasn pointer to pasn info
 * @return TRUE if enabled, else FALSE.
 */
bool
wlc_pasn_enabled(wlc_pasn_info_t *pasn)
{
	int idx;
	wlc_bsscfg_t *cfg = NULL;

	if (!pasn || !pasn->pasn_info) {
		return FALSE;
	}
	//FOREACH_ALL_WLC_BSS(pasn->wlc, idx, cfg)
	FOREACH_BSS(pasn->wlc, idx, cfg) {
		if (BSSCFG_IS_PASN(cfg)) {
			return TRUE;
		}
	}
	return FALSE;
}

/** @brief [External] Check if pasn session is going on.
 *
 * @param[in] *wlc pointer to wlc info
 * @return TRUE if pasn session is going on, else FALSE.
 */
bool
wlc_is_pasn_active(wlc_info_t *wlc)
{
	if (wlc->pasn && wlc->pasn->pasn_info &&
		wlc->pasn->pasn_info->num_active_sessions) {
		return TRUE;
	}
	return FALSE;
}

/** @brief [Internal] Free external data handler info
 *
 * @param[in] *pasn pointer to pasn info
 * @return NULL
 */
static void
pasn_free_ext_data_hdl(wlc_pasn_info_t *pasn)
{
	int i = 0;
	pasn_cmn_info_t *pasn_info = NULL;

	if (!pasn || !pasn->pasn_info || !pasn->pasn_info->ext_data_hdl) {
		return;
	}
	pasn_info = pasn->pasn_info;

	for (i = 0; i < pasn_info->max_num_hdls; i++) {
		if (pasn_info->ext_data_hdl[i] != NULL) {
			MFREE(pasn->wlc->osh, pasn_info->ext_data_hdl[i],
				sizeof(*pasn_info->ext_data_hdl[i]));
			pasn_info->ext_data_hdl[i] = NULL;
		}
	}
	MFREE(pasn->wlc->osh, pasn_info->ext_data_hdl,
		sizeof(pasn_ext_data_handler_t *) * pasn_info->max_num_hdls);
	pasn_info->ext_data_hdl = NULL;
}

/** @brief [Callback]STA only: tx completion callback function.
 *
 * @param[in] *wlc pointer to wlc info
 * @param[in] txstatus tx status
 * @param[in] *arg pointer to cb argument
 * @param[in] *pkt pointer to actual packet
 * @return NULL
 */
static void
wlc_pasn_tx_complete_defercb(wlc_info_t *wlc, uint txstatus, struct ether_addr* ptr,
	uint16 cfg_id, void* arg, void *pkt)
{
	wl_pasn_session_id_t sid = (wl_pasn_session_id_t)(uintptr)arg;
	pasn_session_info_t *sn = NULL;

	BCM_REFERENCE(ptr);
	BCM_REFERENCE(cfg_id);

	if (!wlc->pasn || !wlc->pasn->pasn_info) {
		return;
	}

	sn = pasn_session_find(wlc->pasn->pasn_info, sid);

	if (sn == NULL || IS_SN_FREE(sn)) {
		WL_PASN_ERR(("wlc_pasn_tx_complete:no session found for id(%d)\n",
			sid));
		return;
	} else if (sn->cfg && !BSSCFG_IS_PASN(sn->cfg)) {
		WL_PASN_ERR(("wlc_pasn_tx_complete:PASN DISABLED on bsscfg %d\n",
			sn->cfg->_idx));
		return;
	}
	ASSERT(sn->cfg);
	return pasn_tx_complete(sn, txstatus);
}

static void
wlc_pasn_tx_complete(wlc_info_t *wlc, uint txstatus, void *arg, void *pkt)
{
#ifdef PASN_NOT_YET
	wlc_pcb_add_todeferlist(wlc, txstatus, NULL, 0,
		BCM_FUNC_PTR(wlc_pasn_tx_complete_defercb), arg);
#else
	wlc_pasn_tx_complete_defercb(wlc, txstatus, NULL, 0, arg, pkt);
#endif /* PASN_NOT_YET */
}

pkcb_fn_t
pasn_tx_cpl_cb(void)
{
#ifdef PASN_NOT_YET
	return BCM_FUNC_PTR(wlc_pasn_tx_complete);
#endif /* PASN_NOT_YET */
	return wlc_pasn_tx_complete;
}

static int
wlc_pasn_doiovar(void *hdl, uint32 actionid, void *p, uint plen, void *a,
	uint alen, uint vsize, struct wlc_if *wlcif)
{
	wlc_pasn_info_t *pasn = (wlc_pasn_info_t *)hdl;

	ASSERT(pasn->pasn_info != NULL);
	ASSERT(pasn->pasn_info->iov_parse_ctx != NULL);

	return bcm_iov_doiovar(pasn->pasn_info->iov_parse_ctx, actionid, p,
		plen, a, alen, vsize, wlcif);
}

/** @brief [Callback]STA only: callback function register to scan request.
 *
 * @param[in] *ctx session id
 * @param[in] wlc_status scan status code
 * @param[in] *bsscfg pointer to bsscfg
 * @return BCME_OK or error code
 */
static void
wlc_pasn_scan_complete(void *ctx, int wlc_status, wlc_bsscfg_t *bsscfg)
{
	wl_pasn_session_id_t sid = (wl_pasn_session_id_t)(uintptr)ctx;
	pasn_session_info_t *sn = NULL;
	wlc_info_t *wlc = bsscfg->wlc;
	wlc_bss_info_t *peer_bi = NULL;
	int i = 0;
	int err = BCME_OK;

	if (!BSSCFG_IS_PASN(bsscfg)) {
		return;
	}

	sn = pasn_session_find(wlc->pasn->pasn_info, sid);

	if (sn == NULL || IS_SN_FREE(sn)) {
		goto done;
	}
	sn->substate = PASN_SUB_STATE_NONE;
	ASSERT(sn->config);
	ASSERT(sn->cfg);
	/* STA is allowed to actively start the PASN authentication. */
	if (!PASN_STA(sn)) {
		goto done;
	}

	/* find bss_info in scan_results */
	for (i = 0; i < (int)wlc->scan_results->count; i++) {
		wlc_bss_info_t *bi = wlc->scan_results->ptrs[i];
		WL_PASN_INFO(("AP chanspec 0x%x BSSID" MACF "\n", bi->chanspec,
			ETHERP_TO_MACF(&bi->BSSID)));
		if (!eacmp(&sn->config->peer_addr, &bi->BSSID)) {
			peer_bi = bi;
			break;
		}
	}

	if (peer_bi == NULL) {
		/* Later scan will be supported */
		WL_PASN_ERR(("wlc_pasn_scan_complete peer:"MACF
			" is not found in scanresults.\n",
			ETHERP_TO_MACF(&sn->config->peer_addr)));
		goto done;
	}

#ifdef PASN_NOT_YET
	if (peer_bi->rsn_info == NULL) {
		WL_PASN_ERR(("wlc_pasn_scan_complete peer:"MACF" has no RSN IE.\n",
			ETHERP_TO_MACF(&sn->config->peer_addr)));
		goto done;
	}
#endif /* PASN_NOT_YET */

	/* init state handler will allocate auth_state */
	if ((err = pasn_session_change_state(sn)) != BCME_OK) {
		goto done;
	}

	if ((err = pasn_setup_pmksa_extdata_initiator(sn, RSN_AKM_PASN)) != BCME_OK) {
		goto done;
	}

	if ((err = pasn_process_ap_info(sn, peer_bi)) != BCME_OK) {
		goto done;
	}

	/* trigger PASN auth timer to start authentication. */
	pasn_session_start_timer(sn, PASN_SN_TIMER_SCAN_DONE, 0, FALSE);

done:
	if (err != BCME_OK) {
		WL_PASN_ERR(("wlc_pasn_scan_complete failed with err %d\n", err));
		pasn_session_stop(sn, err);
	}
}

/** @brief [Internal]STA only: scan AP
 *
 * @param[in] *sn pointer to session
 * @return BCME_OK or error code
 */
int
pasn_start_scan(pasn_session_info_t *sn)
{
	int err = BCME_OK;
	/* This function need to be looked in to and is needed */
#ifdef PASN_NOT_YET
	scan_cfg_param_t scan_cfg_params = INIT_SCAN_CONF_PARAMS(DOT11_SCANTYPE_PASSIVE,
		0, 0, 200, 0);
#endif /* PASN_NOT_YET */
	wlc_ssid_t ssid;
	ssid.SSID_len = 0;
	uint scan_flags;

	scan_flags = WL_SCANFLAGS_SWTCHAN;

	err = wlc_scan_request(sn->cfg->wlc, DOT11_BSSTYPE_ANY, &sn->config->peer_addr,
		1u, &ssid, 0, NULL, DOT11_SCANTYPE_PASSIVE, -1, -1, 200, -1,
		&sn->config->chanspec, 1u, 0, TRUE, wlc_pasn_scan_complete,
		(void *)(uintptr)sn->sid, WLC_ACTION_SCAN, scan_flags, sn->cfg,
		NULL, NULL);

	if (err == BCME_OK) {
		sn->substate = PASN_SUB_STATE_SCAN;
	}
	return err;
}

#ifdef PASN_NOT_YET
/** @brief [Internal]STA/AP only: Get bsscfg of amt entry
 *
 * @param[in] *sn pointer to session
 * @return  pointer to bsscfg
 */
static wlc_bsscfg_t *
pasn_session_get_amt_bsscfg(pasn_session_info_t *sn)
{
	wlc_bsscfg_t *amt_cfg = NULL;

	if (!eacmp(&sn->cfg->cur_etheraddr, &sn->config->local_addr)) {
		amt_cfg = sn->cfg;
	} else {
		/* use primary bsscfg of the wlc corresponding to the channel */
#ifdef WLRSDB
		wlc_info_t *to_wlc = NULL;

		to_wlc = wlc_rsdb_find_wlc_for_chanspec(sn->cfg->wlc, NULL,
				sn->config->chanspec, NULL, 0);
		amt_cfg = to_wlc->cfg;
#else
		amt_cfg = sn->cfg->wlc->cfg;
#endif /* WLRSDB */
	}
	return amt_cfg;
}
#endif /* PASN_NOT_YET */

/** @brief [Internal]STA/AP only: Request amt entry
 *
 * @param[in] *sn pointer to session
 * @return  BCME_OK or error code
 */
int
pasn_session_request_amt_entry(pasn_session_info_t *sn)
{
#ifdef PASN_NOT_YET
	int amt_index = BCME_OK;
	wlc_bsscfg_t *amt_cfg = NULL;

	/* request amt for STA */
	if (sn->auth_state->amt_idx_sta != AMT_INDEX_INVALID) {
		goto done;
	}

	amt_cfg = pasn_session_get_amt_bsscfg(sn);
	amt_index = wlc_amt_request(sn->cfg->wlc->hw->amt_mgmt,
		AMT_REQ_ID(WLC_AMT_REQ_ROLE_PASN_STA, WLC_AMT_REQ_COMP_PASN),
		amt_cfg, &sn->config->local_addr,
		WLC_AMT_REQ_LOCAL_ADDR);
	if (amt_index < 0) {
		goto done;
	}
	sn->auth_state->amt_idx_sta = (wlc_amt_index_t)amt_index;
	amt_index = BCME_OK;
	WL_PASN_INFO(("pasn_session_request_amt_entry wl%d:bsscfg%d STA idx %d addr" MACF "\n",
		sn->cfg->wlc->pub->unit, amt_cfg->_idx,
		sn->auth_state->amt_idx_sta, ETHERP_TO_MACF(&sn->config->local_addr)));

	/* request amt for AP */
	if (sn->auth_state->amt_idx_ap != AMT_INDEX_INVALID) {
		goto done;
	}
	amt_index = wlc_amt_request(sn->cfg->wlc->hw->amt_mgmt,
		AMT_REQ_ID(WLC_AMT_REQ_ROLE_PASN_STA, WLC_AMT_REQ_COMP_PASN),
		amt_cfg, &sn->config->peer_addr,
		WLC_AMT_REQ_REMOTE_ADDR);
	if (amt_index < 0) {
		goto done;
	}
	sn->auth_state->amt_idx_ap = (wlc_amt_index_t)amt_index;
	amt_index = BCME_OK;
	WL_PASN_INFO(("pasn_session_request_amt_entry AP wl%d:bsscfg%d idx %d addr" MACF "\n",
		sn->cfg->wlc->pub->unit, amt_cfg->_idx,
		sn->auth_state->amt_idx_ap, ETHERP_TO_MACF(&sn->config->peer_addr)));
done:
	return amt_index;
#else
	return 0;
#endif /* PASN_NOT_YET */
}

/** @brief [Internal]STA/AP only: Release amt entry
 *
 * @param[in] *sn pointer to session
 * @return  BCME_OK or error code
 */
int
pasn_session_release_amt_entry(pasn_session_info_t *sn)
{
#ifdef PASN_NOT_YET
	int err = BCME_OK;

	/* release amt for STA */
	if (sn->auth_state && sn->auth_state->amt_idx_sta != AMT_INDEX_INVALID) {
		err = wlc_amt_release(sn->cfg->wlc->hw->amt_mgmt,
			AMT_REQ_ID(WLC_AMT_REQ_ROLE_PASN_STA, WLC_AMT_REQ_COMP_PASN),
			sn->auth_state->amt_idx_sta, pasn_session_get_amt_bsscfg(sn));
		sn->auth_state->amt_idx_sta = AMT_INDEX_INVALID;
	}

	/* release amt for AP */
	if (sn->auth_state && sn->auth_state->amt_idx_ap != AMT_INDEX_INVALID) {
		err = wlc_amt_release(sn->cfg->wlc->hw->amt_mgmt,
			AMT_REQ_ID(WLC_AMT_REQ_ROLE_PASN_STA, WLC_AMT_REQ_COMP_PASN),
			sn->auth_state->amt_idx_ap, pasn_session_get_amt_bsscfg(sn));
		sn->auth_state->amt_idx_ap = AMT_INDEX_INVALID;
	}
	return err;
#else
	return 0;
#endif /* PASN_NOT_YET */
}

/** @brief [Internal]STA only: Release channel from MSCH scheduler
 * Channel will be released when:
 * PASN module receives one auth frame and processes the frame.
 * Session is done/terminated.
 *
 * @param[in] *wlc pointer to wlc info
 * @param[in] *cfg pointer to bsscfg
 * @param[in] **phdl pointer to pointer to msch request handler
 * @return  BCME_OK or error code
 */
void
pasn_msch_end(wlc_info_t *wlc, wlc_bsscfg_t *cfg, wlc_msch_req_handle_t	**phdl)
{
	if (*phdl) {
#ifdef PASN_NOT_YET
		if (!wlc_sta_timeslot_onchannel(cfg)) {
			wlc_txqueue_end(wlc, cfg, NULL);
		}
#endif /* PASN_NOT_YET */
		wlc_msch_timeslot_unregister(wlc->msch_info, phdl);
	}
}

/** @brief [Callback]Callback function registered to MSCH scheduler
 *
 * @param[in] *handler_ctxt pointer to session
 * @param[in] *cb_info pointer to callback argument
 * @return  BCME_OK or error code
 */
static int
pasn_msch_cb(void* handler_ctxt, wlc_msch_cb_info_t *cb_info)
{
	pasn_session_info_t *sn = (pasn_session_info_t *)handler_ctxt;
	wlc_info_t *wlc = NULL;
	int err = BCME_OK;

	WL_PASN_INFO(("pasn_msch_cb, type 0x%x\n", cb_info->type));
	if (sn == NULL || IS_SN_FREE(sn)) {
		goto done;
	}

	ASSERT(sn->config);
	ASSERT(sn->cfg);
	wlc = sn->cfg->wlc;

	if (cb_info->type & MSCH_CT_ON_CHAN) {
		if (sn->state != WL_PASN_STATE_SCHED_WAIT) {
			err = WL_PASN_E_INVALID_STATE;
			goto done;
		}
		WL_PASN_INFO(("pasn_msch_cb, MSCH_CT_ON_CHAN\n"));
		if (wlc_is_quiet_chanspec(wlc->cmi, sn->config->chanspec)) {
			wlc_clr_quiet_chanspec(wlc->cmi, sn->config->chanspec);
			wlc_mute(wlc, OFF, 0);
		}
#ifdef PASN_NOT_YET
		/* Dont start queue if STA and chancpec is same as sta chanspec */
		if (!wlc_sta_timeslot_onchannel(sn->cfg)) {
			wlc_txqueue_start(wlc, sn->cfg, sn->config->chanspec, NULL);
		}
#endif /* PASN_NOT_YET */
		if ((err = pasn_session_change_state(sn)) != BCME_OK) {
			goto done;
		}
	}
	if ((cb_info->type & MSCH_CT_SLOT_END) ||
		(cb_info->type & MSCH_CT_REQ_END)) {
		err = WL_PASN_E_OFF_CHANNEL;
		WL_PASN_INFO(("pasn_msch_cb, MSCH_CT_REQ_END\n"));
#ifdef PASN_NOT_YET
		if (!wlc_sta_timeslot_onchannel(sn->cfg)) {
			wlc_txqueue_end(wlc, sn->cfg, NULL);
		}
#endif /* PASN_NOT_YET */
		sn->req_msch_hdl = NULL;
	}
done:
	if (err != BCME_OK) {
		pasn_session_stop(sn, err);
	}
	return err;
}

/** @brief [Internal] STA only: Request channel from MSCH scheduler
 *
 * @param[in] *cfg pointer to bsscfg
 * @param[in] chanspec chanspec of pasn session
 * @param[in] *cb_ctx pointer to callback argument
 * @param[in] **phdl pointer to pointer to msch request handler
 * @return  BCME_OK or error code
 */
int
pasn_msch_start(wlc_bsscfg_t *cfg, chanspec_t chanspec, void *cb_ctx, wlc_msch_req_handle_t **phdl)
{
	wlc_msch_req_param_t req;
	uint64 start_time;
	wlc_info_t *wlc = cfg->wlc;
	int err = BCME_OK;

	ASSERT(*phdl == NULL);
	if (*phdl != NULL) {
		WL_PASN_ERR(("pasn_msch_start: Unexpected msch hdl.\n"));
		goto done;
	}

	start_time = msch_future_time(wlc->msch_info, 2000u);
	bzero(&req, sizeof(req));
	req.req_type = MSCH_RT_START_FLEX;
	req.flags = 0;
	req.duration = pasn_channel_duration_us(wlc->pasn->pasn_info);
	req.interval = 0;
	req.priority = MSCH_RP_CONNECTION;
	req.start_time_l = (uint32)(start_time);
	req.start_time_h = (uint32)(start_time >> 32u);

	if ((err = wlc_msch_timeslot_register(wlc->msch_info, &chanspec,
		1u, pasn_msch_cb, cb_ctx, &req, phdl, CHANSW_PASN)) == BCME_OK) {
		WL_PASN_INFO(("wl%d: Channel timeslot request success\n", wlc->pub->unit));
	} else {
		WL_PASN_ERR(("wl%d: Channel timeslot request for channel: %x"
			" failed with error %d\n", wlc->pub->unit, chanspec, err));
	}
done:
	return err;
}

/** @brief [Internal] STA only: Turn on/off power
 *
 * if on is TRUE, request wake and MPC off
 * if on is FALSE, clear wake and MPC off request
 *
 * @param[in] *wlc pointer to wlc info
 * @param[in] on boolean TRUE to turn power ON, FALSE to attempt to turn power OFF
 * @return  BCME_OK or error code
 */
int
pasn_set_power(wlc_info_t *wlc, bool on)
{
#ifdef PASN_NOT_YET
	int err = BCME_OK;
	if (on) {
		if (!wlc->pasn->pwr_on) {
			if ((err = wlc_user_wake_upd(wlc, WLC_USER_WAKE_REQ_PASN_AUTH,
				TRUE)) != BCME_OK) {
				goto done;
			}
			if ((err = wlc_mpc_off_req_set(wlc, MPC_OFF_REQ_PASN_AUTH,
				MPC_OFF_REQ_PASN_AUTH)) != BCME_OK) {
				goto done;
			}
			wlc->pasn->pwr_on = TRUE;
		}
	} else {
		if (wlc->pasn->pwr_on) {
			if ((err = wlc_user_wake_upd(wlc, WLC_USER_WAKE_REQ_PASN_AUTH,
				FALSE)) != BCME_OK) {
				goto done;
			}
			wlc->mpc_delay_off = 0;
			if ((err = wlc_mpc_off_req_set(wlc, MPC_OFF_REQ_PASN_AUTH, 0))
				!= BCME_OK) {
				goto done;
			}
			wlc->pasn->pwr_on = FALSE;
		}
	}
done:
	if (err != BCME_OK) {
		WL_PASN_ERR(("wl%d: pasn_set_power failed to change power from %s to %s"
			" with err %d\n", wlc->pub->unit, wlc->pasn->pwr_on ? "ON" : "OFF",
			on ? "ON" : "OFF", err));
	}
	return err;
#else
	return 0;
#endif /* PASN_NOT_YET */
}

/** @brief [Callback]Bsscfg state change callback function.
 *
 * @param[in] *ctx, pointer to pasn info
 * @param[in] *evt_data, pointer to bsscfg state data
 * @return NULL
 */
static void
pasn_bsscfg_state_upd(void *ctx, bsscfg_state_upd_data_t *evt_data)
{
	wlc_bsscfg_t *cfg = evt_data->cfg;
	wlc_pasn_info_t *pasn = (wlc_pasn_info_t *)ctx;

	/* Generate randbytes used to compute cookie when AP is up */
	if (!evt_data->old_up && cfg->up && BSSCFG_AP(cfg)) {
		pasn_getrand(cfg->wlc, pasn->pasn_info->secret_randbytes,
			sizeof(pasn->pasn_info->secret_randbytes));
	} else if (evt_data->old_up && !cfg->up) {
		pasn_session_delete_all(pasn->wlc, pasn->pasn_info, NULL,
				WL_PASN_E_STOP_ON_REQUEST);
	}

}

#define PASN_TX_TIME_MS (WECA_AUTH_TIMEOUT + 50u)
/** @brief [Internal] Calculate the dwell time for one authentication frame transmission
 * frame transmission
 * @param[in] *pasn_info, pointer to pasn common info
 * @return duration time in us
 */
uint32
pasn_channel_duration_us(pasn_cmn_info_t *pasn_info)
{
	/* Channel dwell time consists of auth frame construction time,
	 * auth frame timeout time and retransmission time.
	 * It takes about max 50ms to construct the frame.
	 * WECA_AUTH_TIMEOUT(300ms) is the timeout of auth frame.
	 * Wrapped data will be prepared before requesting channel,
	 * and will not be counted in the dwell time.
	 */
	return MS_TO_USEC((pasn_info->auth_num_retries + 1u)*
		(pasn_info->auth_timeout_ms + PASN_TX_TIME_MS));
}

/** @brief [Internal] Validate session state prior to process PASN auth frame.
 *
 * @param[in] *sn, pointer to session
 * @param[in] auth_seq received auth frame sequence
 * @return TRUE if frame is valid
 */
static bool
is_valid_rx(pasn_session_info_t *sn, uint16 auth_seq)
{
	bool valid = FALSE;

	do {
		/* Check if session state is expected. */
		if (!((sn->state == WL_PASN_STATE_INIT ||
			sn->state == WL_PASN_STATE_WAIT_AUTH_3) &&
			PASN_RESPONDER(sn)) &&
			!(sn->state == WL_PASN_STATE_WAIT_AUTH_2 &&
			PASN_INITIATOR(sn))) {
			WL_PASN_INFO(("is_valid_rx unexpected auth_seq %d state %d\n",
				auth_seq, sn->state));
			break;
		}
		/* Only seq 1, 2, 3 is valid PASN auth seq */
		if (auth_seq < PASN_AUTH_1 || auth_seq > PASN_AUTH_3) {
			WL_PASN_INFO(("is_valid_rx unexpected auth_seq %d\n", auth_seq));
			break;
		} else if (auth_seq != (sn->auth_state->auth_seq + 1u)) {
			WL_PASN_INFO(("is_valid_rx unexpected auth_seq %d current auth_seq %d\n",
				auth_seq, sn->auth_state->auth_seq));
			break;
		} else if ((auth_seq != PASN_AUTH_1 && auth_seq != PASN_AUTH_3) &&
			PASN_RESPONDER(sn)) {
			WL_PASN_INFO(("is_valid_rx unexpected auth_seq for AP %d\n", auth_seq));
			break;
		} else if ((auth_seq != PASN_AUTH_2) && PASN_INITIATOR(sn)) {
			WL_PASN_INFO(("is_valid_rx unexpected auth_seq for STA %d\n", auth_seq));
			break;
		}
		valid = TRUE;
	} while (0);

	return valid;
}

/** @brief [External] Processing PASN authentication frames from RX module.
 *
 * @param[in] *pasn, pointer to pasn info
 * @param[in] *cfg pointer to bsscfg
 * @param[in] *hdr pointer to d11 header of PASN auth frame
 * @param[in] *body pointer to PASN auth frame body buffer
 * @param[in] body_len length of PASN auth frame body
 * @return BCME_OK or error code
 */
int
wlc_pasn_recv(wlc_pasn_info_t *pasn, wlc_bsscfg_t *cfg, struct dot11_management_header *hdr,
	uint8 *body, uint body_len)
{
	struct dot11_auth *auth = (struct dot11_auth *) body;
	pasn_session_info_t *sn = NULL;
	pasn_cmn_info_t *pasn_info = pasn->pasn_info;
	uint16 auth_alg = 0, auth_seq = 0, auth_status = 0;
	int err = BCME_OK;

	if (body_len < sizeof(struct dot11_auth)) {
		err = BCME_BADLEN;
		goto done;
	}

	BCM_REFERENCE(auth_alg);
	auth_alg = ltoh16(auth->alg);
	auth_seq = ltoh16(auth->seq);
	auth_status = ltoh16(auth->status);

	WL_PASN_INFO(("wlc_pasn_recv: alg %d seq %d status %d len %d from %2X:%2X\n",
		auth_alg, auth_seq, auth_status, body_len, hdr->sa.octet[4], hdr->sa.octet[5]));

	/* Valid cases:
	 * For STA, the cfg could be null because scb is not used in PASN session,
	 * session can not be null.
	 * For AP, the cfg should be AP's bsscfg. session could be null because it
	 * is STA to initiate the PASN session.
	 */
	sn = pasn_session_find_by_addr(pasn_info, &hdr->da, &hdr->sa);

	/* It is only valid case for STA that bsscfg is null,
	 * and STA must have a valid session.
	 * AP must have a valid session for PASN non-initial auth frame.
	 */
	if (sn == NULL && cfg == NULL) {
		err = BCME_NOTFOUND;
		goto done;
	}
	if (sn != NULL && cfg == NULL && !PASN_STA(sn)) {
		err = BCME_NOTSTA;
		goto done;
	}

	if (sn == NULL && BSSCFG_AP(cfg) &&
		auth_seq != PASN_AUTH_1) {
		err = WL_PASN_E_AUTH_UNSOLICITED;
		goto done;
	}

	/* AP receives the first PASN auth frame.
	 * If session is found and session has been done, delete the old
	 * session as peer is expecting to start a new PASN exchange, otherwise
	 * the frame might be a retry frame and will be validated later.
	 * If session is not found, allocate a new session.
	 */
	if (cfg && BSSCFG_AP(cfg) && auth_seq == PASN_AUTH_1) {
		if (sn) {
			/* Cancel current session and start a new one
			 * if first PASN auth frame is received by AP and
			 * if no key installed
			 */
			if (BSSCFG_AP(cfg)) {
				if (IS_SN_DONE_WITH_KEY_INSTALLED(sn)) {
					/* AUTH_1 is unauthenticated/spoofable OTA; do not
					 * tear down an established PTKSA before MIC verify.
					 */
					err = WL_PASN_E_AUTH_UNSOLICITED;
					goto done;
				}
				pasn_session_delete(sn, WL_PASN_E_STOP_ON_REQUEST);
			}
		}

		if (sn == NULL || IS_SN_FREE(sn)) {
			pasn_role_t role = PASN_ROLE_AP;
			if (BSSCFG_AP(cfg)) {
				if ((err = pasn_session_alloc(pasn_info, cfg, 0, role, &sn)) !=
					BCME_OK) {
					goto done;
				}
				eacopy(&hdr->sa, &sn->config->peer_addr);
				if ((err = pasn_session_start(sn)) != BCME_OK) {
					goto done;
				}
			}
		}
	}

	/* return sn not found if sn is null */
	if (sn == NULL) {
		err = WL_PASN_E_SESSION_NOTFOUND;
		goto done;
	}

	if (cfg == NULL) {
		cfg = sn->cfg;
	}

	if (cfg != sn->cfg) {
		/* The bsscfg context saved in session is obsolete. */
		err = BCME_NOTFOUND;
		goto done;
	}

	if (!BSSCFG_IS_PASN(cfg)) {
		err = BCME_DISABLED;
		goto done;
	}

	if ((PASN_RESPONDER(sn) && sn->state == WL_PASN_STATE_WAIT_ACK_2 &&
		auth_seq == PASN_AUTH_3) ||
		(PASN_INITIATOR(sn) && sn->state == WL_PASN_STATE_WAIT_ACK_1 &&
		auth_seq == PASN_AUTH_2)) {
		/* It is possible that next auth frame is received but the ACK of last
		 * auth frame transmitted is missing. Change the state to WAIT_AUTH and move on.
		 */
		sn->auth_state->auth_retries = 0;
		if ((err = pasn_session_change_state(sn)) != BCME_OK) {
			goto done;
		}
	}

	if (!is_valid_rx(sn, auth_seq)) {
		WL_PASN_INFO(("Unexpected PASN auth frame from "MACF"\n",
			ETHERP_TO_MACF(&sn->config->peer_addr)));
		err = WL_PASN_E_AUTH_UNSOLICITED;
		goto done;
	}

	/* auth seq is validated, update sesssion auth seq */
	PASN_SN_SET_AUTH_SEQ(sn, auth_seq);

#ifdef PASN_NOT_YET
	if (auth_status == DOT11_SC_INVALID_PMKID && PASN_INITIATOR(sn)) {
		/* remove PMKID */
		wlc_pmk_info_t info;
		wlc_pmk_search_mask_t pmk_search_mask;
		bzero(&info, sizeof(info));
		info.peer_mac = &sn->config->peer_addr;
		pmk_search_mask = WLC_PMK_MAC_MASK;
		(void)wlc_pmk_remove_match_info(sn->cfg, &info, pmk_search_mask);
		WL_PASN_ERR(("wlc_pasn_recv: remove PMKID\n"));
	}
#endif /* PASN_NOT_YET */

	if (auth_status != DOT11_SC_SUCCESS && auth_status != DOT11_SC_ASSOC_TRY_LATER) {
		WL_PASN_ERR(("wlc_pasn_recv: peer rejected authentication"
			" with status code %d\n", auth_status));
		PASN_SN_UPD_AUTH_STS(sn, auth_status);
		err = WL_PASN_E_AUTH_FAILURE;
		goto done;
	}
	if ((err = pasn_parse_auth(sn, body, body_len)) != BCME_OK) {
		goto done;
	}
#ifdef PASN_NOT_YET
processed:
	err = pasn_session_change_state(sn);
#endif /* PASN_NOT_YET */

done:
	if (err && (err != WL_PASN_E_AUTH_UNSOLICITED)) {
		if (sn && !IS_SN_FREE(sn)) {
			pasn_session_stop(sn, err);
		}
		WL_PASN_ERR(("wlc_pasn_recv status %d err %d\n",
			auth_status, err));
	}
	return err;
}

/** @brief [External] find bsscfg that management frames are protected by PASN security.
 *
 * @param[in] *pasn, pointer to pasn info
 * @param[in] *local_addr pointer to local mac address
 * @param[in] *peer_addr pointer to peer mac address
 * @return pointer to bsscfg
 */
wlc_bsscfg_t *
wlc_pasn_bsscfg_find(wlc_pasn_info_t *pasn, const struct ether_addr *local_addr,
	const struct ether_addr *peer_addr)
{
	pasn_session_info_t *sn = NULL;

	ASSERT(pasn && pasn->pasn_info);

	sn = pasn_session_find_by_addr(pasn->pasn_info, local_addr, peer_addr);
	if (sn != NULL && IS_SN_DONE_WITH_KEY_INSTALLED(sn)) {
		return sn->cfg;
	}
	else {
		return NULL;
	}
}

/** @brief [Callback]SCB state change callback function.
 *
 * @param[in] *ctx, pointer to pasn info
 * @param[in] *data, pointer to scb state data
 * @return NULL
 */
static void
wlc_pasn_scb_update_cb(void *ctx, scb_state_upd_data_t *data)
{
	struct scb *scb;
	wlc_pasn_info_t *pasn = (wlc_pasn_info_t *)ctx;
	pasn_session_info_t *sn = NULL;

	ASSERT(data);
	if (data == NULL) {
		return;
	}
	if (!pasn || !pasn->pasn_info) {
		return;
	}
	scb = data->scb;

	ASSERT(ctx);
	ASSERT(scb);

	/* check transition from NONE to AUTHENTICATED. */
	if (SCB_AUTHENTICATED(scb) && SCB_IS_PASN_AUTHENTICATED(scb)) {
		int i = 0;
		/* search for the session. */
		for (i = 0; i < pasn->pasn_info->max_num_sessions; i++)
		{
			sn = pasn->pasn_info->session_info[i];
			if (sn != NULL && !IS_SN_FREE(sn) && sn->config &&
				!eacmp(&sn->config->peer_addr, &scb->ea)) {
				break;
			}
			sn = NULL;
		}
		if (sn) {
			WL_PASN_INFO(("Successful non-PASN Authentication on src "MACF
				" and dst "MACF". Abandon PASN session %d\n",
				ETHERP_TO_MACF(&scb->bsscfg->cur_etheraddr),
				ETHERP_TO_MACF(&scb->ea), sn->sid));
			pasn_session_cancel(sn, WL_PASN_E_NON_PASN_AUTHENTICATED);
		} else {
			WL_PASN_ERR(("wlc_pasn_scb_update_cb: Unexpected, no valid "
				"session with dst "MACF".\n", ETHERP_TO_MACF(&scb->ea)));
			ASSERT(0);
			SCB_CLR_PASN_AUTHENTICATED(scb);
		}
	}
}

/** @brief [External] Abandon the PASN authentication if received non PASN
 * auth frame from peer.
 * @param[in] *pasn, pointer to pasn info
 * @param[in] *cfg, pointer to bsscfg
 * @param[in] *hdr, pointer to d11 header of auth frame
 * @return NULL
 */
void
wlc_pasn_check_non_pasn_auth_frame(wlc_pasn_info_t *pasn,
	wlc_bsscfg_t *cfg, struct dot11_management_header *hdr)
{
	pasn_session_info_t *sn = NULL;

	if (!pasn || !pasn->pasn_info) {
		return;
	}

	sn = pasn_session_find_by_addr(pasn->pasn_info, &hdr->da, &hdr->sa);

	if (sn && !IS_SN_FREE(sn) && !IS_SN_DONE(sn) &&
		sn->auth_state && sn->auth_state->auth_seq) {
		pasn_session_cancel(sn, WL_PASN_E_AUTH_NON_PASN_RCVD);
	}
}

/** @brief [Internal] Get the registered external data handler info by given akm
 *
 * @param[in] *pasn_info, pointer to pasn common info
 * @param[in] akm akm supported by external security module
 * @return pointer to external data handler info
 */
pasn_ext_data_handler_t*
pasn_get_ext_data_hdl(pasn_cmn_info_t *pasn_info, rsn_akm_t akm_type)
{
	pasn_ext_data_handler_t *hdl = NULL;
	int i = 0;

	for (i = 0; i < pasn_info->max_num_hdls; i++) {
		if (pasn_info->ext_data_hdl[i]) {
			if (pasn_info->ext_data_hdl[i]->akm == akm_type) {
				hdl = pasn_info->ext_data_hdl[i];
				break;
			}
		}
	}
	return hdl;
}

/** @brief [External] External security module to unregister external data handler
 *
 * @param[in] *pasn, pointer to pasn info
 * @param[in] akm akm supported by external security module
 * @return NULL
 */
void
wlc_pasn_ext_data_handler_unregister(wlc_pasn_info_t *pasn, uint8 akm)
{
	uint i = 0;
	if (!pasn || !pasn->pasn_info || !pasn->pasn_info->ext_data_hdl ||
		!(BCM_BIT(akm) & PASN_BASE_AKM_MASK)) {
		return;
	}

	for (i = 0; i < pasn->pasn_info->max_num_hdls; i++) {
		if (pasn->pasn_info->ext_data_hdl[i]) {
			if (akm == pasn->pasn_info->ext_data_hdl[i]->akm) {
				MFREE(pasn->wlc->osh, pasn->pasn_info->ext_data_hdl[i],
					sizeof(*pasn->pasn_info->ext_data_hdl[i]));
				pasn->pasn_info->ext_data_hdl[i] = NULL;
				break;
			}
		}
	}
}

/** @brief [External] External security module to register external data handler
 *
 * @param[in] *pasn, pointer to pasn info
 * @param[in] akm akm supported by external security module
 * @param[in] *cb_ctx argument passed to external data handler
 * @param[in] *cb external data handler
 * @return BCME_OK or error code
 */
int
wlc_pasn_ext_data_handler_register(wlc_pasn_info_t *pasn, uint8 akm, void *cb_ctx,
	wlc_pasn_ext_data_request_cb_t cb)
{
	pasn_ext_data_handler_t *data_hdl = NULL;
	uint i = 0;
	int err = BCME_OK;

	if (!pasn || !pasn->pasn_info) {
		goto done;
	}

	if (!cb_ctx || !cb || !(BCM_BIT(akm) & PASN_BASE_AKM_MASK)) {
		err = BCME_BADARG;
		goto done;
	}

	data_hdl = pasn_get_ext_data_hdl(pasn->pasn_info, BCM_BIT(akm));
	if (data_hdl && (data_hdl->cb == cb) && (data_hdl->cb_ctx == cb_ctx)) {
		goto done;
	} else if (data_hdl == NULL) {
		for (i = 0; i < pasn->pasn_info->max_num_hdls; i++) {
			if (!pasn->pasn_info->ext_data_hdl[i]) {
				if ((data_hdl = (pasn_ext_data_handler_t *)MALLOCZ(pasn->wlc->osh,
					sizeof(*data_hdl))) == NULL) {
					err = BCME_NOMEM;
					goto done;
				}
				pasn->pasn_info->ext_data_hdl[i] = data_hdl;
				break;
			}
		}
	}
	if (data_hdl) {
		data_hdl->akm = akm;
		data_hdl->timeout_ms = pasn_auth_get_ext_data_timeout(akm);
		data_hdl->cb = cb;
		data_hdl->cb_ctx = cb_ctx;
	} else {
		err = BCME_NORESOURCE;
	}
done:
	return err;
}

/** @brief [Callback] Called by external security module to respond to the PASN
 * external data request.
 *
 * @param[in] *pasn, pointer to pasn info
 * @param[in] sid session id
 * @param[in] *rsp_info pasn external data response info
 * @return NULL
 */
void
wlc_pasn_process_ext_data_rsp(wlc_pasn_info_t *pasn, wl_pasn_session_id_t sid,
	wlc_pasn_ext_data_rsp_info_t* rsp_info)
{
	pasn_session_info_t *sn = NULL;
	int err = BCME_OK;

	if (!pasn || !pasn->pasn_info) {
		err = BCME_BADARG;
		goto done;
	}
	if (!rsp_info) {
		err = BCME_BADARG;
		goto done;
	}
	sn = pasn_session_find(pasn->pasn_info, sid);
	if (!sn || IS_SN_FREE(sn)) {
		err = WL_PASN_E_SESSION_NOTFOUND;
		goto done;
	}
	if (sn->state != WL_PASN_STATE_DATA_WAIT_1 &&
		sn->state != WL_PASN_STATE_DATA_WAIT_2 &&
		sn->state != WL_PASN_STATE_DATA_WAIT_3) {
		err = WL_PASN_E_INVALID_STATE;
		WL_PASN_ERR(("PASN: Response from external security module with unexpected"
			" state %d.Abandon the PASN session(%d)\n", sn->state, sn->sid));
		goto done;
	}

	err = pasn_auth_process_ext_data_rsp(sn, rsp_info);

done:
	if (err != BCME_OK) {
		if (sn) {
			/* Switch context to stop the session to avoid doing cleanup
			 * in external module state machine context. The cleanup may
			 * deallocate resources later accessed by external module .
			 */
			sn->status = err;
			pasn_session_start_timer(sn, PASN_SN_TIMER_EXT_DATA_TIMEOUT, 0, FALSE);
		}
	}
	return;
}

/** @brief [External] Process deauth frame.
 * Deauthentication results in deletion of PASN session.
 * Return TRUE if the deauth is processed by PASN.
 *
 * @param[in] *pasn, pointer to pasn info
 * @param[in] *hdr pointer to d11 header of deauth frame
 * @param[in] *body pointer to deauth frame body buffer
 * @param[in] body_len length of deauth frame body
 * @param[in] *rxh pointer to rx header
 * @return BCME_OK if deauth is processed by PASN, otherwise return error code.
 */
int
wlc_pasn_process_deauth(wlc_pasn_info_t *pasn, struct dot11_management_header *hdr,
	uint8 *body, uint body_len, const d11rxhdr_t *rxh)
{
	pasn_session_info_t *sn = NULL;
	int err = BCME_ERROR;

	BCM_REFERENCE(body);
	BCM_REFERENCE(body_len);
	BCM_REFERENCE(rxh);

	ASSERT(pasn && pasn->pasn_info);
	if (!pasn || !pasn->pasn_info) {
		err = BCME_UNSUPPORTED;
		goto done;
	}

	sn = pasn_session_find_by_addr(pasn->pasn_info, &hdr->da, &hdr->sa);
	if (!sn || IS_SN_FREE(sn)) {
		err = WL_PASN_E_SESSION_NOTFOUND;
		goto done;
	}

	WL_PASN_ERR(("wlc_pasn_process_deauth: delete session(%d) state %d\n",
		sn->sid, sn->state));
	pasn_session_delete(sn, WL_PASN_E_RX_DEAUTH);
	err = BCME_OK;

done:
	return err;
}

#ifdef PASN_NOT_YET
#ifdef WL_OCV
/** @brief [External] Check OCV capablity of PASN session
 * by given local and peer mac address
 *
 * @param[in] *pasn, pointer to pasn info
 * @param[in] *local_addr pointer to local mac address
 * @param[in] *peer_addr pointer to peer mac address
 * @return TRUE if OCV is enabled on session, else FALSE
 */
bool
wlc_pasn_session_ocv_capable(wlc_pasn_info_t *pasn, const struct ether_addr *local_addr,
	const struct ether_addr *peer_addr)
{
	pasn_session_info_t *sn = NULL;
	bool ocv = FALSE;

	if (!pasn || !pasn->pasn_info) {
		goto done;
	}

	sn = pasn_session_find_by_addr(pasn->pasn_info, local_addr, peer_addr);
	if (sn && sn->auth_state) {
		if (wpa_check_ocv_caps(sn->auth_state->rsn_info->caps,
			sn->auth_state->peer_rsn_info->caps)) {
			ocv = TRUE;
		}
	}
done:
	return ocv;
}
#endif /* WL_OCV */
#endif /* PASN_NOT_YET */

/** @brief [External] Get chanspec of PASN session
 * by given local and peer mac address
 *
 * @param[in] *pasn, pointer to pasn info
 * @param[in] *local_addr pointer to local mac address
 * @param[in] *peer_addr pointer to peer mac address
 * @return chanspec of session
 */
chanspec_t
wlc_pasn_session_get_chanspec(wlc_pasn_info_t *pasn, const struct ether_addr *local_addr,
	const struct ether_addr *peer_addr)
{
	pasn_session_info_t *sn = NULL;
	chanspec_t chanspec = INVCHANSPEC;

	if (!pasn || !pasn->pasn_info) {
		goto done;
	}

	sn = pasn_session_find_by_addr(pasn->pasn_info, local_addr, peer_addr);
	if (sn && sn->config) {
		chanspec = sn->config->chanspec;
	}

done:
	return chanspec;
}

/** @brief [External] Look up a PASN session
 * by given local and peer mac address
 *
 * @param[in] *pasn, pointer to pasn info
 * @param[in] *local_addr pointer to local mac address
 * @param[in] *peer_addr pointer to peer mac address
 * @return session id or -1
 */
int16
wlc_pasn_sessionid_lookup(wlc_pasn_info_t *pasn, const struct ether_addr *local_addr,
	const struct ether_addr *peer_addr)
{
	//int status = WL_PASN_E_SESSION_NOTFOUND;
	//pasn_session_info_t *sn = NULL;
	int idx = -1;

	if (!pasn || !pasn->pasn_info) {
		goto done;
	}

	idx = pasn_sessionid_find_by_addr(pasn->pasn_info, local_addr, peer_addr);

#ifdef PASN_NOT_YET
	/* Don't do anything (if stopped/done w/ error and the stop/error did not delete it)
	 * Not auto delete sessions are someone else's responsibility to delete.
	 */
	if (sn != NULL && !IS_SN_FREE(sn)) {
		if (IS_SN_DONE_WITH_KEY_INSTALLED(sn)) {
			status = WL_PASN_E_PTK_EXISTS;
		} else if (!IS_SN_DONE(sn)) {
			status = WL_PASN_E_SESSION_IN_PROGRESS;
		} else {
			/* sn->status must be failure if session is done
			 * but key is not derived.
			 */
			ASSERT(sn->status != BCME_OK);
			status = sn->status;
		}
	}
#endif /* PASN_NOT_YET */

done:
	return idx;
}

/** @brief [External] Look up a PASN session
 * by given local and peer mac address
 *
 * @param[in] *pasn, pointer to pasn info
 * @param[in] *local_addr pointer to local mac address
 * @param[in] *peer_addr pointer to peer mac address
 * @return BCME_OK or error code
 */
int
wlc_pasn_session_lookup(wlc_pasn_info_t *pasn, const struct ether_addr *local_addr,
	const struct ether_addr *peer_addr)
{
	int status = WL_PASN_E_SESSION_NOTFOUND;
	pasn_session_info_t *sn = NULL;

	if (!pasn || !pasn->pasn_info) {
		goto done;
	}

	sn = pasn_session_find_by_addr(pasn->pasn_info, local_addr, peer_addr);

	/* Don't do anything (if stopped/done w/ error and the stop/error did not delete it)
	 * Not auto delete sessions are someone else's responsibility to delete.
	 */
	if (sn != NULL && !IS_SN_FREE(sn)) {
		if (IS_SN_DONE_WITH_KEY_INSTALLED(sn)) {
			status = WL_PASN_E_PTK_EXISTS;
		} else if (!IS_SN_DONE(sn)) {
			status = WL_PASN_E_SESSION_IN_PROGRESS;
		} else {
			/* sn->status must be failure if session is done
			 * but key is not derived.
			 */
			ASSERT(sn->status != BCME_OK);
			status = sn->status;
		}
	}

done:
	return status;
}

/** @brief [External] Start a new PASN session
 * FTM module using Infra STA bsscfg
 * NAN initiator and responder using NAN bsscfg.
 *
 * @param[in] *pasn pointer to pasn info
 * @param[in] *params session parameters
 * @return BCME_OK or error code
 */
int
wlc_pasn_auth_start(wlc_pasn_info_t *pasn, const wlc_pasn_session_params_t *params)
{
	int err = BCME_OK;
	pasn_session_info_t *sn = NULL;
	pasn_role_t role = PASN_ROLE_NONE;

	if (!params ||!params->cfg || !params->chanspec ||
		!params->sid || ETHER_ISNULLADDR(&params->local_addr) ||
		ETHER_ISNULLADDR(&params->peer_addr) ||
		((!(params->flags & WLC_PASN_PARAM_FLAG_DEFAULT_PMKSA_POLICY)) &&
		!IS_VALID_POLICY(params->policy))) {
		err = BCME_BADARG;
		goto done;
	}
	WL_PASN_INFO(("wlc_pasn_auth_start enter role %d\n", params->role));

	if (!BSSCFG_IS_PASN(params->cfg)) {
		err = BCME_DISABLED;
		goto done;
	}

	if (BSSCFG_INFRA_STA(params->cfg)) {
		role = PASN_ROLE_STA;
	} else {
		err = BCME_UNSUPPORTED;
		goto done;
	}

	err = wlc_pasn_session_lookup(pasn, &params->local_addr, &params->peer_addr);
	if (err != WL_PASN_E_SESSION_NOTFOUND) {
		goto done;
	}
	if ((err = pasn_session_alloc(pasn->pasn_info, params->cfg, params->sid,
		role, &sn)) != BCME_OK) {
		goto fail;
	}
	eacopy(&params->peer_addr, &sn->config->peer_addr);
	eacopy(&params->local_addr, &sn->config->local_addr);
	/* Global policy overrides caller's policy */
	if (params->flags & WLC_PASN_PARAM_FLAG_DEFAULT_PMKSA_POLICY) {
		sn->config->policy = pasn->pasn_info->policy;
	} else {
		sn->config->policy = params->policy;
	}

	if (params->flags & WLC_PASN_PARAM_FLAG_CONFIG_ALGO) {
		sn->config->cur_algos = params->algos;
	}

	sn->config->chanspec = params->chanspec;
	if (params->key_lifetime_ms != 0) {
		sn->config->key_lifetime_ms = params->key_lifetime_ms;
	}

	if (PASN_STA_AP(sn)) {
		/* Secure LTF support */
		STATIC_ASSERT((sizeof(sn->config->rsnxe_cap) * NBBY) >
			DOT11_EXT_RSN_CAP_SECURE_LTF);
		if (params->flags & WLC_PASN_PARAM_FLAG_SECURE_LTF_SUPPORTED) {
			setbit(&sn->config->rsnxe_cap, DOT11_EXT_RSN_CAP_SECURE_LTF);
		} else {
			clrbit(&sn->config->rsnxe_cap, DOT11_EXT_RSN_CAP_SECURE_LTF);
		}

		/* Ranging MFP is required */
		STATIC_ASSERT((sizeof(sn->config->rsnxe_cap)* NBBY) >
			DOT11_EXT_RSN_CAP_URNM_MFPR);
		if (params->flags & WLC_PASN_PARAM_FLAG_URNM_MFPR_X20) {
			setbit(&sn->config->rsnxe_cap, DOT11_EXT_RSN_CAP_URNM_MFPR_X20);
		} else {
			clrbit(&sn->config->rsnxe_cap, DOT11_EXT_RSN_CAP_URNM_MFPR_X20);
		}
		if (params->flags & WLC_PASN_PARAM_FLAG_URNM_MFPR) {
			setbit(&sn->config->rsnxe_cap, DOT11_EXT_RSN_CAP_URNM_MFPR);
		} else {
			clrbit(&sn->config->rsnxe_cap, DOT11_EXT_RSN_CAP_URNM_MFPR);
		}
	}

	if (params->flags & WLC_PASN_PARAM_FLAG_EVENT_MASK) {
		sn->event_mask = params->event_mask;
	}
	if (params->flags & WLC_PASN_PARAM_FLAG_SET_SSID) {

		if ((err = memcpy_s(&sn->config->ssid, sizeof(sn->config->ssid),
			&params->ssid, sizeof(params->ssid))) != BCME_OK) {
			goto fail;
		}
	}

	err = pasn_session_start(sn);

fail:
	if (err != BCME_OK) {
		WL_PASN_ERR(("wlc_pasn_auth_start failed with %d\n", err));
		if (sn && !IS_SN_FREE(sn)) {
			pasn_session_stop(sn, err);
		}
	}

done:
	return err;
}

#ifdef PASN_SUPPORT_NAN
/** @brief [Internal] Proceed if slot is available
 *
 * @param[in] *sn pointer to session
 * @param[in] *evt_data nan state data
 * @return BCME_OK or error code
 */
static int
pasn_nan_sched_cb(pasn_session_info_t *sn, nan_state_data_t *evt_data)
{
	int err = BCME_OK;

	ASSERT(sn->config);
	ASSERT(sn->cfg);
	if (evt_data->state == WLC_NAN_SLOT_START) {
		if (sn->sched_flag) {
			goto done;
		}
		sn->sched_flag = TRUE;
		WL_PASN_INFO(("PASN-NAN Notif %d %x %x %x\n",
			evt_data->state,
			evt_data->chanspec,
			(uint)evt_data->peer_ctx, sn->state));
		if (sn->state != WL_PASN_STATE_SCHED_WAIT) {
			goto done;
		}
		WL_PASN_INFO(("pasn_nan_sched_cb, WLC_NAN_SLOT_START\n"));
		if ((err = pasn_session_change_state(sn)) != BCME_OK) {
			goto done;
		}
	}
	if (evt_data->state == WLC_NAN_SLOT_IDLE) {
		sn->sched_flag = FALSE;
		goto done;
	}
done:
	if (err != BCME_OK) {
		pasn_session_stop(sn, err);
	}
	return err;
}

#ifdef NAN_NEW_NOTIF
/** @brief [Callback]NAN notification callback function
 *
 * @param[in] *ctx pointer to pasn nan data
 * @param[in] *evt_data nan state data
 * @return NULL
 */
static void
pasn_nan_state_upd(void *ctx, void *evt_data)
{
	wlc_pasn_nan_data_t *nan_notif_data = (wlc_pasn_nan_data_t *)ctx;
	wl_pasn_session_id_t sid = (nan_notif_data->sid);
	pasn_session_info_t *sn;

	sn = pasn_session_find(nan_notif_data->pasn->pasn_info, sid);
	if (sn == NULL || IS_SN_FREE(sn)) {
		return;
	}
	pasn_nan_sched_cb(sn, (nan_state_data_t *)evt_data);
}

#ifdef PASN_NOT_YET
/** @brief [Internal]Manage NAN notification registration
 *
 * @param[in] *sn, pointer to session
 * @param[in] on: TRUE to register, FALSE to unregister
 * @return BCME_OK or error code
 */
int
pasn_register_nan_notif(pasn_session_info_t *sn, bool on)
{
	wlc_info_t *wlc;
	int err = BCME_OK;

	if (!PASN_NAN(sn)) {
		goto done;
	}
	pasn_session_slotbss_update_bsscfg(sn);
	wlc = sn->cfg->wlc;
	wlc->pasn->nan_notif_data.pasn = wlc->pasn;
	wlc->pasn->nan_notif_data.sid = sn->sid;
	if (on) {
		/* It is okay to duplicately register notification */
		wlc_nan_st_notif_peer_add(wlc->nan, &sn->config->peer_addr,
			BCM_FUNC_PTR((nan_st_notif_fn_t)pasn_nan_state_upd),
			(void *)&wlc->pasn->nan_notif_data,
			&sn->user_hdl);
	} else {
		/* Unregister notification when detaching PASN */
		wlc_nan_st_notif_peer_remove(wlc->nan,
			BCM_FUNC_PTR((nan_st_notif_fn_t)pasn_nan_state_upd),
			(void *)&wlc->pasn->nan_notif_data, &sn->user_hdl);
	}
done:
	return err;
}
#endif /* PASN_NOT_YET */
#else
static void
pasn_nan_state_upd(void *ctx, void *evt_data)
{
	wlc_pasn_info_t *pasn = (wlc_pasn_info_t *)ctx;
	nan_state_data_t *data = (nan_state_data_t *)evt_data;
	wl_pasn_session_id_t sid = (wl_pasn_session_id_t)(uintptr)(data->peer_ctx);
	pasn_session_info_t *sn;

	sn = pasn_session_find(pasn->pasn_info, sid);
	if (sn == NULL || IS_SN_FREE(sn)) {
		return;
	}
	pasn_nan_sched_cb(sn, (nan_state_data_t *)evt_data);
}

int
pasn_register_nan_notif(pasn_session_info_t *sn, bool on)
{
	wlc_info_t *wlc;
	int err = BCME_OK;

	if (!PASN_NAN(sn)) {
		goto done;
	}
	pasn_session_slotbss_update_bsscfg(sn);
	wlc = sn->cfg->wlc;
	if (on) {
		/* It is okay to duplicately register notification */
		wlc_nan_st_notif_register(wlc->nan,
				BCM_FUNC_PTR((nan_st_notif_fn_t)pasn_nan_state_upd),
				(void *)wlc->pasn);
		wlc_nan_st_notif_peer_add(wlc->nan, &sn->config->peer_addr,
				(void *)(uintptr)sn->sid, &sn->user_hdl);
	} else {
		wlc_nan_st_notif_peer_remove(wlc->nan, &sn->user_hdl);
		/* Unregister notification when detaching PASN */
	}
done:
	return err;
}
#endif /* NAN_NEW_NOTIF */
#endif /* PASN_SUPPORT_NAN */

/** @brief [External]terminate PASN session with given session id
 *
 * @param[in] *pasn, pointer to pasn info
 * @param[in] sid: session id
 * @return BCME_OK or error code
 */
int
wlc_pasn_auth_delete_session(wlc_pasn_info_t *pasn, wl_pasn_session_id_t sid)
{
	pasn_session_info_t *sn = NULL;
	int err = BCME_OK;

	if (!pasn || !pasn->pasn_info) {
		err = BCME_DISABLED;
		goto done;
	}

	sn = pasn_session_find(pasn->pasn_info, sid);
	if (!sn || IS_SN_FREE(sn)) {
		err = WL_PASN_E_SESSION_NOTFOUND;
		goto done;
	}
	pasn_session_delete(sn, BCME_ERROR);
done:
	return err;
}

#ifdef PASN_NOT_YET
/** @brief [Callback]PMKSA status change callback function
 *
 * @param[in] *arg, pointer to pasn info
 * @param[in] *notif_data: pointer to pmkid notification data.
 * @return NULL
 */
static void
pasn_pmkid_upd(void *arg, pmkid_notif_data_t *notif_data)
{
	wlc_pasn_info_t *pasn = (wlc_pasn_info_t *)arg;
	pasn_session_info_t *sn = NULL;
	wlc_pmk_info_t *pmk_info;
	bool del_pmk_list = FALSE;

	if (!notif_data || !notif_data->cfg ||
		!pasn || !pasn->pasn_info ||
		!BSSCFG_IS_PASN(notif_data->cfg)) {
		return;
	}
	del_pmk_list = (notif_data->pmk_info) ? FALSE : TRUE;

	if (del_pmk_list) {
		int i = 0;
		for (i = 0; i < pasn->pasn_info->max_num_sessions; i++)
		{
			sn = pasn->pasn_info->session_info[i];
			if (sn && IS_SN_DONE_WITH_KEY_INSTALLED(sn) &&
				sn->cfg == notif_data->cfg &&
				PASN_USE_PMKSA(sn)) {
				WL_PASN_ERR(("wlc_pasn_pmkid_upd: PMKSA expired,"
					" delete PASN session(%d)\n", sn->sid));
				pasn_session_delete(sn, WL_PASN_E_AUTH_PMKSA_EXPIRED);
			}
		}
		goto done;
	}

	pmk_info = notif_data->pmk_info;
	sn = pasn_session_find_by_addr(pasn->pasn_info, &notif_data->cfg->cur_etheraddr,
		pmk_info->peer_mac);
	if (!sn || IS_SN_FREE(sn) || !PASN_USE_PMKSA(sn)) {
		goto done;
	}

	/* Check if expired PMK is used by this session */
	if (!pmk_info->time_left &&
		sn->auth_state->rsn_info->sta_akm == pmk_info->akm) {
		WL_PASN_ERR(("wlc_pasn_pmkid_upd, PMKSA expired, delete PASN session(%d)\n",
			sn->sid));
		pasn_session_delete(sn, WL_PASN_E_AUTH_PMKSA_EXPIRED);
	}
done:
	return;
}
#endif /* PASN_NOT_YET */

/** @brief [External]Look up kdk with provided searching information.
 * This function is for debug puropse.
 * KDK will be installed to keymgmt and external module should query keymgmt for kdk info.
 *
 * @param[in] *pasn pointer to pasn info
 * @param[in] *search_info: pointer to pasn search info.
 * @param[out] *kdk_info: pointer to kdk info
 * @return BCME_OK or error code
 */
int
wlc_pasn_get_kdk(wlc_pasn_info_t *pasn,  wlc_pasn_search_info_t *search_info,
	wlc_pasn_kdk_info_t *kdk_info)
{
	pasn_session_info_t *sn = NULL;
	int err = BCME_OK;

	if (!pasn || !pasn->pasn_info) {
		err = BCME_DISABLED;
		goto done;
	}

	sn = pasn_session_find_by_addr(pasn->pasn_info,
		&search_info->local_addr, &search_info->peer_addr);
	if (!sn || IS_SN_FREE(sn) ||
		!IS_SN_DONE_WITH_KEY_INSTALLED(sn)) {
		err = WL_PASN_E_SESSION_NOTFOUND;
		goto done;
	}

	kdk_info->sid = sn->sid;
	if ((kdk_info->kdk = MALLOCZ(pasn->wlc->osh,
		sn->auth_state->key_info->kdk_len)) == NULL) {
		err = BCME_NOMEM;
		goto done;
	}
	kdk_info->kdk_len = sn->auth_state->key_info->kdk_len;
	if ((err = memcpy_s(kdk_info->kdk, kdk_info->kdk_len,
		sn->auth_state->key_info->kdk,
		sn->auth_state->key_info->kdk_len)) != BCME_OK) {
		MFREE(pasn->wlc->osh, kdk_info->kdk, kdk_info->kdk_len);
		kdk_info->kdk = NULL;
		kdk_info->kdk_len = 0;
		goto done;
	}
	WL_PASN_INFO(("wlc_pasn_get_kdk: Found KDK for session(%d)\n", sn->sid));

done:
	return err;
}

/** @brief [External]This function registers a callback that will be invoked when subscribed
 * PASN event occurs.
 *
 * @param[in] *pasn pointer to pasn info
 * @param[in] type: The framework may be extended to provide per-event notification.
 * @param[in] fn callback function
 * @param[in] *arg caller data that will be provided as parameter to the callback.
 * @return BCME_OK or error code
 */
int
wlc_pasn_notif_register(wlc_pasn_info_t *pasn, wl_pasn_event_type_t type,
	pasn_notif_fn_t fn, void *arg)
{
	int err = BCME_OK;
	BCM_REFERENCE(type);
	if (!pasn || !pasn->pasn_info) {
		err = BCME_DISABLED;
		goto done;
	}
	err = bcm_notif_add_interest(pasn->pasn_info->notif_hdl,
	                               (bcm_notif_client_callback)fn,
	                               arg);
done:
	return err;
}

/** @brief [External]This function unregisters a callback that will be invoked when subscribed
 * PASN event occurs.
 *
 * @param[in] *pasn pointer to pasn info
 * @param[in] fn callback function
 * @param[in] *arg caller data that will be provided as parameter to the callback.
 * @return BCME_OK or error code
 */
int
wlc_pasn_notif_unregister(wlc_pasn_info_t *pasn, pasn_notif_fn_t fn, void *arg)
{
	int err = BCME_OK;

	if (!pasn || !pasn->pasn_info) {
		err = BCME_DISABLED;
		goto done;
	}
	err = bcm_notif_remove_interest(pasn->pasn_info->notif_hdl,
	                               (bcm_notif_client_callback)fn,
	                               arg);
done:
	return err;
}

/** @brief [Internal] pasn getrand wrapper function.
 *
 * @param[in] *wlc pointer to wlc info
 * @param[out] *buf pointer to random number buffer
 * @param[in] length octet length of random number
 * @return NULL
 */
void pasn_getrand(struct wlc_info *wlc, uint8 *buf, uint16 len)
{
	wlc_getrand(wlc, buf, len);
	return;
}

/** @brief [Callback] link key status change callback function.
 *
 * @param[in] *ctx pointer to pasn common info
 * @param[in] *evd pointer to keymgmt event data
 * @return NULL
 */
static void
pasn_keymgmt_upd(void *ctx, wlc_keymgmt_event_data_t *evd)
{
#ifdef PASN_NOT_YET
	pasn_cmn_info_t *pasn_info = (pasn_cmn_info_t *)ctx;
	wlc_key_info_t key_info = {0};
	pasn_session_info_t *sn;
	struct ether_addr *peer_addr;

	wlc_key_get_info(evd->key, &key_info);

	/* If the event type is WLC_KEYMGMT_EVENT_SA_QUERY_COMPLETION then
	 * data will have the peer addr if not then populate the peer address
	 * using key_info.
	 */
	if ((evd->event == WLC_KEYMGMT_EVENT_SA_QUERY_TIMEOUT) &&
		(evd->data_len == sizeof(struct ether_addr))) {
		peer_addr = (struct ether_addr *) (evd->data);
	} else {
		peer_addr = &key_info.addr;
	}

	sn = pasn_session_find_by_addr(pasn_info, &evd->bsscfg->cur_etheraddr, peer_addr);
	if (!sn || IS_SN_FREE(sn) ||
		!IS_SN_DONE_WITH_KEY_INSTALLED(sn)) {
		goto done;
	}

	if (evd->event == WLC_KEYMGMT_EVENT_SA_QUERY_TIMEOUT) {
		sn->status = WL_PASN_E_SA_QUERY_TIMEOUT;
	} else {
		sn->status = WL_PASN_E_AUTH_PTKSA_DELETED;
	}

	if (key_info.algo == CRYPTO_ALGO_OFF) {
		/* key deleted by keymgmt */
		pasn_session_start_timer(sn, PASN_SN_TIMER_DELETE_SESSION,
			0, FALSE);
	}

done:
#endif /* PASN_NOT_YET */
	return;
}

/** @brief [Internal] Keymgmt module notification management.
 *
 * @param[in] *pasn_info pointer to pasn common info
 * @param[in] *wlc pointer to wlc info
 * @param[in] subscribe TRUE to register, else FALSE
 * @return BCME_OK or error code
 */
int
pasn_keymgmt_register(pasn_cmn_info_t *pasn_info, wlc_info_t *wlc, bool subscribe)
{
	int err = BCME_OK;

	if (subscribe) {
		err = wlc_keymgmt_set_pasn_key_idle_time(wlc->keymgmt, pasn_info->key_idle_sec);
		if (err != BCME_OK) {
			goto done;
		}
		err = wlc_keymgmt_event_register(wlc->keymgmt, WLC_KEYMGMT_EVENT_KEY_UPDATED,
			pasn_keymgmt_upd, pasn_info);
	} else {
		err = wlc_keymgmt_event_unregister(wlc->keymgmt, WLC_KEYMGMT_EVENT_KEY_UPDATED,
			pasn_keymgmt_upd, pasn_info);
		err = wlc_keymgmt_set_pasn_key_idle_time(wlc->keymgmt, 0);
	}
	WL_PASN_INFO(("pasn_keymgmt_register subscribe %d\n", subscribe));
done:
	if (err != BCME_OK) {
		WL_PASN_ERR(("wl%d: pasn_keymgmt_register subscribe %d"
			" failed with err %d\n", wlc->pub->unit, subscribe, err));
	}
	return err;
}

#ifdef PASN_NOT_YET
/** @brief [External] Get SAE configuration for PASN tunneling SAE.
 * PASN requires SAE to support H2E and PK by default, Not configurable.
 *
 * @param[in] *pasn pointer to pasn info
 * @param[in] *cfg pointer to bsscfg
 * @param[in] *sae_config pointer to sae configuration
 * @return BCME_OK or error code
 */
int
wlc_pasn_get_sae_config(wlc_pasn_info_t *pasn, wlc_bsscfg_t *cfg, wlc_sae_config_info_t *sae_config)
{
	int err = BCME_OK;

	if (sae_config) {
#if defined(WL_SAE_H2E) && !defined(WL_SAE_H2E_DISABLED)
		if (SAE_H2E_ENAB(pasn->wlc->pub)) {
			sae_config->pwe = SAE_PWE_H2E;
		} else
#endif /* WL_SAE_H2E && !WL_SAE_H2E_DISABLED */
		{
			/* PASN with SAE doesn't support PWE LOOPing */
			err = BCME_UNSUPPORTED;
			goto done;
		}

#if defined(WL_SAE_PK) && !defined(WL_SAE_PK_DISABLED)
		if (SAE_PK_ENAB(pasn->wlc->pub) && BSSCFG_INFRA_STA(cfg)) {
			sae_config->pk = 1u;
		} else {
			sae_config->pk = 0;
		}
#endif /* WL_SAE_PK && !WL_SAE_PK_DISABLED */
	}
done:
	return err;
}
#endif /* PASN_NOT_YET */

/** @brief [External]Function to deauthenticate existing PASN session.
 *
 * @param[in] *pasn pointer to pasn info
 * @param[in] *local_addr pointer to local mac address
 * @param[in] *peer_addr pointer to peer mac address
 * @param[in] status_code PASN status code
 * @return BCME_OK or error code
 */
int
wlc_pasn_deauth_peer(wlc_pasn_info_t *pasn, const struct ether_addr *local_addr,
	const struct ether_addr *peer_addr, uint16 status_code)
{
	pasn_session_info_t *sn = NULL;
	int err = WL_PASN_E_SESSION_NOTFOUND;

	BCM_REFERENCE(status_code);
	if (!pasn || !pasn->pasn_info) {
		goto done;
	}

	sn = pasn_session_find_by_addr(pasn->pasn_info, local_addr, peer_addr);
	if (!sn || IS_SN_FREE(sn)) {
		goto done;
	}
	err = WL_PASN_E_DEAUTH_PEER;
	pasn_session_delete(sn, err);

done:
	return err;
}

/** @brief [Internal]STA/AP: Send deauth frame to peer.
 *
 * @param[in] *wlc pointer to wlc info
 * @param[in] *cfg pointer to bsscfg
 * @param[in] *scb pointer to scb
 * @param[in] *da pointer to dest mac address
 * @param[in] *bssid pointer to AP mac address
 * @param[in] *sa pointer to src mac address
 * @param[in] reason_code reason code of deauth frame
 * @return BCME_OK or error code
 */
int
pasn_senddeauth(wlc_info_t *wlc, wlc_bsscfg_t *cfg, struct scb *scb,
	struct ether_addr *da, struct ether_addr *bssid,
	struct ether_addr *sa, uint16 reason_code)
{
	int err = BCME_OK;
	if (BSSCFG_INFRA_STA(cfg)) {
		if ((err = pasn_set_power(wlc, TRUE)) != BCME_OK) {
			WL_PASN_ERR(("pasn_senddeauth fail to set power err %d\n", err));
			return err;
		}
	}

	wlc_senddeauth_ex(wlc, cfg, scb, da, bssid, sa,
		DOT11_RC_INACTIVITY, FALSE, FALSE);

	if (BSSCFG_INFRA_STA(cfg) &&
		!wlc->pasn->pasn_info->num_active_sessions) {
		(void)pasn_set_power(wlc, FALSE);
	}

	return err;
}

/** @brief [Internal]STA/AP: Remove keys and clear PASN status.
 *
 * @param[in] *scb pointer to scb
 * @return NULL
 */
void pasn_scb_cleanup(struct scb *scb)
{
	if (scb && SCB_IS_PASN_AUTHENTICATED(scb)) {
		wlc_key_t *scb_key;

		/* remove TK, kdk will be automatically removed by keymgmt module */
		scb_key = wlc_keymgmt_get_scb_key(scb->bsscfg->wlc->keymgmt, scb,
			WLC_KEY_ID_PAIRWISE, WLC_KEY_FLAG_NONE, NULL);
		wlc_key_set_data(scb_key, CRYPTO_ALGO_OFF, NULL, 0);

		SCB_MFP_DISABLE(scb);
	}
}

/** @brief [Internal]Install session keys to key management module.
 *
 * @param[in] *wlc pointer to wlc info
 * @param[in] *scb pointer to scb
 * @param[in] *tk pointer to TK data
 * @param[in] tk_len length of TK data
 * @param[in] ucipher cipher of unicast key
 * @param[in] *kdk pointer to KDK data
 * @param[in] kdk_len length of KDK data
 * @param[in] hash_type hash algorithm
 * @return BCME_OK or error code
 */
int pasn_plumb_key(wlc_info_t *wlc, struct scb *scb, uint8 *tk, uint16 tk_len, uint8 ucipher,
		uint8 *kdk, uint16 kdk_len, sha2_hash_type_t hash_type)
{
	int err = BCME_OK;
#ifdef PASN_SUPPORT_NAN
	wlc_keymgmt_tk_kdk_params_t kdk_tk_params = {0};
#else
	wlc_key_t *scb_key;
#endif

#ifdef PASN_SUPPORT_NAN
	kdk_tk_params.tk_params.tk_len = tk_len;
	kdk_tk_params.tk_params.tk = tk;
	kdk_tk_params.tk_params.cipher = ucipher;
	kdk_tk_params.kdk_params.kdk_len = kdk_len;
	kdk_tk_params.kdk_params.kdk = kdk;
	kdk_tk_params.kdk_params.kdk_hash_type = hash_type;
	err = wlc_keymgmt_plumb_kdk_tk(wlc, scb, &kdk_tk_params);
	if (err != BCME_OK) {
		WL_PASN_ERR(("wlc_keymgmt_set_kdk failed err %d\n", err));
	}
#else
	if (tk_len > 0) {
		scb_key = wlc_keymgmt_get_scb_key(wlc->keymgmt, scb,
			WLC_KEY_ID_PAIRWISE, WLC_KEY_FLAG_NONE, NULL);

		err = wlc_key_set_data(scb_key, ucipher, tk, tk_len);
		if (err != BCME_OK) {
			WL_PASN_ERR(("wlc_key_set_data failed err %d\n", err));
			goto done;
		}
	}

	if (kdk_len > 0) {
		err = wlc_keymgmt_set_kdk(wlc->keymgmt, &scb->ea, hash_type, kdk, kdk_len);
		if (err != BCME_OK) {
			WL_PASN_ERR(("wlc_keymgmt_set_kdk failed err %d\n", err));
		}
	}
done:
#endif /* PASN_SUPPORT_NAN */
	return err;
}

/** @brief [External]Register IE calc/build function to PASN module.
 *
 * @param[in] *pasn pointer to pasn info
 * @param[in] tag ie tag
 * @param[in] calc_fn pointer to ie length calculation callback function
 * @param[in] build_fn pointer to ie building callback function
 * @param[in] *ctx pointer to callback function argument
 * @return BCME_OK or error code
 */
int
BCMATTACHFN(wlc_pasn_add_build_fn)(wlc_pasn_info_t *pasn, wlc_iem_tag_t tag,
	wlc_iem_calc_fn_t calc_fn, wlc_iem_build_fn_t build_fn, void *ctx)
{
	if (!pasn || !pasn->pasn_info ||
		!pasn->pasn_info->ier_hdl) {
		return BCME_DISABLED;
	}

	return wlc_ier_add_build_fn(pasn->pasn_info->ier_hdl, tag,
			calc_fn, build_fn, ctx);
}

/** @brief [External]Register IE parse function to PASN module.
 *
 * @param[in] *pasn pointer to pasn info
 * @param[in] tag ie tag
 * @param[in] parse_fn pointer to ie parsing callback function
 * @param[in] *ctx pointer to callback function argument
 * @return BCME_OK or error code
 */
int
BCMATTACHFN(wlc_pasn_add_parse_fn)(wlc_pasn_info_t *pasn, wlc_iem_tag_t tag,
	wlc_iem_parse_fn_t parse_fn, void *ctx)
{
	if (!pasn || !pasn->pasn_info ||
		!pasn->pasn_info->ier_hdl) {
		return BCME_DISABLED;
	}

	/* register parse callbacks */
	return wlc_ier_add_parse_fn(pasn->pasn_info->ier_hdl, tag,
			parse_fn, ctx);
}

int
wlc_pasn_ext_data_handler(void *cb_ctx,
		const wlc_pasn_ext_data_req_info_t *req_info)
{
	int err = BCME_OK;
	wlc_info_t *wlc = (wlc_info_t *)cb_ctx;
	wlc_bsscfg_t *bsscfg = NULL;
	struct dot11_auth *auth = NULL;
	uint16 auth_alg = 0, auth_status = 0;
#ifdef PASN_NOT_YET
	uint16 auth_seq;
	uint8 *body =  req_info->data;
#endif /* PASN_NOT_YET */
	uint body_len = req_info->data_len;
	wl_pasn_event_t *pasn_event = NULL;
	uint32 pasn_event_tot_len = 0;
	wl_pasn_session_id_t sid = 0;
	pasn_session_info_t *sn = NULL;

	BCM_REFERENCE(auth_alg);
	BCM_REFERENCE(cb_ctx);
	ASSERT(req_info);

	if (body_len != 0) {
		auth = (struct dot11_auth *) req_info->data;
		auth_alg = ltoh16(auth->alg);
		//auth_seq = ltoh16(auth->seq);
		auth_status = ltoh16(auth->status);
	}

	pasn_event_tot_len = sizeof(wl_pasn_event_t) + req_info->data_len;
	pasn_event = (wl_pasn_event_t *)MALLOCZ(wlc->osh, pasn_event_tot_len);
	if (pasn_event == NULL) {
		WL_PASN_ERR(("wl%d: %s: out of memory for wlc_pasn_event_t, "
				"malloced %d bytes\n",
				wlc->pub->unit, __FUNCTION__, MALLOCED(wlc->osh)));
		return BCME_NOMEM;
	}
	sid = req_info->sid;
	if ((sn = pasn_session_find(wlc->pasn->pasn_info, sid)) == NULL) {
		WL_PASN_ERR(("wl%d: %s: Not found session  for sid=%d \n",
				wlc->pub->unit, __FUNCTION__, sid));
		MFREE(wlc->osh, pasn_event, pasn_event_tot_len);
		return BCME_ERROR;
	}

	memcpy(&pasn_event->peer_addr, &req_info->peer_addr, sizeof(struct ether_addr));
	if (body_len != 0) {
		memcpy(pasn_event->data, req_info->data, req_info->data_len);
	}

	bsscfg = req_info->cfg;
	pasn_event->state =  sn->state;
	wlc_bss_mac_event(wlc, bsscfg, WLC_E_PASN_AUTH, &req_info->peer_addr, WLC_E_STATUS_SUCCESS,
			auth_status, auth_alg, (void *)pasn_event, pasn_event_tot_len);
	MFREE(wlc->osh, pasn_event, pasn_event_tot_len);
	return err;
}
