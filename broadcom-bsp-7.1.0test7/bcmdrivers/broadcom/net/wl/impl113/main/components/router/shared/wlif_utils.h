/*
 * Shell-like utility functions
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
 * <<Broadcom-WL-IPTag/Dual:>>
 *
 * $Id: wlif_utils.h 876813 2026-08-04 07:54:02Z $
 */

#ifndef _wlif_utils_h_
#define _wlif_utils_h_

#include "bcmwifi_channels.h"
#include "ethernet.h"
#include <wlioctl.h>
#include <wpsdefs.h>

#ifndef IFNAMSIZ
#define IFNAMSIZ 16
#endif

#ifndef ETHER_ADDR_LEN
#define ETHER_ADDR_LEN 6
#endif

#ifdef CMWIFI
/* CM-TBD code came from develop to feat_bca_wlan - see if 24 really needed */
#ifdef CMWIFI_RDKB
#define WLIFU_MAX_NO_BRIDGE             128
#else
#define WLIFU_MAX_NO_BRIDGE             24
#endif /* CMWIFI_RDKB */
#else
#ifdef BCA_CPEROUTER
#define WLIFU_MAX_NO_BRIDGE		16
#else
#define WLIFU_MAX_NO_BRIDGE		2
#endif /* BCA_CPEROUTER */
#endif /* CMWIFI */

#define WLIFU_MAX_NO_WAN		2

#define MAX_USER_KEY_LEN	80			/* same as NAS_WKSP_MAX_USER_KEY_LEN */
#define MAX_SSID_LEN		32			/* same as DOT11_MAX_SSID_LEN */

#ifdef __CONFIG_RSDB__
/* Please keep the below enum in sync with wlc_rsdb_modes in wlc_rsdb.h */
enum wlif_rsdb_modes {
	WLIF_RSDB_MODE_AUTO = AUTO,
	WLIF_RSDB_MODE_2X2,
	WLIF_RSDB_MODE_RSDB,
	WLIF_RSDB_MODE_80P80,
	WLIF_RSDB_MODE_MAX
};
#endif /* __CONFIG_RSDB__ */

typedef struct wsec_info_s {
	int unit;					/* interface unit */
	int ibss;					/* IBSS vs. Infrastructure mode */
	int gtk_rekey_secs;		/* group key rekey interval */
	int wep_index;			/* wep key index */
	int ssn_to;				/* ssn timeout value */
	int debug;				/* verbose - 0:no | others:yes */
	int preauth;				/* preauth */
	int auth_blockout_time;	/* update auth blockout retry interval */
	unsigned int auth;	/* shared key authentication optional (0) or required (1) */
	unsigned int akm;			/* authentication mode */
	unsigned int wsec;			/* encryption */
	unsigned int mfp;			/* mfp */
	unsigned int flags;			/* flags */
	char osifname[IFNAMSIZ];	/* interface name */
	unsigned char ea[ETHER_ADDR_LEN];			/* interface hw address */
	unsigned char remote[ETHER_ADDR_LEN];	/* wds remote address */
	unsigned short radius_port;				/* radius server port number */
	char ssid[MAX_SSID_LEN + 1];				/* ssid info */
	char psk[MAX_USER_KEY_LEN + 1];			/* user-supplied psk passphrase */
	char *secret;				/* user-supplied radius secret */
	char *wep_key;			/* user-supplied wep key */
	char *radius_addr;		/* radius server address */
	char *nas_id;			/* nas mac address */
} wsec_info_t;

#define WLIFU_WSEC_SUPPL			0x00000001	/* role is supplicant */
#define WLIFU_WSEC_AUTH			0x00000002	/* role is authenticator */
#define WLIFU_WSEC_WDS			0x00000004	/* WDS mode */

#define WLIFU_AUTH_RADIUS			0x20	/* same as nas_mode_t RADIUS in nas.h */

/* get wsec return code */
#define WLIFU_WSEC_SUCCESS			0
#define WLIFU_ERR_INVALID_PARAMETER	1
#define WLIFU_ERR_NOT_WL_INTERFACE	2
#define WLIFU_ERR_NOT_SUPPORT_MODE	4
#define WLIFU_ERR_WL_REMOTE_HWADDR	3
#define WLIFU_ERR_WL_WPA_ROLE		5

