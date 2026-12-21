/*
 * Linux cfg80211 driver
 *
 * Copyright (C) 2026, Broadcom. All Rights Reserved.
 *
 * Permission to use, copy, modify, and/or distribute this software for any
 * purpose with or without fee is hereby granted, provided that the above
 * copyright notice and this permission notice appear in all copies.
 *
 * THE SOFTWARE IS PROVIDED "AS IS" AND THE AUTHOR DISCLAIMS ALL WARRANTIES
 * WITH REGARD TO THIS SOFTWARE INCLUDING ALL IMPLIED WARRANTIES OF
 * MERCHANTABILITY AND FITNESS. IN NO EVENT SHALL THE AUTHOR BE LIABLE FOR ANY
 * SPECIAL, DIRECT, INDIRECT, OR CONSEQUENTIAL DAMAGES OR ANY DAMAGES
 * WHATSOEVER RESULTING FROM LOSS OF USE, DATA OR PROFITS, WHETHER IN AN ACTION
 * OF CONTRACT, NEGLIGENCE OR OTHER TORTIOUS ACTION, ARISING OUT OF OR IN
 * CONNECTION WITH THE USE OR PERFORMANCE OF THIS SOFTWARE.
 *
 *
 * <<Broadcom-WL-IPTag/Open:>>
 *
 * $Id: wl_cfg80211.h 880711 2026-10-16 07:35:17Z $
 */

/**
 * Older Linux versions support the 'iw' interface, more recent ones the 'cfg80211' interface.
 */

#ifndef _wl_cfg80211_h_
#define _wl_cfg80211_h_

#include <linux/wireless.h>
#include <typedefs.h>
#include <ethernet.h>
#include <linux/wireless.h>
#include <net/cfg80211.h>
#include <linux/rfkill.h>

#include <wlc_types.h>
#if !defined(BCMDONGLEHOST)
#include "wlc_pub.h"
#endif /* BCMDONGLEHOST */
#include <bcmtlv.h>
#include <wlioctl.h>
#include <wl_cfgp2p.h>
struct wl_conf;
struct wl_iface;
struct bcm_cfg80211;
struct wl_security;
struct wl_ibss;

#if defined(IL_BIGENDIAN)
#include <bcmendian.h>
#define htod32(i) bcmswap32(i)
#define htod16(i) bcmswap16(i)
#define dtoh64(i) bcmswap64(i)
#define dtoh32(i) bcmswap32(i)
#define dtoh16(i) bcmswap16(i)
#define htodchanspec(i) htod16(i)
#define dtohchanspec(i) dtoh16(i)
#define htodenum(i) ((sizeof(i) == 4) ? htod32(i) : ((sizeof(i) == 2) ? htod16(i) : i))
#define dtohenum(i) ((sizeof(i) == 4) ? dtoh32(i) : ((sizeof(i) == 2) ? htod16(i) : i))
#else
#define htod32(i) (i)
#define htod16(i) (i)
#define dtoh64(i) (i)
#define dtoh32(i) (i)
#define dtoh16(i) (i)
#define htodchanspec(i) (i)
#define dtohchanspec(i) (i)
#define htodenum(i) (i)
#define dtohenum(i) (i)
#endif /* IL_BIGENDIAN */

#if !defined(BCMDONGLEHOST)
#ifdef ntoh32
#undef ntoh32
#endif
#ifdef ntoh16
#undef ntoh16
#endif
#ifdef htod32
#undef htod32
#endif
#ifdef htod16
#undef htod16
#endif
#define ntoh32(i) (i)
#define ntoh16(i) (i)
#define htod32(i) (i)
#define htod16(i) (i)
#define DNGL_FUNC(func, parameters)
#else
#define DNGL_FUNC(func, parameters) func parameters
#define COEX_DHCP

#endif /* defined(BCMDONGLEHOST) */

#define WL_DBG_NONE	0
#define WL_DBG_P2P_ACTION	(1 << 5)
#define WL_DBG_TRACE	(1 << 4)
#define WL_DBG_SCAN	(1 << 3)
#define WL_DBG_DBG	(1 << 2)
#define WL_DBG_INFO	(1 << 1)
#define WL_DBG_ERR	(1 << 0)

