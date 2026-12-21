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
 * $Id: pasn_auth.h 846954 2024-10-25 19:41:27Z $
 */

/*
 * The internal header file defines macro, data structure and function
 * related to PASN authentication protocol.
 */

#ifndef _PASN_AUTH_H_
#define _PASN_AUTH_H_

#include <wlc.h>
#include <wlc_bsscfg.h>
#include <wlc_assoc.h>
#include <wlc_ap.h>
#include <wlc_sup.h>
#ifdef DONGLEBUILD
#include <bcm_timers.h>
#endif
#include <bcmiov.h>
#include <wl_export.h>
#include <wlc_pcb.h>
#include <wlc_sta.h>
#include <wlc_key.h>
#include <wlc_keymgmt.h>
#include <wlc_msch.h>
#include <wlc_ie_mgmt.h>
#include <wlc_ie_mgmt_ft.h>
#include <wlc_ie_mgmt_vs.h>
#include <wlc_ie_helper.h>
#include <wlc_ie_reg.h>
#include "bcm_ec.h"
#include <bcm_ecdh.h>
#include "sha2.h"
#include <wlc_scan_utils.h>
#include <fils.h>
#include <wlc_akm_ie.h>
#ifdef PASN_NOT_YET
#include <wlc_amt_mgmt.h>
#endif /* PASN_NOT_YET */
#include <wlc_addrmatch.h>
#include <wlc_event_utils.h>
#include <bcmstdlib_s.h>
#include <pasn_ioctl.h>
#include <wlc_pasn.h>
#include <wlc_scb.h>

#ifdef BCMDBG_ERR
#if defined(EVENT_LOG_COMPILE) && defined(ERR_USE_EVENT_LOG)
#include <event_log.h>
#ifdef USE_EVENT_LOG_RA
#define WL_PASN_ERR(args)	EVENT_LOG_RA(EVENT_LOG_TAG_PASN_ERROR, args)
#define WL_PASN_INFO(args)	EVENT_LOG_RA(EVENT_LOG_TAG_PASN_INFO, args)
#else
#define WL_PASN_ERR(args)	EVENT_LOG_COMPACT_CAST_PAREN_ARGS(EVENT_LOG_TAG_PASN_ERROR, args)
#define WL_PASN_INFO(args)	EVENT_LOG_COMPACT_CAST_PAREN_ARGS(EVENT_LOG_TAG_PASN_INFO, args)
#endif /* USE_EVENT_LOG_RA */
#else
#include <wl_dbg.h>
#define WL_PASN_ERR(args)	WL_ERROR(args)
#define WL_PASN_INFO(args)	WL_APSTA(args)
#endif /* EVENT_LOG_COMPILE && ERR_USE_EVENT_LOG */
#else
#ifdef PASN_DEBUG
#define WL_PASN_ERR(args) WL_ERROR(args)
#define WL_PASN_INFO(args) WL_APSTA(args)
#else
#define WL_PASN_ERR(args) WL_ERROR(args)
#define WL_PASN_INFO(args) WL_APSTA(args)
#endif
#endif /* BCMDBG_ERR */

#ifndef MALLOCED
#define MALLOCED(osh)	0
#endif

#define PASN_IE_CB_MAX 10u

#define PASN_SEC_IN_MIN	60u
#define PASN_MS_IN_SEC		1000u
#define PASN_MIN_TO_MS(t) ((t) * PASN_MS_IN_SEC * PASN_SEC_IN_MIN)
#define PASN_MS_TO_MIN(t) (((t) / PASN_SEC_IN_MIN) / PASN_MS_IN_SEC)
#define PASN_MS_TO_SEC(t) ((t) / PASN_MS_IN_SEC)
#define PASN_SEC_TO_MS(t) ((t) * PASN_MS_IN_SEC)
#define PASN_TU_TO_MS(x) (((x) << 10u) / 1000u)
#define PASN_MS_TO_TU(x) (((x) * 1000u) >> 10u)
#define	PASN_US_TO_MS(t)	((t) / 1000u)