/* BSS transition return code */
#define WLIFU_BSS_TRANS_RESP_ACCEPT	0
#define WLIFU_BSS_TRANS_RESP_REJECT	1
#define WLIFU_BSS_TRANS_RESP_UNKNOWN	2

/* NVRAM names */
#define WLIFU_NVRAM_BSS_TRANS_NO_DEAUTH	"bss_trans_no_deauth"

extern int get_wlname_by_mac(unsigned char *mac, char *wlname);
extern int get_wlname_by_mac(unsigned char *mac, char *wlname);
extern char *get_ifname_by_wlmac(unsigned char *mac, char *name);
extern int get_wsec(wsec_info_t *info, unsigned char *mac, char *osifname);
extern bool wl_wlif_is_dwds(char *ifname);
extern int wl_wlif_get_chip_cap(char *ifname, char *cap);
#ifdef __CONFIG_RSDB__
extern int wl_wlif_get_rsdb_mode();
#endif /* __CONFIG_RSDB__ */
extern bool wl_wlif_is_wet_ap(char *ifname);
/* Still referenced by wl_blog.c */
#define wl_wlif_is_psta(a) FALSE

/*
 * Routine for getting the nss value.
 * Params:
 * @bi: BSS info.
 */
extern int wl_wlif_get_max_nss(wl_bss_info_t* bi);
extern int get_bridge_by_ifname(char *ifname, char **brname);
extern int wl_wlif_wds_ap_ifname(char *ifname, char *apname);
extern int wl_wlif_get_hostapd_ctrl_ifname(char *ifname, char *hostapd_ctrl_ifname, int ifname_len);

#define WLIF_STRNCPY(dst, src, count) \
	do { \
		strlcpy((dst), (src), (count)); \
	} while (0)

#define WLIF_MAX_BUF			256

#ifdef CONFIG_HOSTAPD

// Key mgmt types
#define WLIF_WPA_AKM_PSK	0x1	// WPA-PSK
#define WLIF_WPA_AKM_PSK2	0x2	// WPA2-PSK

// Auth algo type
#define WLIF_WPA_AUTH_OPEN	0x1	// OPEN
#define WLIF_WPA_AUTH_SHARED	0x2	// SHARED

// Encryption types
#define WLIF_WPA_ENCR_TKIP	0x1	// TKIP
#define WLIF_WPA_ENCR_AES	0x2	// AES

// SSID and psk size
#define WLIF_SSID_MAX_SZ		32
#define WLIF_PSK_MAX_SZ			64
#define WLIF_ENCR_MAX_SZ		64

#define WLIF_DPP_PARAMS_MAX_SIZE	512

#define DPP_AKM		"dpp"
#define PSK_AKM		"psk"
#define SAE_AKM		"sae"
#define PSK_SAE_AKM	"psk+sae"
#define DPP_SAE_AKM	"dpp+sae"
#define DPP_PSK_SAE_AKM	"dpp+psk+sae"

/* Start of Enterprise akm */
#define HAPD_AKM_WPA			0x800
#define HAPD_AKM_WPA2			0x1000
#define HAPD_AKM_WPA2_OSEN		0x2000
#define HAPD_AKM_WPA3_SUITE_B           0x4000
#define HAPD_AKM_WPA3			0x8000

// Internal akm value bitflags
#define HAPD_AKM_OPEN			0x0
#define HAPD_AKM_WEP			0x1
#define HAPD_AKM_PSK			0x2
#define HAPD_AKM_PSK2			0x4
#define HAPD_AKM_WPA3_SAE		0x8
#define HAPD_AKM_WPA3_SAE_FT		0x10
#define HAPD_AKM_WPA3_DPP		0x20
#define HAPD_AKM_PSK2_FT		0x40
#define HAPD_AKM_OWE			0x80

