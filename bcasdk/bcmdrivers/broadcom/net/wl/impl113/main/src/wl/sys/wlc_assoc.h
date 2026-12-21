/*
 * Association/Roam related routines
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
 * $Id: wlc_assoc.h 879349 2026-09-21 08:19:32Z $
 */

#ifndef __wlc_assoc_h__
#define __wlc_assoc_h__

/* assoc->state values */
enum assoc_state_e {
	AS_IDLE =		0,	/* Idle state */
	AS_JOIN_INIT =		1,
	AS_SCAN =		2,	/* Scan state */
	AS_WAIT_IE =		3,	/* waiting for association ie */
	AS_WAIT_IE_TIMEOUT =	4,	/* TimeOut waiting for assoc ie */
	AS_JOIN_START =		5,	/* Join start state */
	AS_SENT_FTREQ =		6,	/* Sent FT Req state */
	AS_RECV_FTRES =		7,	/* Received FT Resp state */
	AS_WAIT_TX_DRAIN =	8,	/* Waiting for tx packets to drain out */
	AS_SENT_AUTH_1 =	9,	/* Sent Authentication 1 state */
	AS_SENT_AUTH_2 =	10,	/* Sent Authentication 2 state */
	AS_SENT_AUTH_3 =	11,	/* Sent Authentication 3 state */
	AS_SENT_ASSOC =		12,	/* Sent Association state */
	AS_REASSOC_RETRY =	13,	/* Sent Assoc on DOT11_SC_REASSOC_FAIL */
	AS_JOIN_ADOPT =		14,	/* Adopting BSS Params */
	AS_WAIT_RCV_BCN =	15,	/* Waiting to receive beacon state */
	AS_SYNC_RCV_BCN =	16,	/* Waiting Re-sync beacon state */
	AS_WAIT_DISASSOC =	17,	/* Waiting to disassociate state */
	AS_WAIT_PASSHASH =	18,	/* calculating passhash state */
	AS_RECREATE_WAIT_RCV_BCN = 19,	/* wait for former BSS/IBSS bcn in assoc_recreate */
	AS_ASSOC_VERIFY =	20, /* allow former AP time to disassoc/deauth before PS mode */
	AS_LOSS_ASSOC =		21,	/* Loss association */
	AS_JOIN_CACHE_DELAY =	22,
	AS_WAIT_FOR_AP_CSA =	23,	/* Wait for AP to send CSA to clients */
	AS_WAIT_FOR_AP_CSA_ROAM_FAIL = 24,  /* Wait for AP to send CSA to clients on roam fail */
	AS_MODE_SWITCH_START =	25,
	AS_MODE_SWITCH_COMPLETE = 26,
	AS_MODE_SWITCH_FAILED =	27,
	AS_DISASSOC_TIMEOUT =	28,
	AS_IBSS_CREATE =	29,	/* No IBSS peers found, STA will create IBSS */
	AS_RETRY_ESS =		30,	/* Retry the entire join process */
	AS_NEXT_ESS =		31,	/* Try the next BSSID using join process */
	AS_RETRY_BSS =		32,	/* Retry assoc on DOT11_SC_ASSOC_TRY_LATER by AP */
	AS_NEXT_BSS =		33,	/* Try the next join target */
	AS_SCAN_ABORT =		34,
	AS_START_EXT_AUTH =	35,	/* Trigger the external authentication */
	AS_WAIT_AUTH_CONFIRM =	36,	/* Wait for SAE confirm from upper layer or peer device */
	AS_MLO_AUX_JOIN =	37,	/* MLo Association state */
	/* Please update #define AS_LAST_STATE when you add entries to this enum */
};

#define AS_LAST_STATE 38	/* Please update when you add entries to enum assoc_state_e */

/* assoc->type values */
enum assoc_type_e {
	AS_NONE =		0,	/* No association */
	AS_ASSOCIATION =	1,	/* Join association */
	AS_ROAM =		2,	/* Roaming association */
	AS_RECREATE =		3,	/* Re-Creating a prior association */
	AS_VERIFY_TIMEOUT =	4,	/* Re-Creating Timeout */
	AS_VALUE_NOT_SET =	100	/* indicates uninitialized association state or type */
};