#define PASN_KCK_LEN	32u /* bytes */
#define PASN_KDK_LEN	32u /* bytes */
#define PASN_MAX_SESSIONS 4u
#define PASN_MAX_NUM_DATA_HDLS 7u /* FILS:2, SAE:1, FT:4 */
#define PASN_AUTH_RETRY_MAX	1u
#ifdef PASN_WFA_CTT
/* increase the rx timeout to 30 seconds for testing purpose */
#define PASN_AUTH_TIMEOUT_MS	30000u
#define PASN_SN_IN_TEST_INVALID_MIC(sn) ((sn->test_id == WL_PASN_CMD_TEST_INVALID_MIC))
#else
#define PASN_AUTH_TIMEOUT_MS	1000u
#endif /* PASN_WFA_CTT */

#define PASN_EXT_DATA_TIMEOUT_MS	1000u

#define PASN_KEY_LIFETIME_MS	(24*3600*1000u) /* 24 hours. */

#define PASN_KEY_IDLE_TIME_SEC	10*60 /* default key idle time is 10 mins */

#define IS_SN_CONFIG_ALLOWED(sn) ((sn) && (sn)->config && \
	(sn)->state == WL_PASN_STATE_IDLE)
#define IS_SN_FREE(sn)	((sn) && ((sn)->cfg == NULL || (sn)->sid == 0))
#define IS_SN_DONE_WITH_KEY_INSTALLED(sn) ((sn)->state == WL_PASN_STATE_DONE && \
	(sn)->auth_state)
#define IS_SN_DONE(sn) ((sn)->state == WL_PASN_STATE_DONE)

#define PASN_SN_SET_AUTH_SEQ(sn, seq)	((sn)->auth_state->auth_seq = (seq))
#define PASN_SN_UPD_AUTH_STS(sn, st)    ((sn)->auth_status = (st))

#define IS_VALID_POLICY(a) (((a) <= (WL_PASN_POLICY_ALLOW_NO_PMKSA | \
	WL_PASN_POLICY_USE_PMKSA | WL_PASN_POLICY_SETUP_PMKSA)) && ((a) > 0))
#define PASN_OSH(sn) ((sn)->cfg->wlc->osh)
#define HOST_SN(sn) (((sn)->sid >= PASN_SID_HOST_START) && \
					((sn)->sid <= PASN_SID_HOST_END))

/* PMK caching is used in PASN authentication */
#define PASN_USE_PMKSA(sn) ((sn)->flags & WL_PASN_SESSION_FLAG_CACHED_PMK)
/* Establish PMKSA by tunneling protocol data in PASN auth frames */
#define PASN_EST_PMKSA(sn) ((sn)->flags & WL_PASN_SESSION_FLAG_TUNNELED_AKM)

#define PASN_SECRET_SIZE	32u

enum {
	PASN_SN_TIMER_DISABLED		= 0,
	PASN_SN_TIMER_KEY_EXPIRATION	= 1,
	PASN_SN_TIMER_DELETE_SESSION	= 2,
	PASN_SN_TIMER_RETRY_LATER	= 3,
	PASN_SN_TIMER_EXT_DATA_READY	= 4,
	PASN_SN_TIMER_RX_TIMEOUT	= 5,
	PASN_SN_TIMER_SCAN_DONE		= 6,
	PASN_SN_TIMER_EXT_DATA_TIMEOUT	= 7,
	PASN_SN_TIMER_EXT_KEY_READY	= 8
};
typedef uint8 pasn_session_timer_reason_code_t;

enum {
	PASN_SUB_STATE_NONE		= 0,
	PASN_SUB_STATE_SCAN		= 1, /* sub-state of WL_PASN_STATE_INIT, STA only. */
};
typedef uint8 pasn_session_substate_t;

#define PASN_STA(_sn)		((_sn)->role == PASN_ROLE_STA)
#define PASN_AP(_sn)		((_sn)->role == PASN_ROLE_AP)
#define PASN_NAN_INITIATOR(_sn)	((_sn)->role == PASN_ROLE_NAN_INITIATOR)
#define PASN_NAN_RESPONDER(_sn)	((_sn)->role == PASN_ROLE_NAN_RESPONDER)
#define PASN_STA_AP(_sn)	(PASN_STA(_sn) || PASN_AP(_sn))
#define PASN_NAN(_sn)		(PASN_NAN_INITIATOR(_sn) || PASN_NAN_RESPONDER(_sn))
#define PASN_INITIATOR(_sn)	(PASN_STA(_sn) || PASN_NAN_INITIATOR(_sn))
#define PASN_RESPONDER(_sn)	(PASN_AP(_sn))

