/*
 * Security and Key Management WLC Module Public Interface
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
 * $Id: wlc_keymgmt.h 879499 2026-09-24 02:02:02Z $
 */

/* This file is the interface to WLC key management fucntionality
 * that is not specific to an individual key. It includes support for
 *		WLC Module Interface
 *		Key Index Management
 *		Key lookups based on  BSS and SCB
 *		Signaling Key Management related events
 *		Receiving Key Management relevant notifications
 */

#ifndef _wlc_keymgmt_h_
#define _wlc_keymgmt_h_

#include <typedefs.h>
#include <bcmutils.h>
#include <wlc_types.h>
#include <wlc_key.h>

/* Constants */
#define WLC_KEYMGMT_NUM_GROUP_KEYS		4
#define WLC_KEYMGMT_NUM_STA_GROUP_KEYS		2u	/* limit for BSS and IBSS */
#define WLC_KEYMGMT_NUM_BSS_IGTK		2u
#define WLC_KEYMGMT_NUM_BSS_BIGTK		2u
#define WLC_KEYMGMT_NUM_BSS_CIGTK		2u
/* Reserving 4 slots each for BIGTK and CIGTK to support 256-bit ciphers (2 slots per key) */
#define WLC_KEYMGMT_NUM_BSS_BIGTK_HW_KEYS	4u
#define WLC_KEYMGMT_NUM_BSS_CIGTK_HW_KEYS	4u
/* Total default BSS key slots reserved in HW (GTK + IGTK + BIGTK + CIGTK) */
/* Reserving hw key index for all the group keys, though IGTK is not plubed in HW. */
#define WLC_KEYMGMT_NUM_BSS_HW_KEYS		(WLC_KEYMGMT_NUM_GROUP_KEYS + \
						 WLC_KEYMGMT_NUM_BSS_IGTK + \
						 WLC_KEYMGMT_NUM_BSS_BIGTK_HW_KEYS + \
						 WLC_KEYMGMT_NUM_BSS_CIGTK_HW_KEYS)
#define WLC_KEYMGMT_IBSS_MAX_PEERS		16
#define WLC_KEYMGMT_IBSS_MAX_PEERS		16

#ifdef WL_KEY_CACHE
#define KM_KEY_INDEX_NONE -1

/* Minimum number of uses of a key in software before we try to install
 * the key in hardware.
 */
#define KM_KEY_CACHE_HIT_MIN 2

/* Max length of time, in milliseconds, between previous two software hits
 * to trigger key insert in hardware. The point of this is to avoid inserting
 * a key in hardware for a stream with a very low frame rate.
 */
#define KM_KEY_CACHE_HIT_INTERVAL 1000

/* Minimum time, in milliseconds, a key must be unused before it is considered
 * a candidate to be bumped from hardware to make space for another key
 * that is being used. Also used as the amount of time to wait between
 * key cache attempts when an attempt fails because none of the keys in
 * the hardware are preemptible.
 */
#define KM_KEY_CACHE_IDLE_MIN 10000
#endif /* WL_KEY_CACHE */

/* Support for Key Management events */
enum wlc_keymgmt_event {
	WLC_KEYMGMT_EVENT_NONE = 0,
	WLC_KEYMGMT_EVENT_KEY_CREATED = 1,	/* after creation */
	WLC_KEYMGMT_EVENT_KEY_UPDATED = 2,	/* after update - key but not iv */
	WLC_KEYMGMT_EVENT_REKEY = 2,		/* rekey = updated */
	WLC_KEYMGMT_EVENT_KEY_DESTROY = 3,	/* before destroy */
	WLC_KEYMGMT_EVENT_DECODE_ERROR = 4,	/* unacceptable packet format */
	WLC_KEYMGMT_EVENT_DECRYPT_ERROR	= 5,	/* crypto failed (PDU) */
	WLC_KEYMGMT_EVENT_MSDU_MIC_ERROR = 6,	/* TKIP */
	WLC_KEYMGMT_EVENT_REPLAY = 7,
	WLC_KEYMGMT_EVENT_RESET = 8,
	WLC_KEYMGMT_EVENT_TKIP_CM_ACTIVE = 9,	/* TKIP countermeasures active */
	WLC_KEYMGMT_EVENT_KDK_UPDATE = 10,	/* kdk is updated */
	WLC_KEYMGMT_EVENT_LAST			/* add events before this line */
};
typedef enum wlc_keymgmt_event wlc_keymgmt_event_t;