#ifdef DHD_LOG_DUMP
extern void dhd_log_dump_write(int type, const char *fmt, ...);
extern char *dhd_log_dump_get_timestamp(void);
#ifndef _DHD_LOG_DUMP_DEFINITIONS_
#define DLD_BUF_TYPE_GENERAL    0
#define DLD_BUF_TYPE_SPECIAL    1
#define DHD_LOG_DUMP_WRITE(fmt, ...)	\
	dhd_log_dump_write(DLD_BUF_TYPE_GENERAL, "[%s] %s " fmt, \
		dhd_log_dump_get_timestamp(), __func__, ##__VA_ARGS__)
#define DHD_LOG_DUMP_WRITE_EX(fmt, ...)	\
	dhd_log_dump_write(DLD_BUF_TYPE_SPECIAL, "[%s] %s " fmt, \
		dhd_log_dump_get_timestamp(), __func__, ##__VA_ARGS__)
#endif /* !_DHD_LOG_DUMP_DEFINITIONS_ */
#endif /* DHD_LOG_DUMP */

/* 0 invalidates all debug messages.  default is 1 */
#define WL_DBG_LEVEL 0xFF

#define cfg80211_err_print(fmt, ...)	\
	pr_err("(CFG80211 ERROR) %s: " fmt, __func__, ##__VA_ARGS__)

#define cfg80211_info_print(fmt, ...)	\
	pr_info("(CFG80211 INFO) %s: " fmt, __func__, ##__VA_ARGS__)

#define cfg80211_scan_print(fmt, ...)	\
	pr_info("(CFG80211 SCAN) %s: " fmt, __func__, ##__VA_ARGS__)

#define cfg80211_trace_print(fmt, ...)	\
	pr_info("(CFG80211 TRACE) %s: " fmt, __func__, ##__VA_ARGS__)

#define cfg80211_debug_print(fmt, ...)	\
	pr_debug("(CFG80211 DEBUG) %s: " fmt, __func__, ##__VA_ARGS__)

#if defined(DHD_DEBUG)
#ifdef DHD_LOG_DUMP
#define	WL_ERR(args)	\
do {	\
	if (wl_dbg_level & WL_DBG_ERR) {	\
		cfg80211_err_print args;	\
		DHD_LOG_DUMP_WRITE args;	\
	}	\
} while (0)
#define	WL_ERR_MEM(args)	\
do {	\
	if (wl_dbg_level & WL_DBG_ERR) {	\
		DHD_LOG_DUMP_WRITE args;	\
	}	\
} while (0)
#define	WL_ERR_EX(args)	\
do {	\
	if (wl_dbg_level & WL_DBG_ERR) {	\
		cfg80211_err_print args;	\
		DHD_LOG_DUMP_WRITE_EX args;	\
	}	\
} while (0)
#else
#define	WL_ERR(args)	\
do {	\
	if (wl_dbg_level & WL_DBG_ERR) {	\
		cfg80211_err_print args;	\
		}	\
} while (0)
#define WL_ERR_MEM(args) WL_ERR(args)
#define WL_ERR_EX(args) WL_ERR(args)
#endif /* DHD_LOG_DUMP */
#else /* defined(DHD_DEBUG) */
#define	WL_ERR(args)	\
do {	\
	if ((wl_dbg_level & WL_DBG_ERR) && net_ratelimit()) {	\
		cfg80211_err_print args;	\
	}	\
} while (0)
#define WL_ERR_MEM(args) WL_ERR(args)
#define WL_ERR_EX(args) WL_ERR(args)
#endif /* defined(DHD_DEBUG) */

#ifdef WL_INFORM
#undef WL_INFORM
#endif

#define	WL_INFORM(args)	\
do {	\
	if (wl_dbg_level & WL_DBG_INFO) {	\
		cfg80211_info_print args;	\
	}	\
} while (0)

#ifdef WL_SCAN
#undef WL_SCAN
#endif
#define	WL_SCAN(args)	\
do {	\
	if (wl_dbg_level & WL_DBG_SCAN) {	\
		cfg80211_scan_print args;	\
	}	\
} while (0)
#ifdef WL_TRACE
#undef WL_TRACE
#endif
#define	WL_TRACE(args)	\
do {	\
	if (wl_dbg_level & WL_DBG_TRACE) {	\
		cfg80211_trace_print args;	\
	}	\
} while (0)
#if (WL_DBG_LEVEL > 0)
#define	WL_DBG(args)	\
do {	\
	if (wl_dbg_level & WL_DBG_DBG) {	\
		cfg80211_debug_print args;	\
	}	\
} while (0)
#else				/* !(WL_DBG_LEVEL > 0) */
#define WL_DBG(args)	do {} while (0)
#endif				/* (WL_DBG_LEVEL > 0) */
#define WL_SD(x)	do {} while (0)

#define WL_SCAN_RETRY_MAX	3
#define WL_NUM_PMKIDS_MAX	MAXPMKID
#define WL_SCAN_BUF_MAX		(1024 * 8)
#define WL_SCAN_IE_LEN_MAX      2048
#define WL_BSS_INFO_MAX		3072
#define WL_TLV_INFO_MAX		WL_BSS_INFO_MAX
#define WL_IOCTL_LEN_MAX	2048
#define WL_EXTRA_BUF_MAX	4096
#define WL_AP_MAX		256
#define WL_FILE_NAME_MAX	256
#define WL_DWELL_TIME		200
#define WL_MED_DWELL_TIME	400
#define WL_MIN_DWELL_TIME	100
#define WL_LONG_DWELL_TIME	1000
#define IFACE_MAX_CNT		16
#define WL_SCAN_CONNECT_DWELL_TIME_MS		119
#define WL_SCAN_JOIN_PROBE_INTERVAL_MS		20
#define WL_SCAN_JOIN_ACTIVE_DWELL_TIME_MS	WL_SCAN_CONNECT_DWELL_TIME_MS
#define WL_SCAN_JOIN_PASSIVE_DWELL_TIME_MS	WL_SCAN_CONNECT_DWELL_TIME_MS
#define WL_AF_TX_MAX_RETRY	5
#define WL_DPP_AF_ARRAY_SIZE	7
#define WL_DPP_AF_OFF_CHAN_DWELL_TIME	10000 /* ms */
#define WL_DPP_AF_RETRY_DWELL_TIME	50

#define WL_AF_SEARCH_TIME_MAX		450
#define WL_AF_TX_EXTRA_TIME_MAX		200

#define WL_SCAN_TIMER_INTERVAL_MS	10000 /* Scan timeout */
#define WL_CHANNEL_SYNC_RETRY	5
#define WL_INVALID		-1

/* Bring down SCB Timeout to 20secs from 60secs default */
#ifndef WL_SCB_TIMEOUT
#define WL_SCB_TIMEOUT	20
#endif

#ifndef WL_SCB_ACTIVITY_TIME
#define WL_SCB_ACTIVITY_TIME	5
#endif

#ifndef WL_SCB_MAX_PROBE
#define WL_SCB_MAX_PROBE	3
#endif

#ifndef WL_MIN_PSPRETEND_THRESHOLD
#define WL_MIN_PSPRETEND_THRESHOLD	2
#endif

/* Cipher suites */
#ifndef WLAN_CIPHER_SUITE_PMK
#define WLAN_CIPHER_SUITE_PMK		0x00904C00
#endif /* WLAN_CIPHER_SUITE_PMK */

#ifndef WLAN_AKM_SUITE_FT_8021X
#define WLAN_AKM_SUITE_FT_8021X		0x000FAC03
#endif /* WLAN_AKM_SUITE_FT_8021X */

#ifndef WLAN_AKM_SUITE_SAE_SHA256
#define WLAN_AKM_SUITE_SAE_SHA256	0x08AC0F00
#endif /* WLAN_AKM_SUITE_SAE_SHA256 */
#define WLAN_AKM_SUITE_SAE_FBT		0x09AC0F00

#ifndef WLAN_AKM_SUITE_FT_PSK
#define WLAN_AKM_SUITE_FT_PSK		0x000FAC04
#endif /* WLAN_AKM_SUITE_FT_PSK */

#ifndef WLAN_AKM_SUITE_FILS_SHA256
#define WLAN_AKM_SUITE_FILS_SHA256     0x000FAC0E
#define WLAN_AKM_SUITE_FILS_SHA384     0x000FAC0F
#define WLAN_AKM_SUITE_FT_FILS_SHA256  0x000FAC10
#define WLAN_AKM_SUITE_FT_FILS_SHA384  0x000FAC11
#endif /* WLAN_AKM_SUITE_FILS_SHA256 */

#ifndef WLAN_AKM_SUITE_SAE_EXT
#define WLAN_AKM_SUITE_SAE_EXT	       0x000FAC18
#define WLAN_AKM_SUITE_FT_OVER_SAE_EXT 0x000FAC19
#endif /* WLAN_AKM_SUITE_SAE_EXT */

#ifndef WLAN_AKM_SUITE_PASN
#define WLAN_AKM_SUITE_PASN		0x000FAC15
#endif /* WLAN_AKM_SUITE_PASN */

#define MIN_FREQ_5G 5180 /* Min 5G frequency value */
#define MAX_FREQ_5G 5885 /* Max 5G frequency value */
#define MIN_FREQ_6G 5935 /* Min 6G frequency value */
#ifdef WLFCC7G
#define MAX_FREQ_6G 7225 /* Max 6G frequency value */
#else
#define MAX_FREQ_6G 7125 /* Max 6G frequency value */
#endif /* WLFCC7G */
#define MAX_FREQ_2G 2484 /* Max 2G frequency value */
#define WL_INVBAND 0xFFFFu /* Invalid band */

#define CRYPTO_PARAMS_PN_IV_LEN 6

/*
 * BRCM local.
 * Use a high number that's unlikely to clash with linux upstream for a while until we can
 * submit these changes to the community.
*/
#define NL80211_FEATURE_FW_4WAY_HANDSHAKE (1<<31)

/* SCAN_SUPPRESS timer values in ms */
#define WL_SCAN_SUPPRESS_TIMEOUT 31000 /* default Framwork DHCP timeout is 30 sec */
#define WL_SCAN_SUPPRESS_RETRY 3000

#define WL_PM_ENABLE_TIMEOUT 10000

#define IBSS_COALESCE_DEFAULT 1
#define IBSS_INITIAL_SCAN_ALLOWED_DEFAULT 1

#if defined(CONFIG_BCM_KF_NL80211_6G_BAND_SUPPORT) || LINUX_VERSION_CODE >= \
	KERNEL_VERSION(5, 4, 0)
#define KERNEL_SUPPORTS_6GHZ
#endif

#if (LINUX_VERSION_CODE >= KERNEL_VERSION(4, 7, 0))
/* Newer kernels use defines from nl80211.h */
#define IEEE80211_BAND_2GHZ	NL80211_BAND_2GHZ
#define IEEE80211_BAND_5GHZ	NL80211_BAND_5GHZ
#ifdef KERNEL_SUPPORTS_6GHZ
#define IEEE80211_BAND_6GHZ	NL80211_BAND_6GHZ
#endif /* KERNEL_SUPPORTS_6GHZ */
#define IEEE80211_NUM_BANDS	NUM_NL80211_BANDS
#endif /* LINUX_VER >= 4.7 */

#ifdef RDKB_ONE_WIFI
#define USR_BCN_TIM_TMP		"\x05\x04\x00\x01\x00\x00"
#define USR_BCN_TIM_TMP_LEN	6
#endif /* RDKB_ONE_WIFI */

#if (defined(BCM_ROUTER) && (LINUX_VERSION_CODE >= KERNEL_VERSION(5, 15, 25))) || \
	(LINUX_VERSION_CODE >= KERNEL_VERSION(5, 18, 0))
#define KERNEL_SUPPORTS_EHT
#endif /* BCM_ROUTER && LINUX_VER >= 5.15.25 || LINUX_VER >= 5.18 */

/* driver status */
enum wl_status {
	WL_STATUS_READY = 0,
	WL_STATUS_SCANNING,
	WL_STATUS_SCAN_ABORTING,
	WL_STATUS_CONNECTING,
	WL_STATUS_CONNECTED,
	WL_STATUS_DISCONNECTING,
	WL_STATUS_AP_CREATING,
	WL_STATUS_AP_CREATED,
	/* whole sending action frame procedure:
	 * includes a) 'finding common channel' for public action request frame
	 * and b) 'sending af via 'actframe' iovar'
	 */
	WL_STATUS_SENDING_ACT_FRM,
	/* find a peer to go to a common channel before sending public action req frame */
	WL_STATUS_FINDING_COMMON_CHANNEL,
	/* waiting for next af to sync time of supplicant.
	 * it includes SENDING_ACT_FRM and WAITING_NEXT_ACT_FRM_LISTEN
	 */
	WL_STATUS_WAITING_NEXT_ACT_FRM,
	/* it will be set when upper layer requests listen and succeed in setting listen mode.
	 * if set, other scan request can abort current listen state
	 */
	WL_STATUS_REMAINING_ON_CHANNEL,
	WL_STATUS_NESTED_CONNECT
};

typedef enum wl_interface_state {
	WL_IF_CREATE_REQ,
	WL_IF_CREATE_DONE,
	WL_IF_DELETE_REQ,
	WL_IF_DELETE_DONE,
	WL_IF_CHANGE_REQ,
	WL_IF_CHANGE_DONE,
	WL_IF_STATE_MAX,	/* Retain as last one */
} wl_interface_state_t;

/* wi-fi mode */
enum wl_mode {
	WL_MODE_BSS,
	WL_MODE_IBSS,
	WL_MODE_AP,
	WL_MODE_UNUSED,
	WL_MODE_WDS
};

/* driver profile list */
enum wl_prof_list {
	WL_PROF_MODE,
	WL_PROF_SSID,
	WL_PROF_SEC,
	WL_PROF_IBSS,
	WL_PROF_CHAN,
	WL_PROF_BSSID,
	WL_PROF_ACT,
	WL_PROF_BEACONINT,
	WL_PROF_DTIMPERIOD
};

/* donlge escan state */
enum wl_escan_state {
	WL_ESCAN_STATE_IDLE,
	WL_ESCAN_STATE_SCANING
};
/* fw downloading status */
enum wl_fw_status {
	WL_FW_LOADING_DONE,
	WL_NVRAM_LOADING_DONE
};

enum wl_management_type {
	WL_BEACON = 0x1,
	WL_PROBE_RESP = 0x2,
	WL_ASSOC_RESP = 0x4
};

enum wl_pm_workq_act_type {
	WL_PM_WORKQ_SHORT,
	WL_PM_WORKQ_LONG,
	WL_PM_WORKQ_DEL
};

/* beacon / probe_response */
struct beacon_proberesp {
	__le64 timestamp;
	__le16 beacon_int;
	__le16 capab_info;
	u8 variable[0];
} __attribute__ ((packed));

/* driver configuration */
struct wl_conf {
	u32 frag_threshold;
	u32 rts_threshold;
	u32 retry_short;
	u32 retry_long;
	s32 tx_power;
	struct ieee80211_channel channel;
};

typedef s32(*EVENT_HANDLER) (struct bcm_cfg80211 *cfg, bcm_struct_cfgdev *cfgdev,
				const wl_event_msg_t *e, void *data);

/* bss inform structure for cfg80211 interface */
struct wl_cfg80211_bss_info {
	u16 band;
	u16 channel;
	s16 rssi;
	u16 frame_len;
	u8 frame_buf[1];
};

/* basic structure of scan request */
struct wl_scan_req {
	struct wlc_ssid ssid;
};

/* basic structure of information element */
struct wl_ie {
	u16 offset;
	u8 buf[WL_TLV_INFO_MAX];
};

/* event queue for cfg80211 main event */
struct wl_event_q {
	struct list_head eq_list;
	u32 etype;
	wl_event_msg_t emsg;
	s8 edata[1];
};

/* security information with currently associated ap */
struct wl_security {
	u32 wpa_versions;
	u32 auth_type;
	u32 cipher_pairwise;
	u32 cipher_group;
	u32 wpa_auth;
	u32 auth_assoc_res_status;
};

/* ibss information for currently joined ibss network */
struct wl_ibss {
	u8 beacon_interval;	/* in millisecond */
	u8 atim;		/* in millisecond */
	s8 join_only;
	u8 band;
	u8 channel;
};

typedef struct wl_bss_vndr_ies {
	u8  probe_req_ie[VNDR_IES_BUF_LEN];
	u8  probe_res_ie[VNDR_IES_MAX_BUF_LEN];
	u8  assoc_req_ie[VNDR_IES_BUF_LEN];
	u8  assoc_res_ie[VNDR_IES_BUF_LEN];
	u8  beacon_ie[VNDR_IES_MAX_BUF_LEN];
	u32 probe_req_ie_len;
	u32 probe_res_ie_len;
	u32 assoc_req_ie_len;
	u32 assoc_res_ie_len;
	u32 beacon_ie_len;
} wl_bss_vndr_ies_t;

typedef struct wl_cfgbss {
	u8 *wpa_ie;
	u8 *rsn_ie;
	u8 *wps_ie;
	u8 *fils_ind_ie;
	bool security_mode;
	struct wl_bss_vndr_ies ies;	/* Common for STA, P2P GC, GO, AP, P2P Disc Interface */
} wl_cfgbss_t;

/* cfg driver profile */
struct wl_profile {
	u32 mode;
	chanspec_t chspec;
	struct wlc_ssid ssid;
	struct wl_security sec;
	struct wl_ibss ibss;
	u8 bssid[ETHER_ADDR_LEN];
	u16 beacon_interval;
	u8 dtim_period;
	bool active;
};

struct net_info {
	struct net_device *ndev;
	struct wireless_dev *wdev;
	struct wl_profile profile;
	s32 mode;
	s32 roam_off;
	unsigned long sme_state;
	bool pm_restore : 1;
	bool pm_block : 1;
	bool bss_up : 1;	/* cached BSS up state; updated from WLC_E_IF_BSSCFG_UP/DOWN */
	s32 pm;
	s32 bssidx;
	wl_cfgbss_t bss;
	u8 ifidx;
	struct list_head list; /* list of all net_info structure */
};

/* association inform */
#define MAX_REQ_LINE 1024u
struct wl_connect_info {
	u8 req_ie[MAX_REQ_LINE];
	u32 req_ie_len;
	u8 resp_ie[MAX_REQ_LINE];
	u32 resp_ie_len;
};

/* wpa2 pmk list */
struct wl_pmk_list {
	pmkid_list_t pmkids;
	pmkid_t foo[MAXPMKID - 1];
};

struct bss_tm_req {
	u8 category;
	u8 action; /* 7 */
	u8 dialog_token;
	u8 req_mode;
	u16 disassoc_timer;
	u8 validity_interval;
	/* BSS Termination Duration (optional),
	* Session Information URL (optional),
	* BSS Transition Candidate List
	* Entries
	*/
	u8 variable[];
};

#define ESCAN_BUF_SIZE (128 * 1024)

struct escan_info {
	u32 escan_state;
	u8 escan_buf[ESCAN_BUF_SIZE];
	struct wiphy *wiphy;
	struct net_device *ndev;
};

#if defined(STB) && !defined(STBAP)
enum wl_cfg80211_power_state {
	WL_CFG80211_SUSPEND_DONE,
	WL_CFG80211_RESUME_DONE
};
#endif /* STB && STBAP */

struct afx_hdl {
	wl_af_params_t *pending_tx_act_frm;
	struct ether_addr	tx_dst_addr;
	struct net_device *dev;
	struct work_struct work;
	s32 bssidx;
	u32 retry;
	s32 peer_chan;
	s32 peer_listen_chan; /* search channel: configured by upper layer */
	s32 my_listen_chan;	/* listen chanel: extract it from prb req or gon req */
	bool is_listen;
	bool ack_recv;
	bool is_active;
};

struct parsed_ies {
	const wpa_ie_fixed_t *wps_ie;
	u32 wps_ie_len;
	const wpa_ie_fixed_t *wpa_ie;
	u32 wpa_ie_len;
	const bcm_tlv_t *wpa2_ie;
	u32 wpa2_ie_len;
	const bcm_tlv_t *fils_ind_ie;
	u32 fils_ind_ie_len;
#if defined(WLFBT)
	const bcm_tlv_t *md_ie;
	u32 md_ie_len;
	const bcm_tlv_t *ft_ie;
	u32 ft_ie_len;
#endif /* WLFBT */
	const bcm_tlv_t *osen_ie;
	u32 osen_ie_len;
	const bcm_tlv_t *rsnxe_ie;
	u32 rsnxe_ie_len;
	const bcm_tlv_t *ext_sup_rates_ie;
	u32 ext_sup_rates_ie_len;
	const bcm_tlv_t *ext_cap_ie;
	u32 ext_cap_ie_len;
#ifdef WL_MRSNO
	bcm_tlv_t *rsne_override_ie;
	bcm_tlv_t *rsnxe_override_ie;
	bcm_tlv_t *rsne_override_plus_ie;
#endif /* WL_MRSNO */
#if defined(RDKB_ONE_WIFI)
	const bcm_tlv_t *uhr_cap_ie;
	const bcm_tlv_t *rrm_cap_ie;
	u32 rrm_cap_ie_len;
	const bcm_tlv_t *eht_cap_ie;
	const bcm_tlv_t *vht_cap_ie;
	const bcm_tlv_t *ht_cap_ie;
	const bcm_tlv_t *he_cap_ie;
#ifdef WL11U
	const bcm_tlv_t *iw_ie;
	const bcm_tlv_t *rc_ie;
#endif /* WL11U */
#endif /* RDKB_ONE_WIFI */
};

#ifdef WL11U
#define IW_IES_MAX_BUF_LEN	9	/* Max length of IW IE */
#define RC_IES_MAX_BUF_LEN	17	/* Max length of RC IE - upto 3 OUI */
#endif
#ifdef WLFBT
#define FBT_KEYLEN		32
#endif
#define MAX_EVENT_BUF_NUM 64
typedef struct wl_eventmsg_buf {
	u16 num;
	struct {
		u16 type;
		bool set;
	} event [MAX_EVENT_BUF_NUM];
} wl_eventmsg_buf_t;

typedef struct wl_if_event_info {
	bool valid;
	int ifidx;
	int bssidx;
	uint8 mac[ETHER_ADDR_LEN];
	char name[IFNAMSIZ+1];
	uint8 role;
} wl_if_event_info;

#ifndef BCMDONGLEHOST
struct virtual_if_info {
	s32 bssidx;
	u32 ifidx;
	struct net_device *dev;
	void *private_data;
	struct ether_addr mac_addr;
	struct mutex reg_lock;		/* for netdev registration synchronization */
	bool registered;
};
#endif

#ifndef BCMDONGLEHOST
#define BCM_CFG80211_MAGIC	0x14e4eb1b
#else
#define BCM_CFG80211_MAGIC	0x14e4eb1a
#endif

#define wl_get_cfg(_ndev)	_wl_get_cfg((_ndev), 0)

typedef struct wl_loc_info {
	bool in_progress;             /* for tracking listen in progress        */
	struct delayed_work work;     /* for taking care of listen timeout      */
	struct wireless_dev *wdev;    /* interface on which listen is requested */
} wl_loc_info_t;

#ifdef WLMLO_STA
#define WL_MLO_LINKS_MAX 4
#define INVALID_LINK_ID -1
typedef struct wl_cfg80211_mlo_bss_link_info wl_cfg80211_mlo_bss_link_info_t;
#else
#define WL_MLO_LINKS_MAX 1
#endif /* WLMLO_STA */

#ifdef RDKB_ONE_WIFI
/**< callback structure for wldev functions */
struct wldev_callbacks {
	s32 (*ioctl_entry)(struct net_device *dev, wl_ioctl_t *ioc, int cmd);
};
#endif /* RDKB_ONE_WIFI */

/**< private data of cfg80211 interface */
struct bcm_cfg80211 {
	u32 magic;
	struct wireless_dev *wdev;	/* representing cfg cfg80211 device */
	bool registered;		/* indicates associated wiphy instance is registered */

	struct wireless_dev *p2p_wdev;	/* representing cfg cfg80211 device for P2P */
	struct net_device *p2p_net;    /* reference to p2p0 interface */

	struct wl_conf *conf;
	struct cfg80211_scan_request *scan_request;	/* scan request object */
	EVENT_HANDLER evt_handler[WLC_E_LAST];
	struct list_head eq_list;	/* used for event queue */
	struct list_head net_list;     /* used for struct net_info */
	spinlock_t net_list_sync;	/* to protect scan status (and others if needed) */
	spinlock_t eq_lock;	/* for event queue synchronization */
	spinlock_t cfgdrv_lock;	/* to protect scan status (and others if needed) */
	struct completion act_frm_scan;
	struct completion iface_disable;
	struct completion wait_next_af;
	struct mutex usr_sync;	/* maily for up/down synchronization */
	struct mutex if_sync;	/* maily for iface op synchronization */
	struct mutex scan_complete;	/* serialize scan_complete call */
	wl_scan_results_t *bss_list;
	wl_scan_results_t *scan_results;

	/* scan request object for internal purpose */
	struct wl_scan_req *scan_req_int;
#ifdef RDKB_ONE_WIFI
	/* move here as inconsistent defines makes offsets variant */
	struct wldev_callbacks *wldev_cbs; /* callback functions for wldev operations */
#endif /* RDKB_ONE_WIFI */
	/* information element object for internal purpose */
	struct wl_ie ie;

	/* association information container */
	struct wl_connect_info conn_info;
	struct wl_pmk_list *pmk_list;	/* wpa2 pmk list */
	tsk_ctl_t event_tsk;		/* task of main event handler thread */
	void *pub;
	u32 iface_cnt;
	u32 channel;		/* current channel */
	chanspec_t af_sent_chspec;	/**< 20 mhz chanspec on which action frame was sent */
	/* next af subtype to cancel the remained dwell time in rx process */
	u8 next_af_subtype;
	struct escan_info escan_info;   /* escan information */
	bool active_scan;	/* current scan mode */
	bool ibss_starter;	/* indicates this sta is ibss starter */
	bool link_up;		/* link/connection up flag */

	/* indicate whether chip to support power save mode */
	bool pwr_save;
	bool roam_on;		/* on/off switch for self-roaming */
	bool scan_tried;	/* indicates if first scan attempted */
#if defined(BCMPCIE)
	bool wlfc_on;
#endif /* BCMPCIE */
	bool vsdb_mode;
#define WL_ROAM_OFF_ON_CONCURRENT	0x0001
#define WL_ROAM_REVERT_STATUS		0x0002
	u32 roam_flags;
	u8 *ioctl_buf;		/* ioctl buffer */
	struct mutex ioctl_buf_sync;
	u8 *escan_ioctl_buf;
	u8 *extra_buf;	/* maily to grab assoc information */
	struct dentry *debugfsdir;
	struct rfkill *rfkill;
	bool rf_blocked;
	struct ieee80211_channel remain_on_chan;
	enum nl80211_channel_type remain_on_chan_type;
	u64 send_action_id;
	u64 last_roc_id;
	wait_queue_head_t netif_change_event;
	wl_if_event_info if_event_info;
	struct completion send_af_done;
	struct afx_hdl *afx_hdl;
	struct p2p_info *p2p;
	void *btcoex_info;
	struct timer_list scan_timeout;   /* Timer for catch scan event timeout */
	s32(*state_notifier) (struct bcm_cfg80211 *cfg,
		struct net_info *_net_info, enum wl_status state, bool set);
	unsigned long interrested_state;
	wlc_ssid_t hostapd_ssid;
#ifdef WL11U
	bool wl11u;
#endif /* WL11U */
	bool sched_scan_running;	/* scheduled scan req status */
	u8 curr_band;
	bool scan_suppressed;
	struct mutex event_sync;	/* maily for up/down synchronization */
	bool disable_roam_event;
	struct delayed_work pm_enable_work;
	bool event_workq_init;
	struct work_struct event_work;		/* work item for event */
	struct mutex pm_sync;	/* mainly for pm work synchronization */

	vndr_ie_setbuf_t *ibss_vsie;	/* keep the VSIE for IBSS */
	int ibss_vsie_len;
	bool bss_pending_op;		/* indicate where there is a pending IF operation */
#ifdef WLFBT
	uint8 fbt_key[FBT_KEYLEN];
	uint32 fbt_mask;
#endif
	int roam_offload;
	bool down_disc_if;
#ifdef P2PLISTEN_AP_SAMECHN
	bool p2p_resp_apchn_status;
#endif /* P2PLISTEN_AP_SAMECHN */
	struct wl_wsec_key wep_key;
	bool need_wait_afrx;
#ifdef QOS_MAP_SET
	uint8	 *up_table;	/* user priority table, size is UP_TABLE_MAX */
#endif /* QOS_MAP_SET */
	bool rcc_enabled;	/* flag for Roam channel cache feature */
	u16 ap_oper_channel;
	chanspec_t ap_oper_chanspec;	/* last chanspec notified */
	uint16 escan_sync_id_cntr;
#ifdef MFP
	const uint8 *bip_pos;
#ifdef WL_MRSNO
	const uint8 *bip_pos_rsno;
	const uint8 *bip_pos_rsnop;
#endif /* WL_MRSNO */
	int mfp_mode;
#ifdef WL_MRSNO
	int mfp_mode_rsno;
	int mfp_mode_rsnop;
#endif /* WL_MRSNO */
#endif /* MFP */
	uint8 vif_count;	/* Virtual Interface count */
#ifdef WBTEXT
	struct list_head wbtext_bssid_list;
#endif /* WBTEXT */
#ifndef BCMDONGLEHOST
	struct virtual_if_info vif_info;
#endif /* BCMDONGLEHOST */
#if defined(STB) && !defined(STBAP)
	enum wl_cfg80211_power_state cfg_power_state; /* Cfg powersave state */
#endif /* STB && STBAP */
	struct wl_core_priv *wlcore;
	struct ieee80211_supported_band *bands[IEEE80211_NUM_BANDS];
	wl_extjoin_params_t *ext_join_params;
#ifdef WLMLO_STA
	uint8 mlo_bss_count;		/**< Number of MLO BSS link entries */
	wl_cfg80211_mlo_bss_link_info_t *mld_bss_list;	/**< Array of MLO BSS link information */
#endif /* WLMLO_STA */
	/* Bitmask of band ids synthesized into the wiphy by the M-STA band update.
	 * These bands are not backed by this radio and must survive __wl_update_wiphybands()
	 * unpruned. Always present and stays 0 for compile without WLMLO_STA.
	 */
	u32 mlo_synth_band_bm;
	bool extended_ops_support;
	bool scan_params_v2;
	wl_loc_info_t loc;    /* listen on channel state info */
	u8 assoclist[WLC_IOCTL_MAXLEN];
	bool pasn_auth_enable; /* pasn auth enabled */
	bool dpp_chirp_sent;
	bool dpp_priv_intro_update_sent;
	bool mlo;
};

#if defined(STRICT_GCC_WARNINGS) && defined(__GNUC__) && (__GNUC__ > 4 || (__GNUC__ == \
	4 && __GNUC_MINOR__ >= 6))
#define GCC_DIAGNOSTIC_PUSH() \
_Pragma("GCC diagnostic push") \
_Pragma("GCC diagnostic ignored \"-Wcast-qual\"")
#define GCC_DIAGNOSTIC_POP() \
_Pragma("GCC diagnostic pop")
#else
#define GCC_DIAGNOSTIC_PUSH()
#define GCC_DIAGNOSTIC_POP()
#endif /* STRICT_GCC_WARNINGS */

#define BCM_LIST_FOR_EACH_ENTRY_SAFE(pos, next, head, member) \
	list_for_each_entry_safe((pos), (next), (head), member)
extern int ioctl_version;

static inline wl_bss_info_t *next_bss(wl_scan_results_t *list, wl_bss_info_t *bss)
{
	return bss = bss ?
		(wl_bss_info_t *)((uintptr) bss + dtoh32(bss->length)) :
		(wl_bss_info_t *)list->bss_info;
}

static inline void
wl_probe_wdev_all(struct bcm_cfg80211 *cfg)
{
	struct net_info *_net_info, *next;
	unsigned long int flags;
	int idx = 0;
	spin_lock_irqsave(&cfg->net_list_sync, flags);
	GCC_DIAGNOSTIC_PUSH();
	BCM_LIST_FOR_EACH_ENTRY_SAFE(_net_info, next,
		&cfg->net_list, list) {
		WL_ERR(("%s: net_list[%d] bssidx: %d, "
			"ndev: %p, wdev: %p\n", __FUNCTION__,
			idx++, _net_info->bssidx,
			OSL_OBFUSCATE_BUF(_net_info->ndev),
			OSL_OBFUSCATE_BUF(_net_info->wdev)));
	}
	GCC_DIAGNOSTIC_POP();
	spin_unlock_irqrestore(&cfg->net_list_sync, flags);
	return;
}

static inline struct net_info *
wl_get_netinfo_by_fw_idx(struct bcm_cfg80211 *cfg, s32 bssidx, u8 ifidx)
{
	struct net_info *_net_info, *next, *info = NULL;
	unsigned long int flags;

	spin_lock_irqsave(&cfg->net_list_sync, flags);
	GCC_DIAGNOSTIC_PUSH();
	BCM_LIST_FOR_EACH_ENTRY_SAFE(_net_info, next, &cfg->net_list, list) {
		if ((bssidx >= 0) && (_net_info->bssidx == bssidx) &&
			(_net_info->ifidx == ifidx)) {
			info = _net_info;
			break;
		}
	}
	GCC_DIAGNOSTIC_POP();
	spin_unlock_irqrestore(&cfg->net_list_sync, flags);
	return info;
}

static inline void
wl_dealloc_netinfo_by_wdev(struct bcm_cfg80211 *cfg, struct wireless_dev *wdev)
{
	struct net_info *_net_info, *next;
	unsigned long int flags;

	spin_lock_irqsave(&cfg->net_list_sync, flags);
	GCC_DIAGNOSTIC_PUSH();
	BCM_LIST_FOR_EACH_ENTRY_SAFE(_net_info, next, &cfg->net_list, list) {
		if (wdev && (_net_info->wdev == wdev)) {
			wl_cfgbss_t *bss = &_net_info->bss;

			kfree(bss->wpa_ie);
			bss->wpa_ie = NULL;
			kfree(bss->rsn_ie);
			bss->rsn_ie = NULL;
			kfree(bss->wps_ie);
			bss->wps_ie = NULL;
			list_del(&_net_info->list);
			cfg->iface_cnt--;
			kfree(_net_info);
		}
	}
	GCC_DIAGNOSTIC_POP();
	spin_unlock_irqrestore(&cfg->net_list_sync, flags);
}

static inline s32
wl_alloc_netinfo(struct bcm_cfg80211 *cfg, struct net_device *ndev,
	struct wireless_dev * wdev, s32 mode, bool pm_block, u8 bssidx, u8 ifidx)
{
	struct net_info *_net_info;
	s32 err = 0;
	unsigned long int flags;

	/* Check whether there is any duplicate entry for the
	 *  same bssidx && ifidx.
	 */
	if ((_net_info = wl_get_netinfo_by_fw_idx(cfg, bssidx, ifidx))) {
		/* We have a duplicate entry for the same bssidx
		 * already present which shouldn't have been the case.
		 * Attempt recovery.
		 */
		WL_ERR(("Duplicate entry for bssidx=%d ifidx=%d present."
			" Can't add new entry\n", bssidx, ifidx));
		wl_probe_wdev_all(cfg);
#ifdef DHD_DEBUG
		ASSERT(0);
#endif /* DHD_DEBUG */
		return -EINVAL;
	}
	if (cfg->iface_cnt == IFACE_MAX_CNT)
		return -ENOMEM;
	_net_info = kzalloc(sizeof(struct net_info), GFP_KERNEL);
	if (!_net_info)
		err = -ENOMEM;
	else {
		_net_info->mode = mode;
		_net_info->ndev = ndev;
		_net_info->wdev = wdev;
		_net_info->pm_restore = 0;
		_net_info->pm = 0;
		_net_info->pm_block = pm_block;
		_net_info->roam_off = WL_INVALID;
		_net_info->bssidx = bssidx;
		_net_info->ifidx = ifidx;
		spin_lock_irqsave(&cfg->net_list_sync, flags);
		cfg->iface_cnt++;
		list_add(&_net_info->list, &cfg->net_list);
		spin_unlock_irqrestore(&cfg->net_list_sync, flags);
	}

	return err;
}

static inline void
wl_delete_all_netinfo(struct bcm_cfg80211 *cfg)
{
	struct net_info *_net_info, *next;
	unsigned long int flags;

	spin_lock_irqsave(&cfg->net_list_sync, flags);
	GCC_DIAGNOSTIC_PUSH();
	BCM_LIST_FOR_EACH_ENTRY_SAFE(_net_info, next, &cfg->net_list, list) {
		wl_cfgbss_t *bss = &_net_info->bss;

		kfree(bss->wpa_ie);
		bss->wpa_ie = NULL;
		kfree(bss->rsn_ie);
		bss->rsn_ie = NULL;
		kfree(bss->wps_ie);
		bss->wps_ie = NULL;
		kfree(bss->fils_ind_ie);
		bss->fils_ind_ie = NULL;
		list_del(&_net_info->list);
		if (_net_info->wdev)
			kfree(_net_info->wdev);
		kfree(_net_info);
	}
	cfg->iface_cnt = 0;
	GCC_DIAGNOSTIC_POP();
	spin_unlock_irqrestore(&cfg->net_list_sync, flags);
}

static inline u32
wl_get_status_all(struct bcm_cfg80211 *cfg, s32 status)

{
	struct net_info *_net_info, *next;
	u32 cnt = 0;
	unsigned long int flags;

	spin_lock_irqsave(&cfg->net_list_sync, flags);
	GCC_DIAGNOSTIC_PUSH();
	BCM_LIST_FOR_EACH_ENTRY_SAFE(_net_info, next, &cfg->net_list, list) {
		if (_net_info->ndev &&
			test_bit(status, &_net_info->sme_state))
			cnt++;
	}
	GCC_DIAGNOSTIC_POP();
	spin_unlock_irqrestore(&cfg->net_list_sync, flags);
	return cnt;
}

static inline void
wl_set_status_all(struct bcm_cfg80211 *cfg, s32 status, u32 op)
{
	struct net_info *_net_info, *next;
	unsigned long int flags;

	spin_lock_irqsave(&cfg->net_list_sync, flags);
	GCC_DIAGNOSTIC_PUSH();
	BCM_LIST_FOR_EACH_ENTRY_SAFE(_net_info, next, &cfg->net_list, list) {
		switch (op) {
			case 1:
				break; /* set all status is not allowed */
			case 2:
				/* Clear_bit before unlock to avoid UAF if
				 * wl_dealloc_netinfo_by_wdev() races after the unlock
				 */
				clear_bit(status, &_net_info->sme_state);
				spin_unlock_irqrestore(&cfg->net_list_sync, flags);
				if (cfg->state_notifier &&
					test_bit(status, &(cfg->interrested_state)))
					cfg->state_notifier(cfg, _net_info, status, false);
				return;
			case 4:
				break; /* change all status is not allowed */
			default:
				break; /* unknown operation */
		}
	}
	GCC_DIAGNOSTIC_POP();
	spin_unlock_irqrestore(&cfg->net_list_sync, flags);
}

static inline void
wl_set_status_by_netdev(struct bcm_cfg80211 *cfg, s32 status,
	struct net_device *ndev, u32 op)
{

	struct net_info *_net_info, *next;
	unsigned long int flags;

	spin_lock_irqsave(&cfg->net_list_sync, flags);
	GCC_DIAGNOSTIC_PUSH();
	BCM_LIST_FOR_EACH_ENTRY_SAFE(_net_info, next, &cfg->net_list, list) {
		if (ndev && (_net_info->ndev == ndev)) {
			switch (op) {
				case 1:
					/* Set_bit before unlock to avoid UAF */
					set_bit(status, &_net_info->sme_state);
					spin_unlock_irqrestore(&cfg->net_list_sync, flags);
					if (cfg->state_notifier &&
						test_bit(status, &(cfg->interrested_state)))
						cfg->state_notifier(cfg, _net_info, status, true);
					return;
				case 2:
					/* Clear_bit before unlock to avoid UAF */
					clear_bit(status, &_net_info->sme_state);
					spin_unlock_irqrestore(&cfg->net_list_sync, flags);
					if (cfg->state_notifier &&
						test_bit(status, &(cfg->interrested_state)))
						cfg->state_notifier(cfg, _net_info, status, false);
					return;
				case 4:
					change_bit(status, &_net_info->sme_state);
					break;
			}
		}

	}
	GCC_DIAGNOSTIC_POP();
	spin_unlock_irqrestore(&cfg->net_list_sync, flags);

}

static inline wl_cfgbss_t *
wl_get_cfgbss_by_wdev(struct bcm_cfg80211 *cfg,
	struct wireless_dev *wdev)
{
	struct net_info *_net_info, *next;
	wl_cfgbss_t *bss = NULL;
	unsigned long int flags;

	spin_lock_irqsave(&cfg->net_list_sync, flags);
	GCC_DIAGNOSTIC_PUSH();
	BCM_LIST_FOR_EACH_ENTRY_SAFE(_net_info, next, &cfg->net_list, list) {
		if (wdev && (_net_info->wdev == wdev)) {
			bss = &_net_info->bss;
			break;
		}
	}
	GCC_DIAGNOSTIC_POP();

	spin_unlock_irqrestore(&cfg->net_list_sync, flags);
	return bss;
}

static inline u32
wl_get_status_by_netdev(struct bcm_cfg80211 *cfg, s32 status,
	struct net_device *ndev)
{
	struct net_info *_net_info, *next;
	u32 stat = 0;
	unsigned long int flags;

	spin_lock_irqsave(&cfg->net_list_sync, flags);
	GCC_DIAGNOSTIC_PUSH();
	BCM_LIST_FOR_EACH_ENTRY_SAFE(_net_info, next, &cfg->net_list, list) {
		if (ndev && (_net_info->ndev == ndev)) {
			stat = test_bit(status, &_net_info->sme_state);
			break;
		}
	}
	GCC_DIAGNOSTIC_POP();
	spin_unlock_irqrestore(&cfg->net_list_sync, flags);
	return stat;
}

static inline s32
wl_get_mode_by_netdev(struct bcm_cfg80211 *cfg, struct net_device *ndev)
{
	struct net_info *_net_info, *next;
	s32 mode = -1;
	unsigned long int flags;

	spin_lock_irqsave(&cfg->net_list_sync, flags);
	GCC_DIAGNOSTIC_PUSH();
	BCM_LIST_FOR_EACH_ENTRY_SAFE(_net_info, next, &cfg->net_list, list) {
		if (ndev && (_net_info->ndev == ndev)) {
			mode = _net_info->mode;
			break;
		}
	}
	GCC_DIAGNOSTIC_POP();
	spin_unlock_irqrestore(&cfg->net_list_sync, flags);
	return mode;
}

static inline void
wl_set_mode_by_netdev(struct bcm_cfg80211 *cfg, struct net_device *ndev,
	s32 mode)
{
	struct net_info *_net_info, *next;
	unsigned long int flags;

	spin_lock_irqsave(&cfg->net_list_sync, flags);
	GCC_DIAGNOSTIC_PUSH();
	BCM_LIST_FOR_EACH_ENTRY_SAFE(_net_info, next, &cfg->net_list, list) {
		if (ndev && (_net_info->ndev == ndev))
			_net_info->mode = mode;
	}
	GCC_DIAGNOSTIC_POP();
	spin_unlock_irqrestore(&cfg->net_list_sync, flags);
}

static inline s32
wl_get_bssidx_by_wdev(struct bcm_cfg80211 *cfg, struct wireless_dev *wdev)
{
	struct net_info *_net_info, *next;
	s32 bssidx = -1;
	unsigned long int flags;

	spin_lock_irqsave(&cfg->net_list_sync, flags);
	GCC_DIAGNOSTIC_PUSH();
	BCM_LIST_FOR_EACH_ENTRY_SAFE(_net_info, next, &cfg->net_list, list) {
		if (_net_info->wdev && (_net_info->wdev == wdev)) {
			bssidx = _net_info->bssidx;
			break;
		}
	}
	GCC_DIAGNOSTIC_POP();
	spin_unlock_irqrestore(&cfg->net_list_sync, flags);
	return bssidx;
}

static inline struct wireless_dev *
wl_get_wdev_by_fw_idx(struct bcm_cfg80211 *cfg, s32 bssidx, s32 ifidx)
{
	struct net_info *_net_info, *next;
	struct wireless_dev *wdev = NULL;
	unsigned long int flags;

	if (bssidx < 0)
		return NULL;
	spin_lock_irqsave(&cfg->net_list_sync, flags);
	GCC_DIAGNOSTIC_PUSH();
	BCM_LIST_FOR_EACH_ENTRY_SAFE(_net_info, next, &cfg->net_list, list) {
		if ((_net_info->bssidx == bssidx) && (_net_info->ifidx == ifidx)) {
			wdev = _net_info->wdev;
			osl_dev_hold(wdev->netdev);
			break;
		}
	}
	GCC_DIAGNOSTIC_POP();
	spin_unlock_irqrestore(&cfg->net_list_sync, flags);
	return wdev;
}

static inline struct wl_profile *
wl_get_profile_by_netdev(struct bcm_cfg80211 *cfg, struct net_device *ndev)
{
	struct net_info *_net_info, *next;
	struct wl_profile *prof = NULL;
	unsigned long int flags;

	spin_lock_irqsave(&cfg->net_list_sync, flags);
	GCC_DIAGNOSTIC_PUSH();
	BCM_LIST_FOR_EACH_ENTRY_SAFE(_net_info, next, &cfg->net_list, list) {
		if (ndev && (_net_info->ndev == ndev)) {
			prof = &_net_info->profile;
			break;
		}
	}
	GCC_DIAGNOSTIC_POP();
	spin_unlock_irqrestore(&cfg->net_list_sync, flags);
	return prof;
}

static inline struct net_info *
wl_get_netinfo_by_netdev(struct bcm_cfg80211 *cfg, struct net_device *ndev)
{
	struct net_info *_net_info, *next, *info = NULL;
	unsigned long int flags;

	spin_lock_irqsave(&cfg->net_list_sync, flags);
	GCC_DIAGNOSTIC_PUSH();
	BCM_LIST_FOR_EACH_ENTRY_SAFE(_net_info, next, &cfg->net_list, list) {
		if (ndev && (_net_info->ndev == ndev)) {
			info = _net_info;
			break;
		}
	}
	GCC_DIAGNOSTIC_POP();
	spin_unlock_irqrestore(&cfg->net_list_sync, flags);
	return info;
}

static inline struct net_info *
wl_get_netinfo_by_wdev(struct bcm_cfg80211 *cfg, struct wireless_dev *wdev)
{
	struct net_info *_net_info, *next, *info = NULL;
	unsigned long int flags;

	spin_lock_irqsave(&cfg->net_list_sync, flags);
	GCC_DIAGNOSTIC_PUSH();
	BCM_LIST_FOR_EACH_ENTRY_SAFE(_net_info, next, &cfg->net_list, list) {
		if (wdev && (_net_info->wdev == wdev)) {
			info = _net_info;
			break;
		}
	}
	GCC_DIAGNOSTIC_POP();
	spin_unlock_irqrestore(&cfg->net_list_sync, flags);
	return info;
}

#define is_p2p_group_iface(wdev) (((wdev->iftype == NL80211_IFTYPE_P2P_GO) || \
		(wdev->iftype == NL80211_IFTYPE_P2P_CLIENT)) ? 1 : 0)
#define bcmcfg_to_wiphy(cfg) cfg->wdev->wiphy
#define ndev_to_wiphy(ndev) ndev->ieee80211_ptr->wiphy
#define bcmcfg_to_prmry_ndev(cfg) cfg->wdev->netdev
#define bcmcfg_to_prmry_wdev(cfg) cfg->wdev
#define bcmcfg_to_p2p_wdev(cfg) cfg->p2p_wdev
#define ndev_to_wl(n) wdev_to_wl(n->ieee80211_ptr)
#define ndev_to_wdev(ndev) ndev->ieee80211_ptr
#define wdev_to_ndev(wdev) wdev->netdev

#define IS_STA_IFACE(wdev) (wdev && \
		(wdev->iftype == NL80211_IFTYPE_STATION))

#define ndev_to_wlc_ndev(ndev, cfg)	(ndev)

#define wdev_to_wlc_ndev(wdev, cfg)	\
	(wdev_to_ndev(wdev) ? \
	wdev_to_ndev(wdev) : bcmcfg_to_prmry_ndev(cfg))

#define cfgdev_to_wlc_ndev(cfgdev, cfg)	wdev_to_wlc_ndev(cfgdev, cfg)
#define bcmcfg_to_prmry_cfgdev(cfgdev, cfg) bcmcfg_to_prmry_wdev(cfg)

#define cfgdev_to_wdev(cfgdev)	(cfgdev)
#define ndev_to_cfgdev(ndev)	ndev_to_wdev(ndev)
#define cfgdev_to_ndev(cfgdev)	(cfgdev ? (cfgdev->netdev) : NULL)
#define wdev_to_cfgdev(cfgdev)	(cfgdev)

#define scan_req_match(cfg)	(((cfg) && (cfg->scan_request) && \
	(cfg->scan_request->wdev == cfg->p2p_wdev)) ? true : false)