typedef struct pasn_cmn_info pasn_cmn_info_t;
typedef struct pasn_ext_data_handler pasn_ext_data_handler_t;
typedef uint8 pasn_session_idx_t;

/* PASN session derived PTKSA. */
typedef struct pasn_session_key_info {
	uint8 *kdk;
	uint8 *kck;
	uint16 kdk_len;
	uint16 kck_len;
	uint32 count_down; /* key lifetime negotiated divided by checking interval */
	/* TK will be installed to keymgmt, save it here for authentication purpose */
	uint8 *tk;
	uint16 tk_len;
	uint8 *ltf_keyseed;
	uint16 ltf_keyseed_len;
} pasn_session_key_info_t;

/* PASN crypto information */
typedef struct pasn_session_crypto_info {
	ecg_t		*group; /* ECC group */
	bn_ctx_t	*bnx;
	sha2_hash_type_t hash_type;
	bn_t		*private_key; /* ephemeral private key  */
	ecg_elt_t	*public_key; /* ephemeral public key */
	ecg_elt_t	*peer_public_key; /* ephemeral public key of peer */
	bn_t		*dhss; /* shared secret. */
	uint16		prime_len;
} pasn_session_crypto_info_t;

typedef struct pasn_session_ext_data_info {
	pasn_ext_data_handler_t *data_hdl; /* wrapped data handler for this session. */
	uint8		*ext_data;
	uint8		*pmk;
	uint16		ext_data_len;
	uint16		pmk_len;
	uint8		*pmkid;
	uint16		pmkid_len;
	uint8		pad[2];
} pasn_session_ext_data_info_t;

/* PASN session configuration */
typedef struct pasn_session_config {
	struct ether_addr	local_addr;
	struct ether_addr	peer_addr;
	chanspec_t		chanspec;
	wl_pasn_policy_t	policy;		 /* policy supported by the session. */
	uint8			num_groups;	 /* length of cc group list */
	uint32			key_lifetime_ms; /* PTKSA timeout interval configured. */
	uint32			wsec;
	wlc_key_algo_mask_t	cur_algos;
	uint32			rsnxe_cap;
	uint16			cc_group_list[WL_PASN_MAX_CC_GROUP]; /* list of crypto groups */
	wlc_ssid_t		ssid;		 /* Used by NAN */
} pasn_session_config_t;

/* PASN session mic information, save the material to compute MIC in auth 2 and 3 */
typedef struct pasn_session_mic_info {
	uint8		*rsn_ie;     /* NAN use only. For MIC computation */
	uint8		*rsnxe_ie;   /* NAN use only. For MIC computation */
	uint16		rsn_ie_len;
	uint16		rsnxe_ie_len;
	uint8		*af_body;    /* auth frame body for mic computation */
	uint8		*f1_auth;    /* Hash of body of the PASN first frame */
	uint16		af_body_len;
	uint16		f1_auth_len;
	uint8		*rx_af_body; /* auth frame body for mic validation */
	uint16		rx_af_body_len;
	uint8		pad[2];
} pasn_session_mic_info_t;

/* PASN session state information */
typedef struct pasn_session_state {
	uint8		auth_seq; /* Last processed auth sequence. */
	uint8		auth_retries; /* Auth tx retry number */
	wlc_amt_index_t amt_idx_sta; /* amt index. STA only. */
#ifdef PASN_NOT_YET
	ecg_iana_id_t	group_id; /* Finite syclic group id used in the session. */
#endif /* PASN_NOT_YET */
	uint16		comeback_after_ms; /* STA: asked to come back later;
				* AP: comeback later configuration.
				*/
	uint16		cookie_len; /* length of cookie used in negotiation. */
	uint8*		cookie; /* cookie used in negotiation. */
	uint32		key_lifetime_sec; /* PTKSA timeout interval negotiated. */
#ifdef PASN_NOT_YET
	rsn_ie_info_t	*rsn_info; /* rsn ie information. */
	rsn_ie_info_t	*peer_rsn_info; /* peer rsn ie information. */
#endif /* PASN_NOT_YET */
	pasn_session_crypto_info_t	*crypto_info;
	pasn_session_key_info_t		*key_info; /* Derived PTKSA. */
	pasn_session_mic_info_t		*mic_info; /* material for mic computation */
	pasn_session_ext_data_info_t	*ext_data_info; /* wrapped data */
	wlc_bss_info_t			*target_bss; /* target AP info, for STA */
	uint8		ucipher; /* WPA2 cipher type CRYPTO_ALGO_XXX */
	wlc_amt_index_t amt_idx_ap; /* amt index. AP only. */
	uint8		pad[1];
} pasn_session_state_t;

