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
 * $Id: pasn_sn.c 879542 2026-09-24 16:43:11Z $
 */

#include "pasn_auth.h"
#include <pasn_pvt.h>

#define PASN_DEFAULT_COMEBACK_MS 1000u
#define PASN_CHECK_EXPIRATION_SEC 100u

//#define CFG_WSEC(cfg) (cfg)->shared->wsec
#define CFG_WSEC(cfg) (cfg)->wsec
#define SN_WSEC(sn) (sn)->config->wsec

/*
 * PASN exchange will be managed per sessions instead of scb cubby
 * due to short of scb resources.
 * This file is to define the APIs about PASN session management.
 */

static int pasn_session_init_auth_state(pasn_session_info_t *sn);
static int pasn_session_install_key(pasn_session_info_t *sn);
static void pasn_session_done(pasn_session_info_t *sn);

/* PASN state transition APIs */
typedef int (*snst_func_t)(pasn_session_info_t *sn);
struct pasn_snst_handler {
	int8 state;
	snst_func_t fn;
};
#define STATE_HANDLER(_name) pasn_snst_##_name
static int pasn_snst_idle(pasn_session_info_t *sn);
static int pasn_snst_init(pasn_session_info_t *sn);
static int pasn_snst_data_wait(pasn_session_info_t *sn);
static int pasn_snst_sched_wait(pasn_session_info_t *sn);
static int pasn_snst_wait_ack(pasn_session_info_t *sn);
static int pasn_snst_wait_auth_2(pasn_session_info_t *sn);
static int pasn_snst_wait_auth_3(pasn_session_info_t *sn);
static int pasn_snst_wait_key_plumb(pasn_session_info_t *sn);
static int pasn_snst_come_back(pasn_session_info_t *sn);

//static const struct pasn_snst_handler BCMRAMDATA(pasn_snst_tbl[])
static const struct pasn_snst_handler pasn_snst_tbl[] = {
	{WL_PASN_STATE_IDLE, STATE_HANDLER(idle)},
	{WL_PASN_STATE_INIT, STATE_HANDLER(init)},
	/* Initiator */
	{WL_PASN_STATE_DATA_WAIT_1, STATE_HANDLER(data_wait)},
	/* Initiator, NAN responder */
	{WL_PASN_STATE_SCHED_WAIT, STATE_HANDLER(sched_wait)},
	/* Initiator */
	{WL_PASN_STATE_WAIT_ACK_1, STATE_HANDLER(wait_ack)},
	{WL_PASN_STATE_WAIT_AUTH_2, STATE_HANDLER(wait_auth_2)},
	{WL_PASN_STATE_COME_BACK, STATE_HANDLER(come_back)},
	{WL_PASN_STATE_DATA_WAIT_3, STATE_HANDLER(data_wait)},
	{WL_PASN_STATE_WAIT_ACK_3, STATE_HANDLER(wait_ack)},
	/* Initiator END */
	/* Responder */
	{WL_PASN_STATE_DATA_WAIT_2, STATE_HANDLER(data_wait)},
	{WL_PASN_STATE_WAIT_ACK_2, STATE_HANDLER(wait_ack)},
	{WL_PASN_STATE_WAIT_AUTH_3, STATE_HANDLER(wait_auth_3)},
	{WL_PASN_STATE_WAIT_KEY_PLUMB,  STATE_HANDLER(wait_key_plumb)}
	/* Responder END */
};

static struct pasn_event_tbl {
	wl_pasn_session_state_t state;
	wl_pasn_event_type_t etype;
} pasn_state_to_event[] =
{{WL_PASN_STATE_INIT, WL_PASN_EVENT_CREATED},
{WL_PASN_STATE_SCHED_WAIT, WL_PASN_EVENT_SCHED_WAIT},
{WL_PASN_STATE_DATA_WAIT_1, WL_PASN_EVENT_DATA_WAIT},
{WL_PASN_STATE_WAIT_ACK_1, WL_PASN_EVENT_ACK_WAIT},
{WL_PASN_STATE_WAIT_AUTH_2, WL_PASN_EVENT_AUTH_WAIT},
{WL_PASN_STATE_DATA_WAIT_3, WL_PASN_EVENT_DATA_WAIT},
{WL_PASN_STATE_WAIT_ACK_3, WL_PASN_EVENT_ACK_WAIT},
{WL_PASN_STATE_COME_BACK, WL_PASN_EVENT_COME_BACK},
{WL_PASN_STATE_DATA_WAIT_2, WL_PASN_EVENT_DATA_WAIT},
{WL_PASN_STATE_WAIT_ACK_2, WL_PASN_EVENT_ACK_WAIT},
{WL_PASN_STATE_WAIT_AUTH_3, WL_PASN_EVENT_AUTH_WAIT},
{WL_PASN_STATE_DONE, WL_PASN_EVENT_DONE}};

static wl_pasn_event_type_t
pasn_session_state_to_event_type(pasn_session_info_t *sn,
	wl_pasn_session_state_t oldstate, wl_pasn_session_state_t state)
{
	wl_pasn_event_type_t etype = WL_PASN_EVENT_NONE;
	uint i = 0;
	if (state == WL_PASN_STATE_DONE) {
		etype = WL_PASN_EVENT_DONE;
	} else if (oldstate == WL_PASN_STATE_IDLE) {
		etype = WL_PASN_EVENT_CREATED;
	} else if (oldstate == WL_PASN_STATE_INIT) {
		etype = WL_PASN_EVENT_STARTED;
	} else {
		for (i = 0; i < ARRAYSIZE(pasn_state_to_event); i++) {
			if (pasn_state_to_event[i].state == state) {
				etype = pasn_state_to_event[i].etype;
				break;
			}
		}
	}
	return etype;
}

#define PASN_EVENT_ALLOC_LEN(l) (OFFSETOF(wl_pasn_event_t, data) + l)

static int
pasn_session_prepare_event(pasn_session_info_t *sn,
	wl_pasn_session_state_t oldstate, wl_pasn_session_state_t state,
	wl_pasn_event_type_t etype,	wl_pasn_event_t **p_event, uint *event_len)
{
	wl_pasn_event_t *pasn_event = NULL;
	uint pasn_event_tot_len = 0;
	int err = BCME_OK;

	/* Currently there's no need to include data in pasn event. */
	pasn_event_tot_len = PASN_EVENT_ALLOC_LEN(0);

	if ((pasn_event = (wl_pasn_event_t *)MALLOCZ(PASN_OSH(sn), pasn_event_tot_len)) == NULL) {
		err = BCME_NOMEM;
		goto done;
	}
	pasn_event->version = WL_PASN_VERSION;
	pasn_event->type = etype;
	pasn_event->sid = sn->sid;
	pasn_event->state = state;
	pasn_event->prev_state = oldstate;
	pasn_event->len = pasn_event_tot_len;

	*p_event = pasn_event;
	*event_len = pasn_event_tot_len;
done:
	return err;
}

/** @brief PASN event notification function.
 * Event type can be specified by the caller,
 * otherwise it will be detemined based on previous state
 * and current state.
 * User can subscribe event types with event-mask iovar to
 * get notification.
 *
 * @param[in] *sn pointer to session
 * @param[in] oldstate previous session state
 * @param[in] state current session state
 * @param[in] etype event type
 * @return BCME_OK or error code
 */
static int
pasn_session_notify(pasn_session_info_t *sn,
	wl_pasn_session_state_t oldstate, wl_pasn_session_state_t state,
	wl_pasn_event_type_t etype)
{
	int err = BCME_OK;
	wl_pasn_event_t *pasn_event = NULL;
	pasn_notif_data_t notif_data;
	uint pasn_event_tot_len = 0;

	/* determine the event type if not specified */
	if (etype == WL_PASN_EVENT_NONE) {
		etype = pasn_session_state_to_event_type(sn, oldstate, state);
	}
	WL_PASN_INFO(("pasn_session_notify: session %d state %d event type %d\n",
		sn->sid, sn->state, etype));

	if (!(sn->pasn_info->event_mask & BCM_BIT(etype))) {
		/* Event is not subscribed */
		goto done;
	}

	/* construct PASN event */
	if ((err = pasn_session_prepare_event(sn, oldstate, state, etype,
		&pasn_event, &pasn_event_tot_len)) != BCME_OK) {
		WL_PASN_ERR(("pasn_session_notify: pasn_session_prepare_event failed err %d\n",
			err));
		goto done;
	}

	if (HOST_SN(sn)) {
		int msg = PASN_AP(sn) ? WLC_E_AUTH_IND : WLC_E_AUTH;
		wlc_bss_mac_event(sn->cfg->wlc, sn->cfg, msg, &sn->config->peer_addr,
			sn->status, sn->auth_status, DOT11_AUTH_PASN, pasn_event, pasn_event->len);
#ifdef PASN_NOT_YET
		/* send up event to host */
		if ((err = wlc_bss_mac_event(sn->cfg->wlc, sn->cfg, msg, &sn->config->peer_addr,
			sn->status, sn->auth_status, DOT11_AUTH_PASN, pasn_event, pasn_event->len))
			!= BCME_OK) {
			if (err == BCME_EPERM) {
				err = BCME_OK;
			}
			if (err != BCME_OK) {
				WL_PASN_ERR(("pasn_session_notify: wlc_bss_mac_event failed"
					" err %d\n", err));
			}
			goto done;
		}
#endif /* PASN_NOT_YET */
	}
	notif_data.event = *pasn_event;
	notif_data.local_addr = sn->config->local_addr;
	notif_data.peer_addr = sn->config->peer_addr;
	notif_data.chanspec = sn->config->chanspec;
	notif_data.status = sn->status;

	/* call registered notifier */
	if ((err = bcm_notif_signal(sn->pasn_info->notif_hdl, &notif_data)) != BCME_OK) {
		WL_PASN_ERR(("pasn_session_notify: bcm_notif_signal failed err %d\n", err));
		goto done;
	}

done:
	if (pasn_event != NULL) {
		MFREE(PASN_OSH(sn), pasn_event, pasn_event_tot_len);
	}
	return err;
}