#define wl_to_sr(w) w->scan_req_int
#define wl_to_ie(w) (&w->ie)
#define wl_to_conn(w) (&w->conn_info)

#define wl_get_drv_status_all(cfg, stat) \
	(wl_get_status_all(cfg, WL_STATUS_ ## stat))
#define wl_get_drv_status(cfg, stat, ndev)  \
	(wl_get_status_by_netdev(cfg, WL_STATUS_ ## stat, ndev))
#define wl_set_drv_status(cfg, stat, ndev)  \
	(wl_set_status_by_netdev(cfg, WL_STATUS_ ## stat, ndev, 1))
#define wl_clr_drv_status(cfg, stat, ndev)  \
	(wl_set_status_by_netdev(cfg, WL_STATUS_ ## stat, ndev, 2))
#define wl_clr_drv_status_all(cfg, stat)  \
	(wl_set_status_all(cfg, WL_STATUS_ ## stat, 2))
#define wl_chg_drv_status(cfg, stat, ndev)  \
	(wl_set_status_by_netdev(cfg, WL_STATUS_ ## stat, ndev, 4))

#define for_each_bss(list, bss, __i)	\
	for (__i = 0; __i < list->count && __i < WL_AP_MAX; __i++, bss = next_bss(list, bss))

#define for_each_ndev(cfg, iter, next) \
	list_for_each_entry_safe(iter, next, &cfg->net_list, list)

/* In case of WPS from wpa_supplicant, pairwise siute and group suite is 0.
 * In addtion to that, wpa_version is WPA_VERSION_1
 */
#define is_wps_conn(_sme) \
	((wl_cfg_find_wpsie(_sme->ie, _sme->ie_len) != NULL) && \
	 (!_sme->crypto.n_ciphers_pairwise) && \
	 (!_sme->crypto.cipher_group))

#ifdef WLFBT
#if defined(WLAN_AKM_SUITE_FT_8021X) && defined(WLAN_AKM_SUITE_FT_PSK)
#define IS_AKM_SUITE_FT(sec) (sec->wpa_auth == WLAN_AKM_SUITE_FT_8021X || \
		sec->wpa_auth == WLAN_AKM_SUITE_FT_PSK)
#elif defined(WLAN_AKM_SUITE_FT_8021X)
#define IS_AKM_SUITE_FT(sec) (sec->wpa_auth == WLAN_AKM_SUITE_FT_8021X)
#elif defined(WLAN_AKM_SUITE_FT_PSK)
#define IS_AKM_SUITE_FT(sec) (sec->wpa_auth == WLAN_AKM_SUITE_FT_PSK)
#else
#define IS_AKM_SUITE_FT(sec) ({BCM_REFERENCE(sec); FALSE;})
#endif /* WLAN_AKM_SUITE_FT_8021X && WLAN_AKM_SUITE_FT_PSK */
#else
#define IS_AKM_SUITE_FT(sec) ({BCM_REFERENCE(sec); FALSE;})
#endif /* WLFBT */

#define STA_INFO_BIT(info) (1ul << NL80211_STA_ ## info)
#ifdef strnicmp
#undef strnicmp
#endif /* strnicmp */
#define strnicmp(str1, str2, len) strncasecmp((str1), (str2), (len))

extern s32 wl_cfg80211_attach(struct net_device *ndev, void *context);
extern void wl_cfg80211_detach(struct bcm_cfg80211 *cfg);

extern void wl_cfg80211_event(struct net_device *ndev, const wl_event_msg_t *e,
		void *data);
void wl_cfg80211_set_parent_dev(void *dev);
struct device *wl_cfg80211_get_parent_dev(void);

/* clear IEs */
extern s32 wl_cfg80211_clear_mgmt_vndr_ies(struct bcm_cfg80211 *cfg);
extern s32 wl_cfg80211_clear_per_bss_ies(struct bcm_cfg80211 *cfg, struct wireless_dev *wdev);

extern s32 wl_cfg80211_up(struct net_device *net);
extern s32 wl_cfg80211_down(struct net_device *net);
extern s32 wl_cfg80211_notify_ifadd(struct net_device * dev, int ifidx, char *name,
	const uint8 *mac, uint8 bssidx, uint8 role);
extern s32 wl_cfg80211_notify_ifdel(struct bcm_cfg80211 *cfg, int ifidx, uint8 bssidx);
extern s32 wl_cfg80211_notify_ifchange(struct bcm_cfg80211 *cfg);
extern bool wl_cfg80211_ifdel_expected(struct bcm_cfg80211 *cfg, int ifidx, uint8 bssidx);
extern struct net_device* wl_cfg80211_allocate_if(struct bcm_cfg80211 *cfg, int ifidx,
	const char *name, const uint8 *mac, uint8 bssidx, bool rntl_needed, const char *dngl_name);
extern int wl_cfg80211_register_if(void *pub,
	int ifidx, struct net_device* ndev, bool rtnl_lock_reqd);
extern int wl_cfg80211_remove_if(struct bcm_cfg80211 *cfg,
	int ifidx, struct net_device* ndev, bool rtnl_lock_reqd);
extern void wl_cfg80211_scan_abort(struct bcm_cfg80211 *cfg);
#ifdef P2PLISTEN_AP_SAMECHN
extern s32 wl_cfg80211_set_p2p_resp_ap_chn(struct net_device *net, s32 enable);
#endif /* P2PLISTEN_AP_SAMECHN */

/* btcoex functions */
void* wl_cfg80211_btcoex_init(struct net_device *ndev);
void wl_cfg80211_btcoex_deinit(void);

extern chanspec_t wl_chspec_from_legacy(chanspec_t legacy_chspec);
extern chanspec_t wl_chspec_driver_to_host(chanspec_t chanspec);

extern s32 wl_mode_to_nl80211_iftype(s32 mode);
void wl_cfg80211_enable_trace(bool set, u32 level);
extern s32 wl_update_wiphybands(struct bcm_cfg80211 *cfg);
extern chanspec_t wl_chspec_host_to_driver(chanspec_t chanspec);
extern chanspec_t wl_ch_host_to_driver(struct bcm_cfg80211 *cfg,
	struct wireless_dev *wdev, u16 channel);
extern s32 wl_set_tx_power(struct net_device *dev,
	enum nl80211_tx_power_setting type, s32 dbm);
extern s32 wl_get_tx_power(struct net_device *dev, s32 *dbm);
extern s32 wl_add_remove_eventmsg(struct net_device *ndev, u16 event, bool add);
extern void wl_stop_wait_next_action_frame(struct bcm_cfg80211 *cfg, struct net_device *ndev);
extern s32 wl_cfg80211_set_band(struct net_device *ndev, int band);
extern void wl_cfg80211_add_to_eventbuffer(wl_eventmsg_buf_t *ev, u16 event, bool set);
extern s32 wl_cfg80211_apply_eventbuffer(struct net_device *ndev,
	struct bcm_cfg80211 *cfg, wl_eventmsg_buf_t *ev);
extern void wl_cfg80211_update_power_mode(struct net_device *dev);
extern void wl_terminate_event_handler(struct net_device *dev);
extern struct bcm_cfg80211 *_wl_get_cfg(struct net_device *ndev, u32 magic);

void wl_cfg80211_iface_state_ops(struct wireless_dev *wdev,
	wl_interface_state_t state,
	wl_interface_type_t wl_iftype, u16 wl_mode);
int wl_cfg80211_cleanup_mismatch_status(struct net_device *dev, struct bcm_cfg80211 *cfg,
	bool disassociate);
void wl_cfg80211_ch_switch_notify(struct net_device *dev, chanspec_t chanspec,
	struct bcm_cfg80211 *cfg);

#define SCAN_BUF_CNT	2
#define SCAN_BUF_NEXT	1
#define WL_SCANTYPE_LEGACY	0x1
#define WL_SCANTYPE_P2P		0x2

extern s32 wl_cfg80211_ibss_vsie_delete(struct net_device *dev);
extern int wl_cfg80211_set_mgmt_vndr_ies(struct bcm_cfg80211 *cfg,
	bcm_struct_cfgdev *cfgdev, s32 bssidx, s32 pktflag,
	const u8 *vndr_ie, u32 vndr_ie_len);

/* Action frame specific functions */
extern u8 wl_get_action_category(void *frame, u32 frame_len);
extern int wl_get_public_action(void *frame, u32 frame_len, u8 *ret_action);

#define ACS_MSRMNT_DELAY 1000 /* dump_obss delay in ms */
#define IOCTL_RETRY_COUNT 5
#define CHAN_NOISE_DUMMY -80
#define OBSS_TOKEN_IDX 15
#define IBSS_TOKEN_IDX 15
#define TX_TOKEN_IDX 14
#define CTG_TOKEN_IDX 13
#define PKT_TOKEN_IDX 15
#define IDLE_TOKEN_IDX 12
/* ccastats values are normalized to 0-100 range (percentages) by wlc_lq.c firmware */
#define CCASTATS_NORM_MAX 100

extern void wl_cfg80211_register_notifier(void);
extern void wl_cfg80211_unregister_notifier(void);

#ifdef WBTEXT
extern s32 wl_cfg80211_wbtext_set_default(struct net_device *ndev);
extern s32 wl_cfg80211_wbtext_config(struct net_device *ndev, char *data,
		char *command, int total_len);
extern int wl_cfg80211_wbtext_weight_config(struct net_device *ndev, char *data,
		char *command, int total_len);
extern int wl_cfg80211_wbtext_table_config(struct net_device *ndev, char *data,
		char *command, int total_len);
#endif /* WBTEXT */

extern s32 wl_cfg80211_get_chanspecs_2g(struct net_device *ndev,
		void *buf, s32 buflen);
extern s32 wl_cfg80211_get_chanspecs_5g(struct net_device *ndev,
		void *buf, s32 buflen);

extern s32 wl_cfg80211_bss_up(struct bcm_cfg80211 *cfg,
	struct net_device *ndev, s32 bsscfg_idx, s32 up);
extern bool wl_cfg80211_bss_isup(struct net_device *ndev, int bsscfg_idx);

struct net_device *wl_cfg80211_post_ifcreate(struct net_device *ndev,
	wl_if_event_info *event, const u8 *addr, const char *name, bool rtnl_lock_reqd);
extern s32 wl_cfg80211_post_ifdel(struct net_device *ndev);

#define RETURN_EIO_IF_NOT_UP(wlpriv)                        \
do {                                    \
	struct net_device *checkSysUpNDev = bcmcfg_to_prmry_ndev(wlpriv);           \
	if (unlikely(!wl_get_drv_status(wlpriv, READY, checkSysUpNDev))) {  \
		WL_INFORM(("device is not ready\n"));           \
		return -EIO;                        \
	}                               \
} while (0)

void wl_cfg80211_cleanup_virtual_ifaces(struct bcm_cfg80211 *cfg);

#if defined(BCMDONGLEHOST)
int wl_net2idx(struct bcm_cfg80211 *cfg, struct net_device *net);
#endif /* BCMDONGLEHOST */
#ifdef CUSTOM_SET_CPUCORE
void wl_set_cpucore(struct bcm_cfg80211 *cfg, int set);
#endif /* CUSTOM_SET_CPUCORE */
#ifdef PCIE_FULL_DONGLE
int wl_cfg80211_set_ap_isolate(struct bcm_cfg80211 *cfg, uint32 idx, int val);
#endif
int wl_get_roam_env_detection(struct bcm_cfg80211 *cfg);
s32 wl_cfg80211_setup_ndev(struct net_device *parentdev,
		struct net_device *ndev, s32 bssidx, s32 ifidx);

extern bool
wl_cfg_has_ie(const u8 *ie, const u8 **tlvs, u32 *tlvs_len, const u8 *oui, u32 oui_len, u8 type);
/* Check whether pointed-to IE looks like WPA. */
#define wl_cfg_is_wpa_ie(ie, tlvs, len)	wl_cfg_has_ie(ie, tlvs, len, \
		(const uint8 *)WPS_OUI, WPS_OUI_LEN, WPA_OUI_TYPE)
/* Check whether pointed-to IE looks like WPS. */
#define wl_cfg_is_wps_ie(ie, tlvs, len)	wl_cfg_has_ie(ie, tlvs, len, \
		(const uint8 *)WPS_OUI, WPS_OUI_LEN, WPS_OUI_TYPE)
/* Check whether the given IE looks like WFA P2P IE. */
#define wl_cfg_is_p2p_ie(ie, tlvs, len)	wl_cfg_has_ie(ie, tlvs, len, \
		(const uint8 *)WFA_OUI, WFA_OUI_LEN, WFA_OUI_TYPE_P2P)
/* Check whether pointed-to IE looks like OSEN. */
#define wl_cfg_is_osen_ie(ie, tlvs, len)	wl_cfg_has_ie(ie, tlvs, len, \
		(const uint8 *)WFA_OUI, WFA_OUI_LEN, WFA_OUI_TYPE_OSEN)
/* Check whether the given IE looks like WFA OCE IE. */
#define wl_cfg_is_oce_ie(ie, tlvs, len)	wl_cfg_has_ie(ie, tlvs, len, \
		(const uint8 *)WFA_OUI, WFA_OUI_LEN, WFA_OUI_TYPE_MBO_OCE)

/* Check whether the given IE looks like WFA WFDisplay IE. */
#ifndef WFA_OUI_TYPE_WFD
#define WFA_OUI_TYPE_WFD	0x0a			/* WiFi Display OUI TYPE */
#endif
#define wl_cfg_is_wfd_ie(ie, tlvs, len)	wl_cfg_has_ie(ie, tlvs, len, \
		(const uint8 *)WFA_OUI, WFA_OUI_LEN, WFA_OUI_TYPE_WFD)

s32
wl_cfg80211_config_rsnxe_ie(struct bcm_cfg80211 *cfg, struct net_device *dev,
		const u8 *parse, u32 len);
void wl_cfg80211_set_extended_ops_support(struct bcm_cfg80211 *cfg, bool extended_ops_support);
int wl_cfg80211_register_wiphy(struct net_device *primary_ndev);

#ifdef WL_CSIMON_CUST_SENDUP
typedef int (*dhd_linux_csimon_func_t)(struct wiphy *wiphy, struct wireless_dev *wdev,
	void *buf, ssize_t len);
#endif

#ifdef WLMLO_STA
#define IS_MLO_STA_INTERFACE(wdev) (wdev && \
		(wdev->iftype == NL80211_IFTYPE_STATION) && \
		((wl_cfg80211_mlo_ndev_to_linkid(wdev_to_ndev(wdev))) != -1))
s32 wl_cfg80211_alloc_mlo_links(struct net_device *ndev, struct net_device *mlo_link_dev,
	int8 mld_unit, int8 link_id, int8 mld_nlinks);
int wl_mlo_update_linkid(struct net_device *ndev, bool set, int *link_id);
#endif /* WLMLO_STA */
s32
wl_setHEcmd(struct net_device *dev, unsigned short he_id, unsigned short he_len, void *heInfop);
s32
wl_setEHTcmd(struct net_device *dev, unsigned short eht_id, unsigned short eht_len, void *ehtInfop);
s32
wl_setMBOcmd(struct net_device *dev, unsigned short mbo_id, unsigned short mbo_len, void *mboInfop);
s32
wl_setMLOcmd(struct net_device *dev, unsigned short mlo_id, unsigned short mlo_len, void *mloInfop);
s32
wl_setWMFcmd(struct net_device *dev, int val);
#endif /* _wl_cfg80211_h_ */