#define HAPD_AKM_PSK2_SHA256		0x100
#define HAPD_AKM_WPA3_SAE_EXT           0x200
#define HAPD_AKM_WPA3_SAE_FT_EXT        0x400
#ifdef CONFIG_PASN
#define HAPD_AKM_PASN			0x10000
#endif /* CONFIG_PASN */
#define HAPD_AKM_WPA3_EPPKE		0x20000

#define HAPD_AKM_HAS_SAE(akm)		((akm) & (HAPD_AKM_WPA3_SAE | HAPD_AKM_WPA3_SAE_FT | \
						HAPD_AKM_WPA3_SAE_EXT | HAPD_AKM_WPA3_SAE_FT_EXT))

// Security type
#define	HAPD_SEC_OPEN			0	// Open Security system
#define	HAPD_SEC_WPA			1	// IEEE 802.11i/D3.0
#define HAPD_SEC_WPA2			2	// Full  IEEE 802.11i/RSN

// Set of accepted key management algorithms WPA-PSK, WPA-EAP, or both
#define HAPD_KEY_MGMT_WPA			"WPA-PSK"
#define HAPD_KEY_MGMT_EAP			"WPA-EAP"
#define HAPD_KEY_MGMT_WPA_PSK_FT		"WPA-PSK FT-PSK"
#define HAPD_KEY_MGMT_FT_PSK			"FT-PSK"
#define HAPD_KEY_MGMT_EAP_FT			"WPA-EAP FT-EAP"
#define HAPD_KEY_MGMT_WPA_SHA256		"WPA-PSK-SHA256"
#define HAPD_KEY_MGMT_WPA_SHA256_PSK		"WPA-PSK-SHA256 WPA-PSK"
#define HAPD_KEY_MGMT_EAP_SHA256		"WPA-EAP-SHA256"
#define HAPD_KEY_MGMT_EAP_SHA256_FT		"WPA-EAP-SHA256 FT-EAP"
#define HAPD_KEY_MGMT_SAE			"SAE"
#define HAPD_KEY_MGMT_SAE_DPP			"SAE DPP"
#define HAPD_KEY_MGMT_WPA_PSK_SAE		"WPA-PSK SAE"
#define HAPD_KEY_MGMT_WPA_PSK_SAE_DPP		"WPA-PSK SAE DPP"
#define HAPD_KEY_MGMT_WPA_SHA256_SAE		"WPA-PSK-SHA256 SAE"
#define HAPD_KEY_MGMT_WPA_SHA256_SAE_DPP	"WPA-PSK-SHA256 SAE DPP"
#define HAPD_KEY_MGMT_WPA_FT_PSK_SAE		"WPA-PSK FT-PSK SAE"
#define HAPD_KEY_MGMT_WPA_FT_SHA256_SAE		"WPA-PSK-SHA256 FT-PSK SAE"
#define HAPD_KEY_MGMT_FT_SAE			"FT-SAE"
#define HAPD_KEY_MGMT_OSEN			"OSEN"
#define HAPD_KEY_MGMT_DPP			"DPP"
#define HAPD_KEY_MGMT_SUITE_B                   "WPA-EAP-SUITE-B-192"
#define HAPD_KEY_MGMT_EAP_EAP_SHA256		"WPA-EAP WPA-EAP-SHA256"
#define HAPD_KEY_MGMT_EAP_FT_EAP_SHA256		"WPA-EAP FT-EAP WPA-EAP-SHA256"
#define HAPD_KEY_MGMT_OWE			"OWE"
#define HAPD_KEY_MGMT_SAE_EXT                   "SAE-EXT-KEY"
#define HAPD_KEY_MGMT_FT_SAE_EXT                "FT-SAE-EXT-KEY"
#define HAPD_KEY_MGMT_EPPKE			"EPPKE"
#define HAPD_KEY_MGMT_SAE_EPPKE			"SAE EPPKE"
#ifdef CONFIG_PASN
#define HAPD_KEY_MGMT_SAE_PASN			"SAE PASN"
#define HAPD_KEY_MGMT_SAE_EXT_PASN		"SAE SAE-EXT-KEY PASN"
#endif /* CONFIG_PASN */

