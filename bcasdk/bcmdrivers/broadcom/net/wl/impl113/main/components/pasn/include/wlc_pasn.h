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
 * $Id: wlc_pasn.h 867833 2026-02-14 02:54:46Z $
 */
#ifndef _WLC_PASN_H
#define _WLC_PASN_H

#include <d11.h>
#include <wlc_ie_mgmt.h>

/* WL PASN IOV API version */
#define WL_PASN_VERSION WL_PASN_VERSION_1

/* The PASN Authentication Transaction Sequence Number. */
enum {
	PASN_AUTH_NONE	= 0,
	PASN_AUTH_1	= 1, /* Constructed by non-AP STA */
	PASN_AUTH_2	= 2, /* Constructed by AP */
	PASN_AUTH_3	= 3 /* Constructed by non-AP STA */
};

/* The status and constructed wrapped data from external security module.
 * It will be passed to PASN module by callback function.
 */
typedef struct  wlc_pasn_ext_data_rsp_info {
	int	status; /* The status of processing wrapped data. */
	uint8*	data;	/* Constructed wrapped data if any. */
	uint8*	pmk;	/* pmk info if derived. used to compute MIC. */
	uint16	data_len;
	uint16	pmk_len;
	uint8*	pmkid;
	uint16	pmkid_len;
	uint8	pad[2];
} wlc_pasn_ext_data_rsp_info_t;

typedef void (*pasn_cb_fn_t)(wlc_pasn_info_t *pasn, wl_pasn_session_id_t sid,
	wlc_pasn_ext_data_rsp_info_t* rsp_info);

/* The information required by the external security module for processing the wrapped data. */
typedef struct  wlc_pasn_ext_data_req_info {
	wlc_bsscfg_t		*cfg;
	wl_pasn_session_id_t	sid;
	uint8			auth_seq; /* Sequence of PASN
					* authentication frame to be processed.
					*/
	uint8			SSID_len;
	struct ether_addr	local_addr; /* local mac address to do PASN exchange. */
	struct ether_addr	peer_addr; /* peer mac address to do PASN exchange. */
	uint8			*SSID;
	pasn_cb_fn_t		cb;	/* Callback function provided
					* to external security module.
					*/
	uint8			*data;	/* Wrapped data to be processed if any. */
	uint16			data_len;
	uint16			group_id; /* FCC Group id to be used */
	chanspec_t		chanspec; /* chanspec of PASN session */
	uint16			send_timeout_ms; /* timeout to be configured to external
						 * security module.
						 */
	wlc_bss_info_t		*target_bss; /* target AP info */
	uint8			responder; /* PASN role type */
	uint8			pad[3];
} wlc_pasn_ext_data_req_info_t;

/* Function registered by external security module to be called
 * to process the wrapped data for establishing PMKSA.
 */
typedef int (*wlc_pasn_ext_data_request_cb_t)(void *cb_ctx,
	const wlc_pasn_ext_data_req_info_t *req_info);

typedef struct wlc_pasn_kdk_info {
	wl_pasn_session_id_t sid;
	uint16	kdk_len;
	uint8*	kdk;
} wlc_pasn_kdk_info_t;

/* The information used to search for kdk. */
typedef struct wlc_pasn_search_info {
	struct ether_addr local_addr;
	struct ether_addr peer_addr;
} wlc_pasn_search_info_t;

#define PASN_IN_PROGRESS(_wlc) (PASN_ENAB(_wlc->pub) && wlc_is_pasn_active(_wlc))

wlc_pasn_info_t *BCMATTACHFN(wlc_pasn_attach)(wlc_info_t *wlc);
void BCMATTACHFN(wlc_pasn_detach)(wlc_pasn_info_t *pasn);

/* External security module registers ext_data_handler with akm_mask to PASN module. */
int wlc_pasn_ext_data_handler_register(wlc_pasn_info_t *pasn, uint8 akm, void *cb_ctx,
	wlc_pasn_ext_data_request_cb_t cb);

/* External security module un-registers ext_data_handler with akm_mask to PASN module. */
void wlc_pasn_ext_data_handler_unregister(wlc_pasn_info_t *pasn, uint8 akm);