/* PASN session information */
typedef struct pasn_session_info {
	wlc_bsscfg_t		*cfg;
	pasn_cmn_info_t		*pasn_info;
	wl_pasn_session_id_t	sid;
	wl_pasn_session_flags_t	flags;	/* session flags. */
	pasn_session_idx_t	idx;
	wl_pasn_session_state_t	state;    /* PASN state. */
	pasn_session_substate_t substate; /* PASN sub-state */
	pasn_session_timer_reason_code_t auth_timer_rc; /* The reason for starting a timer */
	wl_pasn_status_t	status;
	uint32			auth_status; /* status code in last processed auth frame. */
	bcm_timer_t		*auth_timer;
	//struct wl_timer*	auth_timer;  /* PASN authentication timer. */
	pasn_session_config_t	*config;     /* PASN authentication configuration. */
	pasn_session_state_t	*auth_state; /* PASN session authentication information. */
	wlc_msch_req_handle_t	*req_msch_hdl;	/* hdl to msch request */
	pasn_role_t		role;		/* STA or AP */
	bool			key_plumbed;	/* Indicate if key is plumbed to pasn */
	uint8			sched_flag; /* NAN only to indicate availablity */
	uint8			pad[2];
	uint32			event_mask; /* events type session caller interested */
	uintptr			user_hdl;   /* NAN only. User defined info */
#ifdef PASN_WFA_CTT
	wl_pasn_cmd_test_id_t	test_id; /* test command id */
	uint8			pad1[3];
#endif /* PASN_WFA_CTT */
} pasn_session_info_t;

/* Wrapped data handler structure. */
struct pasn_ext_data_handler {
	//uint8	akm; /* AKM matches with the handler. */
	//uint8	pad[1];
	uint32  akm; /* AKM matches with the handler. */
	uint16	timeout_ms; /* timeout for data response */
	void	*cb_ctx;
	wlc_pasn_ext_data_request_cb_t cb; /* function to process the tunneled data. */
};

typedef struct pasn_iov_digest {
	pasn_session_info_t *sn;
} pasn_iov_digest_t;
/* Wlc independent:
 * Add OBJR_PASN_CMN_INFO in obj_registry_key_t.
 */
struct pasn_cmn_info {
	bcm_iov_parse_context_t *iov_parse_ctx;
	pasn_iov_digest_t	*iov_digest; /* private iovar digest to
					* store module specific data.
					*/
	bcm_notif_h		notif_hdl;	/* pasn notifier handle. */
	wl_pasn_policy_t	policy;		/* authentication policy supported. */
	uint8			auth_num_retries; /* retry limit. */
	uint8			max_num_hdls;	/* tunable. PASN_MAX_NUM_DATA_HDLS by default. */
	uint8			max_num_sessions; /* tunable. PASN_MAX_SESSIONS by default. */
	uint32			event_mask;
	pasn_session_info_t	**session_info; /* array of sessions of len max_num_sessions. */
	pasn_ext_data_handler_t	**ext_data_hdl;	/* array of ext_data_handlers
						* of len max_num_hdls.
						*/
	wl_pasn_flags_t		flags;		/* not used */
	uint16			auth_timeout_ms; /* timeout waiting for auth frame. */
	uint32			key_lifetime_ms; /* tunable value */
	uint8			num_groups;	/* length of cc group list */
	uint8			num_active_sessions; /* number of active sessions. */
	uint8			num_sessions;	/* number of allocated sessions. */
	uint8			num_authed_sessions; /* number of authenticated sessions. */
	uint16			cc_group_list[WL_PASN_MAX_CC_GROUP]; /* list of crypto groups */
	uint8			secret_randbytes[PASN_SECRET_SIZE]; /* random bytes AP used to
						* compute cookie.
						*/
	uint32			key_idle_sec;	/* key idle timeout in seconds */
	uint16			last_sid;	/* array of last allocated session id. */
	uint8			pad[2];
	wlc_ier_reg_t		*ier_hdl;	/* IE management */
#ifdef PASN_WFA_CTT
	wl_pasn_cmd_test_id_t	test_id;	/* test command id for testing purpose */
	uint8			pad1[3];
#endif
};