#define HAPD_MFP_OFF			0	// PMF Off
#define HAPD_MFP_CAP			1	// PMF Capable
#define HAPD_MFP_REQ			2	// PMF Required

#define	HAPD_CIPHER_SUITE_CCMP		"CCMP"
#define	HAPD_CIPHER_SUITE_TKIP		"TKIP"
#define	HAPD_CIPHER_SUITE_SUITE_B	"GCMP-256"
#define HAPD_CIPHER_SUITE_GCMP_256	"GCMP-256"

// Wps states
#define	HAPD_WPS_DISABLED		0
#define	HAPD_WPS_UNCONFIGURED		1
#define HAPD_WPS_CONFIGURED		2

// Wps configuration methods
#define HAPD_WPS_CONFIG_LABEL		0x0004	/* Label */
#define HAPD_WPS_CONFIG_DISPLAY		0x0008	/* Display */
#define HAPD_WPS_CONFIG_PBC		0x0080	/* Push btn either physical or virtual */
#define HAPD_WPS_CONFIG_KEYPAD		0x0100	/* Keypad */
#define HAPD_WPS_CONFIG_VPBC		0x0280	/* Virtual push button */
#define HAPD_WPS_CONFIG_PHYPBC		0x0480	/* Physical push button */
#define HAPD_WPS_CONFIG_VPIN		0x2008	/* Virtual display pin */
#define HAPD_WPS_CONFIG_PHYPIN		0x4008	/* Physical display pin */

#define HAPD_WPS_CONFIG_LABEL_STR	"label "
#define HAPD_WPS_CONFIG_DISPLAY_STR	"display "
#define HAPD_WPS_CONFIG_PBC_STR		"push_button "
#define HAPD_WPS_CONFIG_KEYPAD_STR	"keypad "
#define HAPD_WPS_CONFIG_VPBC_STR	"virtual_push_button "
#define HAPD_WPS_CONFIG_PHYPBC_STR	"physical_push_button "
#define HAPD_WPS_CONFIG_VPIN_STR	"virtual_display "
#define HAPD_WPS_CONFIG_PHYPIN_STR	"physical_display "

// Wps device pin default value
#define HAPD_WPS_DEVICE_PIN_DEFAULT_VAL	"12345670"
#define HAPD_WPS_DEVICE_PIN_LEN		8

// WPS states to update the UI
typedef enum wlif_wps_ui_status_code_id {
	WLIF_WPS_UI_INVALID		= -1,
	WLIF_WPS_UI_INIT		= 0,
	WLIF_WPS_UI_FINDING_PBC_STA	= 1,
	WLIF_WPS_UI_OK			= 2,
	WLIF_WPS_UI_ERR			= 3,
	WLIF_WPS_UI_TIMEOUT		= 4,
	WLIF_WPS_UI_PBCOVERLAP		= 5,
	WLIF_WPS_UI_FIND_PBC_AP		= 6,
	WLIF_WPS_UI_FIND_PIN_AP		= 7
} wlif_wps_ui_status_code_id_t;

// Thread states
typedef enum states {
	WLIF_THREAD_CLOSED	= 0,
	WLIF_THREAD_TOBE_CLOSED	= 1,
	WLIF_THREAD_RUNNING	= 2
} wlif_thread_states;

/* Different types of wps led blink types based on wps process state */
typedef enum wlif_wps_blinktype {
	WLIF_WPS_BLINKTYPE_INVALID	= -1,
	WLIF_WPS_BLINKTYPE_INPROGRESS	= 0,
	WLIF_WPS_BLINKTYPE_ERROR	= 1,
	WLIF_WPS_BLINKTYPE_OVERLAP	= 2,
	WLIF_WPS_BLINKTYPE_SUCCESS	= 3,
	WLIF_WPS_BLINKTYPE_STOP		= 4
} wlif_wps_blinktype_t;

/* Different types of possible wps operations from UI like start, stop etc. */
typedef enum wlif_wps_op_type {
	WLIF_WPS_IDLE		= 0,
	WLIF_WPS_START		= 1,
	WLIF_WPS_RESTART	= 2,
	WLIF_WPS_STOP		= 3
} wlif_wps_op_type_t;