/* assoc->flags */
/* exclude reset AS_F_DO_CHANSWITCH calling assoc init as part of DFS channel switch reassoc */
#define AS_F_INIT_RESET		(AS_F_CACHED_RESULTS | \
					AS_F_CACHED_CHANNELS | \
					AS_F_SPEEDY_RECREATE | \
					AS_F_CACHED_ROAM)

#define AS_F_CACHED_RESULTS	0x0001	/* Assoc used cached results */
#define AS_F_CACHED_CHANNELS	0x0002	/* Assoc used cached results to create a channel list */
#define AS_F_SPEEDY_RECREATE	0x0004	/* Speedy association recreation */
#define AS_F_CACHED_ROAM	0x0008	/* Assoc used cached results when directed roaming */
#define AS_F_DO_CHANSWITCH	0x0010	/* Reassoc after DFS channel switch announcement */

#ifdef BCMQT_CPU
#define WECA_ASSOC_TIMEOUT	3000000	/**< qt is slow, very slow in 2G */
#define WECA_AUTH_TIMEOUT	3000000	/**< qt is slow, very slow in 2G */
#else
#define WECA_ASSOC_TIMEOUT	3000	/**< authentication or association timeout in ms */
#define WECA_AUTH_TIMEOUT	3000	/**< authentication timeout in ms */
#endif /* BCMQT_CPU */

#define WLC_EXT_AUTH_TIMEOUT	3000	/* external auth timeout */

/* Auth timeout access macro */
#define BSSCFG_AUTH_TIMEOUT(cfg) \
	(BSSCFG_EXT_AUTH(cfg)) ? WLC_EXT_AUTH_TIMEOUT : WECA_AUTH_TIMEOUT + DELAY_10MS

#define WLC_ASSOC_TIME_US                   (5000 * 1000)
#define WLC_MSCH_CHSPEC_CHNG_START_TIME_US  2000

/* Additional Auth Status Success cases for WPA3, in addition to DOT11_SC_SUCCESS */
#define WPA3_VALID_AUTH_STATUS(auth_status) \
	((auth_status == DOT11_SC_ANTICLOG_TOCKEN_REQUIRED) || \
	(auth_status == DOT11_SC_SAE_HASH_TO_ELEMENT) || \
	(auth_status == DOT11_SC_INVALID_FINITE_CYCLIC_GRP) || \
	(auth_status == DOT11_SC_SAE_PK))

typedef struct join_pref {
	uint32 score;
	uint32 rssi;
} join_pref_t;

#ifdef STA

extern void wlc_assoc_timer_add(wlc_info_t *wlc, wlc_bsscfg_t *cfg);
extern void
wlc_assoc_timer_del(wlc_info_t *wlc, wlc_bsscfg_t *cfg);

extern int wlc_join(wlc_info_t *wlc, wlc_bsscfg_t *bsscfg, const uint8 *SSID, int len,
	wl_join_scan_params_t *scan_params,
	wl_join_assoc_params_t *assoc_params, int assoc_params_len);
extern void wlc_join_recreate(wlc_info_t *wlc, wlc_bsscfg_t *bsscfg);

extern int wlc_join_cmd_proc(wlc_info_t *wlc, wlc_bsscfg_t *bsscfg,
	wlc_ssid_t *ssid, wl_join_scan_params_t *scan_params,
	wl_join_assoc_params_t *assoc_params, int assoc_params_len);

extern void wlc_join_complete(wlc_bsscfg_t *cfg, wlc_d11rxhdr_t *wrxh, uint8 *plcp,
	struct dot11_bcn_prb *bcn, int bcn_len);
extern int wlc_join_recreate_complete(wlc_bsscfg_t *cfg, wlc_d11rxhdr_t *wrxh, uint8 *plcp,
	struct dot11_bcn_prb *bcn, int bcn_len);

void wlc_join_done(wlc_bsscfg_t *cfg, struct ether_addr *bssid, int bss_type, int status);

extern void wlc_mlo_process_assoc_fail(wlc_info_t *wlc, wlc_bsscfg_t *cfg, uint status);

void wlc_join_pref_reset_cond(wlc_bsscfg_t *cfg);

extern bool wlc_update_pref_score(void *join_pref_list, uint8 index,
	uint32 threshold, uint32 score);

extern int wlc_reassoc(wlc_bsscfg_t *cfg, wl_reassoc_params_t *reassoc_params);