typedef uint8 rsn_akm_t;

int BCMATTACHFN(pasn_iov_attach)(wlc_info_t *wlc, pasn_cmn_info_t *pasn_info);
int BCMATTACHFN(pasn_auth_attach)(wlc_info_t *wlc, pasn_cmn_info_t *pasn_info);

/* send PASN sub-events over WLC_E_AUTH. */
void pasn_send_event(pasn_cmn_info_t *pasn_info, wlc_bsscfg_t *bsscfg, wl_pasn_status_t status,
    uint auth_status, const struct ether_addr *addr, wl_pasn_event_t *event, uint16 len);

/* Allocate a new session and load default configuration. Return session id to caller.
 * session_alloc can be called by iovar, or by PASN upon kdk query.
 */
int pasn_session_alloc(pasn_cmn_info_t *pasn_info, wlc_bsscfg_t *cfg,
	wl_pasn_session_id_t sid, pasn_role_t role, pasn_session_info_t **psn);

/* Return PASN session that authentication is in progress */
pasn_session_info_t *pasn_session_get_active_session(pasn_cmn_info_t *pasn_info);

/* Search for a session with given session id. */
pasn_session_info_t * pasn_session_find(pasn_cmn_info_t *pasn_info, wl_pasn_session_id_t sid);

/* Search for a session with given local and peer address. */
pasn_session_info_t *pasn_session_find_by_addr(pasn_cmn_info_t *pasn_info,
	const struct ether_addr *local_addr, const struct ether_addr *peer_addr);

/* Search for a session id with given local and peer address. */
int16 pasn_sessionid_find_by_addr(pasn_cmn_info_t *pasn_info,
	const struct ether_addr *local_addr, const struct ether_addr *peer_addr);

/* Start PASN session with given session id.
 * session_start can be called by iovar, or by PASN module.
 */
int pasn_session_start(pasn_session_info_t *sn);

/* Stop PASN session with given session id.
 * session_stop can be called by iovar, or by PASN cleanup routine on error handling.
 */
void pasn_session_stop(pasn_session_info_t *sn, wl_pasn_status_t status);

/* Delete PASN session.
 * session_delete can be called by PASN module.
 */
void pasn_session_delete(pasn_session_info_t *sn, wl_pasn_status_t status);

/* Delete all the PASN sessions or sessions associating with given bsscfg.
 * Called when PASN is disabled, detached.
 */
void pasn_session_delete_all(wlc_info_t *wlc, pasn_cmn_info_t *pasn_info, wlc_bsscfg_t *cfg,
	wl_pasn_status_t status);

/* Abandon the PASN session.
 * If session has been done with key installed, delete the session.
 * If session is in progress, stop the session.
 */
void pasn_session_cancel(pasn_session_info_t *sn, wl_pasn_status_t status);

/* Function to handle session state change.
 * Invoke function if any to process state changing .
 */
int pasn_session_change_state(pasn_session_info_t *sn);
/* Function to start session timer. */
void pasn_session_start_timer(pasn_session_info_t *sn,
	pasn_session_timer_reason_code_t reason, uint ms, int periodic);
/* Function to stop session timer. */
void pasn_session_stop_timer(pasn_session_info_t *sn);
/* Function to call external security module to parse/construct msg.
 * Three combinations of start_timer and to_abort:
 * (TRUE, FALSE), PASN requests external security module to process.
 * (FALSE, FALSE), PASN notifies external security module to complete.
 * (X, TRUE), PASN requests external security module to abort.
 */
int pasn_session_request_ext_data(pasn_session_info_t *sn, bool start_timer, bool to_abort);
/* Delete security context */
void pasn_session_free_auth_state(pasn_session_info_t *sn);
/* Function to release msch resource. */
uint32 pasn_channel_duration_us(pasn_cmn_info_t *pasn_info);
/* STA only, to request scan */
int pasn_start_scan(pasn_session_info_t *sn);
/* STA only, to process the information of target AP */
int pasn_process_ap_info(pasn_session_info_t *sn, wlc_bss_info_t *bi);
/* To turn on/off the power */
int pasn_set_power(wlc_info_t *wlc, bool on);
int pasn_msch_start(wlc_bsscfg_t *cfg, chanspec_t chanspec, void *cb_ctx,
	wlc_msch_req_handle_t **phdl);