typedef uint8 kdk_hash_type_t;

/* kdk event data */
typedef struct kdk_notify_info {
	kdk_hash_type_t kdk_hash_type;	/* hashtype used for KDK generation */
	uint8	pad;
	uint16	kdk_len;		/* kdk length passed by pasn/sup */
	const uint8 *kdk;		/* kdk passed by pasn/sup */
	struct ether_addr *peer_addr;	/* pasn/sup peer addr */
} kdk_notify_info_t;

/* Callback function that indicates the key to which the event applies.
 * The key is valid during the callback, but may be deleted after the
 * callback returns. Callbacks must check event type in the event
 * data and ignore events that were not subscribed to.
 */
struct wlc_keymgmt_event_data {
	wlc_keymgmt_event_t event;
	wlc_keymgmt_t		*km;
	wlc_bsscfg_t		*bsscfg;
	wlc_key_t		*key;
	const void		*pkt;
	uint16			data_len;
	uint8			*data;
};
typedef struct wlc_keymgmt_event_data wlc_keymgmt_event_data_t;

/* ivtw sequence info - contains a window of IVTW_TWSIZE, starting at
 * and including lb - the lower bound.
 */
typedef unsigned long long km_uint64_t;
typedef signed long long km_int64_t;
#ifdef WL_BA1024
#define IVTW_WIN_MAX   (2 * 1024)
#else /* WL_BA1024 */
#ifdef WL_BA256
#define IVTW_WIN_MAX	(2 * 256)
#else
#define IVTW_WIN_MAX    (2 * 64)
#endif /* WL_BA256 */
#endif /* WL_BA1024 */

/* Static window size for rxflow entries - kept at 64 bytes to save DDR
 * Dynamic allocation used for larger BA windows (BA512/BA1024)
 */
#define IVTW_WIN_SZ	(2 * 256)
#define IVTW_BUF_SZ	CEIL(IVTW_WIN_SZ, NBBY)

/* ivtw sequence info - contains a window of IVTW_TWSIZE, starting at
 * and including lb - the lower bound.
 */
struct ivtw_seq_info {
	km_uint64_t		wstart;			/* window start */
	uint8*			window;
	uint16			ivtw_twsize:15;		/* Negotiated tw size */
	uint16			is_dyn:1;			/* Dynamic window */
	uint32			head;			/* Bit index corresponding to wstart */
};
typedef struct ivtw_seq_info ivtw_seq_info_t;

/* IVTW SCB sequence info structure
 * Memory optimization: fixed _window buffer is kept at 64 bytes for all rxflow entries
 * to reduce DDR overhead. For BA512/BA1024, a dynamic window is allocated on-demand
 * via DVMALLOC when the BA window size is negotiated. This saves significant DDR
 * (e.g., ~1MB for 512 SCBs) compared to allocating 256 bytes statically for all entries.
 */
struct ivtw_scb_seq_info {
	ivtw_seq_info_t		seq_info;
	uint8			_window[IVTW_BUF_SZ];	/* Fixed 64B buf replay window */
};

typedef struct ivtw_scb_seq_info ivtw_scb_seq_info_t;
typedef void (*wlc_keymgmt_event_callback_t)(void *cb_ctx,
	wlc_keymgmt_event_data_t *event_data);

/* External notification's Key Management module cares about. Some of
 * these are received by subscription and included here for completeness
 */