extern int wlc_roam_scan(wlc_bsscfg_t *cfg, uint reason, chanspec_t *list, uint32 channum);
extern int wlc_roamscan_start(wlc_bsscfg_t *cfg, uint roam_reason);
extern void wlc_txrate_roam(wlc_info_t *wlc, struct scb *scb, bool pkt_sent,
	bool pkt_max_retries, wlc_txs_t *txs, wlc_txs_rtc_t *rtc);
extern void wlc_build_roam_cache(wlc_bsscfg_t *cfg, wlc_bss_list_t *candidates);
extern void wlc_roam_bcns_lost(wlc_bsscfg_t *cfg);
extern bool wlc_roam_scan_islazy(wlc_info_t *wlc, wlc_bsscfg_t *cfg, bool roam_scan_isactive);
extern bool wlc_lazy_roam_scan_suspend(wlc_info_t *wlc, wlc_bsscfg_t *cfg);
extern void wlc_roam_handle_join(wlc_bsscfg_t *cfg);
extern void wlc_roam_handle_beacon_loss(wlc_bsscfg_t *cfg);
extern void wlc_roam_handle_missed_beacons(wlc_bsscfg_t *cfg, uint32 missed_beacons);
extern void wlc_roam_update_time_since_bcn(wlc_bsscfg_t *cfg, uint8 new_time);

extern int wlc_disassociate_client(wlc_bsscfg_t *cfg, bool send_disassociate);

extern void wlc_assoc_abort(wlc_bsscfg_t *cfg);

extern void wlc_assoc_disable_apcfg_on_repeater(wlc_info_t *wlc,
	wlc_bsscfg_t *cfg);

void wlc_restart_sta(wlc_info_t *wlc);
void wlc_resync_sta(wlc_info_t *wlc);
void wlc_resync_recv_bcn(wlc_info_t *wlc, wlc_bsscfg_t *cfg,
	wlc_d11rxhdr_t *wrxh, uint8 *plcp, struct dot11_bcn_prb *bcn);

extern void wlc_assoc_change_state(wlc_bsscfg_t *cfg, enum assoc_state_e newstate);
extern void wlc_assocreq_complete(wlc_info_t *wlc, uint txstatus, void *arg, void *pkt);
extern void wlc_authresp_client(wlc_bsscfg_t *cfg, wlc_auth_resp_client_t *auth_resp_client);

extern void wlc_assocresp_client(wlc_bsscfg_t *cfg, struct scb *scb,
	struct dot11_management_header *hdr, uint8 *body, uint body_len);
extern void wlc_process_assocresp_decision(wlc_info_t *wlc, wlc_bsscfg_t *bsscfg,
	assoc_decision_t * dc);

extern void wlc_sta_assoc_upd(wlc_bsscfg_t *cfg, bool state);

#ifdef ROBUST_DISASSOC_TX
extern void wlc_disassoc_tx(wlc_bsscfg_t *cfg, bool send_disassociate);
#endif /* ROBUST_DISASSOC_TX */

void wlc_link_monitor_watchdog(wlc_info_t *wlc);

#endif /* STA */

extern int wlc_mac_request_entry(wlc_info_t *wlc, wlc_bsscfg_t *cfg, enum wlc_macaction_e macreq,
					uint scan_flags);

extern void wlc_roam_defaults(wlc_info_t *wlc, wlcband_t *band, int *roam_trigger, uint *rm_delta);

extern void wlc_disassoc_complete(wlc_bsscfg_t *cfg, uint status, struct ether_addr *addr,
	uint disassoc_reason, uint bss_type);
extern void wlc_deauth_complete(wlc_info_t *wlc, wlc_bsscfg_t *bsscfg, uint status,
	const struct ether_addr *addr, uint deauth_reason, uint bss_type);

struct wlc_deauth_send_cbargs {
	struct ether_addr	ea;
	int8			_idx;
	bool			deauth_acked;
	uint16			reason_code;
};
extern void wlc_deauth_sendcomplete(wlc_info_t *wlc, uint txstatus, void *arg, void *pkt);
extern void wlc_deauth_sendcomplete_clean(wlc_info_t *wlc, struct scb *scb);

extern void wlc_disassoc_ind_complete(wlc_info_t *wlc, wlc_bsscfg_t *bsscfg, uint status,
	struct ether_addr *addr, uint disassoc_reason, uint bss_type,
	uint8 *body, int body_len);