/** @brief The function goes through state handler table, invokes the
 * state handler of current state, and determines the new state.
 * State will be changed if state handler returns OK, Otherwise
 * returns error code. The caller needs to check error code and
 * stop the session.
 *
 * @param[in] *sn pointer to session
 * @return BCME_OK or error code
 */
int
BCMRAMFN(pasn_session_change_state)(pasn_session_info_t *sn)
{
	wl_pasn_session_state_t state;
	bool stateChanged = FALSE;
	uint i = 0;
	int err = BCME_OK;

	if (sn == NULL || IS_SN_FREE(sn)) {
		err = BCME_NOTUP;
		goto done;
	}

	state = sn->state;

	/* Search for state handler if any */
	for (i = 0; i < ARRAYSIZE(pasn_snst_tbl); i++)
	{
		if (pasn_snst_tbl[i].state == state && pasn_snst_tbl[i].fn) {
			if ((err = pasn_snst_tbl[i].fn(sn)) != BCME_OK) {
				break;
			}
			WL_PASN_INFO(("pasn_session_change_state state change is valid"
				" for session %d from state %d to %d MALLOCed %d \n",
				sn->sid, state, sn->state, MALLOCED(sn->cfg->wlc->osh)));
			stateChanged = TRUE;
			break;
		}
	}
	/* State is not found in the table */
	if (!stateChanged && (err == BCME_OK)) {
		WL_PASN_ERR(("pasn_session_change_state session(%d)"
			" Unexpected state %d\n", sn->sid, state));
		err = WL_PASN_E_SM_INVALID;
	}

	if (err == BCME_OK) {
		goto send_event;
	} else {
		goto done;
	}
send_event:
	pasn_session_notify(sn, state, sn->state, WL_PASN_EVENT_NONE);
done:
	return err;
}

/** @brief Initialize new session
 *
 * @param[in] *sn pointer to session
 * @return BCME_OK or error code
 */
static int
pasn_session_enter_init(pasn_session_info_t *sn)
{
	int err = BCME_OK;
	if ((err = pasn_session_init_auth_state(sn)) != BCME_OK) {
		goto done;
	}

	if (sn->state == WL_PASN_STATE_IDLE) {
		sn->pasn_info->num_active_sessions ++;
	}

	sn->state = WL_PASN_STATE_INIT;

#ifdef PASN_NOT_YET
	if (PASN_NAN_INITIATOR(sn)) {
		if ((err = pasn_nan_initiator_setup_rsn_info(sn)) != BCME_OK) {
			goto done;
		}
		/* NAN initiator to start: INIT -> WAIT_SCHED */
		err = pasn_snst_init(sn);
	}
#endif /* PASN_NOT_YET */
done:
	return err;
}

/** @brief Called when current session state is IDLE.
 * STA/AP:
 * WL_PASN_STATE_IDLE->WL_PASN_STATE_INIT
 *
 * @param[in] *sn pointer to session
 * @return BCME_OK or error code
 */
static int
pasn_snst_idle(pasn_session_info_t *sn)
{
	return pasn_session_enter_init(sn);
}

/** @brief Called when current session state is COMEBACK.
 * STA:
 * WL_PASN_STATE_COME_BACK->WL_PASN_STATE_INIT
 *
 * @param[in] *sn pointer to session
 * @return BCME_OK or error code
 */
static int
pasn_snst_come_back(pasn_session_info_t *sn)
{
	return pasn_session_enter_init(sn);
}

/** @brief Send request to external security module
 * 1. Request external data
 * 2. cancel external data processing
 *
 * @param[in] *sn pointer to session
 * @param[in] start_timer TRUE if session starts timer and wait for response.
 * @param[in] to_abort TRUE if session requests to cancel external data processing
 * @return BCME_OK or error code
 */
int
pasn_session_request_ext_data(pasn_session_info_t *sn, bool start_timer, bool to_abort)
{
	pasn_session_ext_data_info_t *ext_data_info =
		sn->auth_state->ext_data_info;
	pasn_ext_data_handler_t *data_hdl = NULL;
	wlc_pasn_ext_data_req_info_t req_info;
	int err = BCME_OK;
	uint8 responder;

	WL_PASN_INFO(("pasn_session_request_ext_data status %d\n", sn->status));

	responder = PASN_RESPONDER(sn) ? TRUE : FALSE;

	ASSERT(PASN_EST_PMKSA(sn));

	if (responder) {
		if (!ext_data_info || !ext_data_info->data_hdl) {
			if (start_timer) {
				pasn_session_start_timer(sn,
				PASN_SN_TIMER_EXT_DATA_TIMEOUT,
				PASN_US_TO_MS(
				pasn_channel_duration_us(sn->pasn_info)), FALSE);
			}
			goto done;
		}
	} else {
		/* In DATA WAIT 1 for Initiator M1 is from wpa_supplicant */
		if (sn->state == WL_PASN_STATE_DATA_WAIT_1) {
			ext_data_info->ext_data_len = 0;
		}
	}

#ifdef PASN_NOT_YET
	if (PASN_NAN(sn)) {
		err = pasn_session_slotbss_update_bsscfg(sn);
		if (err != BCME_OK) {
			goto done;
		}
	}
#endif /* PASN_NOT_YET */

	data_hdl = ext_data_info->data_hdl;
	bzero(&req_info, sizeof(req_info));
	req_info.cfg = sn->cfg;
	req_info.sid = sn->sid;
	req_info.auth_seq = sn->auth_state->auth_seq;
	req_info.local_addr = sn->config->local_addr;
	req_info.peer_addr = sn->config->peer_addr;
#ifdef PASN_NOT_YET
	req_info.group_id = sn->auth_state->group_id;
#endif /* PASN_NOT_YET */
	req_info.chanspec = sn->config->chanspec;

	if (to_abort) {
		goto send;
	}

	req_info.send_timeout_ms =
		PASN_US_TO_MS(pasn_channel_duration_us(sn->pasn_info));
	if (PASN_STA(sn)) {
		req_info.SSID = sn->auth_state->target_bss->SSID;
		req_info.SSID_len = sn->auth_state->target_bss->SSID_len;
		req_info.target_bss = sn->auth_state->target_bss;
	} else if (PASN_AP(sn)) {
		req_info.target_bss = sn->cfg->target_bss;
		req_info.SSID = sn->cfg->SSID;
		req_info.SSID_len = sn->cfg->SSID_len;
	} else {
		req_info.SSID = sn->config->ssid.SSID;
		req_info.SSID_len = sn->config->ssid.SSID_len;
		req_info.target_bss = NULL;
	}
	//req_info.cb = BCM_FUNC_PTR(wlc_pasn_process_ext_data_rsp);
	req_info.cb = wlc_pasn_process_ext_data_rsp;
	if (start_timer) {
		pasn_session_start_timer(sn, PASN_SN_TIMER_EXT_DATA_TIMEOUT,
			ext_data_info->data_hdl->timeout_ms, FALSE);
	}
	req_info.data = ext_data_info->ext_data;
	req_info.data_len = ext_data_info->ext_data_len;
	req_info.responder = PASN_RESPONDER(sn) ? TRUE : FALSE;

send:
	err = data_hdl->cb(data_hdl->cb_ctx, &req_info);
done:
	return err;
}

#ifdef WLRSDB
/** @brief find bsscfg on other slice
 *
 * @param[in] *cfg pointer to bsscfg.
 * @return pointer to bsscfg on other slice
 */
wlc_bsscfg_t *pasn_find_other_bsscfg(wlc_bsscfg_t *cfg)
{
	wlc_bsscfg_t *other_cfg = NULL;

	if (wlc_bsscfg_primary(cfg->wlc) == cfg) {
		wlc_info_t *other_wlc = wlc_rsdb_get_other_wlc(cfg->wlc);
		other_cfg = wlc_bsscfg_primary(other_wlc);
	} else if (wlc_rsdb_bsscfg_is_linked_cfg(cfg->wlc->rsdbinfo, cfg)) {
		other_cfg = wlc_rsdb_bsscfg_get_linked_cfg(cfg->wlc->rsdbinfo, cfg);
	} else {
		/* secondary interface */
		other_cfg = NULL;
	}
	return other_cfg;
}

/** @brief  Find target bsscfg by chanspec and configure to session
 *
 * @param[in] *sn pointer to session
 * @return BCME_OK or error code
 */
static int
pasn_session_handle_band_switch(pasn_session_info_t *sn)
{
	int err = BCME_OK;
	wlc_info_t* to_wlc = NULL, *from_wlc = sn->cfg->wlc;
	wlc_bsscfg_t *to_cfg = NULL, *from_cfg = sn->cfg;

	to_wlc = wlc_rsdb_find_wlc_for_chanspec(from_wlc, NULL,
			sn->config->chanspec, NULL, 0);
	if (to_wlc == from_wlc) {
		/* Nothing to do */
		goto done;
	}
	to_cfg = pasn_find_other_bsscfg(from_cfg);

	if (to_cfg == NULL || !BSSCFG_IS_PASN(to_cfg)) {
		err = BCME_DISABLED;
		goto done;
	}

	sn->cfg = to_cfg;
	WL_PASN_INFO(("PASN_RSDB: switch from bsscfg[%d] to bsscfg[%d]\n",
		from_cfg->_idx, sn->cfg->_idx));
done:
	if (err != BCME_OK) {
		WL_PASN_INFO(("PASN_RSDB: failed with err %d\n", err));
	}
	return err;
}
#endif /* WLRSDB */