/* Different types of wps operating modes */
typedef enum wlif_wps_mode {
	WLIF_WPS_INVALID	= 0,
	WLIF_WPS_ENROLLEE	= 1,
	WLIF_WPS_REGISTRAR	= 2
} wlif_wps_mode_t;

enum dpp_netrole {
	DPP_NETROLE_STA,
	DPP_NETROLE_AP,
	DPP_NETROLE_CONFIGURATOR,
	DPP_NETROLE_MAPAGENT,
	DPP_NETROLE_MAP_BH_STA
};

// Struct to hold the network settings received using wps or during onboarding using wsc M1/M2.
typedef struct wlif_wps_nw_settings {
	char ssid[WLIF_SSID_MAX_SZ + /* '\0' */ 1];	// SSID.
	char nw_key[WLIF_PSK_MAX_SZ + /* '\0' */ 1];	// Network Key.
	uint8 akm;		// Key mgmt.
	uint8 auth_type;	// Auth type can be open/shared.
	uint8 encr;		// Encryption types TKIP/AES.
	bool invalid;		// Check for the validity of credentials
	char akm_str[WLIF_MAX_BUF];	// Keymgmt str eg:"psk2 sae" specific to enet onboarding.
	char encr_str[WLIF_ENCR_MAX_SZ];	// Encryption type str eg:"aes".
} wlif_wps_nw_creds_t;

#define WLIF_WIFI7_MODE_STR		0x01u	// Wifi7 mode simultaneous transmit and receive
#define WLIF_MAX_NUM_BSTA		8
/* Structure to hold mld backhaul sta config data */
typedef struct {
	uint8 link_count;		// Number of links which can be part of backhaul sta mld
	struct wlif_bsta_obj_t {
		uint8 wifi7_caps;	// of type WLIF_WIFI7_MODE_X
		char ifname[IFNAMSIZ];	// Backhaul sta ifname
	} bsta_objs[WLIF_MAX_NUM_BSTA];
} wlif_bsta_mld_config_t;

// Structure to hold the network settings received in DPP config response.
typedef struct wlif_dpp_config_settings {
	char ssid[WLIF_SSID_MAX_SZ + /* '\0' */ 1];		// SSID
	char akm[WLIF_PSK_MAX_SZ + /* '\0' */ 1];		// AKM
	char dpp_connector[WLIF_DPP_PARAMS_MAX_SIZE];		// DPP connector
	char dpp_csign[WLIF_DPP_PARAMS_MAX_SIZE];		// DPP C-sign
	char dpp_netaccess_key[WLIF_DPP_PARAMS_MAX_SIZE];	// DPP Net access key
	char dpp_pp_key[WLIF_DPP_PARAMS_MAX_SIZE];		// DPP PP key
	unsigned char dpp_psk[WLIF_PSK_MAX_SZ + /* '\0' */ 1];	// PSK
	char dpp_pass[2*WLIF_PSK_MAX_SZ + /* '\0' */ 1];	// PASS
	enum dpp_netrole netrole;				// DPP netrole
	bool mld_bsta_cfg_rcvd;					// MLD BSTA config received or not.
	wlif_bsta_mld_config_t bsta_mld_cfg;			// MLD BSTA config data
} wlif_dpp_creds_t;

/* Struct to store the bss info */
typedef struct wlif_bss {
	char ifname[IFNAMSIZ];		// Ifname of type ethx
	char nvifname[IFNAMSIZ];	// Nvifname of type wlx, wlx.y etc
} wlif_bss_t;

typedef enum wpa_connection_type {
	WPA_CONNECTION_TYPE_WPS = 0,	/* WPS Onboarding */
	WPA_CONNECTION_TYPE_DPP = 1	/* DPP Onboarding */
} wpa_connection_type_t;