extern void wlc_deauth_ind_complete(wlc_info_t *wlc, wlc_bsscfg_t *bsscfg, uint status,
	struct ether_addr *addr, uint deauth_reason, uint bss_type,
	uint8 *body, int body_len);

extern void wlc_join_adopt_ibss_params(wlc_info_t *wlc, wlc_bsscfg_t *cfg);
extern int wlc_join_start_prep(wlc_info_t *wlc, wlc_bsscfg_t *cfg, scb_t *scb);

extern int wlc_assoc_iswpaenab(wlc_bsscfg_t *cfg, bool wpa);

extern void wlc_assoc_init(wlc_bsscfg_t *cfg, enum assoc_type_e type);
extern void wlc_adopt_dtim_period(wlc_bsscfg_t *cfg, uint8 dtim_period);

extern uint32 wlc_bss_pref_score(wlc_bsscfg_t *cfg, wlc_bss_info_t *bi, bool band_rssi_boost,
	uint32 *prssi);

extern int wlc_assoc_chanspec_sanitize(wlc_info_t *wlc, chanspec_list_t *list, int len,
	wlc_bsscfg_t *cfg);

#if defined(STA) && defined(AP)
extern void wlc_try_join_start(wlc_bsscfg_t *cfg, wl_join_scan_params_t *scan_params,
	wl_join_assoc_params_t *assoc_params);
#endif /* STA && AP */

#ifdef WLSCANCACHE
bool wlc_assoc_cache_validate_timestamps(wlc_info_t *wlc, wlc_bss_list_t *bss_list);
#endif
extern bool wlc_assoc_check_roam_candidate(wlc_bsscfg_t *cfg, wlc_bss_info_t *candidate_bi);

/** report assoc/roam state */
typedef struct {
	wlc_bsscfg_t *cfg;
	uint type;	/* See assoc->type values in wlc.h */
	enum assoc_state_e state;
} bss_assoc_state_data_t;

typedef void (*bss_assoc_state_fn_t)(void *arg, bss_assoc_state_data_t *notif_data);
int wlc_bss_assoc_state_register(wlc_info_t *wlc, bss_assoc_state_fn_t fn, void *arg);
int wlc_bss_assoc_state_unregister(wlc_info_t *wlc, bss_assoc_state_fn_t fn, void *arg);

/** report disassoc state */
typedef struct {
	wlc_bsscfg_t *cfg;
	uint type;	/* See DAN_TYPE_XXX */
	uint state;	/* See DAN_ST_XXX */
	const struct ether_addr *addr;
} bss_disassoc_notif_data_t;
typedef void (*bss_disassoc_notif_fn_t)(void *arg, bss_disassoc_notif_data_t *notif_data);
int wlc_bss_disassoc_notif_register(wlc_info_t *wlc, bss_disassoc_notif_fn_t fn, void *arg);
int wlc_bss_disassoc_notif_unregister(wlc_info_t *wlc, bss_disassoc_notif_fn_t fn, void *arg);

/* disassoc type */
#define DAN_TYPE_PEER_DEAUTH	0x01	/* originated from peer - not implemented */
#define DAN_TYPE_PEER_DISASSOC	0x02
#define DAN_TYPE_LOCAL_DEAUTH	0x11	/* originated from local */
#define DAN_TYPE_LOCAL_DISASSOC	0x12

/* disassoc state */
#define DAN_ST_DEAUTH_START	0x01	/* process started - not implemented */
#define DAN_ST_DEAUTH_CMPLT	0x10	/* process completed */
#define DAN_ST_DISASSOC_START	0x11
#define DAN_ST_DISASSOC_CMPLT	0x20

/* return the <N>th join target from the current candidate, <N> is specified by 'offset' */
wlc_bss_info_t *wlc_assoc_get_join_target(wlc_info_t *wlc, int offset);
void wlc_assoc_next_join_target(wlc_info_t *wlc);
/* get the next join requestor */
wlc_bsscfg_t *wlc_assoc_get_as_cfg(wlc_info_t *wlc);
/* unregister packet call back for timed out pkt */
extern void wlc_assoc_unregister_pcb_on_timeout(wlc_info_t *wlc,
	wlc_bsscfg_t *cfg);
extern void wlc_update_scb_crypto(wlc_bsscfg_t *cfg, struct scb *scb);