#ifdef PASN_NOT_YET
/** @brief  Update session bsscfg. NAN only.
 *
 * @param[in] *sn pointer to session
 * @return BCME_OK or error code
 */
int
pasn_session_slotbss_update_bsscfg(pasn_session_info_t *sn)
{
	wlc_info_t *wlc = sn->cfg->wlc;
	int err = BCME_OK;
	/* NAN is using slotted BSS, update slice pointer as per current scb avialability */
	if (BSSCFG_NAN(sn->cfg)) {
		struct scb *scb;
		scb = wlc_scbfind_dualband(wlc, sn->cfg, &sn->config->peer_addr);
		if (!scb) {
			err = BCME_NOTFOUND;
			goto done;
		}
#ifdef WLRSDB
		if (sn->cfg != scb->bsscfg) {
			wlc_bsscfg_t *linked_cfg;
			linked_cfg = wlc_rsdb_bsscfg_get_linked_cfg(wlc->rsdbinfo, sn->cfg);
			if (linked_cfg == NULL) {
				ASSERT(0);
				goto done;
			}
			sn->cfg = linked_cfg;
		}
#endif /* WLRSDB */
	}
done:
	return err;
}
#endif /* PASN_NOT_YET */

/** @brief  Session state transition to transmit PASN auth frame
 * STA: schedule channel if necessary
 * NAN: wait for slot if necessary
 * AP: transmit
 *
 * @param[in] *sn pointer to session
 * @return BCME_OK or error code
 */
static int
pasn_snst_process_tx(pasn_session_info_t *sn)
{
	int err = BCME_OK;
	uint16 auth_seq = sn->auth_state->auth_seq;

	if (auth_seq > PASN_AUTH_3) {
		err = WL_PASN_E_SAE_UNEXPECTED_MSG;
		goto done;
	}

	if (PASN_STA(sn)) {
		if ((sn->state == WL_PASN_STATE_INIT) ||
			(sn->state == WL_PASN_STATE_DATA_WAIT_1) ||
			(sn->state == WL_PASN_STATE_DATA_WAIT_3)) {
			if ((err = pasn_msch_start(sn->cfg, sn->config->chanspec, (void *)sn,
					&sn->req_msch_hdl)) != BCME_OK) {
				goto done;
			}
			sn->state = WL_PASN_STATE_SCHED_WAIT;
			goto done;
		}
	}

#ifdef PASN_NOT_YET
	if (PASN_NAN(sn) && (sn->sched_flag == FALSE) &&
		(sn->state != WL_PASN_STATE_SCHED_WAIT)) {
		sn->state = WL_PASN_STATE_SCHED_WAIT;
		goto done;
	}
#endif /* PASN_NOT_YET */
	/* skip auth_seq increment for retransmittion */
	if (sn->auth_state->auth_retries == 0) {
		auth_seq++;
	}
	PASN_SN_SET_AUTH_SEQ(sn, auth_seq);
	if ((err = pasn_tx_auth(sn)) != BCME_OK) {
		goto done;
	}
	if (auth_seq == PASN_AUTH_1) {
		sn->state = WL_PASN_STATE_WAIT_ACK_1;
	}
	else if (auth_seq == PASN_AUTH_2) {
		sn->state = WL_PASN_STATE_WAIT_ACK_2;
	}
	else {
		sn->state = WL_PASN_STATE_WAIT_ACK_3;
	}
done:
	return err;
}

/** @brief  Called when current session state is INIT.
 * Initiator:
 * WL_PASN_STATE_INIT->WL_PASN_STATE_WAIT_ACK_1
 * WL_PASN_STATE_INIT->WL_PASN_STATE_DATA_WAIT_1
 * WL_PASN_STATE_INIT->WL_PASN_STATE_SCHED_WAIT
 * AP:
 * WL_PASN_STATE_INIT->WL_PASN_STATE_DATA_WAIT_2
 * WL_PASN_STATE_INIT->WL_PASN_STATE_WAIT_ACK_2
 * NAN responder:
 * WL_PASN_STATE_INIT->WL_PASN_STATE_SCHED_WAIT
 * WL_PASN_STATE_INIT->WL_PASN_STATE_DATA_WAIT_2
 * WL_PASN_STATE_INIT->WL_PASN_STATE_WAIT_ACK_2
 *
 * @param[in] *sn pointer to session
 * @return BCME_OK or error code
 */
static int
pasn_snst_init(pasn_session_info_t *sn)
{
	int err = BCME_OK;

#ifdef PASN_NOT_YET
	if (PASN_NAN(sn)) {
		pasn_register_nan_notif(sn, TRUE);
	}
#endif /* PASN_NOT_YET */

	if (PASN_STA(sn)) {
#ifdef WLRSDB
		if ((err = pasn_session_handle_band_switch(sn)) != BCME_OK) {
			goto done;
		}
#endif /* WLRSDB */

		if ((err = pasn_set_power(sn->cfg->wlc, TRUE)) != BCME_OK) {
			goto done;
		}

		if ((err = pasn_session_request_amt_entry(sn)) != BCME_OK) {
			goto done;
		}
	}

#ifdef PASN_NOT_YET
	if (PASN_INITIATOR(sn)) {
		if ((err = pasn_auth_state_init_crypto_info(sn->cfg->wlc,
			sn->auth_state)) != BCME_OK) {
			goto done;
		}
	} else { /* Responder */
		ASSERT(sn->auth_state->auth_seq == PASN_AUTH_1);
		/* crypto info will be allocated on parsing first auth frame */
	}
#endif /* PASN_NOT_YET */

	if (PASN_EST_PMKSA(sn)) {
		if (PASN_INITIATOR(sn)) {
			sn->state = WL_PASN_STATE_DATA_WAIT_1;
		} else {
			sn->state = WL_PASN_STATE_DATA_WAIT_2;
		}
		err = pasn_session_request_ext_data(sn, TRUE, FALSE);
	} else {
		err = pasn_snst_process_tx(sn);
	}

done:
	return err;
}

/** @brief Called when current session state is DATA_WAIT_XXX.
 * STA:
 * WL_PASN_STATE_DATA_WAIT_1->WL_PASN_STATE_SCHED_WAIT
 * WL_PASN_STATE_DATA_WAIT_3->WL_PASN_STATE_SCHED_WAIT
 * NAN initiator:
 * WL_PASN_STATE_DATA_WAIT_1->WL_PASN_STATE_WAIT_ACK_1
 * WL_PASN_STATE_DATA_WAIT_1->WL_PASN_STATE_SCHED_WAIT
 * WL_PASN_STATE_DATA_WAIT_3->WL_PASN_STATE_WAIT_ACK_3
 * WL_PASN_STATE_DATA_WAIT_3->WL_PASN_STATE_SCHED_WAIT
 * AP:
 * WL_PASN_STATE_DATA_WAIT_2->WL_PASN_STATE_WAIT_ACK_2
 *
 * @param[in] *sn pointer to session
 * @return BCME_OK or error code
 */
static int
pasn_snst_data_wait(pasn_session_info_t *sn)
{
	int err = WL_PASN_E_SM_INVALID;
	if ((PASN_INITIATOR(sn) &&
		((sn->state == WL_PASN_STATE_DATA_WAIT_1) ||
		(sn->state == WL_PASN_STATE_DATA_WAIT_3))) ||
		(PASN_RESPONDER(sn) && sn->state == WL_PASN_STATE_DATA_WAIT_2)) {
		err = pasn_snst_process_tx(sn);
	}
	return err;
}

/** @brief Called when current session state is SCHED_WAIT.
 * STA:
 * WL_PASN_STATE_SCHED_WAIT->WL_PASN_STATE_WAIT_ACK_XXX
 *
 * @param[in] *sn pointer to session
 * @return BCME_OK or error code
 */
static int
pasn_snst_sched_wait(pasn_session_info_t *sn)
{
	//ASSERT(PASN_STA(sn) || PASN_NAN(sn));
	ASSERT(PASN_STA(sn));

	return pasn_snst_process_tx(sn);
}

/** @brief Called when session is done.
 * Authentication info will be cleaned up if err occurred.
 * Otherwise install the tk to keymgmt and start a timer
 * for PTKSA timeout.
 *
 * @param[in] *sn pointer to session
 * @return NULL
 */