/* Look up kdk with provided searching information.
 * This functio is for debug puropse.
 * KDK will be installed to keymgmt and external module should query keymgmt for kdk info.
 */
int wlc_pasn_get_kdk(wlc_pasn_info_t *pasn,  wlc_pasn_search_info_t *search_info,
	wlc_pasn_kdk_info_t *kdk_info);

/* Look up bsscfg that active PASN session is on */
wlc_bsscfg_t *
wlc_pasn_bsscfg_find(wlc_pasn_info_t *pasn, const struct ether_addr *local_addr,
	const struct ether_addr *peer_addr);

/* notifier */
typedef struct {
	wl_pasn_event_t		event;
	struct ether_addr	local_addr;
	struct ether_addr	peer_addr;
	chanspec_t		chanspec;
	uint8			pad[2];
	int			status;
} pasn_notif_data_t;

typedef struct wlc_pasn_nan_data {
	wl_pasn_session_id_t sid;
	wlc_pasn_info_t *pasn;
} wlc_pasn_nan_data_t;

typedef void (*pasn_notif_fn_t)(void *arg, pasn_notif_data_t *notif_data);
/*
* This function registers a callback that will be invoked when subscribed
* PASN event occurs.
* type: The framework may be extended to provide per-event notification.
* fn: callback function.
* args: Caller data that will provided as parameter to the callback.
*/
int wlc_pasn_notif_register(wlc_pasn_info_t *pasn, wl_pasn_event_type_t type,
	pasn_notif_fn_t fn, void *arg);
/*
* This function unregisters a callback that will be invoked when subscribed
* PASN event occurs.
* fn: callback function.
* args: Caller data that will provided as parameter to the callback.
*/
int wlc_pasn_notif_unregister(wlc_pasn_info_t *pasn, pasn_notif_fn_t fn, void *arg);

/* Return TRUE if PASN is enabled */
bool wlc_pasn_enabled(wlc_pasn_info_t *pasn);
/* Function to parse received PASN authentication frame. */
int wlc_pasn_recv(wlc_pasn_info_t *pasn, wlc_bsscfg_t *cfg,
	struct dot11_management_header *hdr, uint8 *body, uint body_len);
bool wlc_is_pasn_active(wlc_info_t *wlc);
/* Abandon the PASN session in progress if received non PASN auth frame from peer. */
void wlc_pasn_check_non_pasn_auth_frame(wlc_pasn_info_t *pasn,
	wlc_bsscfg_t *cfg, struct dot11_management_header *hdr);
/* Deauthentication results in deletion of PASN session
 * Return BCME_OK if the deauth is processed by PASN.
 */
int wlc_pasn_process_deauth(wlc_pasn_info_t *pasn, struct dot11_management_header *hdr,
	uint8 *body, uint body_len, const d11rxhdr_t *rxh);
#ifdef PASN_NOT_YET
#ifdef WL_OCV
/* Check if OCVC is supported both by local and peer */
bool wlc_pasn_session_ocv_capable(wlc_pasn_info_t *pasn, const struct ether_addr *local_addr,
	const struct ether_addr *peer_addr);
#endif /* WL_OCV */
#endif /* PASN_NOT_YET */
/* return the chanspec of PASN session */
chanspec_t wlc_pasn_session_get_chanspec(wlc_pasn_info_t *pasn, const struct ether_addr *local_addr,
	const struct ether_addr *peer_addr);

enum {
	WLC_PASN_PARAM_FLAG_NONE			= 0x0000u,
	WLC_PASN_PARAM_FLAG_DEFAULT_PMKSA_POLICY	= 0x0001u,
	WLC_PASN_PARAM_FLAG_URNM_MFPR_X20		= 0x0002u, /* RNM-MFP except BW20 */
	WLC_PASN_PARAM_FLAG_RNM_MFPR			= WLC_PASN_PARAM_FLAG_URNM_MFPR_X20,
	WLC_PASN_PARAM_FLAG_SECURE_LTF_SUPPORTED	= 0x0004u,
	WLC_PASN_PARAM_FLAG_SPARE1			= 0x0008u,
	/* Callers to specify algorithm */
	WLC_PASN_PARAM_FLAG_CONFIG_ALGO			= 0x0010u,
	/* Callers to specify event mask */
	WLC_PASN_PARAM_FLAG_EVENT_MASK			= 0x0020u,
	WLC_PASN_PARAM_FLAG_SET_SSID			= 0x0040u,
	WLC_PASN_PARAM_FLAG_URNM_MFPR			= 0x0080u, /* RNM-MFP (11az/D4.1+) */
};
typedef uint16 wlc_pasn_param_flags_t;