enum wlc_keymgmt_notif {
	WLC_KEYMGMT_NOTIF_NONE				= 0,
	WLC_KEYMGMT_NOTIF_WLC_UP			= 1,
	WLC_KEYMGMT_NOTIF_WLC_DOWN			= 2,
	WLC_KEYMGMT_NOTIF_BSS_UP			= 3,
	WLC_KEYMGMT_NOTIF_BSS_DOWN			= 4,
	WLC_KEYMGMT_NOTIF_BSS_CREATE			= 5,
	WLC_KEYMGMT_NOTIF_BSS_DESTROY			= 6,
	WLC_KEYMGMT_NOTIF_BSS_WSEC_CHANGED		= 7,
	WLC_KEYMGMT_NOTIF_SCB_CREATE			= 8,
	WLC_KEYMGMT_NOTIF_SCB_DESTROY			= 9,
	WLC_KEYMGMT_NOTIF_KEY_UPDATE			= 10,
	WLC_KEYMGMT_NOTIF_KEY_DELETE			= 11,
	WLC_KEYMGMT_NOTIF_M1_RX				= 12,
	WLC_KEYMGMT_NOTIF_M4_TX				= 13,
	WLC_KEYMGMT_NOTIF_SCB_BSSCFG_CHANGED		= 15,
	WLC_KEYMGMT_NOTIF_DECODE_ERROR			= 16,
	WLC_KEYMGMT_NOTIF_DECRYPT_ERROR			= 17,
	WLC_KEYMGMT_NOTIF_MSDU_MIC_ERROR		= 18,	/* includes TKIP */
	WLC_KEYMGMT_NOTIF_TKIP_CM_REPORTED		= 19,	/* tkip CM reported to AP */
	WLC_KEYMGMT_NOTIF_OFFLOAD			= 20,
	WLC_KEYMGMT_NOTIF_BSSID_UPDATE			= 21,
	WLC_KEYMGMT_NOTIF_NEED_PKTFETCH			= 23,
	WLC_KEYMGMT_NOTIF_KDK_UPDATED		        = 24,
	WLC_KEYMGMT_NOTIF_LAST					/* add new notif before this */
};
typedef enum wlc_keymgmt_notif wlc_keymgmt_notif_t;

/* Time in seconds with reference same as wlc->pub->now */
typedef int32 wlc_keymgmt_time_t;
struct wlc_keymgmt_wsec_info {
	wlc_key_algo_mask_t		cur_algos;	/* algorithms configured */
	/* Add more fields */
};
typedef struct wlc_keymgmt_wsec_info wlc_keymgmt_wsec_info_t;

/* Interface definition, functions returning an int return BCME_* status
 * unless otherwise specifiied.
 */

/* Attach Key Management module */
wlc_keymgmt_t* wlc_keymgmt_attach(wlc_info_t *wlc);

/* Detach Key Management module */
void wlc_keymgmt_detach(wlc_keymgmt_t *km);

/* Reset Key Management state inclduing associated h/w state for the specified
 * BSS or SCB. If neither is specified reset all. Reset preseves the key
 * indicies and resets the algorithm for the key to CRYPTO_ALGO_NONE
 */
void wlc_keymgmt_reset(wlc_keymgmt_t *km, wlc_bsscfg_t *bsscfg,
	scb_t *scb);

/* Register for an Key Management event. Callback should check that the event
 * received matches subscription, and ignore ones that do not match.
 */
int wlc_keymgmt_event_register(wlc_keymgmt_t *km, wlc_keymgmt_event_t event,
	wlc_keymgmt_event_callback_t cb, void *cb_ctx);

/* Unregister for an Key Management event */
int wlc_keymgmt_event_unregister(wlc_keymgmt_t *km, wlc_keymgmt_event_t event,
	wlc_keymgmt_event_callback_t cb, void *cb_ctx);

/* Key lookup functions. When a Key is returned, the same call
 * provides an optional output parameter (key_info arg, can be NULL)
 * to obtain additional information about the Key
 */

/* Get (default) Key corresponding to the key ID for a BSS. Returns NULL
 * for IBSS. Multi-STA Group keys are also accessible via this call
 * using corresponding Key ID. IGTK may also be obtained.
 */
wlc_key_t* wlc_keymgmt_get_bss_key(wlc_keymgmt_t *km,
	const wlc_bsscfg_t *bsscfg, wlc_key_id_t key_id,
	wlc_key_info_t *key_info);