static void
pasn_session_done(pasn_session_info_t *sn)
{
	int err = BCME_OK;
	bool key_installed = FALSE;

	if (IS_SN_FREE(sn) || IS_SN_DONE(sn)) {
		/* Nothing to do */
		goto done;
	}
	pasn_session_stop_timer(sn);
	if (PASN_STA(sn)) {
		pasn_msch_end(sn->cfg->wlc, sn->cfg, &sn->req_msch_hdl);
		WL_PASN_INFO(("pasn_msch_end: release chanspec 0x%x\n",
			sn->config->chanspec));
		(void)pasn_session_release_amt_entry(sn);
	}

	if (sn->status == BCME_OK) {
		if ((err = pasn_session_install_key(sn)) != BCME_OK) {
			sn->status = err;
		} else {
			WL_PASN_ERR(("!!!!!!%s: PASN EXCHANGE DONE!!!!!!\n",
				PASN_INITIATOR(sn) ? "Initiator" : "Responder"));
			pasn_auth_state_cleanup(sn->cfg->wlc, sn->auth_state);
			sn->pasn_info->num_authed_sessions ++;
			key_installed = TRUE;
		}
	}

	if (sn->status != BCME_OK) {
		pasn_session_free_auth_state(sn);
		if (sn->flags & WL_PASN_SESSION_FLAG_DELETE_ON_ERR) {
			/* automatically delete the session in
			 * zero-delay timer context.
			 */
			pasn_session_start_timer(sn, PASN_SN_TIMER_DELETE_SESSION,
				0, FALSE);
		}
	}
	/* active session number is counted at WL_PASN_STATE_INIT */
	if (sn->state != WL_PASN_STATE_IDLE) {
		sn->pasn_info->num_active_sessions --;
	}

	if (PASN_STA(sn) && !sn->pasn_info->num_active_sessions) {
		(void)pasn_set_power(sn->cfg->wlc, FALSE);
	}
#ifdef PASN_NOT_YET
	if (PASN_NAN(sn)) {
		pasn_register_nan_notif(sn, FALSE);
	}
#endif /* PASN_NOT_YET */
	sn->state = WL_PASN_STATE_DONE;

	if (key_installed &&
		sn->pasn_info->num_authed_sessions == 1) {
		pasn_keymgmt_register(sn->pasn_info, sn->cfg->wlc, TRUE);
	}

	WL_PASN_INFO(("pasn_session_done session(%d) status(%d)\n",
		sn->sid, sn->status));
done:
	return;
}

/** @brief Called when current session state is WAIT_ACK_X.
 * If tx is not ACKed and requires retransmission:
 * WL_PASN_STATE_WAIT_ACK_X->WL_PASN_STATE_WAIT_ACK_X
 * If tx is ACKed:
 * WL_PASN_STATE_WAIT_ACK_1->WL_PASN_STATE_WAIT_AUTH_2
 * WL_PASN_STATE_WAIT_ACK_2->WL_PASN_STATE_WAIT_AUTH_3
 * WL_PASN_STATE_WAIT_ACK_3->WL_PASN_STATE_DONE
 *
 * @param[in] *sn pointer to session
 * @return BCME_OK or error code
 */
static int
pasn_snst_wait_ack(pasn_session_info_t *sn)
{
	int err = WL_PASN_E_SM_INVALID;
	uint16 auth_seq = sn->auth_state->auth_seq;

	do {
		/* No ack, retry auth frames */
		if (sn->status == WL_PASN_E_AUTH_NO_ACK) {
			if (sn->auth_state->auth_retries < sn->pasn_info->auth_num_retries) {
				sn->auth_state->auth_retries++;
				WL_PASN_INFO(("Retransmit auth frame sid %d seq %d"
					" auth_retries %d.\n", sn->sid, sn->auth_state->auth_seq,
					sn->auth_state->auth_retries));
				sn->status = BCME_OK;
				err = pasn_snst_process_tx(sn);
			} else if (sn->pasn_info->auth_num_retries != 0) {
				err = WL_PASN_E_AUTH_RETRY_LIMIT_REACHED;
			} else {
				/* Retry is not allowed */
				err = WL_PASN_E_AUTH_NO_ACK;
			}
			break;
		}

		if (PASN_INITIATOR(sn)) {
			if (auth_seq == PASN_AUTH_1) {
				pasn_session_start_timer(sn, PASN_SN_TIMER_RX_TIMEOUT,
					sn->pasn_info->auth_timeout_ms, FALSE);
				sn->state = WL_PASN_STATE_WAIT_AUTH_2;
			} else if (auth_seq == PASN_AUTH_3) {
				/* In initiator key case move to key plumbed only if key is not set.
				 * There is a case before we get a ACK for M3 keys may be plumbed
				 */
				if (!sn->key_plumbed) {
					sn->state = WL_PASN_STATE_WAIT_KEY_PLUMB;
					pasn_session_start_timer(sn, PASN_SN_TIMER_EXT_DATA_TIMEOUT,
					sn->pasn_info->auth_timeout_ms, FALSE);
				} else {
					pasn_session_done(sn);
				}
			} else {
				ASSERT(0);
			}
			err = BCME_OK;
			break;
		}

		if (PASN_RESPONDER(sn)) {
			ASSERT(auth_seq == PASN_AUTH_2);
			pasn_session_start_timer(sn, PASN_SN_TIMER_RX_TIMEOUT,
				sn->pasn_info->auth_timeout_ms, FALSE);
			sn->state = WL_PASN_STATE_WAIT_AUTH_3;
			err = BCME_OK;
			break;
		}
	} while (0);

	return err;
}

/** @brief Called when current session state is WAIT_AUTH_2.
 * STA only
 * Retry later if AP requests for come back.
 * WL_PASN_STATE_WAIT_AUTH_2 -> WL_PASN_STATE_COME_BACK
 * Status code is success:
 * WL_PASN_STATE_WAIT_AUTH_2->WL_PASN_STATE_DATA_WAIT_3
 * WL_PASN_STATE_WAIT_AUTH_2->WL_PASN_STATE_WAIT_ACK_3
 *
 * @param[in] *sn pointer to session
 * @return BCME_OK or error code
 */
static int
pasn_snst_wait_auth_2(pasn_session_info_t *sn)
{
	int err = BCME_OK;
	uint16 auth_seq = sn->auth_state->auth_seq;
	BCM_REFERENCE(auth_seq);

	ASSERT((auth_seq == PASN_AUTH_2 ||
		auth_seq == PASN_AUTH_3) && PASN_INITIATOR(sn));

	if (sn->auth_status == DOT11_SC_ASSOC_TRY_LATER) {
		/* STA can release the channel. */
		if (PASN_STA(sn)) {
			pasn_msch_end(sn->cfg->wlc, sn->cfg, &sn->req_msch_hdl);
			pasn_auth_state_reset(sn);
			pasn_session_start_timer(sn, PASN_SN_TIMER_RETRY_LATER,
				sn->auth_state->comeback_after_ms, FALSE);
			sn->state = WL_PASN_STATE_COME_BACK;
		} else {
			ASSERT(0);
		}
	} else {
		if (PASN_EST_PMKSA(sn)) {
			/* STA can release the channel. */
			if (PASN_STA(sn)) {
				pasn_msch_end(sn->cfg->wlc, sn->cfg, &sn->req_msch_hdl);
			}
			sn->state = WL_PASN_STATE_DATA_WAIT_3;
			err = pasn_session_request_ext_data(sn, TRUE, FALSE);
		} else {
			err = pasn_snst_process_tx(sn);
		}
	}

	return err;
}

/** @brief Called when current session state is KEY_PLUMB.
 * Responder only
 * External Authenticator plumbs the key
 * WL_PASN_STATE_WAIT_KEY_PLUMB -> WL_PASN_STATE_DONE
 *
 * @param[in] *sn pointer to session
 * @return BCME_OK or error code
 */
static int
pasn_snst_wait_key_plumb(pasn_session_info_t *sn)
{
	int err = BCME_OK;
	uint16 auth_seq = sn->auth_state->auth_seq;
	BCM_REFERENCE(auth_seq);

	pasn_session_done(sn);
	return err;
}

/** @brief Called when current session state is WAIT_AUTH_3.
 * Responder only
 * Received the third PASN auth frame
 * WL_PASN_STATE_WAIT_AUTH_3 -> WL_PASN_STATE_DONE
 *
 * @param[in] *sn pointer to session
 * @return BCME_OK or error code
 */
static int
pasn_snst_wait_auth_3(pasn_session_info_t *sn)
{
	int err = BCME_OK;
	int start_timer = FALSE;

	if (PASN_EST_PMKSA(sn)) {
		if (PASN_INITIATOR(sn)) {
			return err;
		} else {
			if (!sn->key_plumbed) {
				start_timer = TRUE;
			}
			err = pasn_session_request_ext_data(sn, start_timer, FALSE);
			sn->status = err;
			if (!sn->key_plumbed) {
				sn->state = WL_PASN_STATE_WAIT_KEY_PLUMB;
			} else {
				pasn_session_done(sn);
			}
		}
	} else {
		err = pasn_snst_process_tx(sn);
	}

//done:
	return err;
}

/** @brief The function is for PASN module internal use.
 * PASN module will allocate a session id in internal session id range,
 * and use it to automatically allocate a new session.
 * e.g. Responder receives a PASN auth frame.
 * External caller will assign a session id to PASN module for session allocation.
 *
 * @param[in] *pasn_info pointer to pasn common info
 * @param[out] *sid pointer to session id
 * @return BCME_OK or error code
 */
static int
pasn_alloc_session_id(pasn_cmn_info_t *pasn_info, wl_pasn_session_id_t *sid)
{
	uint16 id, id_start, id_end;
	uint i = 0;
	bool found = FALSE;
	int err = BCME_NORESOURCE;

	ASSERT(pasn_info != NULL);

	id_start = PASN_SID_INTERNAL_START;
	id_end = PASN_SID_INTERNAL_END;

	if (pasn_info->last_sid == 0) {
		/* This is the first internally allocated session id. */
		id = id_start;
	} else if (pasn_info->last_sid >= id_start &&
		pasn_info->last_sid < id_end) {
		id = pasn_info->last_sid + 1u;
		if (id >= id_end) {
			id = id_start;
		}
	} else {
		/* Unexpected, last_sid has a invalid value. */
		ASSERT(0);
		pasn_info->last_sid = 0;
		id = id_start;
	}

	for (i = id; i <= id_end; i ++)
	{
		if (!pasn_session_find(pasn_info, i)) {
			found = TRUE;
			break;
		}
	}
	if (!found) {
		for (i = id_start; i < id; i ++)
		{
			if (!pasn_session_find(pasn_info, i)) {
				found = TRUE;
				break;
			}
		}
	}
	if (found) {
		*sid = i;
		pasn_info->last_sid = i;
		WL_PASN_INFO(("pasn_alloc_session_id alloc id %d\n", *sid));
		err = BCME_OK;
	}

	if (err != BCME_OK) {
		WL_PASN_ERR(("pasn_alloc_session_id failed with err %d\n", err));
	}
	return err;
}