#ifdef STA
extern void wlc_join_attempt(wlc_bsscfg_t *cfg);
extern void wlc_join_attempt_select(wlc_bsscfg_t *cfg);
extern void wlc_join_bss_prep(wlc_bsscfg_t *cfg);
extern void wlc_join_bss_start(wlc_bsscfg_t *cfg);
extern void wlc_assoc_check_drain_complete(wlc_info_t *wlc);
extern void wlc_join_bss(wlc_bsscfg_t *cfg);
extern int wlc_join_attempt_info_get(wlc_bsscfg_t *cfg, uint8 *arg, int len);
extern int wlc_roam_cache_info_get(wlc_bsscfg_t *cfg, void *params,
	uint p_len, void *arg, uint len);
#endif /* STA */

#define AS_IN_PROGRESS_CFG(wlc)	wlc_assoc_get_as_cfg(wlc)
#define AS_IN_PROGRESS(wlc)	(AS_IN_PROGRESS_CFG(wlc) != NULL)

/* ******** WORK-IN-PROGRESS ******** */

/* TODO: make these structure opaque */

/* module info */

/** per bsscfg association states */
struct wlc_assoc {
	bcm_timer_t *timer;		/**< timer for auth/assoc request timeout */
	enum assoc_type_e type;		/**< roam, association, or recreation */
	enum assoc_state_e state;	/**< current state in assoc process */
	uint	flags;			/**< control flags for assoc */

	bool	preserved;		/**< Whether association was preserved */
	uint	recreate_bi_timeout;	/**< bcn intervals to wait to detect our former AP
					 * when performing an assoc_recreate
					 */
	uint	verify_timeout;		/**< ms to wait to allow an AP to respond to class 3
					 * data if it needs to disassoc/deauth
					 */
	uint8	retry_max;		/**< max. retries */
	uint8	ess_retries;		/**< number of ESS retries */
	uint8	bss_retries;		/**< number of BSS retries */

	uint16	capability;		/**< next (re)association request overrides */
	uint16	listen;
	struct ether_addr bssid;
	uint8	*ie;
	uint	ie_len;

	struct dot11_assoc_req *req;	/**< last (re)association request */
	uint	req_len;
	bool	req_is_reassoc;		/**< is a reassoc */
	struct dot11_assoc_resp *resp;	/**< last (re)association response */
	uint	resp_len;
	struct dot11_assoc_resp *resp_aux;	/* Assoc resp frame rcvd on aux, to be used later */
	uint	resp_len_aux;

	bool	rt;			/**< true if sta retry timer active */

	/* ROBUST_DISASSOC_TX */
	uint8	disassoc_tx_retry;		/**< disassoc tx retry number */
	bool block_disassoc_tx;

	struct ether_addr last_upd_bssid;	/**< last BSSID updated to the host */
	uint disassoc_txstatus;			/**< dissassoc packet acknowledgement */
	wlc_msch_req_handle_t	*req_msch_hdl;	/* hdl to msch request */
	uint16	dtim_count;			/* DTIM count */
	dh_params_ie_t *dh_params;		/* Diffie-Hellman Parameter */
	bool elink_pending;
#ifdef STA
	/* UHR Security Profile IE (IEEE P802.11bn) supplied by supplicant via
	 * uhr_sec_ie IOVAR; inserted verbatim into (Re)AssocReq and Auth frames.
	 */
	uint8  *uhr_sec_ie;		/* stored Security Profile IE bytes, or NULL */
	uint16  uhr_sec_ie_len;		/* length of uhr_sec_ie */
#endif /* STA */
};

/* per bsscfg roam states */
#define ROAM_CACHELIST_SIZE		4
#define MAX_ROAM_CHANNEL		20
#define WLC_SRS_DEF_ROAM_CHAN_LIMIT	6	/* No. of cached channels for Split Roam Scan */

#define WL_RMC_REPORT_CMD_VERSION		1

/* wlc_roam:state variables different states */
#define WLC_ROAM_STATE_ENABLED		0	/* Roaming enabled for Low RSSI and on disconnect */
#define WLC_ROAM_STATE_DISABLED		1	/* Roaming disabled completely */
#define WLC_ROAM_STATE_LOW_RSSI		2	/* Roaming enabled only on low RSSI */