/* Get the TX/Primary Key for a BSS. IGTK TX Key (AP) can also
 * be requested rather than BSS TX Key.
 */
wlc_key_t* wlc_keymgmt_get_bss_tx_key(wlc_keymgmt_t *km,
	const wlc_bsscfg_t *bsscfg, wlc_key_info_t *key_info,
	wlc_key_flags_t key_flags);

/* Get TX key ID corresponding for a BSS, or IGTK */
wlc_key_id_t wlc_keymgmt_get_bss_tx_key_id(wlc_keymgmt_t *km,
	const wlc_bsscfg_t *bsscfg, wlc_key_flags_t key_flags);

#ifdef WL_GTK_CLASSID
wlc_key_t *
wlc_keymgmt_get_bss_key_classid(wlc_keymgmt_t *km, const wlc_bsscfg_t *bsscfg,
	wlc_key_id_t key_id, uint16 classid, wlc_key_info_t *key_info);
bool km_bss_classid_is_enabled(wlc_info_t *wlc, wlc_bsscfg_t *bsscfg);
uint16 wlc_keymgmt_get_scb_classid(wlc_keymgmt_t *km, scb_t *scb);
int wlc_keymgmt_set_scb_classid(wlc_keymgmt_t *km,
	wlc_bsscfg_t *bsscfg, wl_wsec_scb_classid_t *scb_classid);
#endif /* WL_GTK_CLASSID */

/* Get the BSS key algorithm */
wlc_key_algo_t wlc_keymgmt_get_bss_key_algo(wlc_keymgmt_t *km,
	const wlc_bsscfg_t *bsscfg, wlc_key_flags_t key_flags);

/* Get the Key for the SCB - ID 0 for primary Key, 0..3 for group keys.
 * IBSS peer group keys or BSS group keys for the SCB are selected by using
 * the WLC_KEY_FLAG_GROUP or WLC_KEY_FLAG_IBSS_PEER_GROUP flag
 * respectively. An SCB may have multiple pairwise keys
 * each with a different key ID
 */
wlc_key_t* wlc_keymgmt_get_scb_key(wlc_keymgmt_t *km, scb_t *scb,
	wlc_key_id_t key_id, wlc_key_flags_t flags, wlc_key_info_t *key_info);

/* Get the key for any generic tx case, given the scb */
wlc_key_t* wlc_keymgmt_get_tx_key(wlc_keymgmt_t *km, scb_t *scb,
	wlc_bsscfg_t *bsscfg, wlc_key_info_t *key_info);

/* M4 Rx on AP: promote a pending SW-only pairwise key (installed at M3 Tx) to
 * a HW key. Returns TRUE if a pending SW key was found and promoted.
 */
bool wlc_keymgmt_m4_rx_upgrade(wlc_keymgmt_t *km, wlc_bsscfg_t *bsscfg, scb_t *scb);

/* get the amt index reserved for scb; allocate it if necessary;
 * return valid amt index or BCM error status (negative)
 */
int wlc_keymgmt_get_scb_amt_idx(wlc_keymgmt_t *km, scb_t *scb);

void wlc_keymgmt_restore_scb_amt_entry(wlc_keymgmt_t *km, scb_t *scb);

int wlc_keymgmt_alloc_amt(wlc_keymgmt_t *km);
void wlc_keymgmt_free_amt(wlc_keymgmt_t *km, int *amt_idx);
void wlc_keymgmt_amt_reserve(wlc_keymgmt_t *km,
	uint8 amt_idx, size_t count, bool reserve);

/* Get the key based on a peer (SCB) address. This also allows selection
 * of IBSS peer Group Keys. If the address matches BSSID for the BSS
 * or is NULL, the TX (default) Key for the BSS is returned.
 */
wlc_key_t* wlc_keymgmt_get_key_by_addr(wlc_keymgmt_t *km,
	wlc_bsscfg_t *bsscfg, const struct ether_addr *addr,
	wlc_key_flags_t flags, wlc_key_info_t *key_info);