/** @brief Free internal allocated session id.
 *
 * @param[in] *pasn_info pointer to pasn common info
 * @param[in] sid session id
 * @return BCME_OK or error code
 */
static void
pasn_free_session_id(pasn_cmn_info_t *pasn_info, wl_pasn_session_id_t sid)
{

	if (sid < PASN_SID_INTERNAL_START ||
		sid > PASN_SID_INTERNAL_END) {
		/* sid is not internal allocated. */
		return;
	}

	if (sid != pasn_info->last_sid) {
		return;
	}
	if (pasn_info->last_sid == PASN_SID_INTERNAL_START) {
		pasn_info->last_sid = 0;
	} else {
		pasn_info->last_sid --;
	}
}

/** @brief Start PASN internal timer with given parameters.
 *
 * @param[in] *sn pointer to session
 * @param[in] reason reason to start timer
 * @param[in] periodic timer is periodic or not
 * @return NULL
 */
void
pasn_session_start_timer(pasn_session_info_t *sn,
	pasn_session_timer_reason_code_t reason, uint ms, int periodic)
{
	ASSERT(sn->auth_timer != NULL);

	timer_stop(sn->auth_timer);
	timer_start_ms(sn->auth_timer, ms, periodic);
#ifdef PASN_NOT_YET
	wl_del_timer(sn->cfg->wlc->wl, sn->auth_timer);
	wl_add_timer(sn->cfg->wlc->wl, sn->auth_timer,
		ms, periodic);
#endif /* PASN_NOT_YET */
	sn->auth_timer_rc = reason;
	WL_PASN_INFO(("PASN session %d timer start %d ms reason %d\n",
		sn->sid, ms, reason));
}

/** @brief Stop PASN internal timer.
 *
 * @param[in] *sn pointer to session
 * @return NULL
 */
void
pasn_session_stop_timer(pasn_session_info_t *sn)
{
	ASSERT(sn->auth_timer != NULL);
	WL_PASN_INFO(("PASN session %d timer stop. reason %d\n",
		sn->sid, sn->auth_timer_rc));
	//wl_del_timer(sn->cfg->wlc->wl, sn->auth_timer);
	timer_stop(sn->auth_timer);
	sn->auth_timer_rc = PASN_SN_TIMER_DISABLED;

}

/** @brief PTKSA expiration check.
 *
 * @param[in] *sn pointer to session
 * @return NULL
 */
static void
pasn_session_ptksa_expire(pasn_session_info_t *sn)
{
	WL_PASN_INFO(("PASN session %d: PTKSA count down %d.\n", sn->sid,
		sn->auth_state->key_info->count_down));
	if (sn->auth_state->key_info->count_down == 0) {
		WL_PASN_ERR(("PASN PTKSA expired. Delete session %d.\n", sn->sid));
		pasn_session_stop_timer(sn);
		pasn_session_delete(sn, WL_PASN_E_AUTH_PTKSA_EXPIRED);
	} else {
		sn->auth_state->key_info->count_down --;
	}
}

/** @brief PASN session internal timer callback
 *
 * @param[in] *ctx pointer to session
 * @return NULL
 */
static void
pasn_session_auth_timer(bcm_timer_t *ctx)
{
	//pasn_session_info_t *sn	= (pasn_session_info_t *)ctx;
	pasn_session_info_t *sn = (pasn_session_info_t *)timer_get_context(ctx);
	int err = BCME_OK;

	if (IS_SN_FREE(sn)) {
		return;
	}
	ASSERT(sn->auth_timer_rc != PASN_SN_TIMER_DISABLED);
	WL_PASN_INFO(("pasn_session_auth_timer session %d: reason %d state %d.\n",
		sn->sid, sn->auth_timer_rc, sn->state));
	switch (sn->auth_timer_rc) {
		case PASN_SN_TIMER_SCAN_DONE:
		{
			if (PASN_AP(sn)) {
				ASSERT(0);
				/* Unexpected */
				break;
			}

			if (sn->state != WL_PASN_STATE_INIT) {
				err = WL_PASN_E_INVALID_STATE;
				goto stop_session;
			}

			if ((err = pasn_session_change_state(sn)) != BCME_OK) {
				goto stop_session;
			}
			break;
		}
		case PASN_SN_TIMER_RETRY_LATER:
		{
			ASSERT(PASN_INITIATOR(sn));
			if (sn->state != WL_PASN_STATE_COME_BACK) {
				err = WL_PASN_E_INVALID_STATE;
				goto stop_session;
			}
			if ((err = pasn_start_scan(sn)) != BCME_OK) {
				goto stop_session;
			}
			break;
		}
		case PASN_SN_TIMER_RX_TIMEOUT:
		{
			/* Timeout on waiting for auth frame.
			 * Terminate the PASN auth exchange.
			 */
			if (sn->state != WL_PASN_STATE_WAIT_AUTH_2 &&
				sn->state != WL_PASN_STATE_WAIT_AUTH_3) {
				err = WL_PASN_E_INVALID_STATE;
				goto stop_session;
			}
			err = WL_PASN_E_AUTH_RX_TIMEOUT;
			goto stop_session;
		}
		case PASN_SN_TIMER_KEY_EXPIRATION:
		{
			if (sn->state != WL_PASN_STATE_DONE) {
				err = WL_PASN_E_INVALID_STATE;
				goto stop_session;
			}
			pasn_session_ptksa_expire(sn);
			break;
		}
		case PASN_SN_TIMER_DELETE_SESSION:
		{
			if (sn->state != WL_PASN_STATE_DONE) {
				err = WL_PASN_E_INVALID_STATE;
				goto stop_session;
			}
			pasn_session_delete(sn, sn->status);
			break;
		}
		case PASN_SN_TIMER_EXT_DATA_TIMEOUT:
		{
			/* WL_PASN_STATE_DATA_WAIT_1/2/3 */
			if (sn->state != WL_PASN_STATE_DATA_WAIT_1 &&
				sn->state != WL_PASN_STATE_DATA_WAIT_2 &&
				sn->state != WL_PASN_STATE_DATA_WAIT_3 &&
				sn->state != WL_PASN_STATE_WAIT_KEY_PLUMB) {
				err = WL_PASN_E_INVALID_STATE;
				goto stop_session;
			}
			if (sn->status == BCME_OK) {
				err = WL_PASN_E_AUTH_WRAPPED_DATA_TIMEOUT;
			} else {
				err = sn->status;
			}
			goto stop_session;
		}
		case PASN_SN_TIMER_EXT_DATA_READY:
		case PASN_SN_TIMER_EXT_KEY_READY:
		{
			if (sn->state != WL_PASN_STATE_WAIT_AUTH_3) {
				if ((err = pasn_session_change_state(sn)) != BCME_OK) {
					goto stop_session;
				}
			} else if (sn->state == WL_PASN_STATE_WAIT_AUTH_3) {
				sn->key_plumbed = TRUE;
			}
			break;
		}
		default:
			break;
	}
	return;
stop_session:
	pasn_session_stop(sn, err);
	return;
}

/** @brief initialize session flag
 * responder session will be automatically deleted once done
 * since responder session is automatically created when receiving
 * PASN auth frame.
 *
 * @param[in] *sn pointer to session
 * @return NULL
 */
static void
pasn_session_init_flags(pasn_session_info_t *sn)
{
	sn->flags = 0;

	if (PASN_RESPONDER(sn)) {
#ifdef PASN_NOT_YET
		sn->flags |= WL_PASN_SESSION_FLAG_DELETE_ON_ERR;
#endif /* PASN_NOT_YET */
		sn->flags |= WL_PASN_SESSION_FLAG_DELETE_ON_ERR |
				WL_PASN_SESSION_FLAG_TUNNELED_AKM;
	}
}

/** @brief AP: copy base bsscfg configurations to PASN session configurations
 *
 * @param[in] *sn pointer to session
 * @return BCME_OK or error code
 */
static int
pasn_config_bsscfg_override(pasn_session_info_t *sn)
{
	int err = BCME_OK;
	wlc_keymgmt_wsec_info_t wsec_info;

	/* update security configuration */
	SN_WSEC(sn) = CFG_WSEC(sn->cfg);

	//if (SN_WSEC(sn) != AES_ENABLED)
	if (!(WSEC_AES_ENABLED(SN_WSEC(sn))))
	{
		err = BCME_UNSUPPORTED;
		goto done;
	}
	wlc_keymgmt_get_wsec_info(sn->cfg->wlc->keymgmt, sn->cfg, &wsec_info);
	sn->config->cur_algos = wsec_info.cur_algos;

	/* copy rsnxe cap to session */
	err = memcpy_s((uint8 *)&sn->config->rsnxe_cap, sizeof(sn->config->rsnxe_cap),
		sn->cfg->ext_rsn_cap, sn->cfg->ext_rsn_cap_len);
done:
	return err;
}

/** @brief Session default security settings, not configurable.
 *
 * @param[in] *sn pointer to session
 * @return BCME_OK or error code
 */
static int
pasn_session_init_sec_config(pasn_session_info_t *sn)
{
	uint32	rsnxe_cap = 0;

	/* PASN support AES */
	SN_WSEC(sn) = AES_ENABLED;
	/* default is AES-CCM-128 */
	if (sn->config->cur_algos == 0) {
		sn->config->cur_algos |= KEY_ALGO_MASK(CRYPTO_ALGO_AES_CCM);
	}

	/* RSNXE capabilities */
	if (PASN_STA(sn)) {
		setbit(&rsnxe_cap, DOT11_EXT_RSN_CAP_URNM_MFPR_X20);
	}
	sn->config->rsnxe_cap = rsnxe_cap;

	return BCME_OK;
}