#define WLC_ROAM_ENABLED(roam)		((roam)->state == WLC_ROAM_STATE_ENABLED)
#define WLC_ROAM_DISABLED(roam)		((roam)->state == WLC_ROAM_STATE_DISABLED)
#define WLC_ROAM_ON_LOW_RSSI(roam)	((roam)->state == WLC_ROAM_STATE_LOW_RSSI)

/* Extra grace time (in ms) added to association timeout
 * to account for APs not transmitting a beacon immediately
 * after MCST timeout expiry.
 */
#define MCST_ASSOC_GRACE_TIME_MS   2000

struct wlc_roam {
	uint	bcn_timeout;		/**< seconds w/o bcns until loss of connection */
	bool	assocroam;		/**< roam to preferred assoc band in oid bcast scan */
	uint8	state;			/**< Roam state. State can have values WLC_ROAM_STATE_XXX */
	uint8	time_since_bcn;		/**< second count since our last beacon from AP */
	uint8	minrate_txfail_cnt;	/**< tx fail count at min rate */
	uint8	minrate_txpass_cnt;	/**< number of consecutive frames at the min rate */
	uint	minrate_txfail_thresh;	/**< min rate tx fail threshold for roam */
	uint	minrate_txpass_thresh;	/**< roamscan threshold for being stuck at min rate */
	uint	txpass_cnt;		/**< turn off roaming if we get a better tx rate */
	uint	txpass_thresh;		/**< turn off roaming after x many packets */
	uint32	tsf_h;			/**< TSF high bits (to detect retrograde TSF) */
	uint32	tsf_l;			/**< TSF low bits (to detect retrograde TSF) */
	uint	scan_block;		/**< roam scan frequency mitigator */
	uint	ratebased_roam_block;	/**< limits mintxrate/txfail roaming frequency */
	uint	partialscan_period;	/**< user-specified roam scan period */
	uint	fullscan_period; 	/**< time between full roamscans */
	uint	reason;			/**< cache so we can report w/WLC_E_ROAM event */
	uint	original_reason;	/**< record the reason for precise reporting on link down */
	bool	active;			/**< RSSI based roam in progress */
	bool	cache_valid;		/**< RSSI roam cache is valid */
	uint	time_since_upd;		/**< How long since our update? */
	uint	fullscan_count;		/**< Count of full rssiroams */
	int	prev_rssi;		/**< Prior RSSI, used to invalidate cache */
	uint	cache_numentries;	/**< # of rssiroam APs in cache */
	bool	thrash_block_active;	/**< Some/all of our APs are unavaiable to reassoc */
	bool	motion;			/**< We are currently moving */
	int	RSSIref;		/**< trigger for motion detection */
	uint16	motion_dur;		/**< How long have we been moving? */
	uint16	motion_timeout;		/**< Time left using modifed values */
	uint8	motion_rssi_delta;	/**< Motion detect RSSI delta */
	bool	roam_scan_piggyback;	/**< Use periodic broadcast scans as roam scans */
	bool	piggyback_enab;		/**< Turn on/off roam scan piggybacking */
	struct {			/**< Roam cache info */
		chanspec_t chanspec;
		struct ether_addr BSSID;
		uint16 time_left_to_next_assoc;
		union {
			struct {
				uint8 reason;
				uint8 status;
			} roam_st;
			int16 rssi;
		} rssi_st;
		uint16 bss_load;
		uint32 time;
		uint32 fullscan_cnt;
	} cached_ap[ROAM_CACHELIST_SIZE];
	uint8	ap_environment;		/**< Auto-detect the AP density of the environment */
	bool	bcns_lost;		/**< indicate if the STA can see the AP */
	uint8	consec_roam_bcns_lost;	/**< counter to keep track of consecutive calls
					 * to wlc_roam_bcns_lost function
					 */
	uint8   nfullscans;     /* Number of full scans before switching to partial scans */

	/* WLRCC: Roam Channel Cache */
	bool    rcc_mode;
	bool    rcc_valid;
	bool	roam_scan_started;
	bool	roam_fullscan;
	uint16	n_rcc_channels;
	chanspec_t *rcc_channels;
	uint16  max_roam_time_thresh;   /* maximum roam threshold time in ms */
	/* Roam hot channel cache */
	chanvec2g5g6g_t roam_chn_cache;	/**< split roam scan channel cache */
	bool	roam_chn_cache_locked;	/**< indicates cache was cfg'd manually */
	uint8	roam_chn_cache_limit;	/**< Max chan to use from cache for split roam scan */