/* Get the key corresponding to a key index */
wlc_key_t* wlc_keymgmt_get_key(wlc_keymgmt_t *km,
	wlc_key_index_t key_index, wlc_key_info_t *key_info);

int wlc_keymgmt_km_scb_reset(wlc_keymgmt_t *km, scb_t *scb);
/* End Key  lookup functions */

/* Set TX key ID for a BSS to that corresponding to the key ID. note that
 * his may be set on a  STA for gtk/igtk, although is not valid for TX.
 * that is controlled by WLC_KEY_FLAG_TX
 */
int wlc_keymgmt_set_bss_tx_key_id(wlc_keymgmt_t *km,
	wlc_bsscfg_t *bsscfg, wlc_key_id_t key_id, bool igtk);

/* Receive a notification and handle it */
void wlc_keymgmt_notify(wlc_keymgmt_t *km, wlc_keymgmt_notif_t notif,
	wlc_bsscfg_t *bsscfg, scb_t *scb, wlc_key_t *key, void *pkt);

/* Check if TKIP Countermeasures are enabled, and return whether they are active */
bool wlc_keymgmt_tkip_cm_enabled(wlc_keymgmt_t *km, const wlc_bsscfg_t *bsscfg);

/* enable or disable tkip countermeasures. No effect if already enabled */
void wlc_keymgmt_tkip_set_cm(wlc_keymgmt_t *km, wlc_bsscfg_t *bsscfg, bool enable);

/* Returns whether B4/M4 Key buffering for is enabled for a BSS */
bool wlc_keymgmt_b4m4_enabled(wlc_keymgmt_t *km, wlc_bsscfg_t *bsscfg);

/* Returns the corresponding wlc, bsscfg, scb. if key is shared between
 * scb's across multiple bands, one of the scbs is returned.
 */
wlc_info_t *wlc_keymgmt_get_wlc(wlc_keymgmt_t *km);
wlc_bsscfg_t *wlc_keymgmt_get_bsscfg(wlc_keymgmt_t *km,
	wlc_key_index_t key_idx);

scb_t *wlc_keymgmt_get_scb(wlc_keymgmt_t *km,
	wlc_key_index_t key_idx);

/* Map key algo to h/w algo. This mapping depends on corerev */
wlc_key_hw_algo_t wlc_keymgmt_algo_to_hw_algo(wlc_keymgmt_t *km,
	wlc_key_algo_t algo);

/* utility -  rx frame support */
int wlc_keymgmt_recvdata(wlc_keymgmt_t *km, wlc_frminfo_t *f);

void wlc_keymgmt_adjust_iv_len(wlc_info_t *wlc, struct scb *scb, wlc_frminfo_t *f);

#if defined(BCMDBG) || defined(WLMSG_WSEC) || defined(TESTBED_AP_11BE)

/* Get event name */
const char* wlc_keymgmt_event_name(wlc_keymgmt_event_t event);

/* get notification name */
const char* wlc_keymgmt_notif_name(wlc_keymgmt_notif_t notif);

/* get algo names */
const char *wlc_keymgmt_get_algo_name(wlc_keymgmt_t *km, wlc_key_algo_t algo);
const char *wlc_keymgmt_get_hw_algo_name(wlc_keymgmt_t *km, wlc_key_hw_algo_t algo, int mode);

#endif

#ifdef BRCMAPIVTW
/* ivtw support */
int wlc_keymgmt_ivtw_enable(wlc_keymgmt_t *km, scb_t *scb, bool enable);
void wlc_keymgmt_set_ivtw_twsize(wlc_keymgmt_t *km, scb_t *scb, uint8 tid, uint16 wsize);
#endif /* BRCMAPIVTW */
#if defined(ACKSUPR_MAC_FILTER) || defined(WL_CCA_STATS_MESH)
bool wlc_keymgmt_amt_idx_isset(wlc_keymgmt_t *km, int amt_idx);
#endif /* ACKSUPR_MAC_FILTER || WL_CCA_STATS_MESH */
int wlc_keymgmt_wsec(wlc_info_t *wlc, wlc_bsscfg_t *bsscfg, uint32 val);
int wlc_keymgmt_get_cur_wsec_algo(wlc_keymgmt_t *km, wlc_bsscfg_t *bsscfg,
	uint32 key_size, wlc_key_algo_t *key_algo);