/** @brief Copy global configuration to session.
 *
 * @param[in] *sn pointer to session
 * @return BCME_OK or error code
 */
static int
pasn_session_init_config(pasn_session_info_t *sn)
{
	pasn_cmn_info_t *pasn_info = NULL;
	pasn_session_config_t *sn_config = NULL;
	wlc_info_t *wlc = NULL;
	int err = BCME_OK;

	ASSERT(sn != NULL);
	ASSERT(sn->cfg != NULL);
	ASSERT(sn->cfg->wlc != NULL);
	BCM_REFERENCE(wlc);
	wlc = sn->cfg->wlc;

	pasn_info = sn->pasn_info;
	ASSERT(pasn_info != NULL);

	sn->config = sn_config = (pasn_session_config_t *)MALLOCZ(wlc->osh, sizeof(*sn_config));
	if (sn_config == NULL) {
		err = BCME_NOMEM;
		goto done;
	}
	sn_config->local_addr = sn->cfg->cur_etheraddr;
	/* copy global configuration to session */
	sn_config->key_lifetime_ms = pasn_info->key_lifetime_ms;
	sn_config->policy = pasn_info->policy;
	if ((err = memcpy_s(sn_config->cc_group_list, sizeof(sn_config->cc_group_list),
		pasn_info->cc_group_list, sizeof(pasn_info->cc_group_list))) != BCME_OK) {
		goto done;
	}
	sn_config->num_groups = pasn_info->num_groups;

	if (PASN_AP(sn)) {
		sn->config->chanspec = sn->cfg->wlc->chanspec;
		/* AP: inherit the configurations from base bsscfg */
		err = pasn_config_bsscfg_override(sn);
	} else {
		/* NON-AP: use default PASN attributes */
		err = pasn_session_init_sec_config(sn);
	}

done:
	if (err != BCME_OK) {
		WL_PASN_ERR(("pasn_session_init_config failed with err %d\n", err));
	}
	return err;
}

/** @brief Session auth state info initialization.
 *
 * @param[in] *sn pointer to session
 * @return BCME_OK or error code
 */
static int
pasn_session_init_auth_state(pasn_session_info_t *sn)
{
	pasn_session_state_t *auth_state = sn->auth_state;
	wlc_info_t *wlc = NULL;
	int err = BCME_OK;

	ASSERT(sn);
	ASSERT(sn->cfg);
	ASSERT(sn->cfg->wlc);

	BCM_REFERENCE(wlc);

	wlc = sn->cfg->wlc;
	if (auth_state == NULL) {
		if ((auth_state = sn->auth_state =
			(pasn_session_state_t *)MALLOCZ(wlc->osh, sizeof(*auth_state))) == NULL) {
			WL_PASN_ERR(("pasn_session_init_auth_state malloc failed\n"));
			err = BCME_NOMEM;
			goto done;
		}
	}
	PASN_SN_UPD_AUTH_STS(sn, DOT11_SC_SUCCESS);
	sn->status = BCME_OK;
	auth_state->auth_retries = 0;
	auth_state->key_lifetime_sec =
		PASN_MS_TO_SEC(sn->config->key_lifetime_ms);
	auth_state->amt_idx_sta = AMT_INDEX_INVALID;
	auth_state->amt_idx_ap = AMT_INDEX_INVALID;
	auth_state->ucipher = CRYPTO_ALGO_NONE;
	if (PASN_RESPONDER(sn)) {
		auth_state->comeback_after_ms = PASN_DEFAULT_COMEBACK_MS;
	} else {
		/* STA picks up the first group id in group list. */
#ifdef PASN_NOT_YET
		auth_state->group_id = sn->config->cc_group_list[0];
#endif /* PASN_NOT_YET */
	}

#ifdef PASN_NOT_YET
	if (auth_state->mic_info == NULL) {
		if ((auth_state->mic_info =
			(pasn_session_mic_info_t *)MALLOCZ(wlc->osh,
			sizeof(*auth_state->mic_info))) == NULL) {
			err = BCME_NOMEM;
			goto done;
		}
	}
#endif /* PASN_NOT_YET */

	/* crypto_info and key_info will be allocated during session. */
done:
	if (err != BCME_OK) {
		WL_PASN_ERR(("pasn_session_init_auth_state failed with err %d\n", err));
	}
	return err;
}

/** @brief Lookup scb and allocate scb if scb not exist for key installation
 *
 * @param[in] *sn pointer to session
 * @return scb pointer
 */
static struct scb *
pasn_session_lookup_scb(pasn_session_info_t *sn)
{
	wlc_info_t *wlc = sn->cfg->wlc;
	wlc_bsscfg_t *cfg = sn->cfg;
	struct scb *scb = NULL;
	//uint bandunit = CHSPEC_WLCBANDUNIT(sn->config->chanspec);
	uint bandunit = CHSPEC_BANDUNIT(sn->config->chanspec);

#ifdef PASN_NOT_YET
	if (BSSCFG_NAN(sn->cfg)) {
		if ((scb = wlc_scbfind_dualband(wlc, cfg, &sn->config->peer_addr)) != NULL) {
			pasn_session_slotbss_update_bsscfg(sn);
		} else {
			WL_PASN_ERR(("pasn_session_lookup_scb slotted scb not found %d\n",
				sn->sid));
		}
	} else
#endif /* PASN_NOT_YET */
	{
		if ((scb = wlc_scbfind(wlc, cfg, &sn->config->peer_addr)) != NULL) {
			/* PASN session is not expected if scb is associating */
			if (SCB_DURING_JOIN(scb)) {
				scb = NULL;
			}
		} else {
			scb = wlc_scblookupband(wlc, cfg, &sn->config->peer_addr, bandunit);
		}
	}

	WL_PASN_INFO(("pasn_session_lookup_scb PASN session %d scb %p\n", sn->sid, scb));

	return scb;
}

/** @brief STA/AP: scb will be cleaned up when session is deleted and key will be removed.
 * It is not applicable to NAN. NAN module will manage scb and keys.
 *
 * @param[in] *sn pointer to session
 * @return NULL
 */
static void
pasn_session_free_scb(pasn_session_info_t *sn)
{
	wlc_info_t *wlc = sn->cfg->wlc;
	struct scb *scb;

#ifdef PASN_NOT_YET
	if (BSSCFG_NAN(sn->cfg)) {
		scb = wlc_scbfind_dualband(wlc, sn->cfg, &sn->config->peer_addr);
	} else
#endif /* PASN_NOT_YET */
	{
		scb = wlc_scbfind(wlc, sn->cfg, &sn->config->peer_addr);
	}
	pasn_scb_cleanup(scb);
}

/** @brief Session auth state info deinitialization.
 *
 * @param[in] *sn pointer to session
 * @return NULL
 */
void
pasn_session_free_auth_state(pasn_session_info_t *sn)
{
	wlc_info_t *wlc = NULL;

	ASSERT(sn != NULL);
	ASSERT(sn->cfg != NULL);
	ASSERT(sn->cfg->wlc != NULL);

	wlc = sn->cfg->wlc;
	if (sn->auth_state == NULL) {
		return;
	}
	pasn_auth_state_reset(sn);
	pasn_auth_state_free_key_info(wlc, sn->auth_state);
#ifdef PASN_NOT_YET
	if (!PASN_NAN(sn))
#endif /* PASN_NOT_YET */
	{
		pasn_session_free_scb(sn);
	}
	if (sn->auth_state->cookie_len > 0) {
		MFREE(wlc->osh, sn->auth_state->cookie, sn->auth_state->cookie_len);
	}
	MFREE(wlc->osh, sn->auth_state, sizeof(*sn->auth_state));
	sn->auth_state = NULL;
}

/** @brief Processing derived keys.
 *
 * @param[in] *sn pointer to session
 * @return BCME_OK or error code
 */