/* PASN role */
enum  {
	PASN_ROLE_NONE		= 0, /* Not used */
	PASN_ROLE_STA		= 1,
	PASN_ROLE_AP		= 2,
	PASN_ROLE_NAN_INITIATOR	= 3, /* Initiator stats the PASN */
	PASN_ROLE_NAN_RESPONDER	= 4, /* Responder stats the PASN */
	/* Add new roles above and update ROLE_MAX */
	PASN_ROLE_MAX		= 4
};
typedef uint8 pasn_role_t;

/* Information to start a pasn session. All the members must be assigned
 * a valid value except fn and arg.
 */
typedef struct wlc_pasn_session_params {
	wl_pasn_session_id_t	sid; /* External module is expected to manage the session id,
					* and provides the session id in defined range.
					*/
	chanspec_t		chanspec; /* Channel of AP */
	wlc_bsscfg_t		*cfg; /* the bsscfg to start PASN authentication */
	struct ether_addr	local_addr;
	struct ether_addr	peer_addr;
	uint32			key_lifetime_ms; /* PTKSA timeout interval configured. */
	wl_pasn_policy_t	policy; /* caller specifies policy supported by the session. */
	uint8			pad[1];
	wlc_pasn_param_flags_t	flags;	/* parameter options */
	wlc_key_algo_mask_t	algos;
	uint32			event_mask; /* event types called interested */
	wlc_ssid_t		ssid; /* Used by NAN */
	pasn_role_t		role; /* External module(NAN) to specify the role */
} wlc_pasn_session_params_t;

int wlc_pasn_auth_start(wlc_pasn_info_t *pasn, const wlc_pasn_session_params_t *params);
int wlc_pasn_auth_stop(wlc_pasn_info_t *pasn, struct ether_addr *local_addr,
	struct ether_addr *peer_addr);
int wlc_pasn_auth_delete_session(wlc_pasn_info_t *pasn, wl_pasn_session_id_t sid);
int wlc_pasn_session_lookup(wlc_pasn_info_t *pasn, const struct ether_addr *local_addr,
	const struct ether_addr *peer_addr);
int16
wlc_pasn_sessionid_lookup(wlc_pasn_info_t *pasn, const struct ether_addr *local_addr,
	const struct ether_addr *peer_addr);
#ifdef PASN_NOT_YET
int wlc_pasn_get_sae_config(wlc_pasn_info_t *pasn, wlc_bsscfg_t *cfg,
	wlc_sae_config_info_t *sae_config);
#endif /* PASN_NOT_YET */
/* Function to deauthenticate existing PASN session */
int wlc_pasn_deauth_peer(wlc_pasn_info_t *pasn, const struct ether_addr *local_addr,
	const struct ether_addr *peer_addr, uint16 status_code);
int wlc_pasn_add_build_fn(wlc_pasn_info_t *pasn, wlc_iem_tag_t tag,
	wlc_iem_calc_fn_t calc_fn, wlc_iem_build_fn_t build_fn, void *ctx);
int wlc_pasn_add_parse_fn(wlc_pasn_info_t *pasn, wlc_iem_tag_t tag,
	wlc_iem_parse_fn_t parse_fn, void *ctx);
int
wlc_pasn_ext_data_handler(void *cb_ctx,
		const wlc_pasn_ext_data_req_info_t *req_info);
void
wlc_pasn_process_ext_data_rsp(wlc_pasn_info_t *pasn, wl_pasn_session_id_t sid,
	wlc_pasn_ext_data_rsp_info_t* rsp_info);
void pasn_free_mem(void *ctx, void *ptr, size_t len_bytes);
#endif /* _WLC_PASN_H */