/* Return TRUE if ap is already configured otherwise retuns FALSE */
bool wl_wlif_does_ap_needs_to_be_configured(char *ifname);
/* Sets the AP state to configured */
void wl_wlif_set_ap_as_configured(char *ifname);
/* Gets the status code from the wps_proc_status nvram value */
int wl_wlif_get_wps_status_code(void);
/* Updates the nvram value of wps_proc_status which is used to update ui */
void wl_wlif_update_wps_ui(wlif_wps_ui_status_code_id_t idx);
/* Updates the nvram value of dpp_status which is used to update ui */
void wl_wlif_update_dpp_ui(DPP_UI_SCSTATE idx, char *ifname);
/* Applies the received network credentials to the interface provided in bss */
int wl_wlif_apply_creds(wlif_bss_t *bss, wlif_wps_nw_creds_t *creds);
/* Invokes the hostapd/wpa_supplicant wps session */
int wl_wlif_wps_pbc_hdlr(char *wps_ifname, char *bh_ifname);
/* Stops the hostapd/wpa_supplicant wps session */
int wl_wlif_wps_stop_session(char *wps_ifname, bool bUpdateUI);
/* Function pointer to be provided to the thread creation routine */
typedef void* (*wlif_thrd_func)(void *arg);
/* Thread creation routine */
int wl_wlif_create_thrd(pthread_t *thread_id, wlif_thrd_func fptr, void *arg, bool is_detached);
#ifdef MULTIAP
/* Checks whether the wps session for the multiap onboarding or not */
bool wl_wlif_is_map_onboarding(char *prefix);
/* Updates the bSTA interface with network settings after successful wps/dpp/eth session  */
int wl_wlif_map_configure_backhaul_sta_interface(wlif_bss_t *bss, void *creds, bool is_dpp);
/* Updates the bsta  settings will be applied to the provided bss pointer only */
int wl_wlif_update_backhaul_sta_settings(wlif_bss_t *bss_in, void *creds, bool is_dpp);
/* Updates the bSTA interface with network settings after successful wps session  */
int wl_wlif_map_wps_configure_backhaul_sta_interface(wlif_bss_t *bss, wlif_wps_nw_creds_t *creds);
/* Updates the bSTA interface with network settings after successful dpp session  */
int wl_wlif_map_dpp_configure_backhaul_sta_interface(wlif_bss_t *bss_in, wlif_dpp_creds_t *creds);
/* Apply the credentials on all the supplicants except from the one where it got the DPP
 * credentials. Because, the supplicant applies it on the one which it got the credentials. This is
 * to support the case where the STA gets DPP credentials on STA interface but the backhaul BSS
 * is not present on that band
 */
void wpa_supp_map_apply_creds_to_all_supp(char *ifname,
	wpa_connection_type_t connection_type);
#endif	/* MULTIAP */
/* Get the first and second network block IDs from wpa_supplicant */
int wl_wlif_wpa_supp_get_network_ids(char *ifname, int *first_id, int *second_id);
/* Apply the credentials on the supplicants network block based on the network ID */
void  wl_wlif_apply_creds_to_supplicant(char *ifname, unsigned long int network_id,
	wpa_connection_type_t connection_type);
/* Applies DPP credentials to the interface provided in bss */
int wl_wlif_apply_dpp_creds(wlif_bss_t *bss, wlif_dpp_creds_t *dpp_creds);
/* convert hex string to ascii */
int wl_wlif_hexstr2ascii(const char *hex_str, unsigned char *buf, size_t len);

int get_all_lanifname_sz(void);
int does_interface_exist(char *brname);
int get_all_lanifname(char *ifnames, int ifnames_sz);
int get_all_lanifnames_listsz(void);
int get_all_lanifnames_list(char *ifnames_list, int ifnames_listsz);

/* wps session timeout */
#define WLIF_WPS_TIMEOUT		120

#ifdef BCA_HNDROUTER
/* Routine for changing wps led status */
void wl_wlif_wps_gpio_led_blink(int board_fp, wlif_wps_blinktype_t blinktype);
/* Routine for initializing wps gpio board */
int wl_wlif_wps_gpio_init(void);
/* Routine to cleanup wps gpio board handle */
void wl_wlif_wps_gpio_cleanup(int board_fp);
#else
#define	wl_wlif_wps_gpio_led_blink(a, b)	do {} while (0)
#define	wl_wlif_wps_gpio_init()		(0)
#define wl_wlif_wps_gpio_cleanup(a)		do {} while (0)
#endif	/* BCA_HNDROUTER */
#endif	/* CONFIG_HOSTAPD */