static int
pasn_session_install_key(pasn_session_info_t *sn)
{
	wlc_info_t *wlc;
	pasn_session_key_info_t	*key_info = sn->auth_state->key_info;
	struct scb *scb;
	sha2_hash_type_t hash_type;
	int err = BCME_OK;

	ASSERT(key_info->tk);
	ASSERT(key_info->tk_len);
	if ((scb = pasn_session_lookup_scb(sn)) == NULL) {
		err = WL_PASN_E_NO_SCB;
		goto done;
	}
	SCB_SET_PASN_AUTHENTICATED(scb);
	SCB_MFP_ENABLE(scb);
	wlc = sn->cfg->wlc;

	if (sn->auth_state->ucipher == CRYPTO_ALGO_AES_GCM256 ||
		sn->auth_state->ucipher == CRYPTO_ALGO_AES_CCM256) {
		hash_type = HASH_SHA384;
	} else {
		hash_type = HASH_SHA256;
	}

	err = pasn_plumb_key(wlc, scb, key_info->tk, key_info->tk_len, sn->auth_state->ucipher,
		key_info->kdk, key_info->kdk_len, hash_type);
	if (err != BCME_OK) {
		WL_PASN_ERR(("pasn_plumb_key failed err %d\n", err));
		goto done;
	}

	/* Delete the local copy since keys are installed successfully.
	 * key_info will be freed on session deletion.
	 */
#if !defined(WL_UNITTEST) && !defined(PASN_WFA_CTT)
#ifdef PASN_NOT_YET
	if (key_info->kck != NULL) {
		MFREE(wlc->osh, key_info->kck, key_info->kck_len);
		key_info->kck_len = 0;
		key_info->kck = NULL;
	}
#endif /* PASN_NOT_YET */
	/* tk is asserted non-NULL above; free unconditionally. */
	MFREE(wlc->osh, key_info->tk, key_info->tk_len);
	key_info->tk_len = 0;
	key_info->tk = NULL;
	if (key_info->ltf_keyseed != NULL) {
		MFREE(wlc->osh, key_info->ltf_keyseed, key_info->ltf_keyseed_len);
		key_info->ltf_keyseed_len = 0;
		key_info->ltf_keyseed = NULL;
	}
	if (key_info->kdk != NULL) {
		MFREE(wlc->osh, key_info->kdk, key_info->kdk_len);
		key_info->kdk_len = 0;
		key_info->kdk = NULL;
	}
#endif /* WL_UNITTEST && PASN_WFA_CTT */

#ifdef PASN_NOT_YET
	if (PASN_NAN(sn)) {
		/* Key lifetime is not applicable to NAN */
		goto done;
	}
#endif /* PASN_NOT_YET */
	/* start PTKSA lifetime timer meanwhile key idle check might be on */
	key_info->count_down =
		sn->auth_state->key_lifetime_sec / PASN_CHECK_EXPIRATION_SEC;
	WL_PASN_ERR(("PASN session %d: PTKSA will expire after %d ms."
		" Session will be deleted in the meantime.\n", sn->sid,
		PASN_SEC_TO_MS(sn->auth_state->key_lifetime_sec)));
	pasn_session_start_timer(sn, PASN_SN_TIMER_KEY_EXPIRATION,
		PASN_SEC_TO_MS(PASN_CHECK_EXPIRATION_SEC), TRUE);
done:
	if (err != BCME_OK) {
		WL_PASN_ERR(("pasn_session_install_key failed err %d\n", err));
	}
	return err;
}

/** @brief Allocate a new session and load default configuration. Return session id to caller.
 * session_alloc can be called by iovar, or by PASN upon kdk query.
 *
 * @param[in] *pasn_info pointer to pasn common info
 * @param[in] *cfg pointer to bsscfg
 * @param[in] sid session id
 * @param[in] role session role
 * @param[out] **psn pointer to pointer of allocated session
 * @return BCME_OK or error code
 */
int
pasn_session_alloc(pasn_cmn_info_t *pasn_info, wlc_bsscfg_t *cfg,
	wl_pasn_session_id_t sid, pasn_role_t role, pasn_session_info_t **psn)
{
	pasn_session_info_t *sn = NULL;
	wlc_info_t *wlc = NULL;
	int i = 0;
	int8 idx = PASN_INVALID_SESSION_INDEX;
	int err = BCME_OK;
	ASSERT(pasn_info != NULL);
	ASSERT(cfg != NULL);
	if (!pasn_info || !cfg) {
		err = BCME_BADARG;
		goto done;
	}

	if (!BSSCFG_IS_PASN(cfg)) {
		err = BCME_DISABLED;
		goto done;
	}

	if ((role == PASN_ROLE_NONE) || (role > PASN_ROLE_MAX)) {
		err = BCME_UNSUPPORTED;
		goto done;
	}

	wlc = cfg->wlc;

	/* Alloc session id if it is not available. */
	if (sid == 0) {
		err = pasn_alloc_session_id(pasn_info, &sid);
		if (err != BCME_OK) {
			err = BCME_NORESOURCE;
			goto done;
		}
	}

	/* TODO: Is session id always validated to be
	 * a free session id before invoking alloc?
	 */
	/* pick up a null or free session. */
	for (i = 0; i < pasn_info->max_num_sessions; i++)
	{
		sn = pasn_info->session_info[i];
		if (sn == NULL || IS_SN_FREE(sn)) {
			idx = i;
			WL_PASN_INFO(("pasn_session_alloc free slot idx %d\n", idx));
			break;
		}
	}
	if (idx == PASN_INVALID_SESSION_INDEX) {
		sn = NULL;
		err = BCME_NORESOURCE;
		goto done;
	}
	if (!sn) {
		sn = pasn_info->session_info[idx] =
			(pasn_session_info_t *)MALLOCZ(cfg->wlc->osh, sizeof(*sn));
		if (sn == NULL) {
			err = BCME_NOMEM;
			goto done;
		}
	}
	sn->cfg = cfg;
	sn->sid = sid;
	sn->idx = idx;
	sn->role = role;
	sn->pasn_info = pasn_info;

	if ((err = pasn_session_init_config(sn)) != BCME_OK) {
		goto done;
	}
#ifdef PASN_WFA_CTT
	sn->test_id = pasn_info->test_id;
#endif /* PASN_WFA_CTT */

	pasn_session_init_flags(sn);
//	sn->auth_timer = wl_init_timer(wlc->wl,
//		pasn_session_auth_timer, sn, "pasn_timer");
		//BCM_FUNC_PTR(pasn_session_auth_timer), sn, "pasn_timer");
	sn->auth_timer = timer_create(wlc->osh, pasn_session_auth_timer, sn);
	if (sn->auth_timer == NULL) {
		err = BCME_NOMEM;
		goto done;
	}
	sn->auth_timer_rc = PASN_SN_TIMER_DISABLED;
	sn->event_mask = pasn_info->event_mask;
	*psn = sn;
	pasn_info->num_sessions++;

done:
	if (err != BCME_OK) {
		if (sn) {
			pasn_session_delete(sn, err);
		}
		WL_PASN_ERR(("pasn_session_alloc failed to alloc session err %d\n", err));
	}
	return err;
}

/** @brief Search for a session with given session id.
 *
 * @param[in] *pasn_info pointer to pasn common info
 * @param[in] sid session id
 * @return pointer to session.
 */
pasn_session_info_t *
pasn_session_find(pasn_cmn_info_t *pasn_info, wl_pasn_session_id_t sid)
{
	pasn_session_info_t *sn = NULL;
	int8 idx = PASN_INVALID_SESSION_INDEX;
	int i = 0;

	if (pasn_info == NULL) {
		return NULL;
	}
	/* search for the session. */
	for (i = 0; i < pasn_info->max_num_sessions; i++)
	{
		sn = pasn_info->session_info[i];
		if (sn != NULL && sn->sid == sid) {
			idx = i;
			break;
		}
	}
	if (idx == PASN_INVALID_SESSION_INDEX) {
		return NULL;
	}
	return sn;
}

/** @brief Search for a sessionID with given local and peer address.
 *
 * @param[in] *pasn_info pointer to pasn common info
 * @param[in] *local_addr pointer to local mac address variable
 * @param[in] *peer_addr pointer to peer mac address variable
 * @return pointer to session.
 */
int16
pasn_sessionid_find_by_addr(pasn_cmn_info_t *pasn_info, const struct ether_addr *local_addr,
	const struct ether_addr *peer_addr)
{
	pasn_session_info_t *sn = NULL;
	int16 idx = PASN_INVALID_SESSION_INDEX;
	int i = 0;

	ASSERT(pasn_info != NULL);

	/* search for the session. */
	for (i = 0; i < pasn_info->max_num_sessions; i++)
	{
		sn = pasn_info->session_info[i];
		if (sn != NULL && sn->config &&
			!eacmp(&sn->config->peer_addr, peer_addr) &&
			!eacmp(&sn->config->local_addr, local_addr)) {
			idx = sn->sid;
			WL_PASN_INFO(("pasn_sessionid_find_by_addr local "MACF" "
					"peer "MACF" idx %d\n", CONST_ETHERP_TO_MACF(local_addr),
					CONST_ETHERP_TO_MACF(peer_addr), idx));
			break;
		}
	}

	return idx;
#ifdef PASN_NOT_YET
	if (idx == PASN_INVALID_SESSION_INDEX) {
		return NULL;
	}
	return sn;
#endif /* PASN_NOT_YET */
}

/** @brief Search for a session with given local and peer address.
 *
 * @param[in] *pasn_info pointer to pasn common info
 * @param[in] *local_addr pointer to local mac address variable
 * @param[in] *peer_addr pointer to peer mac address variable
 * @return pointer to session.
 */
pasn_session_info_t *
pasn_session_find_by_addr(pasn_cmn_info_t *pasn_info, const struct ether_addr *local_addr,
	const struct ether_addr *peer_addr)
{
	pasn_session_info_t *sn = NULL;
	int8 idx = PASN_INVALID_SESSION_INDEX;
	int i = 0;

	ASSERT(pasn_info != NULL);

	/* search for the session. */
	for (i = 0; i < pasn_info->max_num_sessions; i++)
	{
		sn = pasn_info->session_info[i];
		if (sn != NULL && sn->config &&
			!eacmp(&sn->config->peer_addr, peer_addr) &&
			!eacmp(&sn->config->local_addr, local_addr)) {
			idx = i;
			WL_PASN_INFO(("pasn_session_find_by_addr local "MACF" peer "MACF" idx %d\n",
				CONST_ETHERP_TO_MACF(local_addr),
				CONST_ETHERP_TO_MACF(peer_addr), idx));
			break;
		}
	}
	if (idx == PASN_INVALID_SESSION_INDEX) {
		return NULL;
	}
	return sn;
}

/* compatibility */
#ifdef WLC_CFG_IN_AS_PROG
#define PASN_CFG_IN_AS_PROG(wlc, cfg) WLC_CFG_IN_AS_PROG(cfg)
#else
#define PASN_CFG_IN_AS_PROG(wlc, cfg) (AS_IN_PROGRESS_CFG(wlc) == cfg)
#endif

/** @brief Start PASN session with given session id.
 * session_start can be called by iovar, or by PASN internal.
 *
 * @param[in] *sn pointer to session
 * @return BCME_OK or error code.
 */