	/* Split roam scan */
	int16	roam_trigger_aggr;	/**< aggressive trigger values set by host for roaming */
	uint16	roam_delta_aggr;	/**< aggressive roam mode - roam delta value */
	bool	multi_ap;	/**< TRUE when there is more than one AP for the SSID on one band */
	uint8	split_roam_phase;	/**< tracks the phases of a split roam scan */
	bool	split_roam_scan;	/**< flag for enabling split roam scans */
	uint8	ci_delta;		/**< roam cache invalidate delta */
	uint	roam_type;		/**< Type of roam (standard, partial, split phase) */

	wl_reassoc_params_t *reassoc_param;
	uint8	reassoc_param_len;
	bcm_timer_t *timer;		/**< timer to start roam after uatbtt */

	/* OPPORTUNISTIC_ROAM */
	bool	oppr_roam_off;		/**< disable opportunistic roam */

	int8	roam_rssi_boost_thresh;
	int8	roam_rssi_boost_delta;	/**< RSSI boost can be negative */
	int16	roam_prof_idx;		/**< current roaming profile (based upon band/RSSI) */

	uint32  link_monitor_last_update;	/**< last time roam scan counters decreased */

	uint	bcn_thresh;		/**< bcn intervals w/o bcn --> bcn lost event */
	uint	bcn_interval_cnt;	/**< count of bcn intervals since last bcn */
	bool    roam_bcnloss_off;      /* disable roaming for beacon loss */

#ifdef BCMDBG
	uint8	tbtt_since_bcn;		/**< tbtt count since our last beacon from AP */
#endif
	bool    recvd_curr_bss_bcn;
	int8    old_roam_stop;         /* Current cfg80211_roam state */
};

#if defined(WL_SAE)
int
wlc_start_assoc(wlc_info_t *wlc, wlc_bsscfg_t *bsscfg, struct scb *scb);
#endif /* WL_SAE */

extern void wlc_assoc_homech_req_update(wlc_bsscfg_t *bsscfg);
extern void wlc_assoc_homech_req_unregister(wlc_bsscfg_t *bsscfg);

/* attach/detach interface */
wlc_assoc_info_t *wlc_assoc_attach(wlc_info_t *wlc);
void wlc_assoc_detach(wlc_assoc_info_t *asi);

extern bool wlc_assoc_is_associating(wlc_bsscfg_t* bsscfg);
extern int8 wlc_assoc_get_as_state(wlc_bsscfg_t *cfg);
extern int wlc_ext_auth_tx_complete(wlc_info_t *wlc, wlc_bsscfg_t *cfg, void *pkt, void *arg);
extern void wlc_assoc_dh_params_free(wlc_info_t *wlc, wlc_bsscfg_t *cfg);
#ifdef STA
extern void wlc_assoc_uhr_sec_ie_free(wlc_info_t *wlc, wlc_bsscfg_t *cfg);
#endif /* STA */
#ifdef WL_MLO
extern struct dot11_assoc_resp *
wlc_assocresp_mlo_save_retrieve(wlc_bsscfg_t *cfg, uint8 *body, uint *body_len,
	struct dot11_management_header *hdr, bool retrieve);
wlc_bss_list_t* wlc_mlo_get_as_join_target_list(wlc_info_t *wlc);

extern bool wlc_mlo_sta_chk_invalid_auth_assoc(wlc_info_t *wlc, wlc_bsscfg_t *cfg, scb_t *scb,
	uint8 *body, uint16 body_len, uint16 ft);
extern void
wlc_assoc_req_allowed(wlc_info_t *wlc, wlc_bsscfg_t *cfg);
#endif /* WL_MLO */
extern int wlc_mlo_auth_complete(wlc_bsscfg_t *cfg, uint status, struct ether_addr *addr,
	uint auth_status, uint auth_type);
extern void wlc_handle_ap_lost(wlc_info_t *wlc, wlc_bsscfg_t *cfg);
extern void wlc_add_to_target_bss_list(wlc_info_t *wlc, wlc_bss_info_t *bss);
extern void wlc_clear_target_bss_list(wlc_info_t *wlc);
#endif /* __wlc_assoc_h__ */