/* convert ascii string to hex string */
void wl_ascii_str_to_hex_str(char *ascii_str, uint16 ascii_len, char *hex_str, uint16 hex_len);

/* LGI supported rate bitmap control feature */
typedef enum _bits {
	BIT0 = 0,	BIT1,	BIT2,	BIT3,	BIT4,	BIT5,	BIT6,	BIT7,
	BIT8,		BIT9,	BIT10,	BIT11,	BIT12,	BIT13,	BIT14,	BIT15,
	BIT16,		BIT17,	BIT18,	BIT19,	BIT20,	BIT21,	BIT22,	BIT23,
	BIT24,		BIT25,	BIT26,	BIT27,	BIT28,	BIT29,	BIT30,	BIT31
} bits_t;

/*
 * supported rate bitmap definition
 * b19b18b17b16b15b14b13b12b11b10b9b8b1b7b6b5b4b3b2b1b0
 * mcs7mcs6mcs5mcs4mcs3mcs2mcs1mcs054Mbps48Mbps36Mbps24Mbps18Mbps12Mpbs9Mbps6Mbps11Mbps5.5Mbps2Mps
 * 1Mbps
 */
typedef struct bit2rate_map {
	bits_t bit;	/* bitmap order */
	int rate;       /* in 500 kbps unit for legacy rate */
} bit2rate_map_t;

/* from wlu_common.h of the same type name */
typedef union wl_rateset_args_u {
	wl_rateset_args_v1_t rsv1;
	wl_rateset_args_v2_t rsv2;
} wl_rateset_args_u_t;

#define WLIF_NVRAM_SUPPORT_RATE_BITMAP	"support_rate_bitmap"

int wl_rateset_get_bitmap_index(bit2rate_map_t *tbl, int tbl_sz, int i, int *l);
void wl_rateset_init_fields(wl_rateset_args_u_t* rs, int rsver);
void wl_rateset_get_fields(wl_rateset_args_u_t *rs, int rsver, uint32 **rscount, uint8 **rsrates,
		uint8 **rsmcs, uint16 **rsvht_mcs, uint16 **rshe_mcs);
int wl_rateset_get_args_info(void *wl, int *rs_len, int *rs_ver);
bool rateset_overwrite_by_supportedRatesBitmap(char *name, char *prefix);

int wl_interface_find(char *ifname);

#define QOSMGMT_LSA_API_VER 3u
typedef struct qm_lsa_api_params {
	uint16			version;
	uint16			length;
	struct ether_addr	ea;	/* sta mac */
	uint8			pad1[2];
	ll_api_dir_t		dir;	/* direction: DL */
	uint8			tid;	/* TID: 0 - 7 */
	bool			force;
	uint8			pad2[2];
	uint32			min_servintrvl;	/* minimum service interval (msec) */
	uint32			max_servintrvl;	/* maximum service interval (msec) */
	uint32			mean_datarate;	/* mean datarate in kbps */
	ll_api_srcid_t		src_id;	/* Low Latency trigger source */
	char			ifname[IFNAMSIZ];
} qm_lsa_api_params_t;

extern int wl_wlif_get_wlan_ifnames(char *ret_buf, size_t ret_buf_len, int band_needle);
// Helper function to get the band type for wireless interface
extern int wl_wlif_get_band_type(char *ifname);

#ifdef CONFIG_HOSTAPD
/* Helper fn to check for ftsae support based on corerev */
bool hapd_wpasupp_is_ftsae_supported(char *nv_ifname);
/* Helper fn to get security info */
void hapd_wpasupp_get_security_details(char *nv_ifname, int *out_akm);
void hapd_wpasupp_get_security_details_mrsno(char *nv_ifname, int *out_akm, int mrsno, bool rsno,
	bool rsnop);