void pasn_msch_end(wlc_info_t *wlc, wlc_bsscfg_t *cfg, wlc_msch_req_handle_t **phdl);
int pasn_session_request_amt_entry(pasn_session_info_t *sn);
int pasn_session_release_amt_entry(pasn_session_info_t *sn);
/* Function to check if maximum number of sessions is reached */
bool pasn_allow_new_sessions(pasn_cmn_info_t *pasn_info);
int pasn_auth_state_init_crypto_info(wlc_info_t *wlc, pasn_session_state_t *auth_state);
void pasn_auth_state_reset(pasn_session_info_t *sn);
void pasn_auth_state_free_key_info(wlc_info_t *wlc, pasn_session_state_t *auth_state);
void pasn_auth_state_cleanup(wlc_info_t *wlc, pasn_session_state_t *auth_state);
/* Construct and transmit PASN auth frame */
int pasn_tx_auth(pasn_session_info_t *sn);
/* To parse valid PASN authentication frames */
int pasn_parse_auth(pasn_session_info_t *sn, uint8 *body, uint body_len);
/* To get tx completion callback function */
pkcb_fn_t pasn_tx_cpl_cb(void);
/* Tx completion callback function */
void pasn_tx_complete(pasn_session_info_t *sn, uint txstatus);
/* To query the registered external data handler for given akm */
pasn_ext_data_handler_t *pasn_get_ext_data_hdl(pasn_cmn_info_t *pasn_info,
	rsn_akm_t akm_type);
#ifdef PASN_NOT_YET
/* Called by external security module to respond to the external data request form PASN */
void wlc_pasn_process_ext_data_rsp(wlc_pasn_info_t *pasn, wl_pasn_session_id_t sid,
	wlc_pasn_ext_data_rsp_info_t* rsp_info);
#endif /* PASN_NOT_YET */
/* Dispatch the external data response to corresponding PASN function based on base akm */
int pasn_auth_process_ext_data_rsp(pasn_session_info_t *sn,
	wlc_pasn_ext_data_rsp_info_t* rsp_info);
uint16 pasn_auth_get_ext_data_timeout(uint8 akm);
/* Subscribe key update event */
int pasn_keymgmt_register(pasn_cmn_info_t *pasn_info, wlc_info_t *wlc, bool subscribe);
#ifdef WLRSDB
wlc_bsscfg_t *pasn_find_other_bsscfg(wlc_bsscfg_t *from_cfg);
#endif /* WLRSDB */
/* NAN only */
int pasn_session_slotbss_update_bsscfg(pasn_session_info_t *sn);
int pasn_nan_initiator_setup_rsn_info(pasn_session_info_t *sn);
#ifdef PASN_SUPPORT_NAN
int pasn_register_nan_notif(pasn_session_info_t *sn, bool on);
#else
#define pasn_register_nan_notif(s, b)
#endif /* PASN_SUPPORT_NAN */
int pasn_session_send_deauth(pasn_session_info_t *sn);
void pasn_getrand(wlc_info_t *wlc, uint8 *buf, uint16 buf_len);
void pasn_scb_cleanup(struct scb *scb);
int pasn_senddeauth(wlc_info_t *wlc, wlc_bsscfg_t *cfg, struct scb *scb,
	struct ether_addr *da, struct ether_addr *bssid,
	struct ether_addr *sa, uint16 reason_code);
int pasn_plumb_key(wlc_info_t *wlc, struct scb *scb, uint8 *tk, uint16 tk_len, uint8 ucipher,
		uint8 *kdk, uint16 kdk_len, sha2_hash_type_t hash_type);
int pasn_auth_state_set_key_info(wlc_info_t *wlc,  pasn_cmn_info_t *pasn_info,
	pasn_session_state_t *auth_state, wl_pasn_key_info_t *key_info);
int pasn_auth_scb_install_kdk(wlc_info_t *wlc, struct scb *scb, wl_pasn_key_info_t *key_info);
int
pasn_setup_pmksa_extdata_initiator(pasn_session_info_t *sn, uint32 base_akms);
#endif /* _PASN_AUTH_H_ */