void wlc_keymgmt_get_wsec_info(wlc_keymgmt_t *km, wlc_bsscfg_t *bsscfg,
	wlc_keymgmt_wsec_info_t * wsec_info);
uint16 wlc_keymgmt_get_kdk_len(wlc_keymgmt_t *km, wlc_bsscfg_t *bsscfg,
	const struct ether_addr *peer_addr);
kdk_hash_type_t wlc_keymgmt_get_kdk_hash_type(wlc_keymgmt_t *km, wlc_bsscfg_t *bsscfg,
	const struct ether_addr *peer_addr);
int wlc_keymgmt_get_kdk(wlc_keymgmt_t *km, wlc_bsscfg_t *bsscfg,
	const struct ether_addr *peer_addr, uint8 *kdk);
int wlc_keymgmt_set_kdk(wlc_keymgmt_t *km, struct ether_addr *peer_addr,
	kdk_hash_type_t kdk_hash_type, const uint8 *kdk, uint16 kdk_len);
int wlc_keymgmt_rsno_sel(wlc_info_t *wlc, wlc_bsscfg_t *bsscfg, uint8 val);
#ifdef WL_MRSNO
int wlc_keymgmt_wsec_rsno(wlc_info_t *wlc, wlc_bsscfg_t *bsscfg, uint32 val);
int wlc_keymgmt_wsec_rsno_plus(wlc_info_t *wlc, wlc_bsscfg_t *bsscfg, uint32 val);
#endif /* WL_MRSNO */
#ifdef WLCFP
union d11txhdr;
extern void key_aes_tx_mpdu_fast(wlc_key_t *key, void *pkt, uint8 *body,
	union d11txhdr *txd);
#endif

#ifdef WL_KEY_CACHE
extern bool km_hkc_should_cache(wlc_keymgmt_t *km, wlc_key_t *key);
extern int km_hkc_key_cache(wlc_keymgmt_t *km, wlc_key_t *key);
extern int km_hkc_key_soft(wlc_keymgmt_t *km, int key_index);
#if defined(BCMDBG) || defined(MFP_TEST)
extern void km_hkc_sw_enc_start(wlc_keymgmt_t *km, uint32 *startTime);
extern void km_hkc_sw_enc_stop(wlc_keymgmt_t *km, uint32 startTime);
extern void km_hkc_sw_dec_start(wlc_keymgmt_t *km, uint32 *startTime);
extern void km_hkc_sw_dec_stop(wlc_keymgmt_t *km, uint32 startTime);
#endif /* BCMDBG */
#endif /* WL_KEY_CACHE */

#ifdef WL_EAP_REKEY_WAR
bool wlc_keymgmt_in_rekey(wlc_keymgmt_t *km);
void wlc_keymgmt_set_rekey(wlc_keymgmt_t *km, bool in_rekey);
#endif /* WL_EAP_REKEY_WAR */

int BCMWATCHDOG(wlc_keymgmt_get_scb_amt_idx_only)(wlc_keymgmt_t *km, scb_t *scb, bool alloc);
int wlc_keymgmt_scb_amt_release(wlc_keymgmt_t *km, scb_t *scb);
#ifdef WL_MLO
int wlc_keymgmt_reserve_amt_idx_for_mlo_scb(wlc_keymgmt_t *km, scb_t *scb, int amt_idx);
int wlc_keymgmt_reserve_amt_idx_for_dummy_linkmem(wlc_keymgmt_t *km, struct ether_addr *mld_addr,
	int amt_idx, bool reserve);
#endif /* WL_MLO */

#ifdef WL_PASN
int wlc_keymgmt_set_pasn_key_idle_time(wlc_keymgmt_t *km, uint32 pasn_key_idle_sec);
#endif

#endif /* _wlc_keymgmt_h_ */