int
pasn_session_start(pasn_session_info_t *sn)
{
	wlc_info_t *wlc = NULL;
	wlc_bss_info_t *peer_bi = NULL;
	int err = BCME_OK;
	int i = 0;

	BCM_REFERENCE(peer_bi);
	BCM_REFERENCE(i);
	BCM_REFERENCE(wlc);
	ASSERT(sn != NULL);
	if (sn == NULL || !sn->config || !sn->cfg) {
		ASSERT(0);
		err = BCME_NOTFOUND;
		goto done;
	}

	wlc = sn->cfg->wlc;

	/* AP will request check when parsing the first PASN auth frame */
	if (PASN_INITIATOR(sn) && !pasn_allow_new_sessions(sn->pasn_info)) {
		err = BCME_BUSY;
		goto done;
	}

	/* Check if session is configured. */
	if (ETHER_ISNULLADDR(&sn->config->local_addr) || ETHER_ISNULLADDR(&sn->config->peer_addr) ||
		(eacmp(sn->config->local_addr.octet, sn->config->peer_addr.octet) == 0)) {
		err = BCME_BADADDR;
		goto done;
	}

	/* Reject if local and peer are associating or associated */
	if (PASN_STA(sn)) {
		if (wlc_bsscfg_is_associated(sn->cfg) &&
			!eacmp(&sn->config->peer_addr, &sn->cfg->current_bss->BSSID)) {
			err = BCME_ASSOCIATED;
			goto done;
		}
		if (PASN_CFG_IN_AS_PROG(wlc, sn->cfg) &&
			!eacmp(&sn->config->peer_addr, &sn->cfg->target_bss->BSSID)) {
			err = BCME_BUSY;
			goto done;
		}
	}

	if (PASN_AP(sn)) {
		struct scb *scb = NULL;
		if (((scb = wlc_scbfind(wlc, sn->cfg, &sn->config->peer_addr)) != NULL) &&
			SCB_DURING_JOIN(scb)) {
			err = BCME_ASSOCIATED;
			goto done;
		}
	}

	if (PASN_STA(sn)) {
		if ((err = pasn_start_scan(sn)) != BCME_OK) {
			goto done;
		}
	} else {
		if ((err = pasn_session_change_state(sn)) != BCME_OK) {
			goto done;
		}
	}

	WL_PASN_INFO(("pasn_session_start session(%d) started\n", sn->sid));
done:
	if (err != BCME_OK) {
		WL_PASN_ERR(("pasn_session_start failed with err %d\n", err));
	}
	return err;
}

/** @brief Stop PASN session with given session id.
 * Function can be called by iovar, or by PASN cleanup routine on error handling.
 *
 * @param[in] *sn pointer to session
 * @param[in] status status code to stop session
 * @return NULL
 */
void
pasn_session_stop(pasn_session_info_t *sn, wl_pasn_status_t status)
{
	wl_pasn_session_state_t oldstate;
	ASSERT(sn && !IS_SN_FREE(sn));
	/* save the err code */
	sn->status = status;
	oldstate = sn->state;
	pasn_session_done(sn);
	pasn_session_notify(sn, oldstate, WL_PASN_STATE_DONE, WL_PASN_EVENT_DONE);
	WL_PASN_ERR(("pasn_session_stop session(%d) stopped status %d\n",
		sn->sid, status));
}

/** @brief Notify peer that SA is deleted by sending deauth frame.
 *
 * @param[in] *sn pointer to session
 * @return BCME_OK or error code.
 */
int
pasn_session_send_deauth(pasn_session_info_t *sn)
{
	int err = BCME_OK;
	switch (sn->status)
	{
		/* PTKSA exists, deauth frame will be protected */
		case WL_PASN_E_AUTH_PMKSA_EXPIRED:
		case WL_PASN_E_AUTH_PTKSA_EXPIRED:
		case WL_PASN_E_AUTH_PTKSA_DELETED:
		case WL_PASN_E_DEAUTH_PEER:
		{
			struct scb *scb =
				wlc_scbfind(sn->cfg->wlc, sn->cfg, &sn->config->peer_addr);
			if (scb) {
				err = pasn_senddeauth(sn->cfg->wlc, sn->cfg, scb,
					&sn->config->peer_addr,
					(PASN_STA(sn) ? &sn->config->peer_addr :
					&sn->config->local_addr),
					&sn->config->local_addr, DOT11_RC_INACTIVITY);
			}
			break;
		}
		default:
			break;
	}

	return err;
}

/** @brief Delete PASN session.
 * Function can be called by iovar, or by PASN cleanup routine.
 * Session memory will be reset instead of being freed.
 *
 * @param[in] *sn pointer to session
 * @param[in] status status code to delete session
 * @return NULL
 */
void
pasn_session_delete(pasn_session_info_t *sn, wl_pasn_status_t status)
{
	wlc_info_t *wlc = NULL;
	wl_pasn_session_state_t oldstate;
	bool key_installed = FALSE;
	pasn_cmn_info_t *pasn_info;
	wlc_bsscfg_t *cfg;
	struct scb *scb = NULL;

	if (sn == NULL || IS_SN_FREE(sn)) {
		/* Nothing to do. */
		return;
	}
	oldstate = sn->state;
	cfg = sn->cfg;
	pasn_info = sn->pasn_info;
	wlc = cfg->wlc;
	sn->status = status;

	WL_PASN_INFO(("pasn_session_delete sid %d idx %d deleted status %d "
		"state %d caller %p\n", sn->sid, sn->idx, status, sn->state, CALL_SITE));
	if (sn->state == WL_PASN_STATE_IDLE ||
		sn->state == WL_PASN_STATE_DONE) {
		goto free_session;
	}
	pasn_session_stop(sn, status);
free_session:
	if (IS_SN_DONE_WITH_KEY_INSTALLED(sn)) {
		key_installed = TRUE;
		pasn_info->num_authed_sessions --;
#ifdef PASN_NOT_YET
		if (!PASN_NAN(sn)) {
#endif /* PASN_NOT_YET */
			/* if PASN AUTH frame is corrupted eg incorrect MIC
			 * silently drop the frame
			 */
			if (status != WL_PASN_E_AUTH_FRAME_CORRUPTED) {
				pasn_session_send_deauth(sn);
			}
#ifdef PASN_NOT_YET
		}
#endif /* PASN_NOT_YET */
		if (((scb = wlc_scbfind(wlc, cfg, &sn->config->peer_addr)) != NULL) &&
			((status == WL_PASN_E_STOP_ON_REQUEST) ||
			(status == WL_PASN_E_AUTH_NON_PASN_RCVD) ||
			(status == WL_PASN_E_AUTH_FRAME_CORRUPTED))) {
			/* defer free until after notify so subscribers drain sn->scb */
		} else {
			scb = NULL;
 		}
	}
	pasn_session_notify(sn, oldstate, sn->state, WL_PASN_EVENT_DESTROYED);
	if (scb != NULL) {
		wlc_scbfree(wlc, scb);
	}
	pasn_session_free_auth_state(sn);
#ifdef PASN_NOT_YET
	wl_del_timer(wlc->wl, sn->auth_timer);
	wl_free_timer(wlc->wl, sn->auth_timer);
#endif /* PASN_NOT_YET */
	timer_stop(sn->auth_timer);
	timer_destroy(sn->auth_timer);
	MFREE(wlc->osh, sn->config, sizeof(*sn->config));
	pasn_info->num_sessions--;
	pasn_free_session_id(pasn_info, sn->sid);
	bzero(sn, sizeof(*sn));
	if (key_installed && !pasn_info->num_authed_sessions) {
		pasn_keymgmt_register(pasn_info, wlc, FALSE);
	}
}

/** @brief Delete all the existing PASN sessions on given bsscfg.
 *
 * @param[in] *wlc pointer to wlc
 * @param[in] *pasn_info pointer to pasn common info
 * @param[in] *cfg pointer to bsscfg
 * @param[in] status status code to delete session
 * @return NULL
 */
void
pasn_session_delete_all(wlc_info_t *wlc, pasn_cmn_info_t *pasn_info, wlc_bsscfg_t *cfg,
	wl_pasn_status_t status)
{
	if (pasn_info && pasn_info->session_info) {
		pasn_session_info_t *sn = NULL;
		int i = 0;
		for (i = 0; i < pasn_info->max_num_sessions; i++)
		{
			sn = pasn_info->session_info[i];
			if (sn == NULL || IS_SN_FREE(sn)) {
				/* Nothing to do for this slot; check the rest. */
				continue;
			}
			if (cfg == NULL || cfg == sn->cfg) {
				pasn_session_delete(sn, status);
				if (sn != NULL) {
					MFREE(wlc->osh, sn, sizeof(pasn_session_info_t));
					pasn_info->session_info[i] = NULL;
				}
			}
		}
	}
}

/** @brief Abandon the PASN session.
 * If session has been done with key installed, delete the session.
 * If session is in progress, stop the session.
 *
 * @param[in] *sn pointer to session
 * @param[in] status status code to delete session
 * @return NULL
 */
void
pasn_session_cancel(pasn_session_info_t *sn, wl_pasn_status_t status)
{
	if (!IS_SN_DONE(sn)) {
		WL_PASN_ERR(("PASN session(%d) is stopped for reason %d.\n",
			sn->sid, status));
		pasn_session_stop(sn, status);
	} else if (IS_SN_DONE_WITH_KEY_INSTALLED(sn)) {
		WL_PASN_ERR(("PASN session(%d) PTKSA is deleted for reason %d.\n",
			sn->sid, status));
		pasn_session_delete(sn, status);
	}
}