/* Helper fn To check if fbt is enabled in AP */
int hapd_fbt_enabled(char *nv_ifname);
/* Helper fn to derive key_mgmt for hostapd from akm nvram */
void hapd_wpasupp_get_key_mgmt(char *nv_ifname, int fbt_enabled, int akm, char *key_mgmt);
/* Hepler fn to figure out mfp capbility based on akm and nvram value */
int wl_wlif_find_out_mfp_cap(int akm, int nv_mfp);
int wl_wlif_find_out_mfp_cap_mrsno(int akm, int nv_mfp, int mrsno, bool rsno, bool rsnop,
	bool is_band_6g, bool mbo);
/* Helper fn to convert crypto nvram to hostapd.conf format */
void hapd_wpasupp_fill_pairwise(char *nv_ifname, char *name, char *out_val, int sz);
/* Helper fn to prepare r0kh string */
int wl_wlif_prepare_r0kh_string(char *nv_ifname, char *out_val, int out_sz);
/* Helper fn to prepare r1kh string */
int wl_wlif_prepare_r1kh_string(char *nv_ifname, char *out_val, int out_sz);
/* Helper fn to check if wps is possible */
bool wl_wlif_is_wps_possible(char *nv_ifname);
/* Helper fn to get the wps state */
int wl_wlif_get_wps_state(char *nv_ifname, char *out_val, int out_sz);
/* Helper fn to get wps config method */
int wl_wlif_get_wpsconfig_method(char *nvname, char *out_val, int out_sz);
/* Helper fn to generate wps device PIN */
int wl_wlif_wps_generate_device_pin(unsigned char *rand_bytes,
	char *device_pin, int device_pin_len);
/* Helper fn to get wps device PIN */
int wl_wlif_get_wps_device_pin(char *nvname, unsigned char *rand_bytes,
	char *out_val, int out_sz);
int is_saepk_enabled(char *nv_ifname);
/* Common fn to validate and fill WPA pre-shared key for WPA-PSK for both hostapd and
 * wpa_supplicant in resepctive conf files. The key can be ASCII passhrase of 8..63 characters
 * (inclusive) or a 64 hex-digit PSK (of 32 bytes). In hostapd conf file,the placeholder is
 * "wpa_passphrase" for passphrase and "wpa_psk" for hex-digit PSK. In wpa_supplicant conf file,
 * the placeholder is same - "psk" for both passphrase and PSK but passphrase is quoted and
 * hex PSK is unquoted.
 * @param hapd: TRUE if called from hostapd context, FALSE for wpa_supplicant.
 */
void hapd_wpasupp_psk_key_hndlr(char *nv_ifname, char *nv_name, char **placeholder,
	char *out_val, int out_sz, int flags);
/* This fn is invoked by new_cfg_arr, wds_cfg_arr, map_new_cfg_arr etc.
 * So be catious while modifying this fn as non-zero positive return value
 * indicates the array tuples to be skipped. Chances of exceeding array bounds
 * if return values is > no of array entries.
 */
bool hapd_wpasupp_hex_validate(const char *s);
/*
 * Escape a string for safe embedding inside single-quoted shell arguments.
 * Single quotes in the input are replaced by the POSIX '\'' sequence.
 * The output is always NUL-terminated; at most output_size-1 chars are written.
 * Safe to call with nvram_safe_get() output (which never returns NULL).
 */
void wl_wlif_shell_escape(const char *input, char *output, size_t output_size);
/*
 * Validate a DPP connector (base64url-encoded JWT).
 * Returns TRUE only when every character belongs to the base64url alphabet
 * (A-Za-z0-9 plus '-', '_', '=', '.').  No shell metacharacters exist in
 * this set, so a validated connector is safe for embedding in shell commands.
 */
bool wl_wlif_dpp_connector_validate(const char *s);
int hapd_mfp_conv_fn(char *nv_ifname, char *cfg_arr_nvname, char **ph, char *out, int sz);
int wpa_supp_key_mgmt_conv_fn(char *nv_ifname, char *cfg_arr_nvname,
		char **placeholder, char *out_val, int out_sz);
#endif	/* CONFIG_HOSTAPD */

void get_ifname_by_wlmac_prep(void);

int get_median_value(uint32 *arr, int arrsz, uint32 *median);
#endif /* _wlif_utils_h_ */
