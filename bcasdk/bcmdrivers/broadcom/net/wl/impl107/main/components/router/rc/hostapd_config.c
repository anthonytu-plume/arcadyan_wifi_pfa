/*
 * Router hostapd control script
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
 * $Id: hostapd_config.c 874933 2026-06-23 15:30:33Z $
 */

#ifdef CONFIG_HOSTAPD

#include <stdio.h>
#include <string.h>
#include <stdlib.h>
#include <unistd.h>
#include <limits.h>
#include <bcmnvram.h>
#include <shutils.h>
#include <wlutils.h>
#include <common_utils.h>
#include <wlif_utils.h>
#include <bcmutils.h>
#include <bcmdevs.h>
#include <time.h>
#include <md5.h>
#ifdef BCA_HNDROUTER
#include <sys/types.h>
#include <sys/stat.h>
#include <fcntl.h>
#include <poll.h>
#include <sys/ioctl.h>
#include <board.h>
#endif /* BCA_HNDROUTER */
#include <pthread.h>
#include <dirent.h>
#include <ctype.h>
#include <typedefs.h>
#include <net/if.h>
#include <netinet/in.h>
#include <sys/ioctl.h>
#include <arpa/inet.h>
#include <sys/socket.h>
#include <sys/stat.h>
#include <errno.h>

#include "hostapd_config.h"
#ifdef __CONFIG_IPV6__
#include <netdb.h>
#include <ifaddrs.h>
#endif /* __CONFIG_IPV6__ */

#ifndef IFNAMSIZ
#define IFNAMSIZ			16
#endif	/* IFNAMSIZ */

#ifdef HAPD_WDS_DRAFT
//#define HAPD_WDS_DBG
#endif /* HAPD_WDS_DRAFT */

#ifndef MAX_RADIO_NUM
#define MAX_RADIO_NUM			4	// Max 4 radio interfaces on router platform
#endif /* MAX_RADIO_NUM */

#define MAX_WDS_IF			16	// Max 16 WDS interfaces per radio. TODO: revisit

#ifndef MAX
#define MAX(X, Y)			((X) > (Y) ? (X) : (Y))
#endif	/* MAX */

#ifndef MIN
#define MIN(X, Y)			((X) < (Y) ? (X) : (Y))
#endif	/* MIN */

/* Swap the bytes in a 16-bits word */
#define swap16(x) (\
	(uint16)(((uint16)(x) & 0xff) << 8 | ((uint16)(x) & 0xff00) >> 8)  \
)

#define	HAPD_MAX_BUF			512
#define	HAPD_MIN_BUF			128
#define HAPD_WPA2_PSK_HEXLEN		64	/* 32 bytes hex-digit PSK */
#define HAPD_PASSPH_MIN_LEN		8	/* passphrase min length */
#define HAPD_PASSPH_MAX_LEN		63	/* passphrase max length */
/* Rounddown 215. Found through sae_pk_gen app for group 19 */
#define HAPD_SAEPK_PW_MIN_LEN		200
#define HAPD_SAEPK_PW_MAX_LEN		461	/* For group21, sec=3 */
#define HAPD_SAEPK_PW_SSID_BACKUP	"ssid_saepk_backup"
#define HAPD_SAEPK_PW_GROUP		"sae_grp_for_saepk_pwd"
#define HAPD_SAEPK_PW_LEN		"saepk_pw_len"
#define HAPD_SAEPK_PW_GROUP_BACKUP	"sae_grp_for_saepk_pwd_backup"
#define HAPD_SAEPK_PW_LEN_BACKUP	"saepk_pw_len_backup"
#define HAPD_SAEPK_PW_GROUP_DEFAULT	"19"
#define HAPD_SAEPK_PW_LEN_DEFAULT	"12"
#define HAPD_SAEPK_PW_GROUP_DEFAULT_INT	19
#define HAPD_SAEPK_PW_LEN_DEFAULT_INT	12
#define HAPD_R0KH_R1KH_KEY_LEN		16	/* R0KH or R1KH Key length */
#define HAPD_SAEPK_PW_MAXLEN_SAE_G19	"48"
#define HAPD_SAEPK_PW_MAXLEN_SAE_G19_INT	48
#define HAPD_SAEPK_PW_MAXLEN_SAE_G20_INT	76
#define HAPD_SAEPK_PW_MAXLEN_SAE_G21_INT	100
/* Values could be 19/20/21.So the string will always be of Max 3 bytes len */
#define HAPD_SAE_GROUP_NVRAM_MAX_LEN	3
/* Values could be in the range of Max 3-4 bytes length */
#define HAPD_SAEPK_PW_NVRAM_MAX_LEN	4

#define HAPD_DIR			"/var/run/hostapd"
#define HAPD_FILE_DIR			"/tmp"
#define HAPD_FILENAME_SUFFIX		"hapd.conf"
#define HAPD_PSKFILE_SUFFIX		"hapd.psk"
#define HAPD_PINFILE_SUFFIX		"hapd.pin-req"
#define WBD_HS_MAP_CONTROLLER_PREFIX    "map_ctrl_"

// Config flags
#define HAPD_CFG_DEFER			0x1	// Flag to handle a prev entry to defer
#define HAPD_CFG_IFR			0x2	// Flag to indicate interface specific settings
#define	HAPD_CFG_BSS			0x4	// Flag to indicate bss specific settings
#define HAPD_CFG_PERBSS			0x8	// Flag to indicate that nvram is per bss
#define HAPD_CFG_PERRADIO		0x10	// Flag to indicate that nvram is per radio
#define HAPD_CFG_USEDEFAULT		0x20	// Flag to write the default value in config file
#define HAPD_CFG_COMMON			(HAPD_CFG_BSS | HAPD_CFG_IFR)
#define HAPD_CFG_LRG_BUF		0x40	// Flag to allocate large size buffer to write to
						//  conf file
#define WPA_SUP_CFG_GBL			0x80	// Flag to indicate global settings for supplicant

// auth algo
#define HAPD_AUTH_OPEN_SYSTEM		1
#define HAPD_AUTH_SHARED_KEY		2

// Operation mode or hw_mode
#define	HAPD_HW_MODE_80211_A		"a"	// When operating in 5G and HT or VHT phy
#define HAPD_HW_MODE_80211_G		"g"	// when Operating in 2.4G for 802.11n phy
#define HAPD_HW_MODE_80211_B		"b"	// When operating in 2.4G for 802.11n phy

#define HAPD_IEEE8021X_SUPPORTED	"1"
#define HAPD_SUPPORTED			"1"
#define HAPD_UNSUPPORTED		"0"

#define HAPD_DISABLE_BCN		"1"	/* start BSS with beaconing disabled by default */
#define HAPD_ENABLE_BCN			"0"

// Wps cred processing attribute values
#define HAPD_WPS_DO_NOT_PROCESS_CREDS_PASS_TO_CTRL_INTERFACE		"1"
#define HAPD_WPS_PROCESS_CREDS_AND_PASS_TO_CTRL_INTERFACE		"2"

#define WPA_SUPP_FILE_DIR		"/tmp"
#define WPA_SUPP_FILENAME_SUFFIX	"wpa_supplicant.conf"

#define HAPD_START_DEFER		4	// Defer hostapd start by so much sec

#ifdef HAPD_WDS
#define WDS_DEV_NAME			"wds"
#define CTRL_IF_DIR			"/var/run"			  // ctrl if socket dir
#define GLOBAL_CTRL_IF			"/var/run/wpa_supplicant-global"  // global ctrl if socket
#define SUPPLICANT_NAME			"wpa_supplicant"
#define WDS_WPA_ROLE_AUTH		0
#define WDS_WPA_ROLE_SUP		1
#define WDS_WPA_ROLE_ERR		-1
#endif /* HAPD_WDS */

#ifndef HAPD_WPASUPP_DBG
#define HAPD_WPASUPP_DBG
#endif /* HAPD_WPASUPP_DBG */

#define HSFLG_DGAF_DS			10      /* DGAF BIT in HS FLAG.
						* Should be in sync with passpoint
						*/
#define HAPD_ENABLE			1
#define HAPD_DISABLE			0

#define SPP_AMSDU_DISABLED		0	// SPP AMSDU disabled
#define SPP_AMSDU_CAPABLE		1	// SPP AMSDU capable not required
#define SPP_AMSDU_REQUIRED		2	// SPP AMSDU required, but not capable
#define SPP_AMSDU_CAPABLE_AND_REQUIRED	3	// SPP AMSDU capable and required

#ifdef HAPD_WPASUPP_DBG
#define PRINT_IFLIST(iflist)	do {		\
	char ifname[IFNAMSIZ] = {0};		\
	char *next = NULL;			\
	foreach(ifname, iflist, next) {		\
		printf("%s ", ifname);		\
	}					\
	printf("\n");				\
} while (0);
#define ENABLE_BSS_IFLIST(iflist)	do {		\
	char ifname[IFNAMSIZ] = {0};		\
	char *next = NULL;			\
	foreach(ifname, iflist, next) {		\
		char cmd[HAPD_MIN_BUF] = {0};		\
		snprintf(cmd, sizeof(cmd), "wl -i %s bss up", ifname);	\
		system(cmd);			\
	}					\
} while (0);
#endif /* HAPD_WPASUPP_DBG */

#define HAPD_ON_PRIMARY_IFACE		0x0	/* run hostapd on primary interface */
#define HAPD_ON_VIRTUAL_IFACE		0x1	/* run hostapd on virtual interface */
#define HAPD_ON_APMLO_IFACE		0x2	/* run hostapd on virtual interface */

#define WPAX_FIELDS_NUM			8
#define SAE_FIELDS_NUM			5
#define FBT_FIELDS_NUM			9
#define RADIUS_ACC_FIELDS_NUM		7
#define RADIUS_FIELDS_NUM		(17 + RADIUS_ACC_FIELDS_NUM)
#define PREAUTH_FIELDS_NUM		1
#define WPS_FIELDS_NUM			19
#define MAP_FIELDS_NUM			3
#define WPASUPP_WPS_FIELDS_NUM		10
#define HAPD_DPP_FIELDS_NUM		5
#define WPASUPP_DPP_FIELDS_NUM		5
#define OWE_FIELDS_NUM			2
#define WPASUPP_OWE_FIELDS_NUM		3
#ifdef RDKB
#define BRCM_HOTSPOT_FIELDS_NUM		2
#endif /* RDKB */
#define WPASUPP_1X_FIELDS_NUM		6

#define HAPD_MAX_BRIDGE_NUM 16

#ifdef CONFIG_DRIVER_BRCM_MLO
/* Macros for MLO configuration */
#define MLO_INVALID		-1
#define MLO_PSEUDO_MLD_ID	255
#define BRCM_MLO_FIELDS_NUM	2
#endif /* CONFIG_DRIVER_BRCM_MLO */

#define WPASUPP_LOG_PATH		"/tmp/supp_logs"
#define WPASUPP_LOG_LEN			50
#define WPASUPP_SUBCMD_LEN		200
#define WPASUPP_TIMESTAMP_LEN		30

/* Wpa supp conf variable name to indicate support for generational capabilities */
#define WPASUPP_GEN_CAP_SUPPORT "wfa_gen_capa"

/* Per radio structure to hold info on WDS interfaces with role as SUPPLICANT.
 * Max 4 WDS interfaces per radio.A WDS ifce is assigned the role of SUPPLICANT if its
 * primary radio ifce MAC address < MAC addresss of its WDS peer.
 */
struct hapd_wpasupp_wds_info {
	uint8 wds_if_count; // No of WDS interfaces with role as supplicant for the radio.
	uint8 wds_idx[MAX_WDS_IF]; // array to hold the index of WDS ifce(s) with SUPPLICANT role.
	char wds_ifname[MAX_WDS_IF][IFNAMSIZ]; // wdsx.y.1, wdsx.y.2, wdsx.y.3, wdsx.y.4
	char wds_peers_mac_arr[MAX_WDS_IF][ETHER_ADDR_LEN]; // MAC address of WDS peer(s)
};

typedef struct hapd_wpasupp_wds_info  hapd_wpasupp_wds_info_t;

#define WPA_PSK_FLAG_IS_WPASUPP			(0)
#define WPA_PSK_FLAG_IS_HAPD			(1 << 0)
#define WPA_PSK_FLAG_IS_SAE_ONLY		(1 << 1)

extern void RAND_bytes(unsigned char *buf, int num);

static bool hapd_is_cap_set(char *nv_ifname, char *cap_needle);

typedef struct hapd_nvram_config hapd_nvram_config_t;

/* Fn ptr for the conversion functions
 * @param nv_ifname		interface name in the format as stored in nvram (wlX / wlX.Y / ...)
 * @param cfg_arr_nvname	nvram name as in cfg_arr, without iface/bss prefix.
 * @param placeholder		placeholder string as in cfg_arr to be written into hostapd or
				wpa_supplicant conf file. Can be over-written by conv callback fn.
 * @out_val			output value after conversion. To be filled against placeholder in
				hostapd/wpa_supplicant conf file.
 * @out_sz			length of the out_val buffer.
 * @return			0 on success -1 on error.Any +ve value implies next defer count.
 */
typedef int (*hapd_convert_fn)
	(char *nv_ifname, char *cfg_arr_nvname, char **placeholder, char *out_val, int out_sz);

#ifdef CONFIG_DRIVER_BRCM_MLO
static int hapd_wpasupp_link_config_conv_fn(char *nv_ifname, char *cfg_arr_nvname,
		char **placeholder, char *out_val, int out_sz);
static int hapd_wpasupp_ap_scan_config_conv_fn(char *nv_ifname, char *cfg_arr_nvname,
		char **placeholder, char *out_val, int out_sz);
static int wpa_supp_eht_features_conv_fn(char *nv_ifname, char *cfg_arr_nvname,
		char **placeholder, char *out_val, int out_sz);
static int wpa_supp_gen_cap_suport_conv_fn(char *nv_ifname, char *cfg_arr_nvname,
		char **placeholder, char *out_val, int out_sz);
static int wpa_supp_gen_cap_supp_conv_fn(char *nv_ifname, char *cfg_arr_nvname,
		char **placeholder, char *out_val, int out_sz);
static int wpa_supp_gen_cap_cert_conv_fn(char *nv_ifname, char *cfg_arr_nvname,
		char **placeholder, char *out_val, int out_sz);
static int hapd_wpasupp_eht_features_conv_fn(char *nv_ifname, char *cfg_arr_nvname,
		char **placeholder, char *out_val, int out_sz);
static int
hapd_wpasupp_connect_pref_link_config_conv_fn(char *nv_ifname, char *cfg_arr_nvname,
	char **placeholder, char *out_val, int out_sz);
#endif /* CONFIG_DRIVER_BRCM_MLO */
/* hostapd callbacks */
static int hapd_br_conv_fn(char *nv_ifnm, char *cfg_arr_nvname, char **ph, char *out, int sz);
static int hapd_phytype_conv_fn(char *nv_ifnm, char *cfg_arr_nvname, char **ph, char *out, int sz);
static int hapd_channel_conv_fn(char *nv_ifnm, char *cfg_arr_nvname, char **ph, char *out, int sz);
static int hapd_auth_conv_fn(char *nv_ifnm, char *cfg_arr_nvname, char **ph, char *out, int sz);
static int hapd_wep_conv_fn(char *nv_ifnm, char *cfg_arr_nvname, char **ph, char *out, int sz);
static int hapd_wep_key_conv_fn(char *nv_ifnm, char *cfg_arr_nvname, char **ph, char *out, int sz);
static int hapd_fbt_mdid_conv_fn(char *nv_if, char *cfg_arr_nvname, char **ph, char *out, int sz);
static int hapd_r1kh_id_conv_fn(char *nv_ifnm, char *cfg_arr_nvname, char **ph, char *out, int sz);
static int hapd_fbtap_r0kh_conv_fn(char *nv_if, char *cfg_arr_nv, char **ph, char *out, int sz);
static int hapd_fbtap_r1kh_conv_fn(char *nv_if, char *cfg_arr_nv, char **ph, char *out, int sz);
static int hapd_key_mgmt_conv_fn(char *nv_if, char *cfg_arr_nvname, char **ph, char *out, int sz);
static int hapd_preauth_conv_fn(char *nv_if, char *cfg_arr_nvname, char **ph, char *out, int sz);
static int hapd_preauth_interfaces_conv_fn(char *nvif, char *carr_nv, char **ph, char *out, int sz);
static int hapd_own_ip_addr_conv_fn(char *nvif, char *carr_nv, char **ph, char *out, int sz);
static int hapd_nas_id_conv_fn(char *nvif, char *carr_nv, char **ph, char *out, int sz);
static int hapd_radius_client_addr_conv_fn(char *nvif, char *carr_nv, char **ph, char *out, int sz);
static int hapd_radius_akm_conv_fn(char *nv_if, char *cfg_arr_nv, char **ph, char *out, int sz);
static int hapd_secondary_radius_server_conv_fn(char *nv_if,
		char *cfg_arr_nv, char **ph, char *out, int sz);
static int hapd_acct_server_conv_fn(char *nv_if, char *cfg_arr_nv, char **ph, char *out, int sz);
static int hapd_acct_interim_interval_conv_fn(char *nv_if,
		char *cfg_arr_nv, char **ph, char *out, int sz);
static int hapd_secondary_acct_server_conv_fn(char *nv_if,
		char *cfg_arr_nv, char **ph, char *out, int sz);
static int hapd_radius_das_port_conv_fn(char *nv_if,
		char *cfg_arr_nv, char **ph, char *out, int sz);
static int hapd_radius_das_client_conv_fn(char *nv_if,
		char *cfg_arr_nv, char **ph, char *out, int sz);
static int hapd_wpsstate_conv_fn(char *nv_if, char *cfg_arr_nvname, char **ph, char *out, int sz);
static int hapd_wps_aplockdown_conv_fn(char *nvif, char *cfg_arr_nv, char **ph, char *out, int sz);
static int hapd_wps_device_pin_conv_fn(char *nvif, char *cfg_arr_nv, char **ph, char *out, int sz);
static int hapd_wps_rf_bands_conv_fn(char *nv_if, char *cfg_arr_nv, char **ph, char *out, int sz);
static int hapd_wpsuuid_conv_fn(char *nv_if, char *cfg_arr_nvname, char **ph, char *out, int sz);
static int hapd_wpsconfig_method_conv_fn(char *nvif, char *carr_nv, char **ph, char *out, int sz);
static int hapd_wps_upnp_conv_fn(char *nvif, char *carr_nv, char **ph, char *out, int sz);
static int hapd_bcn_prot_conv_fn(char *nv_ifname, char *cfg_arr_nvname, char **ph,
	char *out, int sz);
static int hapd_sae_pwe_conv_fn(char *nv_ifname, char *cfg_arr_nvname, char **ph,
	char *out, int sz);
static int hapd_mfp_cipher_conv_fn(char *nv_ifname, char *cfg_arr_nvname, char **ph,
	char *out_val, int out_sz);
#ifdef CONFIG_PASN
static int ftm_mode_conv_fn(char *nv_if, char *cfg_arr_nvname, char **ph, char *out, int sz);
static int pasn_noauth_conv_fn(char *nv_if, char *cfg_arr_nvname, char **ph, char *out, int sz);
#endif /* CONFIG_PASN */
#if defined(MULTIAP)
static int hapd_map_conv_fn(char *nv_ifname, char *cfg_arr_nvname, char **ph, char *out, int sz);
static int hapd_wpsmap_conv_fn(char *nvif, char *cfg_arr_nv, char **placeholder, char *out, int sz);
static int wpa_supp_map_conv_fn(char *nv_ifnm, char *cfg_arr_nvname, char **ph, char *out, int sz);
#endif	/* MULTIAP */
static int hapd_wmmconfig_conv_fn(char *nv_if, char *cfg_arr_nvname, char **ph, char *out, int sz);
static int start_disabled_conv_fn(char *nv_ifname, char *cfg_arr_nvname, char **ph, char *out_val,
		int out_sz);
static int hapd_sae_immediate_confirm_conv_fn(char *nv_ifname, char *cfg_arr_nvname, char **ph,
		char *out_val, int out_sz);
static int hapd_osen_conv_fn(char *nv_ifname, char *cfg_arr_nvname, char **ph, char *out, int sz);
static int hapd_dgaf_conv_fn(char *nv_ifname, char *cfg_arr_nvname, char **ph, char *out, int sz);
static int hapd_11d_conv_fn(char *nv_ifname, char *cfg_arr_nvname, char **ph, char *out, int sz);
static int hapd_11h_conv_fn(char *nv_ifname, char *cfg_arr_nvname, char **ph, char *out, int sz);
static int hapd_cc_conv_fn(char *nv_ifname, char *cfg_arr_nvname, char **ph, char *out, int sz);
static int hapd_dtim_conv_fn(char *nvif, char *cfg_arr_nv, char **placeholder, char *out, int sz);
static int hapd_bi_conv_fn(char *nv_if, char *cfg_arr_nv, char **placeholder, char *out, int sz);
static int hapd_dpp_connector_conv_fn(char *nv_ifname, char *cfg_arr_nvname, char **ph,
		char *out_val, int out_sz);
static int hapd_dpp_controller_conv_fn(char *nv_ifname, char *cfg_arr_nvname, char **ph,
		char *out_val, int out_sz);
static int wpa_supp_dpp_connector_conv_fn(char *nv_ifname, char *cfg_arr_nvname,
		char **ph, char *out_val, int out_sz);
static int wpa_supp_owe_group_conv_fn(char *nv_ifname, char *cfg_arr_nvname, char **ph,
		char *out_val, int out_sz);
static int wpa_supp_owe_only_conv_fn(char *nv_ifname, char *cfg_arr_nvname, char **ph,
		char *out_val, int out_sz);
static int wpa_supp_owe_ptk_workaround_conv_fn(char *nv_ifname, char *cfg_arr_nvname, char **ph,
		char *out_val, int out_sz);
static int hapd_owe_groups_conv_fn(char *nv_ifname, char *cfg_arr_nvname, char **ph,
		char *out_val, int out_sz);
static int hapd_owe_trans_ifname_conv_fn(char *nv_ifname, char *cfg_arr_nvname, char **ph,
		char *out_val, int out_sz);
static int hapd_spp_amsdu_conv_fn(char *nv_ifname, char *cfg_arr_nvname, char **ph,
		char *out_val, int out_sz);
#ifdef RDKB
static int hapd_rdk_radius_greylist_conv_fn(char *nv_ifname, char *cfg_arr_nvname,
		char **ph, char *out, int sz);
static int hapd_brcm_hs20_conv_fn(char *nv_ifname, char *cfg_arr_nvname,
		char **ph, char *out, int sz);
static int hapd_hs20_release_conv_fn(char *nv_ifname, char *cfg_arr_nvname,
		char **ph, char *out, int sz);
#endif /* RDKB */

/* hostapd, wpa_supplicant common helper functions */
static bool hapd_validate_saepk_pw(char *nv_ifname);
static bool is_new_saepk_pw_needed(char *nv_ifname, char *ssid_nvram, char *pgrp, char *psae_grp,
	uint *sae_group, char *pw_len, char *plambda);
static bool hapd_store_saepk_config(char *saepk, char *nv_ifname, char *pgrp, char *plambda);
static void hapd_cleanup_saepk_config(char *nv_ifname);
static void hapd_gen_saepk_pw(char *nv_ifname);
static uint is_saepk_pw_len_valid(uint len, uint group);
static uint is_saepk_pw_len_in_wpapsk_range(uint len);
static bool hapd_wpasupp_is_ifce_ap(const char *ifname);
static bool hapd_wpasupp_is_bss_enabled(const char* ifname);
static bool hapd_wpasupp_is_primary_ifce(const char *ifname);
static void hapd_wpasupp_set_deferred(int cur_pos, int count);
static void hapd_wpasupp_get_filtered_ifnames_list(char *iflist, char *fltrd_iflist, int flist_sz);
static void hapd_wpasupp_get_primary_virtual_iflist(char *flist, char *plist, char *slist, int sz);
static void hapd_wpasupp_get_ap_sta_iflist(char *flist,	char *aplist, char *stalist, int sz);
static void hapd_wpasupp_get_radio_list(char *ifnames_list, char *rlist, int rlistsz, int idx);
static int hapd_wpasupp_get_primary_ifce(char *nv_ifname, char *wlpr_ifname, int sz);
static int hapd_saepk_key_hndlr(char *nv_ifname, char *nv_name, char **ph,
	char *out, int out_sz, int flags);
static bool hapd_wpasupp_is_ifce_monitormode(const char *ifname);

/* hostapd helper functions */
static void hapd_fill_nvrams_to_config_file(FILE *fp, char *nv_ifname, uint32 flags);
static int hapd_get_config_filename(char *nv_ifname, char *o_fname, int sz,
		uint32 *o_flgs, int mode);
static int hapd_create_config_file(char *nv_ifname, char *filename, uint32 flags);
static int hapd_wps_add_sae_enabled(char *nv_ifname);

/* wpa_supplicant helper functions */
static int wpa_supp_create_config_file(char *nv_ifname, char *filename, uint32 flags,
		int idx, hapd_wpasupp_wds_info_t *wdsi_ptr);

static int wpa_supp_get_config_filename(char *nv_ifname, char *o_fname, int size, uint32 *o_flgs);
static void wpa_supp_set_deferred(hapd_nvram_config_t *cfg_arr, int cur_pos, int count);
static void wpa_supp_fill_nvrams_to_config_file(FILE *fp, char *nv_ifname, uint32 flags,
	hapd_nvram_config_t *cfg_arr);

/* wpa_supplicant callbacks */
static int wpa_supp_wps_conv_fn(char *nv_ifname, char *cfg_arr_nvname,
	char **placeholder, char *out_val, int out_sz);
static int wpa_supp_wps_cred_processing_conv_fn(char *nv_ifname, char *cfg_arr_nvname,
	char **placeholder, char *out_val, int out_sz);
#ifdef CONFIG_PASN
static int wpa_supp_disable_nw_conv_fn(char *nv_ifname, char *cfg_arr_nvname,
		char **placeholder, char *out_val, int out_sz);
static int wpa_urnm_mfpr_conv_fn(char *nv_ifname, char *cfg_arr_nvname,
		char **placeholder, char *out_val, int out_sz);
#endif /* CONFIG_PASN */
static int wpa_supp_group_conv_fn(char *nv_ifname, char *cfg_arr_nvname,
                char **placeholder, char *out_val, int out_sz);
static int wpa_supp_1x_conv_fn(char *nv_ifname, char *cfg_arr_nvname,
		char **placeholder, char *out_val, int out_sz);
static int wpa_supp_ssid_conv_fn(char *nv_ifname, char *cfg_arr_nvname,
		char **placeholder, char *out_val, int out_sz);

int start_hostapd(char *fltrd_iflist, char *pri_iflist, char *vr_iflist, int link_count);
static int start_wpa_supplicant(int idx, char *iflist, hapd_wpasupp_wds_info_t *wdsi_ptr);

#define WAIT_HOSTAPD_MAX_TIME 5 /* seconds */
static void stop_hostapd_per_radio(int radio_idx);
static void stop_wpa_supplicant_per_radio(int radio_idx);
static int get_hostapd_wpasupp_pid(int radio_idx, pid_t *pid, char *proc_name, int proc_name_sz);

#ifdef HAPD_WDS_DRAFT
static void hapd_wpasupp_init_wds_info_arr(hapd_wpasupp_wds_info_t wdsi_arr[]);
static int hapd_wpasupp_get_pr_if_mac_addr(unsigned char pr_if_mac_arr[][ETHER_ADDR_LEN]);
static int hapd_wpasupp_get_wds_peer_mac_list(unsigned char wds_peer_mac_list_arr[][HAPD_MAX_BUF]);
static int hapd_wpasupp_cp_peer_mac(const char *a, unsigned char *e);
static int hapd_wpasupp_fill_wds_info(hapd_wpasupp_wds_info_t wdsi_arr[],
		unsigned char wds_peer_mac_list_arr[][HAPD_MAX_BUF],
		unsigned char pr_if_mac_arr[][ETHER_ADDR_LEN]);
#ifdef HAPD_WDS_DBG
void hapd_wpasupp_print_wds_peer_mac_list(unsigned char wds_peer_mac_list_arr[][HAPD_MAX_BUF]);
int hapd_wpasupp_print_wds_info(hapd_wpasupp_wds_info_t wdsi_arr[MAX_RADIO_NUM]);
#endif /* HAPD_WDS_DBG */
#endif /* HAPD_WDS_DRAFT */

#ifdef HAPD_WDS
void hapd_wpasupp_wds_hndlr(const char *pkt);
bool hapd_wpasupp_is_ps_running(const char *ps_name);
void wpasupp_add_and_enable_network(char *ifname);
#endif /* HAPD_WDS */

int start_hapd_wpasupp();
void stop_hapd_wpasupp();
int start_hapd_wpasupp_per_radio(int radio_idx);
void stop_hapd_wpasupp_per_radio(int radio_idx);
static void hapd_wpasupp_get_radio_ifnames_list(char *radio_iflist[]);

struct hapd_nvram_config
{
	char *nv_name;			/* nvram name without iface/bss prefix */
	char *placeholder;		/* If this changes dynamically, reassign on each call */
	uint32 flags;			/* flags of type CFG_XXX */
	char *def_val;			/* default value. Can be used for testing and in some cases
					 * we can directly write into hostapd config file
					 */
	hapd_convert_fn cb_fn;		/* convertion callback function ptr */
};

/* In a repeater with multiple virtual/secondary interfaces as BSS' AP, the radio parameters such as
 * interface, hw_mode and channel fields of hostapd.conf file are to be filled only once for the
 * first virtual interface. Rest of BSS specific settings are filled as usual for all the BSS'.
 * In this case, the first virtual interface acts like a regualr primary interface (ethX)
 */

bool radio_params_set[MAX_RADIO_NUM] = {FALSE};

/* cache primary ifname's in wlX format */
char ifname_arr[MAX_RADIO_NUM][IFNAMSIZ] = {{0}};

/*
 * Presently the nvram order is important as for nvram's some specific value
 * we are defering the next array elements.
 * For exp: when wep is disabled we are defering key1, key2 key3 and key4 entries.
 */
static hapd_nvram_config_t cfg_arr[] =
{
	{"ifname", "interface", (HAPD_CFG_IFR | HAPD_CFG_PERBSS), "eth0", NULL},
	{"phytype", "hw_mode", (HAPD_CFG_IFR | HAPD_CFG_PERBSS), "g", hapd_phytype_conv_fn},
	{"chanspec", "channel", (HAPD_CFG_IFR | HAPD_CFG_PERBSS), "11", hapd_channel_conv_fn},
	{"country_code", "country_code", (HAPD_CFG_IFR | HAPD_CFG_PERBSS), "US", hapd_cc_conv_fn},
	{"reg_mode", "ieee80211d", (HAPD_CFG_IFR | HAPD_CFG_PERBSS), "1", hapd_11d_conv_fn},
	{"reg_mode", "ieee80211h", (HAPD_CFG_IFR | HAPD_CFG_PERBSS), "1", hapd_11h_conv_fn},
	{"bcn", "beacon_int", (HAPD_CFG_IFR | HAPD_CFG_PERBSS), "100", hapd_bi_conv_fn},
	{"ifname", "bss", (HAPD_CFG_BSS | HAPD_CFG_PERBSS), "wl0.1", NULL},
	{"lan_ifname", "bridge", (HAPD_CFG_COMMON | HAPD_CFG_PERBSS), "br0", hapd_br_conv_fn},
	{"dtim", "dtim_period", (HAPD_CFG_COMMON | HAPD_CFG_PERBSS), "2", hapd_dtim_conv_fn},
	{"", "ctrl_interface", (HAPD_CFG_COMMON | HAPD_CFG_PERBSS | HAPD_CFG_USEDEFAULT),
		HAPD_DIR, NULL},
	{"hwaddr", "bssid", (HAPD_CFG_BSS | HAPD_CFG_PERBSS), "00:00:00:00:00:00", NULL},
	{"ssid", "ssid", (HAPD_CFG_COMMON | HAPD_CFG_PERBSS), "Broadcom", NULL},
	{"auth", "auth_algs", (HAPD_CFG_COMMON | HAPD_CFG_PERBSS), "1", hapd_auth_conv_fn},
	{"ap_isolate", "ap_isolate", (HAPD_CFG_COMMON | HAPD_CFG_PERBSS), "0", NULL},
	{"closed", "ignore_broadcast_ssid", (HAPD_CFG_COMMON | HAPD_CFG_PERBSS), "0", NULL},
	// wep_def_key and from key0 till key4 vals are dependent on the wep nvram.
	{"key", "wep_default_key", (HAPD_CFG_COMMON | HAPD_CFG_PERBSS), "0", hapd_wep_conv_fn},
	{"key1", "wep_key0", (HAPD_CFG_COMMON | HAPD_CFG_PERBSS), "1234567890",
		hapd_wep_key_conv_fn},
	{"key2", "wep_key1", (HAPD_CFG_COMMON | HAPD_CFG_PERBSS), "1234567890",
		hapd_wep_key_conv_fn},
	{"key3", "wep_key2", (HAPD_CFG_COMMON | HAPD_CFG_PERBSS), "1234567890",
		hapd_wep_key_conv_fn},
	{"key4", "wep_key3", (HAPD_CFG_COMMON | HAPD_CFG_PERBSS), "1234567890",
		hapd_wep_key_conv_fn},
	// wpa, akm rsn and wpa_psk vals fbt are dependent on the akm and wep nvram.
	{"wpa",	"wpa", (HAPD_CFG_COMMON | HAPD_CFG_PERBSS), "0", hapd_key_mgmt_conv_fn},
	{"akm",	"wpa_key_mgmt",	(HAPD_CFG_COMMON | HAPD_CFG_PERBSS),
		"WPA-PSK", hapd_key_mgmt_conv_fn},
	{"crypto", "wpa_pairwise", (HAPD_CFG_COMMON | HAPD_CFG_PERBSS),
		"CCMP", hapd_key_mgmt_conv_fn},
	{"wpa_gtk_rekey", "wpa_group_rekey", (HAPD_CFG_COMMON | HAPD_CFG_PERBSS), "0", NULL},
	{"wpa_ptk_rekey", "wpa_ptk_rekey", (HAPD_CFG_COMMON | HAPD_CFG_PERBSS), "0", NULL},
	{"wpa_pairwise_retries", "wpa_pairwise_update_count", (HAPD_CFG_COMMON | HAPD_CFG_PERBSS),
		"4", NULL},
	{"wpa_pmk_lifetime", "dot11RSNAConfigPMKLifetime", (HAPD_CFG_COMMON | HAPD_CFG_PERBSS),
		"", NULL},
	// The placeholder field is modified run-time based on passphrase or PSK in psk_key_hndlr()
	{"wpa_psk", "wpa_passphrase", (HAPD_CFG_COMMON | HAPD_CFG_PERBSS), "12345678",
		hapd_key_mgmt_conv_fn},
	{"sae_password", "sae_password", (HAPD_CFG_COMMON | HAPD_CFG_PERBSS), "",
		hapd_key_mgmt_conv_fn},
	{"mfp",	"sae_require_mfp", (HAPD_CFG_COMMON | HAPD_CFG_PERBSS), "0", hapd_key_mgmt_conv_fn},
	{"sae_anti_clog_threshold", "sae_anti_clogging_threshold",
		(HAPD_CFG_COMMON | HAPD_CFG_PERBSS), "5", NULL},
	{"sae_sync", "sae_sync", (HAPD_CFG_COMMON | HAPD_CFG_PERBSS), "5", NULL},
	{"sae_groups", "sae_groups", (HAPD_CFG_COMMON | HAPD_CFG_PERBSS), "19", NULL},
	{"sae_pwe", "sae_pwe", (HAPD_CFG_COMMON | HAPD_CFG_PERBSS), "0", hapd_sae_pwe_conv_fn},
	{"mfp",	"ieee80211w", (HAPD_CFG_COMMON | HAPD_CFG_PERBSS), "0", hapd_mfp_conv_fn},
	{"fbt_mdid", "mobility_domain", (HAPD_CFG_COMMON | HAPD_CFG_PERBSS), NULL,
			hapd_fbt_mdid_conv_fn},
	{"r0kh_id", "nas_identifier", (HAPD_CFG_COMMON | HAPD_CFG_PERBSS), NULL, NULL},
	{"r1kh_id", "r1_key_holder", (HAPD_CFG_COMMON | HAPD_CFG_PERBSS), NULL,
			hapd_r1kh_id_conv_fn},
	{"fbt_reassoc_time", "reassociation_deadline", (HAPD_CFG_COMMON | HAPD_CFG_PERBSS),
			"1000", NULL},
	{"fbtoverds", "ft_over_ds", (HAPD_CFG_COMMON | HAPD_CFG_PERBSS), NULL, NULL},
	{"r0kh", "r0kh", (HAPD_CFG_COMMON | HAPD_CFG_PERBSS | HAPD_CFG_LRG_BUF), NULL,
			hapd_fbtap_r0kh_conv_fn},
	{"r1kh", "r1kh", (HAPD_CFG_COMMON | HAPD_CFG_PERBSS | HAPD_CFG_LRG_BUF), NULL,
			hapd_fbtap_r1kh_conv_fn},
	{"fbt_generate_local", "ft_psk_generate_local", (HAPD_CFG_COMMON | HAPD_CFG_PERBSS), "0",
			NULL},
	{"", "pmk_r1_push", (HAPD_CFG_COMMON | HAPD_CFG_PERBSS | HAPD_CFG_USEDEFAULT), "1", NULL},
	// Setting for radius server
	{"akm", "ieee8021x", (HAPD_CFG_COMMON | HAPD_CFG_PERBSS), "0", hapd_radius_akm_conv_fn},
	{"preauth", "rsn_preauth", (HAPD_CFG_COMMON | HAPD_CFG_PERBSS), "1", hapd_preauth_conv_fn},
	{"preauth", "rsn_preauth_interfaces", (HAPD_CFG_COMMON | HAPD_CFG_PERBSS), "",
		hapd_preauth_interfaces_conv_fn},
	{"", "own_ip_addr", (HAPD_CFG_COMMON), "127.0.0.1", hapd_own_ip_addr_conv_fn},
	{"r0kh_id", "nas_identifier", (HAPD_CFG_COMMON | HAPD_CFG_PERBSS), NULL,
		hapd_nas_id_conv_fn},
	{"", "radius_client_addr", (HAPD_CFG_COMMON), "127.0.0.1", hapd_radius_client_addr_conv_fn},
	{"radius_ipaddr", "auth_server_addr", (HAPD_CFG_COMMON | HAPD_CFG_PERBSS), "0.0.0.0", NULL},
	{"radius_port", "auth_server_port", (HAPD_CFG_COMMON | HAPD_CFG_PERBSS), "1812", NULL},
	{"radius_key", "auth_server_shared_secret", (HAPD_CFG_COMMON | HAPD_CFG_PERBSS),
		"12345678", NULL},
	{"radius2_ipaddr", "auth_server_addr", (HAPD_CFG_COMMON | HAPD_CFG_PERBSS), "0.0.0.0",
		hapd_secondary_radius_server_conv_fn},
	{"radius2_port", "auth_server_port", (HAPD_CFG_COMMON | HAPD_CFG_PERBSS), "1812", NULL},
	{"radius2_key", "auth_server_shared_secret", (HAPD_CFG_COMMON | HAPD_CFG_PERBSS),
		"12345678", NULL},
	{"radius_acct_ipaddr", "acct_server_addr", (HAPD_CFG_COMMON | HAPD_CFG_PERBSS),
		"0.0.0.0", hapd_acct_server_conv_fn},
	{"radius_acct_port", "acct_server_port", (HAPD_CFG_COMMON | HAPD_CFG_PERBSS),
		"1813", NULL},
	{"radius_acct_key", "acct_server_shared_secret", (HAPD_CFG_COMMON | HAPD_CFG_PERBSS),
		"12345678", NULL},
	{"radius_acct_interim_interval", "radius_acct_interim_interval",
		(HAPD_CFG_COMMON | HAPD_CFG_PERBSS), "600", hapd_acct_interim_interval_conv_fn},
	{"radius_acct2_ipaddr", "acct_server_addr", (HAPD_CFG_COMMON | HAPD_CFG_PERBSS),
		"0.0.0.0", hapd_secondary_acct_server_conv_fn},
	{"radius_acct2_port", "acct_server_port", (HAPD_CFG_COMMON | HAPD_CFG_PERBSS),
		"1813", NULL},
	{"radius_acct2_key", "acct_server_shared_secret", (HAPD_CFG_COMMON | HAPD_CFG_PERBSS),
		"12345678", NULL},
	{"radius_das_port", "radius_das_port", (HAPD_CFG_COMMON | HAPD_CFG_PERBSS), "",
		hapd_radius_das_port_conv_fn},
	{"", "radius_das_client", (HAPD_CFG_COMMON | HAPD_CFG_PERBSS), "",
		hapd_radius_das_client_conv_fn},
	{"radius_reauth_interval", "eap_reauth_period", (HAPD_CFG_COMMON | HAPD_CFG_PERBSS),
		"", NULL},
	{"radius_operator_name", "radius_auth_req_attr", (HAPD_CFG_COMMON | HAPD_CFG_PERRADIO),
		"", NULL},
	{"radius_location_data", "radius_auth_req_attr", (HAPD_CFG_COMMON | HAPD_CFG_PERRADIO),
		"", NULL},
	{"mfp", "group_mgmt_cipher", (HAPD_CFG_COMMON | HAPD_CFG_PERBSS), "AES-128-CMAC",
			hapd_mfp_cipher_conv_fn},
	{"hsflag", "disable_dgaf", (HAPD_CFG_COMMON | HAPD_CFG_PERBSS), "0", hapd_dgaf_conv_fn},
	{"hs20_deauth_req_timeout", "hs20_deauth_req_timeout",
			(HAPD_CFG_COMMON | HAPD_CFG_PERBSS), "0", NULL},
	{"akm", "osen", (HAPD_CFG_COMMON | HAPD_CFG_PERBSS), "0", hapd_osen_conv_fn},
	// Settings for wps
	{"wps_mode", "wps_state", (HAPD_CFG_COMMON | HAPD_CFG_PERBSS), "2", hapd_wpsstate_conv_fn},
	{"", "wps_independent", (HAPD_CFG_COMMON | HAPD_CFG_USEDEFAULT), "1", NULL},
	{"wps_aplockdown", "ap_setup_locked", (HAPD_CFG_COMMON), "0", hapd_wps_aplockdown_conv_fn},
	{"", "uuid", (HAPD_CFG_COMMON), "", hapd_wpsuuid_conv_fn},
	{"wps_device_name", "device_name", (HAPD_CFG_COMMON), "BroadcomAP", NULL},
	{"wps_mfstring", "manufacturer", (HAPD_CFG_COMMON), "Broadcom", NULL},
	{"wps_modelname", "model_name", (HAPD_CFG_COMMON), "Broadcom", NULL},
	{"wps_modelnum", "model_number", (HAPD_CFG_COMMON), "1234", NULL},
	{"boardnum", "serial_number", (HAPD_CFG_COMMON), "267", NULL},
	{"", "os_version", (HAPD_CFG_COMMON | HAPD_CFG_USEDEFAULT), "134217728", NULL},
	{"", "device_type", (HAPD_CFG_COMMON | HAPD_CFG_USEDEFAULT), "6-0050F204-1", NULL},
	{"wps_config_method", "config_methods", (HAPD_CFG_COMMON),
		"label display push_button keypad", hapd_wpsconfig_method_conv_fn},
	{"wps_device_pin", "ap_pin", (HAPD_CFG_COMMON), "", hapd_wps_device_pin_conv_fn},
	{"", "wps_cred_processing", (HAPD_CFG_COMMON | HAPD_CFG_USEDEFAULT),
		HAPD_WPS_PROCESS_CREDS_AND_PASS_TO_CTRL_INTERFACE, NULL},
	{"", "wps_rf_bands", (HAPD_CFG_COMMON), "", hapd_wps_rf_bands_conv_fn},
	{"wps_upnp_support", "upnp_iface", (HAPD_CFG_COMMON | HAPD_CFG_PERBSS), "",
		hapd_wps_upnp_conv_fn},
	{"", "friendly_name", (HAPD_CFG_COMMON | HAPD_CFG_USEDEFAULT), "WPS Access Point", NULL},
	{"", "eap_server", (HAPD_CFG_COMMON | HAPD_CFG_USEDEFAULT), "1", NULL},
	{"wps_cred_add_sae", "wps_cred_add_sae", (HAPD_CFG_COMMON | HAPD_CFG_PERBSS), "0", NULL},
#if defined(MULTIAP)
	{"map", "multi_ap", (HAPD_CFG_COMMON | HAPD_CFG_PERBSS), "", hapd_map_conv_fn},
	{"bh_ssid", "multi_ap_backhaul_ssid", (HAPD_CFG_COMMON | HAPD_CFG_PERBSS), "",
		hapd_wpsmap_conv_fn},
	{"bh_psk", "multi_ap_backhaul_wpa_passphrase", (HAPD_CFG_COMMON | HAPD_CFG_PERBSS), "",
		hapd_wpsmap_conv_fn},
#endif	/* MULTIAP */
	{"wme_bss_disable", "wmm_enabled", (HAPD_CFG_COMMON | HAPD_CFG_PERBSS), "0",
		hapd_wmmconfig_conv_fn},
	{"bss_bcn_disabled", "start_disabled", (HAPD_CFG_COMMON | HAPD_CFG_PERBSS), "1",
		start_disabled_conv_fn},
	{"dpp_connector", "dpp_connector", (HAPD_CFG_COMMON | HAPD_CFG_PERBSS), "",
		hapd_dpp_connector_conv_fn},
	{"dpp_csign", "dpp_csign", (HAPD_CFG_COMMON | HAPD_CFG_PERBSS), "", NULL},
	{"dpp_netaccess_key", "dpp_netaccesskey", (HAPD_CFG_COMMON | HAPD_CFG_PERBSS), "", NULL},
	{"dpp_pfs", "dpp_pfs", (HAPD_CFG_COMMON | HAPD_CFG_PERBSS), "0", NULL},
	{"dpp_mud_url", "dpp_mud_url", (HAPD_CFG_COMMON | HAPD_CFG_PERBSS),
		"https://example.com/mud", NULL},
	{"dpp_configurator_connectivity", "dpp_configurator_connectivity",
		(HAPD_CFG_COMMON | HAPD_CFG_PERBSS), "0", NULL},
	{"", "dpp_controller", (HAPD_CFG_COMMON | HAPD_CFG_PERBSS), "",
		hapd_dpp_controller_conv_fn},
	{"dpp_name", "dpp_name", HAPD_CFG_COMMON, "", NULL},
	{"owe_groups", "owe_groups", (HAPD_CFG_COMMON | HAPD_CFG_PERBSS), "19",
		hapd_owe_groups_conv_fn},
	{"owe_ptk_workaround", "owe_ptk_workaround", (HAPD_CFG_COMMON | HAPD_CFG_PERBSS),
		"1", NULL},
	{"owe_transition_ifname", "owe_transition_ifname", (HAPD_CFG_COMMON | HAPD_CFG_PERBSS),
		"", hapd_owe_trans_ifname_conv_fn},
	{"beacon_prot", "beacon_prot", (HAPD_CFG_COMMON | HAPD_CFG_PERBSS),
		"0", hapd_bcn_prot_conv_fn},
	{"ocv", "ocv", (HAPD_CFG_COMMON | HAPD_CFG_PERBSS), "0", NULL},
	{"spp_amsdu", "spp_amsdu", (HAPD_CFG_COMMON | HAPD_CFG_PERBSS),
		"0", hapd_spp_amsdu_conv_fn},
	{"transition_disable", "transition_disable", (HAPD_CFG_COMMON | HAPD_CFG_PERBSS),
		"0", NULL},
	{"ft_rrb_lo_sock", "ft_rrb_lo_sock", (HAPD_CFG_IFR | HAPD_CFG_PERBSS), "1", NULL},
#ifdef RDKB
	{"rdk_radius_greylist", "rdk_greylist", (HAPD_CFG_COMMON | HAPD_CFG_PERBSS),
		"0", hapd_rdk_radius_greylist_conv_fn},
	{"vlan_id", "ap_vlan", (HAPD_CFG_COMMON | HAPD_CFG_PERBSS),
		"0", NULL},
	/**
	 * Settings for hs20
	 *
	 * We don't set hostapd's hs20 flag, because our proprietary hotspot app
	 * is used, but still we need to tell hostapd hotspot is enabled for some
	 * hotspot features, e.g., add some hotspot AVPs in RADIUS Access-Request.
	 * So we introduce a new hostapd configuration item 'brcm_hs20', it is set
	 * when nvram variable hspot is set and our proprietary hotspot app is used.
	 *
	 * TODO: brcm_hs20 is to be removed when we set hostapd's hs20 flag to 1,
	 * i.e., we start to fully use hostapd's hs20 feature.
	 */
	{"", "brcm_hs20", (HAPD_CFG_COMMON | HAPD_CFG_PERBSS),
		"0", hapd_brcm_hs20_conv_fn},
	{"hs2cap", "hs20_release", (HAPD_CFG_COMMON | HAPD_CFG_PERBSS),
		"0", hapd_hs20_release_conv_fn},
#endif /* RDKB */
#ifdef CONFIG_DRIVER_BRCM_MLO
	{"", "link_id", (HAPD_CFG_COMMON | HAPD_CFG_PERBSS), "",
		hapd_wpasupp_link_config_conv_fn},
	{"mld_unit", "mld_unit", (HAPD_CFG_COMMON | HAPD_CFG_PERBSS), "", NULL},
	{"", "ieee80211be", (HAPD_CFG_COMMON | HAPD_CFG_PERBSS), "",
		hapd_wpasupp_eht_features_conv_fn},
	{"sae_confirm_immediate", "sae_confirm_immediate", (HAPD_CFG_COMMON | HAPD_CFG_PERBSS), "0",
		hapd_sae_immediate_confirm_conv_fn},
	{"mlo_aff_link_kde", "mlo_aff_link_kde", (HAPD_CFG_COMMON | HAPD_CFG_PERRADIO), "0", NULL},
	{"rsn_override_akm", "rsn_override_key_mgmt", (HAPD_CFG_COMMON | HAPD_CFG_PERBSS), "SAE",
		hapd_key_mgmt_conv_fn},
	{"rsn_override_crypto", "rsn_override_pairwise", (HAPD_CFG_COMMON | HAPD_CFG_PERBSS),
		"CCMP", hapd_key_mgmt_conv_fn},
	{"rsn_override_mfp", "rsn_override_mfp", (HAPD_CFG_COMMON | HAPD_CFG_PERBSS), "2",
		hapd_mfp_conv_fn},
	{"rsn_override_akm_2", "rsn_override_key_mgmt_2",
		(HAPD_CFG_COMMON | HAPD_CFG_PERBSS), "SAE-EXT-KEY", hapd_key_mgmt_conv_fn},
	{"rsn_override_crypto_2", "rsn_override_pairwise_2",
		(HAPD_CFG_COMMON | HAPD_CFG_PERBSS), "GCMP-256", hapd_key_mgmt_conv_fn},
	{"rsn_override_mfp_2", "rsn_override_mfp_2", (HAPD_CFG_COMMON | HAPD_CFG_PERBSS),
		"2", hapd_mfp_conv_fn},
#endif /* CONFIG_DRIVER_BRCM_MLO */
#ifdef CONFIG_PASN
	{"ftm_mode",	"ftm_mode", (HAPD_CFG_COMMON | HAPD_CFG_PERBSS), "", ftm_mode_conv_fn},
	{"urnm_mfpr", "urnm_mfpr", (HAPD_CFG_COMMON | HAPD_CFG_PERBSS), "", wpa_urnm_mfpr_conv_fn},
	{"pasn_noauth", "pasn_noauth", (HAPD_CFG_COMMON | HAPD_CFG_PERBSS), "",
		pasn_noauth_conv_fn},
#endif /* CONFIG_PASN */
	{0, 0, 0, 0, 0}
};

/* wpa_supplicant config array */
static hapd_nvram_config_t wpa_supp_cfg_arr[] =
{
	{"wps_device_name", "device_name", (WPA_SUP_CFG_GBL), "BroadcomAP", wpa_supp_wps_conv_fn},
	{"wps_mfstring", "manufacturer", (WPA_SUP_CFG_GBL), "Broadcom", NULL},
	{"wps_modelname", "model_name", (WPA_SUP_CFG_GBL), "Broadcom", NULL},
	{"wps_modelnum", "model_number", (WPA_SUP_CFG_GBL), "1234", NULL},
	{"boardnum", "serial_number", (WPA_SUP_CFG_GBL), "267", NULL},
	{"", "os_version", (WPA_SUP_CFG_GBL | HAPD_CFG_USEDEFAULT), "134217728", NULL},
	{"", "device_type", (WPA_SUP_CFG_GBL | HAPD_CFG_USEDEFAULT), "6-0050F204-1", NULL},
	{"wps_config_method", "config_methods", (WPA_SUP_CFG_GBL),
		"label display push_button keypad", hapd_wpsconfig_method_conv_fn},
	{"", "wps_cred_processing", (WPA_SUP_CFG_GBL | HAPD_CFG_PERBSS), "",
		wpa_supp_wps_cred_processing_conv_fn},
	{"wps_cred_add_sae", "wps_cred_add_sae", (WPA_SUP_CFG_GBL | HAPD_CFG_PERBSS), "0", NULL},
	{"mfp", "pmf", (WPA_SUP_CFG_GBL | HAPD_CFG_PERBSS), "0", hapd_mfp_conv_fn},
	{"", "dpp_config_processing", (WPA_SUP_CFG_GBL | HAPD_CFG_USEDEFAULT), "2", NULL},
	{"", "dpp_mud_url", (WPA_SUP_CFG_GBL | HAPD_CFG_USEDEFAULT),
			"https://example.com/mud", NULL},
	{"dpp_name", "dpp_name", WPA_SUP_CFG_GBL, "", NULL},
	{"sae_groups", "sae_groups", (WPA_SUP_CFG_GBL | HAPD_CFG_PERBSS), "19", NULL},
	{"sae_pwe", "sae_pwe", (WPA_SUP_CFG_GBL | HAPD_CFG_PERBSS), "0", hapd_sae_pwe_conv_fn},
	{"spp_amsdu", "spp_amsdu", (WPA_SUP_CFG_GBL | HAPD_CFG_PERBSS),
		"0", hapd_spp_amsdu_conv_fn},
#ifdef CONFIG_DRIVER_BRCM_MLO
	{"", "link_id", (WPA_SUP_CFG_GBL | HAPD_CFG_PERBSS), "",
		hapd_wpasupp_link_config_conv_fn},
	{"mld_unit", "mld_unit", (WPA_SUP_CFG_GBL | HAPD_CFG_PERBSS), "", NULL},
	{"mld_link_pref", "mld_link_pref", (WPA_SUP_CFG_GBL | HAPD_CFG_PERBSS), "",
		hapd_wpasupp_connect_pref_link_config_conv_fn},
	{"", "ap_scan", (WPA_SUP_CFG_GBL | HAPD_CFG_PERBSS), "",
		hapd_wpasupp_ap_scan_config_conv_fn},
	{"rssi_threshold", "rssi_threshold", (WPA_SUP_CFG_GBL | HAPD_CFG_PERBSS), "-80", NULL},
#endif /* CONFIG_DRIVER_BRCM_MLO */
	{"", "disable_eht", (WPA_SUP_CFG_GBL | HAPD_CFG_PERBSS), "",
		wpa_supp_eht_features_conv_fn},
	{"disable_wfa_gen_capa", WPASUPP_GEN_CAP_SUPPORT, (WPA_SUP_CFG_GBL | HAPD_CFG_PERBSS), "",
		wpa_supp_gen_cap_suport_conv_fn},
	{"wfa_gen_capa_supp", "wfa_gen_capa_supp", (WPA_SUP_CFG_GBL | HAPD_CFG_PERBSS), "",
		wpa_supp_gen_cap_supp_conv_fn},
	{"wfa_gen_capa_cert", "wfa_gen_capa_cert", (WPA_SUP_CFG_GBL | HAPD_CFG_PERBSS), "",
		wpa_supp_gen_cap_cert_conv_fn},
	{0, 0, 0, 0, 0}
};

/* wpa_supplicant network block config array */
static hapd_nvram_config_t wpa_supp_nw_cfg_arr[] =
{
	{"ssid", "ssid", (HAPD_CFG_COMMON | HAPD_CFG_PERBSS), "Broadcom", wpa_supp_ssid_conv_fn},
#ifdef CONFIG_PASN
	{"akm", "disabled", (HAPD_CFG_COMMON | HAPD_CFG_PERBSS), "0", wpa_supp_disable_nw_conv_fn},
	{"urnm_mfpr", "urnm_mfpr", (HAPD_CFG_COMMON | HAPD_CFG_PERBSS), "0", wpa_urnm_mfpr_conv_fn},
	  {"ftm_mode", "ftm_mode", (HAPD_CFG_COMMON | HAPD_CFG_PERBSS), "", ftm_mode_conv_fn},
#endif /*  CONFIG_PASN */
	{"akm", "key_mgmt", (HAPD_CFG_COMMON | HAPD_CFG_PERBSS), "NONE", wpa_supp_key_mgmt_conv_fn},
	{"proto", "proto", (HAPD_CFG_COMMON | HAPD_CFG_PERBSS), "RSN", wpa_supp_key_mgmt_conv_fn},
	{"crypto", "pairwise", (HAPD_CFG_COMMON | HAPD_CFG_PERBSS), "CCMP TKIP",
		wpa_supp_key_mgmt_conv_fn},
	{"grp_crypto", "group", (HAPD_CFG_COMMON | HAPD_CFG_PERBSS), "CCMP GCMP-256",
		wpa_supp_group_conv_fn},
	{"1x_identity", "identity", (HAPD_CFG_COMMON | HAPD_CFG_PERBSS), "", wpa_supp_1x_conv_fn},
	{"1x_password", "password", (HAPD_CFG_COMMON | HAPD_CFG_PERBSS), "", wpa_supp_1x_conv_fn},
	{"1x_ca_cert", "ca_cert", (HAPD_CFG_COMMON | HAPD_CFG_PERBSS), "", wpa_supp_1x_conv_fn},
	{"1x_client_cert", "client_cert", (HAPD_CFG_COMMON | HAPD_CFG_PERBSS), "",
		wpa_supp_1x_conv_fn},
	{"1x_private_key", "private_key", (HAPD_CFG_COMMON | HAPD_CFG_PERBSS), "",
		wpa_supp_1x_conv_fn},
	{"1x_private_key_passwd", "private_key_passwd", (HAPD_CFG_COMMON | HAPD_CFG_PERBSS), "",
		wpa_supp_1x_conv_fn},
	{"wpa_psk", "psk", (HAPD_CFG_COMMON | HAPD_CFG_PERBSS), "1234567890",
		wpa_supp_key_mgmt_conv_fn},
	{"owe_group", "owe_group", (HAPD_CFG_COMMON | HAPD_CFG_PERBSS), "0",
		wpa_supp_owe_group_conv_fn},
	{"owe_only", "owe_only", (HAPD_CFG_COMMON | HAPD_CFG_PERBSS), "0",
		wpa_supp_owe_only_conv_fn},
	{"owe_ptk_workaround", "owe_ptk_workaround", (HAPD_CFG_COMMON | HAPD_CFG_PERBSS),
		"0", wpa_supp_owe_ptk_workaround_conv_fn},
	{"mfp",	"ieee80211w", (HAPD_CFG_COMMON | HAPD_CFG_PERBSS), "0", hapd_mfp_conv_fn},
	{"key", "wep_tx_keyidx", (HAPD_CFG_COMMON | HAPD_CFG_PERBSS), "0", hapd_wep_conv_fn},
	{"key1", "wep_key0", (HAPD_CFG_COMMON | HAPD_CFG_PERBSS), "1234567890",
		hapd_wep_key_conv_fn},
	{"key2", "wep_key1", (HAPD_CFG_COMMON | HAPD_CFG_PERBSS), "1234567890",
		hapd_wep_key_conv_fn},
	{"key3", "wep_key2", (HAPD_CFG_COMMON | HAPD_CFG_PERBSS), "1234567890",
		hapd_wep_key_conv_fn},
	{"key4", "wep_key3", (HAPD_CFG_COMMON | HAPD_CFG_PERBSS), "1234567890",
		hapd_wep_key_conv_fn},
	{"", "scan_ssid", (HAPD_CFG_COMMON | HAPD_CFG_PERBSS | HAPD_CFG_USEDEFAULT), "1", NULL},
#ifdef MULTIAP
	{"map", "multi_ap_backhaul_sta", (HAPD_CFG_COMMON | HAPD_CFG_PERBSS), "",
		wpa_supp_map_conv_fn},
#endif	/* MULTIAP */
	{"dpp_connector", "dpp_connector", (HAPD_CFG_COMMON | HAPD_CFG_PERBSS), "",
		wpa_supp_dpp_connector_conv_fn},
	{"dpp_csign", "dpp_csign", (HAPD_CFG_COMMON | HAPD_CFG_PERBSS), "", NULL},
	{"dpp_netaccess_key", "dpp_netaccesskey", (HAPD_CFG_COMMON | HAPD_CFG_PERBSS), "", NULL},
	{"dpp_pp_key", "dpp_pp_key", (HAPD_CFG_COMMON | HAPD_CFG_PERBSS), "", NULL},
	{"dpp_pfs", "dpp_pfs", (HAPD_CFG_COMMON | HAPD_CFG_PERBSS), "0", NULL},
	{"ocv", "ocv", (HAPD_CFG_COMMON | HAPD_CFG_PERBSS), "0", NULL},
	{"wpa_frequency", "freq_list", (HAPD_CFG_COMMON | HAPD_CFG_PERBSS), "", NULL},
	{0, 0, 0, 0, 0}
};
#ifdef HAPD_WDS_DRAFT
/*  wpa_supplicant network block for each WDS interface of the radio */
static hapd_nvram_config_t wpa_supp_wds_cfg_arr[] =
{
	{"ssid", "ssid", (HAPD_CFG_COMMON | HAPD_CFG_PERBSS), "Broadcom", wpa_supp_ssid_conv_fn},
	{"akm", "key_mgmt", (HAPD_CFG_COMMON | HAPD_CFG_PERBSS), "NONE", wpa_supp_key_mgmt_conv_fn},
	{"proto", "proto", (HAPD_CFG_COMMON | HAPD_CFG_PERBSS), "RSN", wpa_supp_key_mgmt_conv_fn},
	{"crypto", "pairwise", (HAPD_CFG_COMMON | HAPD_CFG_PERBSS), "CCMP TKIP",
		wpa_supp_key_mgmt_conv_fn},
	{"wpa_psk", "psk", (HAPD_CFG_COMMON | HAPD_CFG_PERBSS), "1234567890",
		wpa_supp_key_mgmt_conv_fn},
	{"mfp",	"ieee80211w", (HAPD_CFG_COMMON | HAPD_CFG_PERBSS), "0", hapd_mfp_conv_fn},
	{0, 0, 0, 0, 0}
};
#endif /* HAPD_WDS_DRAFT */

/* wpa_supplicant extended network block config array */
static hapd_nvram_config_t wpa_supp_ext_nw_cfg_arr[] =
{
	{"ssid", "ssid", (HAPD_CFG_COMMON | HAPD_CFG_PERBSS), "Broadcom", wpa_supp_ssid_conv_fn},
	{"akm", "key_mgmt", (HAPD_CFG_COMMON | HAPD_CFG_PERBSS), "NONE", wpa_supp_key_mgmt_conv_fn},
	{"proto", "proto", (HAPD_CFG_COMMON | HAPD_CFG_PERBSS), "RSN", wpa_supp_key_mgmt_conv_fn},
	{"crypto", "pairwise", (HAPD_CFG_COMMON | HAPD_CFG_PERBSS), "CCMP TKIP",
		wpa_supp_key_mgmt_conv_fn},
	{"grp_crypto", "group", (HAPD_CFG_COMMON | HAPD_CFG_PERBSS), "CCMP GCMP-256",
		wpa_supp_group_conv_fn},
	{"wpa_psk", "psk", (HAPD_CFG_COMMON | HAPD_CFG_PERBSS), "1234567890",
		wpa_supp_key_mgmt_conv_fn},
	{"mfp",	"ieee80211w", (HAPD_CFG_COMMON | HAPD_CFG_PERBSS), "0", hapd_mfp_conv_fn},
	{"", "scan_ssid", (HAPD_CFG_COMMON | HAPD_CFG_PERBSS | HAPD_CFG_USEDEFAULT), "1", NULL},
#ifdef MULTIAP
	{"map", "multi_ap_backhaul_sta", (HAPD_CFG_COMMON | HAPD_CFG_PERBSS), "",
		wpa_supp_map_conv_fn},
#endif /* MULTIAP */
	{"dpp_connector", "dpp_connector", (HAPD_CFG_COMMON | HAPD_CFG_PERBSS), "",
		wpa_supp_dpp_connector_conv_fn},
	{"dpp_csign", "dpp_csign", (HAPD_CFG_COMMON | HAPD_CFG_PERBSS), "", NULL},
	{"dpp_netaccess_key", "dpp_netaccesskey", (HAPD_CFG_COMMON | HAPD_CFG_PERBSS), "", NULL},
	{"dpp_pp_key", "dpp_pp_key", (HAPD_CFG_COMMON | HAPD_CFG_PERBSS), "", NULL},
	{"dpp_pfs", "dpp_pfs", (HAPD_CFG_COMMON | HAPD_CFG_PERBSS), "0", NULL},
	{"bssid", "bssid", (HAPD_CFG_COMMON | HAPD_CFG_PERBSS), "0", NULL},
	{"", "priority", (HAPD_CFG_COMMON | HAPD_CFG_USEDEFAULT), "1", NULL},
	{0, 0, 0, 0, 0}
};

/* helps check if the string returned by 'wl cap' contains the token cap_needle */
static bool
hapd_is_cap_set(char *nv_ifname, char *cap_needle)
{
	char os_ifname[IFNAMSIZ] = {0};
	char caps[WLC_IOCTL_MEDLEN], cap[80], *next;

	if (nvifname_to_osifname(nv_ifname, os_ifname, sizeof(os_ifname))) {
		dprintf("Err: rc: %d: converting %s to os name \n", __LINE__, nv_ifname);
		return FALSE;
	}

	if (wl_iovar_get(os_ifname, "cap", (void *)caps, sizeof(caps))) {
		return FALSE;
	}
	caps[sizeof(caps) - 1] = '\0';
	foreach(cap, caps, next) {
		if (!strcmp(cap, cap_needle)) {
			return TRUE;
		}
	}

	return FALSE;
}

#ifdef CONFIG_PASN
static int
ftm_mode_conv_fn(char *nv_ifname, char *cfg_arr_nvname, char **ph, char *out_val, int out_sz)
{
	char nv_name[HAPD_MAX_BUF] = {0};

	/* build interface/bss specific nvram - wlX_nvram or wlX.Y_nvram */
	snprintf(nv_name, sizeof(nv_name), "%s_%s", nv_ifname, cfg_arr_nvname);

	if (!nvram_match(nv_name, "1"))
		return BCME_UNSUPPORTED;

	snprintf(out_val, out_sz, "%s", "1");

	return 0;
}

static int
pasn_noauth_conv_fn(char *nv_ifname, char *cfg_arr_nvname, char **ph, char *out_val, int out_sz)
{
	char nv_name[HAPD_MAX_BUF] = {0};

	/* build interface/bss specific nvram - wlX_nvram or wlX.Y_nvram */
	snprintf(nv_name, sizeof(nv_name), "%s_%s", nv_ifname, cfg_arr_nvname);

	if (!nvram_match(nv_name, "0"))
		return BCME_UNSUPPORTED;

	snprintf(out_val, out_sz, "%s", "0");

	return 0;
}
#endif /* CONFIG_PASN  */

/* Fn to identify the bridge corresponding to wireless interface *
 */
static int
hapd_br_conv_fn(char *nv_ifname, char *cfg_arr_nvname,
		char **placeholder, char *out_val, int out_sz)
{
	char tmp[HAPD_MAX_BUF] = {0};
	char tmplist[HAPD_MAX_BUF] = {0};
	char *wl_name = nvram_safe_get(strcat_r_s(nv_ifname, "_ifname", tmp, sizeof(tmp)));
	char *lan_ifnames[HAPD_MAX_BRIDGE_NUM];
	char *lan_ifname[HAPD_MAX_BRIDGE_NUM];
	int i = 0;

	for (i = 0; i < HAPD_MAX_BRIDGE_NUM; ++i) {
		if (i == 0) {
			snprintf(tmp, sizeof(tmp), "lan_ifname");
			snprintf(tmplist, sizeof(tmplist), "lan_ifnames");
		} else {
			snprintf(tmp, sizeof(tmp), "lan%d_ifname", i);
			snprintf(tmplist, sizeof(tmplist), "lan%d_ifnames", i);
		}
		lan_ifname[i] = nvram_safe_get(tmp);
		lan_ifnames[i] = nvram_safe_get(tmplist);
	}

	for (i = 0; i < HAPD_MAX_BRIDGE_NUM; ++i) {
		if (lan_ifnames[i][0] != '\0' && find_in_list(lan_ifnames[i], wl_name)) {
			if (lan_ifname[i][0] == '\0') {
				snprintf(out_val, out_sz, "%s%d", "br", i);
			} else {
				snprintf(out_val, out_sz, "%s", lan_ifname[i]);
			}
			dprintf("Info: rc: %d: %s %s\n", __LINE__, nv_ifname, out_val);
			return 0;
		}
	}

	cprintf("Err: rc: %s %s\n", __FUNCTION__, nv_ifname);

	return -1;
}

/* Callback fn to get the hw_mode from phytype nvram and band info. */
static int
hapd_phytype_conv_fn(char *nv_ifname, char *cfg_arr_nvname,
		char **placeholder, char *out_val, int out_sz)
{
	char nv_name[HAPD_MAX_BUF] = {0}, os_ifname[IFNAMSIZ] = {0}, *phy_type;
	uint16 chanspec = 0;

	if (nvifname_to_osifname(nv_ifname, os_ifname, sizeof(os_ifname))) {
		dprintf("Err: rc: %d: converting %s to os name \n", __LINE__, nv_ifname);
		return -1;
	}

	if (wl_iovar_get(os_ifname, "chanspec", &chanspec, sizeof(chanspec)) < 0) {
		cprintf("Err: rc: %d: chanspec iovar cmd failed for %s\n", __LINE__, os_ifname);
		return -1;
	}

	if (!wf_chspec_valid(chanspec)) {
		cprintf("Err: rc: %d: invalid chanspec %x for %s\n", __LINE__, chanspec, os_ifname);
		return -1;
	}

	/* build interface/bss specific nvram - wlX_nvram or wlX.Y_nvram */
	snprintf(nv_name, sizeof(nv_name), "%s_%s", nv_ifname, cfg_arr_nvname);
	phy_type = nvram_safe_get(nv_name);

	if (CHSPEC_IS2G(chanspec)) {
		snprintf(out_val, out_sz, "%s", HAPD_HW_MODE_80211_G);
	} else if (CHSPEC_IS5G(chanspec) || strchr(phy_type, 'v') || strchr(phy_type, 'h') ||
			CHSPEC_IS6G(chanspec)) {
		snprintf(out_val, out_sz, "%s", HAPD_HW_MODE_80211_A);
	} else {
		cprintf("Err: rc: %d: invalid hw mode for %s\n", __LINE__, os_ifname);
		return -1;
	}

	return 0;
}

/* Callback funtion to get the channel info */
static int
hapd_channel_conv_fn(char *nv_ifname, char *cfg_arr_nvname,
		char **placeholder, char *out_val, int out_sz)
{
	uint16 chanspec = 0x0;
	char os_ifname[IFNAMSIZ] = {0};

	if (nvifname_to_osifname(nv_ifname, os_ifname, sizeof(os_ifname))) {
		dprintf("Err: rc: %d: converting %s to os name \n", __LINE__, nv_ifname);
		return -1;
	}

	if (wl_iovar_get(os_ifname, cfg_arr_nvname, &chanspec, sizeof(chanspec)) < 0) {
		cprintf("Err: rc: %d: %s iovar cmd failed for %s\n",
				__LINE__, cfg_arr_nvname, os_ifname);
		return -1;
	}

	if (!wf_chspec_valid(chanspec)) {
		cprintf("Err: rc: %d invalid chanspec %x for %s\n", __LINE__, chanspec, os_ifname);
		return -1;
	}

	snprintf(out_val, out_sz, "%d", wf_chspec_ctlchan(chanspec));

	return 0;
}

/* Callback fn to get the auth_algs info. */
static int
hapd_auth_conv_fn(char *nv_ifname, char *cfg_arr_nvname,
		char **placeholder, char *out_val, int out_sz)
{
	int auth_val;
	char nv_name[HAPD_MAX_BUF] = {0};

	/* build interface/bss specific nvram - wlX_nvram or wlX.Y_nvram */
	snprintf(nv_name, sizeof(nv_name), "%s_%s", nv_ifname, cfg_arr_nvname);
	auth_val = atoi(nvram_safe_get(nv_name));

	if (auth_val == 0) {
		snprintf(out_val, out_sz, "%d", HAPD_AUTH_OPEN_SYSTEM);
	} else if (auth_val == 1) {
		snprintf(out_val, out_sz, "%d", HAPD_AUTH_SHARED_KEY);
	}

	return 0;
}

/* Callback funtion to get the wep security info */
static int
hapd_wep_conv_fn(char *nv_ifname, char *cfg_arr_nvname,
		char **placeholder, char *out_val, int out_sz)
{
	char nv_name[HAPD_MAX_BUF] = {0}, *wep = NULL;
	int ret = -1, def_key_index = 0;

	snprintf(nv_name, sizeof(nv_name), "%s_wep", nv_ifname);
	wep = nvram_safe_get(nv_name);

	if (!strcmp(wep, "enabled")) {
		/* build interface/bss specific nvram - wlX_nvram or wlX.Y_nvram */
		snprintf(nv_name, sizeof(nv_name), "%s_%s", nv_ifname, cfg_arr_nvname);
		def_key_index = atoi(nvram_safe_get(nv_name));
		if (def_key_index > 0) {
			snprintf(out_val, out_sz, "%d", def_key_index - 1);
		}
		ret = 0;
	} else {
			/* skip next 4 indexes key1 key2 key3 and key4 */
			ret = 4;
	}

	return ret;
}

/* Callback fn to get WEP keys. The keys can be 5 or 13 ASCII characters in which case they should
 * be enclosed in quotes in conf file or they can be unquoted hexadecimal number of 10 or 26 digits.
 */
static int
hapd_wep_key_conv_fn(char *nv_ifname, char *cfg_arr_nvname, char **ph, char *out_val, int out_sz)
{
	char nv_name[HAPD_MAX_BUF] = {0};
	char *wep_key = NULL;
	size_t length; /* key length */

	/* build interface/bss specific nvram - wlX_nvram or wlX.Y_nvram. wlX_keyN, N = [1-4] */
	snprintf(nv_name, sizeof(nv_name), "%s_%s", nv_ifname, cfg_arr_nvname);

	wep_key = nvram_safe_get(nv_name);

	if (wep_key[0] != '\0') {
		length = strlen(wep_key);

		switch (length)
		{
			case 5:
			case 13: /* ASCII characters -  Enclose in quotes */
				snprintf(out_val, out_sz, "\"%s\"", wep_key);
				break;
			case 10:
			case 26:
				if (hapd_wpasupp_hex_validate(wep_key)) {
					/* Unquoted hex digits */
					snprintf(out_val, out_sz, "%s", wep_key);
				}
				break;
			default:
				cprintf("Err: rc: %d: default: key len: %zu\n", __LINE__, length);
				break;
		}
	}

	return 0;
}

static int
hapd_fbt_mdid_conv_fn(char *nv_ifname, char *cfg_arr_nvname, char **ph, char *out_val, int out_sz)
{
	char nv_name[HAPD_MAX_BUF] = {0};
	char *mdid;
	uint16 mdie, swp_mdie;
	int fbt_enabled = 0;

	fbt_enabled = hapd_fbt_enabled(nv_ifname);

	if (!fbt_enabled) {
		//skip next 8 nvrams since mdid is accounted for
		return FBT_FIELDS_NUM - 1;
	}

	/* build interface/bss specific nvram - wlX_nvram or wlX.Y_nvram */
	snprintf(nv_name, sizeof(nv_name), "%s_fbt_mdid", nv_ifname);
	mdid = nvram_safe_get(nv_name);

	mdie = (uint16)atoi(mdid);

	/* swap the bytes in 2-octet mdie */
	swp_mdie = swap16(mdie);

	/* 2 octet MDID as hex string */
	snprintf(out_val, out_sz, "%04x", swp_mdie);

	return 0;
}

static int
hapd_r1kh_id_conv_fn(char *nv_ifname, char *cfg_arr_nvname, char **ph, char *out_val, int out_sz)
{
	char nv_name[HAPD_MAX_BUF] = {0};
	char *r1_key_holder;
	unsigned char ea[ETHER_ADDR_LEN];
	int err = 0;

	/* build interface/bss specific nvram - wlX_nvram or wlX.Y_nvram */
	snprintf(nv_name, sizeof(nv_name), "%s_r1kh_id", nv_ifname);
	r1_key_holder = nvram_safe_get(nv_name);

	if (r1_key_holder != NULL) {
		err = ether_atoe(r1_key_holder, ea);
		if (err < 0)
			return err;
	}
	snprintf(out_val, out_sz, "%02x%02x%02x%02x%02x%02x",
		ea[0], ea[1], ea[2], ea[3], ea[4], ea[5]);

	return 0;
}

static int
hapd_fbtap_r0kh_conv_fn(char *nv_ifname, char *cfg_arr_nvname,
		char **ph, char *out_val, int out_sz)
{
	return wl_wlif_prepare_r0kh_string(nv_ifname, out_val, out_sz);
}

static int
hapd_fbtap_r1kh_conv_fn(char *nv_ifname, char *cfg_arr_nvname,
		char **ph, char *out_val, int out_sz)
{
	return wl_wlif_prepare_r1kh_string(nv_ifname, out_val, out_sz);
}

static int hapd_wps_add_sae_enabled(char *nv_ifname)
{
	char nv_name[HAPD_MAX_BUF] = {0};

	snprintf(nv_name, sizeof(nv_name), "%s_wps_cred_add_sae", nv_ifname);
	return nvram_match(nv_name, "1");
}

static int
hapd_saepk_key_hndlr(char *nv_ifname, char *nv_name, char **placeholder,
	char *out_val, int out_sz, int flags)
{
	char *key = NULL;
	size_t length = 0;      // key length
	bool hapd = flags & WPA_PSK_FLAG_IS_HAPD;
	bool saepk;
	int ret = 0;

	saepk = is_saepk_enabled(nv_ifname);
	key = nvram_safe_get(nv_name);
	if (saepk) {
		if (key[0] != '\0') {
			length = strlen(key);
			if ((flags & WPA_PSK_FLAG_IS_SAE_ONLY) && hapd) {
				*placeholder = "sae_password";
				snprintf(out_val, out_sz, (hapd ? "%s": "\"%s\""), key);
			}
			else {
				cprintf("rc: %d, Short sae-pk:%s, length %zu, Ignore\n",
					__LINE__, key, length);
			}
		} else {
			ret = BCME_ERROR;
			cprintf("Err: rc: %d, Empty key for saepk\n", __LINE__);
		}
	}
	else
		ret = BCME_UNSUPPORTED;
	return ret;
}

/* Callback fn to fill key mgmt details */
static int
hapd_key_mgmt_conv_fn(char *nv_ifname, char *cfg_arr_nvname, char **ph,
	char *out_val, int out_sz)
{
	char nv_name[HAPD_MAX_BUF] = {0}, key_mgmt[HAPD_MAX_BUF] = {0}, *nv_val, *str;
	int sae_require_mfp = 0;
	int akm = 0, ret = 0;
	bool psk_required;
	int fbt_enabled = 0;
	int wps_add_sae = 0;
	int flags = WPA_PSK_FLAG_IS_HAPD;
	bool rsno = FALSE, rsnop = FALSE;
	int mrsno = 0;
	bool is_band_6g = FALSE;

	if ((!strncmp(cfg_arr_nvname, "rsn_override_akm", sizeof("rsn_override_akm"))) ||
		(!strncmp(cfg_arr_nvname, "rsn_override_crypto", sizeof("rsn_override_crypto")))) {
		is_band_6g = (wl_wlif_get_band_type(nv_ifname) == 0);
		if (is_band_6g) {
			return BCME_UNSUPPORTED;
		}
		rsno = TRUE;
	}

	if ((!strncmp(cfg_arr_nvname, "rsn_override_akm_2", sizeof("rsn_override_akm_2"))) ||
		(!strncmp(cfg_arr_nvname, "rsn_override_crypto_2", sizeof("rsn_override_crypto_2")))) {
		rsnop = TRUE;
	}

	snprintf(nv_name, sizeof(nv_name), "%s_mrsno", nv_ifname);
	str = nvram_safe_get(nv_name);

	if (str[0] != '\0') {
		mrsno = atoi(str);
	}

	if (!mrsno && (rsno || rsnop)) {
		return BCME_UNSUPPORTED;
	}

	hapd_wpasupp_get_security_details_mrsno(nv_ifname, &akm, mrsno, rsno, rsnop);

	if (!hapd_is_cap_set(nv_ifname, "suite-b")) {
		if (akm & HAPD_AKM_WPA3_SUITE_B) {
			cprintf("Err: rc: %d: WPA3 SUITEB is not supported \n", __LINE__);
			if (!strcmp(cfg_arr_nvname, "wpa")) {
				snprintf(out_val, out_sz, "%d", HAPD_SEC_OPEN);
				return (WPAX_FIELDS_NUM + SAE_FIELDS_NUM + FBT_FIELDS_NUM);
			}
			return -1;
		}
	}

	if (!hapd_is_cap_set(nv_ifname, "gcmp")) {
	        snprintf(nv_name, sizeof(nv_name), "%s_crypto", nv_ifname);
		if (nvram_match(nv_name, "gcmp256")) {
			cprintf("Err: rc: %d: GCMP256 is not supported\n", __LINE__);
			if (!strcmp(cfg_arr_nvname, "wpa")) {
				snprintf(out_val, out_sz, "%d", HAPD_SEC_OPEN);
				return (WPAX_FIELDS_NUM + SAE_FIELDS_NUM + FBT_FIELDS_NUM);
			}
			return -1;
		}
	}

	psk_required = ((akm & HAPD_AKM_PSK2) || (akm & HAPD_AKM_PSK) ||
		(akm & HAPD_AKM_PSK2_SHA256) || (akm & HAPD_AKM_WPA3_SAE) ||
		(akm & HAPD_AKM_WPA3_SAE_FT) || (akm & HAPD_AKM_WPA3_SAE_EXT) ||
		(akm & HAPD_AKM_WPA3_SAE_FT_EXT)) ? TRUE : FALSE;

	fbt_enabled = hapd_fbt_enabled(nv_ifname);

	wps_add_sae = hapd_wps_add_sae_enabled(nv_ifname);

	hapd_wpasupp_get_key_mgmt(nv_ifname, fbt_enabled, akm, key_mgmt);

	switch (akm) {
		/* open | wep security in both the cases wpa should be 0 */
		case HAPD_AKM_OPEN:
		case HAPD_AKM_WEP:
			if (!strcmp(cfg_arr_nvname, "wpa")) {
				snprintf(out_val, out_sz, "%d", HAPD_SEC_OPEN);
				if (wps_add_sae) {
					/* preserve SAE Fields, next is sae_require_mfp */
					ret = WPAX_FIELDS_NUM - 1;
				} else {
					// skip akm, crypto, wpa_psk, mfp plus SAE, FBT
					// and RADIUS fields.
					ret = WPAX_FIELDS_NUM + SAE_FIELDS_NUM + FBT_FIELDS_NUM;

#ifdef RDKB
					/* Per radius greylist access control feature request,
					 * hostapd has to send access-request with customer
					 * specific AVPs to the radius server, so skip RADIUS
					 * fields only when rdk_greylist is not enabled.
					 *
					 * There are changes in hostapd as well.
					 */
					snprintf(nv_name, sizeof(nv_name), "%s_%s",
						nv_ifname, "rdk_radius_greylist");
					if (!nvram_match(nv_name, "1"))
#endif /* RDKB */
						ret += RADIUS_FIELDS_NUM;
				}
			} else if (wps_add_sae && !strcmp(cfg_arr_nvname, "mfp")) {
				/* wps_add_sae is true, set sae_require_mfp */
				sae_require_mfp = 1;
				snprintf(out_val, out_sz, "%d", sae_require_mfp);
			}
			break;

		/* HAPD_SEC_WPA */
		case HAPD_AKM_PSK:
			if (!strcmp(cfg_arr_nvname, "wpa")) {
				snprintf(out_val, out_sz, "%d", HAPD_SEC_WPA);
			} else if (!strcmp(cfg_arr_nvname, "crypto")) {
				// Set wpa_pairwise based on crypto
				/* build interface/bss specific nvram - wlX_nvram or wlX.Y_nvram */
				hapd_wpasupp_fill_pairwise(nv_ifname,
					cfg_arr_nvname, out_val, out_sz);
			} else if (!strcmp(cfg_arr_nvname, "akm")) {
				snprintf(out_val, out_sz, "%s", key_mgmt);
			} else if (psk_required && !strcmp(cfg_arr_nvname, "wpa_psk")) {
				/* build interface/bss specific nvram - wlX_nvram or wlX.Y_nvram */
				snprintf(nv_name, sizeof(nv_name), "%s_%s",
					nv_ifname, cfg_arr_nvname);
				hapd_wpasupp_psk_key_hndlr(nv_ifname, nv_name, ph, out_val,
					out_sz, flags);
				// skip SAE fields
				ret = SAE_FIELDS_NUM;
			}
			break;

			/* WPA2PSK | WPA2PSK_FT */
		case HAPD_AKM_PSK2:
		case HAPD_AKM_PSK2_SHA256:
		case (HAPD_AKM_PSK2 | HAPD_AKM_PSK2_SHA256):
		case (HAPD_AKM_PSK2 | HAPD_AKM_PSK2_FT):
		case (HAPD_AKM_PSK2 | HAPD_AKM_PSK2_FT | HAPD_AKM_PSK2_SHA256):
			if (!strcmp(cfg_arr_nvname, "wpa")) {
#ifdef RDKB
				snprintf(out_val, out_sz, "%d", HAPD_SEC_WPA2);
#else /* RDKB */
				snprintf(nv_name, sizeof(nv_name), "%s_crypto", nv_ifname);
				// Set wpa based on crypto
				if (nvram_match(nv_name, "tkip+aes")) {
					snprintf(out_val, out_sz, "%d",
						(HAPD_SEC_WPA | HAPD_SEC_WPA2));
				} else {
					snprintf(out_val, out_sz, "%d", HAPD_SEC_WPA2);
				}
#endif /* RDKB */
			} else if (!strcmp(cfg_arr_nvname, "crypto")) {
				// Set wpa_pairwise based on crypto
				/* build interface/bss specific nvram - wlX_nvram or wlX.Y_nvram */
				hapd_wpasupp_fill_pairwise(nv_ifname,
					cfg_arr_nvname, out_val, out_sz);
			} else if (!strcmp(cfg_arr_nvname, "akm")) {
				snprintf(out_val, out_sz, "%s", key_mgmt);
			} else if (psk_required &&
					!strcmp(cfg_arr_nvname, "wpa_psk")) {
				/* build interface/bss specific nvram - wlX_nvram or wlX.Y_nvram */
				snprintf(nv_name, sizeof(nv_name), "%s_%s",
					nv_ifname, cfg_arr_nvname);
				hapd_wpasupp_psk_key_hndlr(nv_ifname, nv_name, ph, out_val,
					out_sz, flags);
				if (!wps_add_sae) {
					// skip SAE fields
					ret = SAE_FIELDS_NUM;
				}
			} else if (wps_add_sae && !strcmp(cfg_arr_nvname, "mfp")) {
				/* wps_add_sae is true, set sae_require_mfp */
				sae_require_mfp = 1;
				snprintf(out_val, out_sz, "%d", sae_require_mfp);
			}
			break;

		/* HAPD_SEC_WPA-HAPD_SEC_WPA2 */
		case (HAPD_AKM_PSK | HAPD_AKM_PSK2):
		case (HAPD_AKM_WPA | HAPD_AKM_WPA2):
			if (!strcmp(cfg_arr_nvname, "wpa")) {
				snprintf(out_val, out_sz, "%d", (HAPD_SEC_WPA | HAPD_SEC_WPA2));
			} else if (!strcmp(cfg_arr_nvname, "crypto")) {
				// Set wpa_pairwise based on crypto
				/* build interface/bss specific nvram - wlX_nvram or wlX.Y_nvram */
				hapd_wpasupp_fill_pairwise(nv_ifname,
					cfg_arr_nvname, out_val, out_sz);
			} else if (!strcmp(cfg_arr_nvname, "akm")) {
				snprintf(out_val, out_sz, "%s", key_mgmt);
			} else if (psk_required && !strcmp(cfg_arr_nvname, "wpa_psk")) {
				/* build interface/bss specific nvram - wlX_nvram or wlX.Y_nvram */
				snprintf(nv_name, sizeof(nv_name), "%s_%s",
					nv_ifname, cfg_arr_nvname);
				hapd_wpasupp_psk_key_hndlr(nv_ifname, nv_name, ph, out_val,
					out_sz, flags);
				// skip SAE fields
				ret = SAE_FIELDS_NUM;
			}
			else if (!psk_required && !strcmp(cfg_arr_nvname, "wpa_psk")) {
				// skip SAE fields
				ret = SAE_FIELDS_NUM;
			}
			break;

		case HAPD_AKM_WPA:
			if (!strcmp(cfg_arr_nvname, "wpa")) {
				snprintf(out_val, out_sz, "%d", HAPD_SEC_WPA);
			} else if (!strcmp(cfg_arr_nvname, "crypto")) {
				// Set wpa_pairwise based on crypto
				/* build interface/bss specific nvram - wlX_nvram or wlX.Y_nvram */
				hapd_wpasupp_fill_pairwise(nv_ifname,
					cfg_arr_nvname, out_val, out_sz);
			} else if (!strcmp(cfg_arr_nvname, "akm")) {
				snprintf(out_val, out_sz, "%s", key_mgmt);
			} else if (psk_required && !strcmp(cfg_arr_nvname, "wpa_psk")) {
				/* build interface/bss specific nvram - wlX_nvram or wlX.Y_nvram */
				snprintf(nv_name, sizeof(nv_name), "%s_%s",
					nv_ifname, cfg_arr_nvname);
				hapd_wpasupp_psk_key_hndlr(nv_ifname, nv_name, ph, out_val,
					out_sz, flags);
				// skip SAE fields
				ret = SAE_FIELDS_NUM;
			}
			else if (!psk_required && !strcmp(cfg_arr_nvname, "wpa_psk")) {
				// skip SAE fields
				ret = SAE_FIELDS_NUM;
			}
			break;

		case HAPD_AKM_WPA2:
		case HAPD_AKM_WPA3:
		case (HAPD_AKM_WPA2 | HAPD_AKM_WPA3):
			if (!strcmp(cfg_arr_nvname, "wpa")) {
				snprintf(out_val, out_sz, "%d", HAPD_SEC_WPA2);
			} else if (!strcmp(cfg_arr_nvname, "crypto")) {
				// Set wpa_pairwise based on crypto
				/* build interface/bss specific nvram - wlX_nvram or wlX.Y_nvram */
				hapd_wpasupp_fill_pairwise(nv_ifname,
					cfg_arr_nvname, out_val, out_sz);
			} else if (!strcmp(cfg_arr_nvname, "akm")) {
				snprintf(out_val, out_sz, "%s", key_mgmt);
			} else if (psk_required && !strcmp(cfg_arr_nvname, "wpa_psk")) {
				/* build interface/bss specific nvram - wlX_nvram or wlX.Y_nvram */
				hapd_wpasupp_fill_pairwise(nv_ifname,
					cfg_arr_nvname, out_val, out_sz);
				snprintf(nv_name, sizeof(nv_name), "%s_%s",
						nv_ifname, cfg_arr_nvname);
				hapd_wpasupp_psk_key_hndlr(nv_ifname, nv_name, ph, out_val,
					out_sz, flags);
				// skip SAE fields
				ret = SAE_FIELDS_NUM;
			}
			else if (!psk_required && !strcmp(cfg_arr_nvname, "wpa_psk")) {
				// skip SAE fields
				ret = SAE_FIELDS_NUM;
			}
			break;
		case HAPD_AKM_WPA2_OSEN:
			/* MFP  FBT not valid for OSEN */
			if (!strcmp(cfg_arr_nvname, "wpa")) {
				snprintf(out_val, out_sz, "%d", HAPD_SEC_OPEN);
			} else if (!strcmp(cfg_arr_nvname, "crypto")) {
				// Set wpa_pairwise based on crypto
				/* build interface/bss specific nvram - wlX_nvram or wlX.Y_nvram */
				snprintf(nv_name, sizeof(nv_name), "%s_%s",
						nv_ifname, cfg_arr_nvname);
				if (nvram_match(nv_name, "aes")) {
					snprintf(out_val, out_sz, "%s", HAPD_CIPHER_SUITE_CCMP);
				} else {
					cprintf("Err: %d, unsupported crypto for OSEN\n", __LINE__);
				}
			} else  if (!strcmp(cfg_arr_nvname, "akm")) {
				snprintf(out_val, out_sz, "%s", key_mgmt);
			}
			break;
		case HAPD_AKM_WPA3_DPP:
		case HAPD_AKM_OWE:
			if (!strcmp(cfg_arr_nvname, "wpa")) {
				snprintf(out_val, out_sz, "%d", HAPD_SEC_WPA2);
			} else if (!strcmp(cfg_arr_nvname, "crypto")) {
				// Set wpa_pairwise based on crypto
				/* build interface/bss specific nvram - wlX_nvram or wlX.Y_nvram */
				snprintf(nv_name, sizeof(nv_name), "%s_%s",
						nv_ifname, cfg_arr_nvname);
				nv_val = nvram_safe_get(nv_name);
				if (!strcmp(nv_val, "aes")) {
					snprintf(out_val, out_sz, "%s", HAPD_CIPHER_SUITE_CCMP);
				} else if (!strcmp(nv_val, "gcmp256")) {
					snprintf(out_val, out_sz, "%s", HAPD_CIPHER_SUITE_GCMP_256);
				} else if ((!strcmp(nv_val, "aes+gcmp256")) ||
						(!strcmp(nv_val, "gcmp256+aes"))) {
					if (hapd_is_cap_set(nv_ifname, "gcmp")) {
						snprintf(out_val, out_sz, "%s %s",
							HAPD_CIPHER_SUITE_CCMP,
							HAPD_CIPHER_SUITE_GCMP_256);
					} else {
						snprintf(out_val, out_sz, "%s",
							HAPD_CIPHER_SUITE_CCMP);
					}
				}
			} else if (!strcmp(cfg_arr_nvname, "akm")) {
				snprintf(out_val, out_sz, "%s", key_mgmt);
			} else if (!strcmp(cfg_arr_nvname, "sae_password")) {
				// skip next SAE fields
				ret = SAE_FIELDS_NUM - 1;
			}
			break;
		case HAPD_AKM_WPA3_SUITE_B:
			if (!strcmp(cfg_arr_nvname, "wpa")) {
				snprintf(out_val, out_sz, "%d", HAPD_SEC_WPA2);
			} else if (!strcmp(cfg_arr_nvname, "crypto")) {
				// Set wpa_pairwise based on crypto
				/* build interface/bss specific nvram - wlX_nvram or wlX.Y_nvram */
				hapd_wpasupp_fill_pairwise(nv_ifname,
					cfg_arr_nvname, out_val, out_sz);
			} else if (!strcmp(cfg_arr_nvname, "akm")) {
				snprintf(out_val, out_sz, "%s", key_mgmt);
			}
			else if (!psk_required) {
				// skip SAE fields
				ret = SAE_FIELDS_NUM;
			}
			break;
		default:
			if (!HAPD_AKM_HAS_SAE(akm)) {
				cprintf("Err: rc: %d: Invalid akm %d\n", __LINE__, akm);
				return -1;
			}
			break;
	}; /* switch */

	if (HAPD_AKM_HAS_SAE(akm)) {
		if (!strncmp(cfg_arr_nvname, "wpa", sizeof("wpa"))) {
			snprintf(out_val, out_sz, "%d", HAPD_SEC_WPA2);
		} else if (!strncmp(cfg_arr_nvname, "crypto", sizeof("crypto")) ||
			(!strncmp(cfg_arr_nvname, "rsn_override_crypto",
				sizeof("rsn_override_crypto"))) ||
			(!strncmp(cfg_arr_nvname, "rsn_override_crypto_2",
				sizeof("rsn_override_crypto_2")))) {
			// Set wpa_pairwise based on crypto
			/* build interface/bss specific nvram - wlX_nvram or wlX.Y_nvram */
			snprintf(nv_name, sizeof(nv_name), "%s_crypto", nv_ifname);
			if (nvram_match(nv_name, "aes")) {
				snprintf(out_val, out_sz, "%s", HAPD_CIPHER_SUITE_CCMP);
			} else if (nvram_match(nv_name, "gcmp256")) {
				snprintf(out_val, out_sz, "%s", HAPD_CIPHER_SUITE_GCMP_256);
			} else if ((nvram_match(nv_name, "aes+gcmp256")) ||
				(nvram_match(nv_name, "gcmp256+aes"))) {
				if (!mrsno) {
					if (hapd_is_cap_set(nv_ifname, "gcmp")) {
						snprintf(out_val, out_sz, "%s %s",
							HAPD_CIPHER_SUITE_CCMP, HAPD_CIPHER_SUITE_GCMP_256);
					} else {
						snprintf(out_val, out_sz, "%s", HAPD_CIPHER_SUITE_CCMP);
					}
				} else {
					if (rsnop) {
						snprintf(out_val, out_sz, "%s", HAPD_CIPHER_SUITE_GCMP_256);
					} else {
						snprintf(out_val, out_sz, "%s", HAPD_CIPHER_SUITE_CCMP);
					}
				}
			} else {
				cprintf("Err: rc: %d: unsupported crypto for SAE\n", __LINE__);
			}
		} else if (!strncmp(cfg_arr_nvname, "akm", sizeof("akm")) ||
			!strncmp(cfg_arr_nvname, "rsn_override_akm", sizeof("rsn_override_akm")) ||
			!strncmp(cfg_arr_nvname, "rsn_override_akm_2",
				sizeof("rsn_override_akm_2"))) {
			snprintf(out_val, out_sz, "%s", key_mgmt);
		} else if (psk_required && !strncmp(cfg_arr_nvname, "wpa_psk", sizeof("wpa_psk"))) {
			if ((akm == HAPD_AKM_WPA3_SAE) || (akm == HAPD_AKM_WPA3_SAE_EXT) ||
					(akm == (HAPD_AKM_WPA3_SAE | HAPD_AKM_WPA3_SAE_EXT)))
				flags |= WPA_PSK_FLAG_IS_SAE_ONLY;
			/* build interface/bss specific nvram - wlX_nvram or wlX.Y_nvram */
			snprintf(nv_name, sizeof(nv_name), "%s_%s", nv_ifname, cfg_arr_nvname);
			hapd_wpasupp_psk_key_hndlr(nv_ifname, nv_name, ph, out_val, out_sz, flags);
		} else if (psk_required && !strncmp(cfg_arr_nvname, "sae_password",
				sizeof("sae_password"))) {
			if ((akm == HAPD_AKM_WPA3_SAE) || (akm == HAPD_AKM_WPA3_SAE_EXT) ||
					(akm == (HAPD_AKM_WPA3_SAE | HAPD_AKM_WPA3_SAE_EXT)))
				flags |= WPA_PSK_FLAG_IS_SAE_ONLY;
			/* build interface/bss specific nvram - wlX_nvram or wlX.Y_nvram */
			snprintf(nv_name, sizeof(nv_name), "%s_%s", nv_ifname, cfg_arr_nvname);
			ret = hapd_saepk_key_hndlr(nv_ifname, nv_name, ph, out_val, out_sz, flags);
		} else if (!strncmp(cfg_arr_nvname, "mfp", sizeof("mfp"))) {
			/* Set sae_require_mfp to 1, irrespective of MFP nvram */
			sae_require_mfp = 1;
			snprintf(out_val, out_sz, "%d", sae_require_mfp);
		}
	}

	if (out_val[0] == '\0' && !ret) {
		return -1;
	}

	return ret;
}

/* Callback fn to get fill pre-authentication capability */
static int
hapd_preauth_conv_fn(char *nv_ifname, char *cfg_arr_nvname, char **ph, char *out_val, int out_sz)
{
	char nv_name[HAPD_MAX_BUF] = {0};
	char *ptr;

	/* build interface/bss specific nvram - wlX_nvram or wlX.Y_nvram */
	snprintf(nv_name, sizeof(nv_name), "%s_%s", nv_ifname, cfg_arr_nvname);
	ptr = nvram_get(nv_name);

	/* Set preauth to disable, if it is explicitly disabled */
	if (ptr != NULL && (atoi(ptr) == 0)) {
		snprintf(out_val, out_sz, "%d", HAPD_DISABLE);
		return PREAUTH_FIELDS_NUM;
	} else {
		snprintf(out_val, out_sz, "%d", HAPD_ENABLE);
	}

	return 0;
}

#ifdef __CONFIG_IPV6__
/* get ipv6 addr */
static int
hapd_get_ipv6_addr(char *ifname, char ipv6_addr[INET6_ADDRSTRLEN])
{
	struct ifaddrs *ifaddr, *ifa;
	int ret = -1;
	char host[INET6_ADDRSTRLEN];
	char suffix[16] = "%", *ptr = NULL;

	ret = getifaddrs(&ifaddr);
	if (ret == -1) {
		cprintf("%s:%d getifaddrs failed\n", __FUNCTION__, __LINE__);
		return ret;
	}

	strncat(suffix, ifname, sizeof(suffix) - 1);
	cprintf("%s: interface suffix: %s\n", __FUNCTION__, suffix);

	for (ifa = ifaddr; ifa != NULL; ifa = ifa->ifa_next) {
		if (ifa->ifa_addr == NULL) {
			continue;
		}

		if (ifa->ifa_addr->sa_family == AF_INET6 &&
			strncmp(ifa->ifa_name, ifname, strlen(ifa->ifa_name)) == 0) {

			ret = getnameinfo(ifa->ifa_addr, sizeof(struct sockaddr_in6),
				host, INET6_ADDRSTRLEN, NULL, 0, NI_NUMERICHOST);

			if (ret == 0) {
				cprintf("Find ipv6 host=%s suffix=%s\n", host, suffix);
				/* get rid off the suffix */
				if ((ptr = strstr(host, suffix)) != NULL) {
					*ptr = 0;
				}
				strncpy(ipv6_addr, host, INET6_ADDRSTRLEN);
				break;
			}
			cprintf("getnameinfo() failed ret=%d\n", ret);
			continue;
		}
	}

	freeifaddrs(ifaddr);
	return ret;
}
#endif /* __CONFIG_IPV6__ */

static int
hapd_own_ip_addr_conv_fn(char *nv_ifname, char *cfg_arr_nvname, char **ph, char *out_val,
		int out_sz)
{
	char *wan_ifname;
	int fd;
	struct ifreq ifr;

	/* default value */
	snprintf(out_val, out_sz, "%s", "127.0.0.1");

	/* Get IP addr of WAN port.
	 * If fails, still use default IP addr.
	 */
	wan_ifname = nvram_get("wan_ifname");
	if (wan_ifname && *wan_ifname != '\0') {
#ifdef __CONFIG_IPV6__
		char nv_name[HAPD_MAX_BUF] = {0}, *radius_ipaddr = NULL;
		int use_ipv6 = 0;
		struct in6_addr ipv6_addr;

		/* wan interface may contain both ipv4 and ipv6 address,
			use wlX_radius_ipaddr to distinguish
		*/
		snprintf(nv_name, sizeof(nv_name), "%s_radius_ipaddr", nv_ifname);
		radius_ipaddr = nvram_get(nv_name);

		cprintf("%s:%d nv_name=%s radius_ipaddr=%s\n",
			__FUNCTION__, __LINE__, nv_name,
			radius_ipaddr ? radius_ipaddr : "null");

		if (radius_ipaddr) {
			use_ipv6 = inet_pton(AF_INET6, radius_ipaddr, &ipv6_addr);
		}

		cprintf("%s:%d use_ipv6=%d\n", __FUNCTION__, __LINE__, use_ipv6);

		/* try ipv6 first, if failed, try ipv4 */
		if (use_ipv6) {
			/* read ipv6 from wan interface */
			char ip6[INET6_ADDRSTRLEN];
			if (hapd_get_ipv6_addr(wan_ifname, ip6) == 0) {
				snprintf(out_val, out_sz, "%s", ip6);

				cprintf("%s:%d get ipv6 addr %s for %s\n",
					__FUNCTION__, __LINE__, ip6, wan_ifname);
				return 0;
			}
		}
#endif /* __CONFIG_IPV6__ */
		/* currently below socket solution only works well for ipv4 */
		fd = socket(AF_INET, SOCK_DGRAM, 0);
		if (fd == -1) {
			cprintf("%s:%d fail to get ip addr of %s\n",
				__FUNCTION__, __LINE__, wan_ifname);
			return 0;
		}
		ifr.ifr_addr.sa_family = AF_INET;
		snprintf(ifr.ifr_name, sizeof(ifr.ifr_name), "%s", wan_ifname);
		if (ioctl(fd, SIOCGIFADDR, &ifr) == -1) {
			close(fd);
			cprintf("%s:%d fail to get ip addr of %s\n",
				__FUNCTION__, __LINE__, wan_ifname);
			return 0;
		}
		close(fd);
		snprintf(out_val, out_sz, "%s",
			inet_ntoa(((struct sockaddr_in *)&ifr.ifr_addr)->sin_addr));
	}
	return 0;
}

static int
hapd_nas_id_conv_fn(char *nvif, char *carr_nv,
		char **ph, char *out, int sz)
{
#ifdef CMWIFI_RDKB
	FILE *fp;
	const char *cmd = "/usr/sbin/deviceinfo.sh -cmac";
	char nv_name[HAPD_MAX_BUF] = {0}, *ptr;
	int ret = 0;
	const int txt_mac_addr_len = 18;

	if (sz < txt_mac_addr_len) {
		cprintf("%s: output buf sz is too small\n", __func__);
		return -1;
	}

	snprintf(nv_name, sizeof(nv_name), "%s_%s", nvif, carr_nv);
	ptr = nvram_safe_get(nv_name);
	/*
	 * If nvram 'r0kh_id' is defined for fbt, don't overwrite
	 * nas_identifier specified by 'r0kh_id'
	 */
	if (*ptr)
		return 0;

	fp = popen(cmd, "r");

	if (fp == NULL) {
		cprintf("%s: popen failed\n", __func__);
		return -1;
	}

	if (!fgets(out, txt_mac_addr_len, fp)) {
		ret = -1;
		cprintf("%s: fgets failed\n", __func__);
	}

	pclose(fp);

	return ret;
#else /* CMWIFI_RDKB */
	return 0;
#endif /* CMWIFI_RDKB */
}

static int
hapd_radius_client_addr_conv_fn(char *nv_ifname, char *cfg_arr_nvname, char **ph, char *out_val,
		int out_sz)
{
	char *radius_client_ifname;
	int fd;
	struct ifreq ifr;

	radius_client_ifname = nvram_get("radius_client_ifname");
	if (!radius_client_ifname || *radius_client_ifname == '\0') {
		return 0;
	} else {
		fd = socket(AF_INET, SOCK_DGRAM, 0);
		if (fd == -1) {
			cprintf("%s:%d fail to get ip addr of %s\n",
				__FUNCTION__, __LINE__, radius_client_ifname);
			return -1;
		}
		ifr.ifr_addr.sa_family = AF_INET;
		snprintf(ifr.ifr_name, sizeof(ifr.ifr_name), "%s", radius_client_ifname);
		if (ioctl(fd, SIOCGIFADDR, &ifr) == -1) {
			close(fd);
			cprintf("%s:%d fail to get ip addr of %s\n",
				__FUNCTION__, __LINE__, radius_client_ifname);
			return -1;
		}
		close(fd);
		snprintf(out_val, out_sz, "%s",
			inet_ntoa(((struct sockaddr_in *)&ifr.ifr_addr)->sin_addr));
	}
	return 0;
}

static int
hapd_preauth_interfaces_conv_fn(char *nv_ifname, char *cfg_arr_nvname,
		char **ph, char *out_val, int out_sz)
{
	char nv_name[HAPD_MAX_BUF] = {0};
	char *ptr;

	/* build interface/bss specific nvram - wlX_nvram or wlX.Y_nvram */
	snprintf(nv_name, sizeof(nv_name), "%s_%s", nv_ifname, cfg_arr_nvname);
	ptr = nvram_get(nv_name);

	/* Set preauth_interfaces to all bridge interfaces if enabled */
	if (ptr != NULL && (atoi(ptr) == 1)) {
		get_all_lanifname(out_val, out_sz);
	} else {
		snprintf(out_val, out_sz, "%s", "");
	}

	return 0;
}

/* Callback fn to get fill RADIUS details */
static int
hapd_radius_akm_conv_fn(char *nv_ifname, char *cfg_arr_nvname,
		char **ph, char *out_val, int out_sz)
{
	char nv_name[HAPD_MAX_BUF] = {0};

	/* build interface/bss specific nvram - wlX_nvram or wlX.Y_nvram */
	snprintf(nv_name, sizeof(nv_name), "%s_%s", nv_ifname, cfg_arr_nvname);

	/* string match successfull only with trailing space */
	if (nvram_match(nv_name, "wpa2") ||
		nvram_match(nv_name, "wpa2 ") ||	/* trailing space */
		nvram_match(nv_name, "wpa") ||
		nvram_match(nv_name, "wpa ")||		/* trailing space */
		nvram_match(nv_name, "wpa2 wpa") ||
		nvram_match(nv_name, "wpa wpa2") ||
		nvram_match(nv_name, "wpa2 wpa ") ||	/* trailing space */
		nvram_match(nv_name, "wpa wpa2 ") ||	/* trailing space */
		nvram_match(nv_name, "osen") ||
		nvram_match(nv_name, "suite-b") ||
		nvram_match(nv_name, "suite-b ") ||	/* trailing space */
		nvram_match(nv_name, "wpa3")||		/* trailing space */
		nvram_match(nv_name, "wpa3 ")||		/* trailing space */
		nvram_match(nv_name, "wpa2 wpa3") ||
		nvram_match(nv_name, "wpa3 wpa2") ||
		nvram_match(nv_name, "wpa2 wpa2ft ") ||
		nvram_match(nv_name, "wpa2 wpa2ft")) {
		snprintf(out_val, out_sz, "%s", HAPD_IEEE8021X_SUPPORTED);
	} else {
#ifdef RDKB
		/* Per radius greylist access control feature request,
		 * hostapd has to send access-request with customer
		 * specific AVPs to the radius server, so skip RADIUS
		 * fields only when rdk_greylist is not enabled.
		 *
		 * There are changes in hostapd as well.
		 */
		snprintf(nv_name, sizeof(nv_name), "%s_%s",
				nv_ifname, "rdk_radius_greylist");
		if (!nvram_match(nv_name, "1"))
#endif /* RDKB */
			return RADIUS_FIELDS_NUM - 1;
	}

	return 0;
}

static int
hapd_secondary_radius_server_conv_fn(char *nv_ifname, char *cfg_arr_nvname,
		char **ph, char *out_val, int out_sz)
{
	char nv_name[HAPD_MAX_BUF] = {0};
	char *ptr = NULL;

	snprintf(nv_name, sizeof(nv_name), "%s_%s", nv_ifname, cfg_arr_nvname);
	ptr = nvram_safe_get(nv_name);
	if (*ptr == '\0') {
		/* skip rest of secondary RADIUS server settings */
		return 2;
	} else {
		snprintf(out_val, out_sz, "%s", ptr);
	}

	return 0;
}

static int
hapd_acct_server_conv_fn(char *nv_ifname, char *cfg_arr_nvname,
		char **ph, char *out_val, int out_sz)
{
	char nv_name[HAPD_MAX_BUF] = {0};
	char *ptr = NULL;

	snprintf(nv_name, sizeof(nv_name), "%s_radius_acct_enabled", nv_ifname);
	if (!nvram_match(nv_name, "1")) {
		return RADIUS_ACC_FIELDS_NUM - 1;
	}

	snprintf(nv_name, sizeof(nv_name), "%s_%s", nv_ifname, cfg_arr_nvname);
	ptr = nvram_get(nv_name);
	if (!ptr) {
		return -1;
	} else {
		snprintf(out_val, out_sz, "%s", ptr);
	}

	return 0;
}

static int
hapd_acct_interim_interval_conv_fn(char *nv_ifname, char *cfg_arr_nvname,
		char **ph, char *out_val, int out_sz)
{
	char nv_name[HAPD_MAX_BUF] = {0};
	char *ptr = NULL;

	snprintf(nv_name, sizeof(nv_name), "%s_%s", nv_ifname, cfg_arr_nvname);
	ptr = nvram_get(nv_name);
	if (ptr)
		snprintf(out_val, out_sz, "%s", ptr);

	return 0;
}

static int
hapd_secondary_acct_server_conv_fn(char *nv_ifname, char *cfg_arr_nvname,
		char **ph, char *out_val, int out_sz)
{
	char nv_name[HAPD_MAX_BUF] = {0};
	char *ptr = NULL;

	snprintf(nv_name, sizeof(nv_name), "%s_%s", nv_ifname, cfg_arr_nvname);
	ptr = nvram_get(nv_name);
	if (!ptr) {
		/* skip rest of secondary accounting server settings */
		return 2;
	} else {
		snprintf(out_val, out_sz, "%s", ptr);
	}

	return 0;
}

static int
hapd_radius_das_port_conv_fn(char *nv_ifname, char *cfg_arr_nvname,
		char **ph, char *out_val, int out_sz)
{
	char nv_name[HAPD_MAX_BUF] = {0};
	char *ptr = NULL;

	snprintf(nv_name, sizeof(nv_name), "%s_%s", nv_ifname, cfg_arr_nvname);
	ptr = nvram_get(nv_name);
	if (!ptr) {
		/* skip rest of das settings */
		return 1;
	} else {
		snprintf(out_val, out_sz, "%s", ptr);
	}

	return 0;
}

static int
hapd_radius_das_client_conv_fn(char *nv_ifname, char *cfg_arr_nvname,
		char **ph, char *out_val, int out_sz)
{
	char nv_name[HAPD_MAX_BUF] = {0};
	char *ptr = NULL;
	int size = 0;

	/* radius_das_client=192.168.1.123 shared secret here */
	snprintf(nv_name, sizeof(nv_name), "%s_radius_das_client_ipaddr", nv_ifname);
	ptr = nvram_safe_get(nv_name);
	if (ptr[0] != '\0') {
		size = snprintf(out_val, out_sz, "%s", ptr);
	} else {
		return -1;
	}

	snprintf(nv_name, sizeof(nv_name), "%s_radius_das_key", nv_ifname);
	ptr = nvram_safe_get(nv_name);

	/* RDKB configures DAS on its GREYLIST enabled SSID,
	 * key can be null for open SSID,
	 * DAS client may disconnect the WiFi client via DISCONNECT DAS message.
	 */
	if (ptr[0] != '\0') {
		snprintf(out_val + size, out_sz - size, " %s", ptr);
	}
#ifndef RDKB
	else {
		return -1;
	}
#endif /* !RDKB */

	return 0;
}

/* Callback funtion to get the wps state setting
 * lan_wps_oob/lan1_wps_oob = disabled => Configured
 * lan_wps_oob/lan1_wps_oob = enabled => Unconfigured
 * default nvram value is enabled
 */
static int
hapd_wpsstate_conv_fn(char *nv_ifname, char *cfg_arr_nvname, char **ph, char *out_val, int out_sz)
{
#if defined(MULTIAP)
	{
		char tmp[HAPD_MAX_BUF] = {0};
		uint16 map = 0, map_mode = 0;
		char *ptr = NULL;

		ptr = nvram_safe_get("multiap_mode");
		if (ptr[0] != '\0') {
			map_mode = (uint16)strtoul(ptr, NULL, 0);
		}

		ptr = nvram_safe_get(strcat_r_s(nv_ifname, "_map", tmp, sizeof(tmp)));
		if (ptr[0] != '\0') {
			map = (uint16)strtoul(ptr, NULL, 0);
		}
		/* wps should be disabled for multiap backhaul bss */
		if (map_mode != 0 && map == 2) {
			/* Skip remaining wps settings. */
			return (WPS_FIELDS_NUM - 1);
		}
	}
#endif	/* MULTIAP */

	if (wl_wlif_is_wps_possible(nv_ifname) == FALSE) {
		/* Skip remaining wps settings. */
#if defined(MULTIAP)
		return (WPS_FIELDS_NUM + MAP_FIELDS_NUM - 1);
#else
		return (WPS_FIELDS_NUM - 1);
#endif	/* MULTIAP */
	}

	return wl_wlif_get_wps_state(nv_ifname, out_val, out_sz);
}

/* Callback fn to fill wps ap lockdown field */
static int
hapd_wps_aplockdown_conv_fn(char *nv_ifname, char *name, char **ph, char *out_val, int out_sz)
{
	// If nvram wps_aplockdown is set to 1 or wps_wer_mode is deny than enable aplockdown
	if (nvram_match(name, "1") || nvram_match("wps_wer_mode", "deny")) {
		snprintf(out_val, out_sz, "%d", HAPD_ENABLE);
	}

	return 0;
}

/* Callback fn to fill wps uuid field */
static int
hapd_wpsuuid_conv_fn(char *nv_ifname, char *cfg_arr_nvname, char **ph, char *out_val, int out_sz)
{
	const unsigned char dev_type[] = "urn:schemas-wifialliance-org:device:WFADevice";
	char *mac_str;
	unsigned char mac[6] = {0}, uuid[16] = {0};
	MD5_CTX md_context;

	mac_str = nvram_safe_get("lan_hwaddr");
	if (!ether_atoe(mac_str, mac)) {
		cprintf("Err: rc: %d ether_atoe failed for mac (%s) \n", __LINE__, mac_str);
		return -1;
	}

	/* Generate hash */
	MD5Init(&md_context);
	MD5Update(&md_context, mac, sizeof(mac));
	MD5Update(&md_context, dev_type, strlen((const char *)dev_type));
	MD5Final(uuid, &md_context);

	snprintf(out_val, out_sz, "%02x%02x%02x%02x-%02x%02x-%02x%02x-"
		"%02x%02x-%02x%02x%02x%02x%02x%02x",
		uuid[0], uuid[1], uuid[2], uuid[3], uuid[4], uuid[5], uuid[6], uuid[7],
		uuid[8], uuid[9], uuid[10], uuid[11], uuid[12], uuid[13], uuid[14], uuid[15]);

	return 0;
}

/* Callback fn to fill wps pin method field */
static int
hapd_wps_device_pin_conv_fn(char *nv_ifname, char *cfg_arr_nvname,
		char **ph, char *out_val, int out_sz)
{
	unsigned char rand_bytes[HAPD_WPS_DEVICE_PIN_LEN];

	/* Generate random bytes and compute the checksum */
	RAND_bytes(rand_bytes, sizeof(rand_bytes));

	return wl_wlif_get_wps_device_pin(cfg_arr_nvname, rand_bytes, out_val, out_sz);
}

/* Callback fn to fill the wps rf bands field */
static int
hapd_wps_rf_bands_conv_fn(char *nv_ifname, char *cfg_arr_nvname,
		char **ph, char *out_val, int out_sz)
{
	char ifname[IFNAMSIZ] = {0};
	char *next;
	char *ifnames_list;
	int ifnames_listsz = 0;
	int band_type = 0, device_band_type = 0;

	ifnames_listsz = get_all_lanifnames_listsz();
	if (ifnames_listsz == 0) {
		dprintf("Err: rc: %d: all lan ifnames are empty\n", __LINE__);
		return -1;
	}

	ifnames_list = (char *) calloc(1, ifnames_listsz);
	if (!ifnames_list) {
		cprintf("Info: rc: %d: calloc failed for %d bytes\n", __LINE__, ifnames_listsz);
		return -1;
	}

	get_all_lanifnames_list(ifnames_list, ifnames_listsz);

	// Traverse the list of interfaces in all lan ifnames
	foreach(ifname, ifnames_list, next) {
		// Skip non wireless interfaces
		if (wl_probe(ifname)) {
			dprintf("Info: rc: %d: skipping non wireless iface %s\n", __LINE__, ifname);
			continue;
		}

		// Get the band type for interface
		band_type = wl_wlif_get_band_type(ifname);

		// Aggregate the valid band type to get the device band type
		if (band_type != 0) {
			device_band_type |= band_type;
		}
	}

	switch (device_band_type) {
	case (WLC_BAND_2G | WLC_BAND_5G):	// Dual band case
		snprintf(out_val, out_sz, "%s%s", HAPD_HW_MODE_80211_A, HAPD_HW_MODE_80211_G);
		break;
	case WLC_BAND_5G:	// 5G only
		snprintf(out_val, out_sz, "%s", HAPD_HW_MODE_80211_A);
		break;
	case WLC_BAND_2G:	// 2.4 G only
		snprintf(out_val, out_sz, "%s", HAPD_HW_MODE_80211_G);
		break;
	default:
		cprintf("Info rc: %d unknown device band type %d\n", __LINE__, device_band_type);
		break;

	}

	free(ifnames_list);

	return 0;
}

/* Callback fn to fill wps config method field */
static int
hapd_wpsconfig_method_conv_fn(char *nv_ifname, char *cfg_arr_nvname,
		char **ph, char *out_val, int out_sz)
{
	return wl_wlif_get_wpsconfig_method(cfg_arr_nvname, out_val, out_sz);
}

/* Callback fn to fill upnp_iface field required for ER(external registrar) functionality */
static int
hapd_wps_upnp_conv_fn(char *nv_ifname, char *cfg_arr_nvname, char **ph, char *out_val, int out_sz)
{
	char *ptr = nvram_get(cfg_arr_nvname);

	if (ptr && !atoi(ptr)) {
		/* Skip friendly_name attribute which is required for only ER functionality */
		return 1;
	}

	return hapd_br_conv_fn(nv_ifname, cfg_arr_nvname, ph, out_val, out_sz);
}

#if defined(MULTIAP)
/* Values accepted by hostapd for multiap bss configuration */
#define HAPD_MAP_BH_BSS			1
#define HAPD_MAP_FH_BSS			2

// Nvram values for fronthaul, backhaul bss and backhaul sta
#define HAPD_MAP_FH_BSS_NVVAL		0x1	// Fronthaul BSS
#define HAPD_MAP_BH_BSS_NVVAL		0x2	// Backhaul BSS
#define HAPD_MAP_BH_STA_NVVAL		0x4	// Backhaul STA

#define IS_HAPD_MAP_FH_BSS(val)		(val & HAPD_MAP_FH_BSS_NVVAL)
#define IS_HAPD_MAP_BH_BSS(val)		(val & HAPD_MAP_BH_BSS_NVVAL)
#define IS_HAPD_MAP_BH_STA(val)		(val & HAPD_MAP_BH_STA_NVVAL)

/* Callback fn to fill the multiap attribute */
static int
hapd_map_conv_fn(char *nv_ifname, char *cfg_arr_nvname, char **ph, char *out_val, int out_sz)
{
	char tmp[HAPD_MIN_BUF] = {0}, *mode, *ptr = NULL;
	uint16 map_mode = 0, map = 0;
	uint16 val = 0;

	ptr = nvram_safe_get("multiap_mode");
	if (ptr[0] != '\0') {
		map_mode = (uint16)strtoul(ptr, NULL, 0);
	}

	/* build interface/bss specific nvram - wlX_nvram or wlX.Y_nvram */
	snprintf(tmp, sizeof(tmp), "%s_%s", nv_ifname, cfg_arr_nvname);

	ptr = nvram_safe_get(tmp);
	if (ptr[0] != '\0') {
		map = (uint16)strtoul(ptr, NULL, 0);
	}

	if (!map_mode || !map) {
		return (MAP_FIELDS_NUM - 1);	/* Skip remaining multiap settings */
	}

	snprintf(tmp, sizeof(tmp), "%s_mode", nv_ifname);
	mode = nvram_safe_get(tmp);

	if ((IS_HAPD_MAP_FH_BSS(map) || IS_HAPD_MAP_BH_BSS(map)) && strcmp(mode, "ap")) {
		cprintf("Err: rc: %s Multi-AP Fronthaul or Backhaul AP setting (%d) "
			"on a non AP interface\n", __FUNCTION__, map);
		return (MAP_FIELDS_NUM - 1);	/* Skip remaining multiap settings */
	}

	if (IS_HAPD_MAP_FH_BSS(map)) {
		val |= HAPD_MAP_FH_BSS;
	}

	if (IS_HAPD_MAP_BH_BSS(map)) {
		val |= HAPD_MAP_BH_BSS;
	}

	if (val) {
		snprintf(out_val, out_sz, "%d", val);
	} else {
		cprintf("Err: rc: %d Multi-AP Unsupported setting\n", __LINE__);
		return (MAP_FIELDS_NUM - 1);
	}

	return 0;
}

/* Callback fn to fill multiap backhaul settings to be used by wps in hostapd */
static int
hapd_wpsmap_conv_fn(char *nv_ifname, char *cfg_arr_nvname, char **ph, char *out_val, int out_sz)
{
	uint16 map = 0;
	char *ptr, *next, tmp[HAPD_MIN_BUF] = {0}, prefix[IFNAMSIZ] = {0};
	char *val = NULL, ifname[IFNAMSIZ];
	int akm = 0;

	/* For backhaul bss skip multi_ap_backhaul_ssid, multi_ap_backhaul_wpa_passphrase */
	snprintf(tmp, sizeof(tmp), "%s_map", nv_ifname);
	val = nvram_safe_get(tmp);
	if (val[0] != '\0') {
		map = (uint16)strtoul(val, NULL, 0);
		if (IS_HAPD_MAP_BH_BSS(map)) {
			return MAP_FIELDS_NUM - 2;
		}
	}

	ptr = nvram_safe_get("wbd_ifnames");
	foreach(ifname, ptr, next) {
		if (osifname_to_nvifname(ifname, prefix, sizeof(prefix))) {
			continue;
		}
		snprintf(tmp, sizeof(tmp), "%s_map", prefix);
		val = nvram_safe_get(tmp);
		if (val[0] != '\0') {
			map = (uint16)strtoul(val, NULL, 0);
		}
		if (IS_HAPD_MAP_BH_BSS(map)) {
			break;
		}
	} /* foreach */

	if (prefix[0] == '\0') {
		return MAP_FIELDS_NUM - 2;	// skip map related backhaul settings.
	}

	hapd_wpasupp_get_security_details_mrsno(prefix, &akm, 0, 0, 0);
	if ((akm & (HAPD_AKM_PSK | HAPD_AKM_PSK2 | HAPD_AKM_PSK2_SHA256 |
			HAPD_AKM_WPA3_SAE | HAPD_AKM_WPA3_SAE_EXT)) == 0) {
		cprintf("Info: rc: %s for wps onboarding unsupported auth value %d "
			"in multiap backhaul bss(%s) \n", __func__, akm, prefix);
		return MAP_FIELDS_NUM - 2;	/* Skip remaining multiap settings */
	}

	if (!strcmp(cfg_arr_nvname, "bh_ssid")) {
		snprintf(tmp, sizeof(tmp), "%s_ssid", prefix);
		snprintf(out_val, out_sz, "\"%s\"", nvram_safe_get(tmp));
	} else if (!strcmp(cfg_arr_nvname, "bh_psk")) {
		char *psk;
		int len;
		bool psk_hex_fmt;

		snprintf(tmp, sizeof(tmp), "%s_wpa_psk", prefix);
		psk = nvram_safe_get(tmp);
		len = strlen(psk);
		psk_hex_fmt = ((len == HAPD_WPA2_PSK_HEXLEN) && hapd_wpasupp_hex_validate(psk));
		if ((len >= HAPD_PASSPH_MIN_LEN && len <= HAPD_PASSPH_MAX_LEN) || psk_hex_fmt) {
			if (psk_hex_fmt) {
				/* 64 hex-digit PSK(of 32 bytes) */
				*ph = "multi_ap_backhaul_wpa_psk";
			}
			snprintf(out_val, out_sz, "%s", psk);
		} else {
			return -1;
		}
	} else {
		return -1;
	}

	return 0;
}

/* Callback fn to fill multiap backhaul sta attribute to be used by wps in wpa supplicant */
static int
wpa_supp_map_conv_fn(char *nv_ifname, char *cfg_arr_nvname,
		char **placeholder, char *out_val, int out_sz)
{
	char tmp[HAPD_MIN_BUF] = {0}, *ptr = NULL;
	uint16 map_mode = 0, map = 0;

	ptr = nvram_safe_get("multiap_mode");
	if (ptr[0] != '\0') {
		map_mode = (uint16)strtoul(ptr, NULL, 0);
	}

	/* build interface/bss specific nvram - wlX_nvram or wlX.Y_nvram */
	snprintf(tmp, sizeof(tmp), "%s_%s", nv_ifname, cfg_arr_nvname);

	ptr = nvram_safe_get(tmp);
	if (ptr[0] != '\0') {
		map = (uint16)strtoul(ptr, NULL, 0);
	}

	if (!map_mode || !map) {
		*out_val = '\0';
		return 0;
	}

	if (IS_HAPD_MAP_BH_STA(map)) {
		snprintf(out_val, out_sz, "1");
	} else {
		return -1;
	}

	return 0;
}

#endif	/* MULTIAP */

static int
hapd_sae_immediate_confirm_conv_fn(char *nv_ifname, char *cfg_arr_nvname,
	char **ph, char *out_val, int out_sz)
{
	char nv_name[HAPD_MAX_BUF] = {0};
	int akm = 0;
	int val = 0;

	/* build interface/bss specific nvram - wlX_nvram or wlX.Y_nvram */

	hapd_wpasupp_get_security_details_mrsno(nv_ifname, &akm, 0, 0, 0);
	if (!((akm & HAPD_AKM_WPA3_SAE) || (akm & HAPD_AKM_WPA3_SUITE_B)))
		return FALSE;

	snprintf(nv_name, sizeof(nv_name), "%s_%s", nv_ifname, cfg_arr_nvname);
	if (nvram_match(nv_name, "1")) {
		snprintf(out_val, out_sz, "%s", HAPD_SUPPORTED);
		val = 1;
	}
	if (wl_iovar_setint(nv_ifname, "imm_confirm", val)) {
		dprintf("Err: setting iovar %s_imm_confirm "
				"faild\n", nv_ifname);
	}
	return 0;
}

/* Callback fn to fill dpp_connector attribute to be used by sta */
static int
wpa_supp_dpp_connector_conv_fn(char *nv_ifname, char *cfg_arr_nvname,
		char **ph, char *out_val, int out_sz)
{
	char nv_name[HAPD_MAX_BUF] = {0};
	char *nv_val = NULL;

	/* build interface/bss specific nvram - wlX_nvram or wlX.Y_nvram */
	snprintf(nv_name, sizeof(nv_name), "%s_%s", nv_ifname, cfg_arr_nvname);
	nv_val = nvram_safe_get(nv_name);

	/* If dpp_connector is not present, skip DPP specific fields */
	if (nv_val[0] == '\0') {
		return WPASUPP_DPP_FIELDS_NUM - 1;
	}
	snprintf(out_val, out_sz, "\"%s\"", nv_val);

	return 0;
}

/* Callback fn to fill osen authentication */
static int
hapd_osen_conv_fn(char *nv_ifname, char *cfg_arr_nvname, char **ph, char *out_val, int out_sz)
{
	char nv_name[HAPD_MAX_BUF] = {0};

	/* build interface/bss specific nvram - wlX_nvram or wlX.Y_nvram */
	snprintf(nv_name, sizeof(nv_name), "%s_%s", nv_ifname, cfg_arr_nvname);

	if (nvram_match(nv_name, "osen")) {
		snprintf(out_val, out_sz, "%d", HAPD_ENABLE);
	} else {
		snprintf(out_val, out_sz, "%d", HAPD_DISABLE);
	}

	return 0;
}

static int
hapd_dgaf_conv_fn(char *nv_ifname, char *cfg_arr_nvname, char **ph, char *out_val, int out_sz)
{
	char nv_name[HAPD_MAX_BUF] = {0};
	char *ptr;

	/* build interface/bss specific nvram - wlX_nvram or wlX.Y_nvram */
	snprintf(nv_name, sizeof(nv_name), "%s_%s", nv_ifname, cfg_arr_nvname);

	ptr = nvram_get_bitflag(nv_name, HSFLG_DGAF_DS);

	if (ptr != NULL && atoi(ptr)) {
		snprintf(out_val, out_sz, "%d", HAPD_ENABLE);
	} else {
		snprintf(out_val, out_sz, "%d", HAPD_DISABLE);
	}

	return 0;
}

static int
hapd_mfp_cipher_conv_fn(char *nv_ifname, char *cfg_arr_nvname, char **ph, char *out_val, int out_sz)
{
	char nv_name[HAPD_MAX_BUF] = {0};
	int akm = 0;

	/* build interface/bss specific nvram - wlX_nvram or wlX.Y_nvram */
	snprintf(nv_name, sizeof(nv_name), "%s_%s", nv_ifname, cfg_arr_nvname);

	hapd_wpasupp_get_security_details_mrsno(nv_ifname, &akm, 0, 0, 0);

	if (akm & HAPD_AKM_WPA3_SUITE_B) {
		snprintf(out_val, out_sz, "%s", "BIP-GMAC-256");
	} else if (akm & (HAPD_AKM_WPA3_SAE | HAPD_AKM_WPA3_SAE_EXT)) {
		memset(nv_name, 0x0, HAPD_MAX_BUF);
		snprintf(nv_name, sizeof(nv_name), "%s_crypto", nv_ifname);
		if (!strcmp(nvram_safe_get(nv_name), "gcmp256")) {
			if (hapd_is_cap_set(nv_ifname, "gcmp"))
				snprintf(out_val, out_sz, "%s", "BIP-GMAC-256");
			else
				snprintf(out_val, out_sz, "%s", "AES-128-CMAC");
		}
	} else {
		snprintf(out_val, out_sz, "%s", "AES-128-CMAC");
	}

	return 0;
}

/* Callback fn to fill beacon protection parameters */
static int
hapd_bcn_prot_conv_fn(char *nv_ifname, char *cfg_arr_nvname, char **ph, char *out_val, int out_sz)
{
	char nv_name[HAPD_MAX_BUF] = {0}, os_ifname[IFNAMSIZ] = {0};
	char *val = NULL;
	int bcnprot_enab = 0;

	/* build interface/bss specific nvram - wlX_nvram or wlX.Y_nvram */
	memset(nv_name, 0x0, HAPD_MAX_BUF);
	snprintf(nv_name, sizeof(nv_name), "%s_%s", nv_ifname, cfg_arr_nvname);
	val = nvram_safe_get(nv_name);

	if (val[0] != '\0') {
		bcnprot_enab = atoi(val);
	} else {
		if (nvifname_to_osifname(nv_ifname, os_ifname, sizeof(os_ifname))) {
			dprintf("Err: rc: %d: converting %s to os name \n", __LINE__, nv_ifname);
			return -1;
		}
		bcnprot_enab = wl_iovar_xtlv_getint(os_ifname, "bcnprot", WL_BCN_PROT_IOV_VERSION,
		WL_BCN_PROT_CMD_ENABLE, WL_BCN_PROT_XTLV_ENABLE, BCM_XTLV_OPTION_ALIGN32);
	}

	if (bcnprot_enab != 0) {
		snprintf(out_val, out_sz, "%d", 1);
	} else {
		snprintf(out_val, out_sz, "%d", 0);
	}
	return 0;
}

/* Callback fn to fill sae_pwe parameters */
static int
hapd_sae_pwe_conv_fn(char *nv_ifname, char *cfg_arr_nvname, char **ph, char *out_val, int out_sz)
{
	char nv_name[HAPD_MAX_BUF] = {0};
	char *sae_pwe = NULL;
	int akm = 0;
	bool ap_mode = FALSE;
	bool is_saeext_enabled = FALSE;

	snprintf(nv_name, sizeof(nv_name),  "%s_mode", nv_ifname);
	ap_mode = nvram_match(nv_name, "ap");

	/* build interface/bss specific nvram - wlX_nvram or wlX.Y_nvram */
	memset(nv_name, 0x0, HAPD_MAX_BUF);
	snprintf(nv_name, sizeof(nv_name), "%s_%s", nv_ifname, cfg_arr_nvname);
	sae_pwe = nvram_safe_get(nv_name);

	hapd_wpasupp_get_security_details_mrsno(nv_ifname, &akm, 0, 0, 0);
	is_saeext_enabled = !!(akm & (HAPD_AKM_WPA3_SAE_EXT | HAPD_AKM_WPA3_SAE_FT_EXT));

	if ((akm & (HAPD_AKM_WPA3_SAE)) &&
		(!ap_mode || (is_saeext_enabled || is_saepk_enabled(nv_ifname)))) {
		/* For SAE-PK or SAE-EXT security, H2E is to be enabled by default */
		if (nvram_match(nv_name, "0")) {
			snprintf(out_val, out_sz, "%d", 2);
			nvram_set(nv_name, "2");
		} else {
			snprintf(out_val, out_sz, "%d", atoi(sae_pwe));
		}
	} else {
		snprintf(out_val, out_sz, "%d", atoi(sae_pwe));
	}

	return 0;
}

/* Callback fn to fill wmm parameters */
static int
hapd_wmmconfig_conv_fn(char *nv_ifname, char *cfg_arr_nvname, char **ph, char *out_val, int out_sz)
{
	char nv_name[HAPD_MAX_BUF] = {0};

	/* build interface/bss specific nvram - wlX_nvram or wlX.Y_nvram */
	snprintf(nv_name, sizeof(nv_name), "%s_%s", nv_ifname, cfg_arr_nvname);

	if (nvram_match(nv_name, "1")) {
		snprintf(out_val, out_sz, "%s", HAPD_UNSUPPORTED);
	} else {
		snprintf(out_val, out_sz, "%s", HAPD_SUPPORTED);
	}

	return 0;
}

static int
start_disabled_conv_fn(char *nv_ifname, char *cfg_arr_nvname, char **ph, char *out_val, int out_sz)
{
	char nv_name[HAPD_MAX_BUF] = {0};

	/* build interface/bss specific nvram - wlX_nvram or wlX.Y_nvram */
	snprintf(nv_name, sizeof(nv_name), "%s_%s", nv_ifname, cfg_arr_nvname);

	if (nvram_match(nv_name, "1")) {
		/* beaconing disabled */
		snprintf(out_val, out_sz, "%s", HAPD_DISABLE_BCN);

	} else {
		snprintf(out_val, out_sz, "%s", HAPD_ENABLE_BCN);
	}
	return 0;
}

/* Callback fn to fill dpp specific parameters */
static int
hapd_dpp_connector_conv_fn(char *nv_ifname, char *cfg_arr_nvname, char **ph,
		char *out_val, int out_sz)
{
	char nv_name[HAPD_MAX_BUF] = {0}, *akms;

	snprintf(nv_name, sizeof(nv_name), "%s_akm", nv_ifname);
	akms = nvram_safe_get(nv_name);

	/* If akm is not DPP, skip DPP specific fields */
	if (!strstr(akms, "dpp")) {
		return HAPD_DPP_FIELDS_NUM - 1;
	}

	memset(nv_name, 0, sizeof(nv_name));

	/* build interface/bss specific nvram - wlX_nvram or wlX.Y_nvram */
	snprintf(nv_name, sizeof(nv_name), "%s_%s", nv_ifname, cfg_arr_nvname);

	snprintf(out_val, out_sz, "%s", nvram_safe_get(nv_name));

	return 0;
}

/* Callback fn to fill dpp specific parameters */
static int
hapd_dpp_controller_conv_fn(char *nv_ifname, char *cfg_arr_nvname, char **ph,
		char *out_val, int out_sz)
{
	char nv_name_ip_addr[HAPD_MAX_BUF] = {0};
	char nv_name_pkhash[HAPD_MAX_BUF] = {0};
	char nv_name_dpp_role[HAPD_MAX_BUF] = {0};
	char nv_name[HAPD_MIN_BUF] = {0};
	char *ptr1 = NULL, *ptr2 = NULL;

	snprintf(nv_name_dpp_role, sizeof(nv_name_dpp_role), "%s_dpp_role", nv_ifname);

	/* If role is not dpp_relay, skip dpp_controller field. */
	if (!nvram_match(nv_name_dpp_role, "dpp_relay")) {
		return 0;
	}

	/* build interface/bss specific nvram - wlX_nvram or wlX.Y_nvram */
	snprintf(nv_name_ip_addr, sizeof(nv_name_ip_addr), "%s_ctrl_ipaddr", nv_ifname);
	snprintf(nv_name_pkhash, sizeof(nv_name_pkhash), "%s_ctrl_pkhash", nv_ifname);

	memset(nv_name, 0, sizeof(nv_name));
	if (strtoul(nvram_safe_get("multiap_mode"), NULL, 0) &&
		strtoul(nvram_safe_get(
			strcat_r_s(nv_ifname, "_map", nv_name, sizeof(nv_name))), NULL, 0)) {
		snprintf(nv_name_pkhash, sizeof(nv_name_pkhash), "%spkhash",
			WBD_HS_MAP_CONTROLLER_PREFIX);
	}

	ptr1 = nvram_safe_get(nv_name_ip_addr);
	ptr2 = nvram_safe_get(nv_name_pkhash);

	if (ptr1[0] != 0 && ptr2[0] != 0) {
		snprintf(out_val, out_sz, "ipaddr=%s pkhash=%s ", ptr1, ptr2);
	}

	return 0;
}

/* fn to fill owe group parameters */
static int
wpa_supp_owe_group_conv_fn(char *nv_ifname, char *cfg_arr_nvname, char **ph,
		char *out_val, int out_sz)
{
	char nv_name[HAPD_MAX_BUF] = {0};
	char *nv_val = NULL;
	int  owe_grp = 0;

	snprintf(nv_name, sizeof(nv_name), "%s_akm", nv_ifname);
	nv_val = nvram_safe_get(nv_name);
	/* If akm is not OWE, skip OWE specific fields */
	if (!nvram_match(nv_name, "owe")) {
	    return WPASUPP_OWE_FIELDS_NUM-1;
	}

	snprintf(nv_name, sizeof(nv_name), "%s_%s", nv_ifname, cfg_arr_nvname);
	nv_val = nvram_safe_get(nv_name);

	if ((nv_val[0] != '\0') && atoi(nv_val)) {

	    owe_grp = atoi(nvram_safe_get(nv_name));
	    snprintf(out_val, out_sz, "%d", owe_grp);
	}
	return 0;
}

static int
wpa_supp_owe_only_conv_fn(char *nv_ifname, char *cfg_arr_nvname, char **ph,
		char *out_val, int out_sz)
{
	char nv_name[HAPD_MAX_BUF] = {0};
	char *nv_val = NULL;
	int  owe_only = 0;

	snprintf(nv_name, sizeof(nv_name), "%s_%s", nv_ifname, cfg_arr_nvname);
	nv_val = nvram_safe_get(nv_name);

	if ((nv_val[0] != '\0') && atoi(nv_val)) {
	    owe_only = atoi(nvram_safe_get(nv_name));
	    snprintf(out_val, out_sz, "%d", owe_only);
	}
	return 0;
}

static int
wpa_supp_owe_ptk_workaround_conv_fn(char *nv_ifname, char *cfg_arr_nvname, char **ph,
		char *out_val, int out_sz)
{
	char nv_name[HAPD_MAX_BUF] = {0};
	char *nv_val = NULL;
	int  owe_ptk_wkrarnd = 0;

	snprintf(nv_name, sizeof(nv_name), "%s_%s", nv_ifname, cfg_arr_nvname);
	nv_val = nvram_safe_get(nv_name);

	if ((nv_val[0] != '\0') && atoi(nv_val)) {
	    owe_ptk_wkrarnd = atoi(nvram_safe_get(nv_name));
	    snprintf(out_val, out_sz, "%d", owe_ptk_wkrarnd);
	}
	return 0;
}

/* Callback fn to fill owe specific parameters */
    static int
hapd_owe_groups_conv_fn(char *nv_ifname, char *cfg_arr_nvname, char **ph,
	char *out_val, int out_sz)
{
	char nv_name[HAPD_MAX_BUF] = {0};

	snprintf(nv_name, sizeof(nv_name), "%s_akm", nv_ifname);

	/* If akm is not OWE, skip OWE specific fields */
	if (!nvram_match(nv_name, "owe")) {
	    return OWE_FIELDS_NUM - 1;
	}

	memset(nv_name, 0, sizeof(nv_name));

	/* build interface/bss specific nvram - wlX_nvram or wlX.Y_nvram */
	snprintf(nv_name, sizeof(nv_name), "%s_%s", nv_ifname, cfg_arr_nvname);

	snprintf(out_val, out_sz, "%s", nvram_safe_get(nv_name));

	return 0;
}

/* Callback fn to fill owe transition ifname */
static int
hapd_owe_trans_ifname_conv_fn(char *nv_ifname, char *cfg_arr_nvname, char **ph,
		char *out_val, int out_sz)
{
	char nv_name[HAPD_MAX_BUF] = {0};

	/* build interface/bss specific nvram - wlX_nvram or wlX.Y_nvram */
	snprintf(nv_name, sizeof(nv_name), "%s_%s", nv_ifname, cfg_arr_nvname);

	/* If owe_transition_ifname is not set */
	if (nvram_match(nv_name, "")) {
		/* Do not add owe_transition_ifname */
		return -1;
	}

	snprintf(out_val, out_sz, "%s", nvram_safe_get(nv_name));

	return 0;
}

/* Callback fn to fill dtim period */
static int
hapd_dtim_conv_fn(char *nv_ifname, char *cfg_arr_nvname, char **ph, char *out_val, int out_sz)
{
	char nv_name[HAPD_MAX_BUF] = {0}, wl_pri_ifname[IFNAMSIZ] = {0};
	bool follow_primary = FALSE;

	if (hapd_wpasupp_is_primary_ifce(nv_ifname) == FALSE) {
		uint8 dtim_en = 0;
		char os_ifname[IFNAMSIZ] = {0};

		if (nvifname_to_osifname(nv_ifname, os_ifname, sizeof(os_ifname))) {
			dprintf("Err: rc: %d: converting %s to os name \n", __LINE__,
				nv_ifname);
			return -1;
		}

		if (wl_iovar_get(os_ifname, "dtim_en", &dtim_en, sizeof(dtim_en)) < 0) {
			cprintf("Info: rc: %d: dtim_en isn't supported for %s\n", __LINE__,
				os_ifname);
		}

		if (!dtim_en) {
			/* If dtim_en isn't true, try to follow cfg of primary interface */
			if (hapd_wpasupp_get_primary_ifce(nv_ifname, wl_pri_ifname,
				sizeof(wl_pri_ifname)) < 0) {
				dprintf("Err: rc: %d: fetching primary iface name for %s\n",
					__LINE__, nv_ifname);
				return -1;
			} else {
				follow_primary = TRUE;
			}
		}
	}

	/* build iface specific nvram - wlX_nvram or wlX.Y_nvram */
	snprintf(nv_name, sizeof(nv_name), "%s_%s", follow_primary ?
		wl_pri_ifname : nv_ifname, cfg_arr_nvname);
	snprintf(out_val, out_sz, "%s", nvram_safe_get(nv_name));

	return 0;
}

/* Callback fn to fill beacon interval */
static int
hapd_bi_conv_fn(char *nv_ifname, char *cfg_arr_nvname, char **ph, char *out_val, int out_sz)
{

	char nv_name[HAPD_MAX_BUF] = {0}, wl_pri_ifname[IFNAMSIZ] = {0};

	/* Bcn interval is per radio setting. Get primary ifname from nv_ifname to build nvram */
	if (hapd_wpasupp_get_primary_ifce(nv_ifname, wl_pri_ifname, sizeof(wl_pri_ifname)) < 0) {
		dprintf("Err: rc: %d: fetching primary iface name for %s\n", __LINE__, nv_ifname);
		return -1;
	}

	/* build primary iface specific nvram - wlX_nvram */
	snprintf(nv_name, sizeof(nv_name), "%s_%s", wl_pri_ifname, cfg_arr_nvname);

	snprintf(out_val, out_sz, "%s", nvram_safe_get(nv_name));

	return 0;
}

/* Callback fn to fill country code - mandatory for 11d */
static int
hapd_cc_conv_fn(char *nv_ifname, char *cfg_arr_nvname, char **ph, char *out_val, int out_sz)
{
	char nv_name[HAPD_MAX_BUF] = {0}, wl_pri_ifname[IFNAMSIZ] = {0};

	/* Country code is per radio setting. Get primary ifname from nv_ifname to build nvram */
	if (hapd_wpasupp_get_primary_ifce(nv_ifname, wl_pri_ifname, sizeof(wl_pri_ifname)) < 0) {
		dprintf("Err: rc: %d: fetching primary iface name for %s\n", __LINE__, nv_ifname);
		return -1;
	}

	 /* build primary iface speific nvram - wlX_nvram */
	snprintf(nv_name, sizeof(nv_name), "%s_%s", wl_pri_ifname, cfg_arr_nvname);

	snprintf(out_val, out_sz, "%s", nvram_safe_get(nv_name));

	return 0;
}

/* Callback fn to fill 11d parameters */
static int
hapd_11d_conv_fn(char *nv_ifname, char *cfg_arr_nvname, char **ph, char *out_val, int out_sz)
{
	char nv_name[HAPD_MAX_BUF] = {0}, wl_pri_ifname[IFNAMSIZ] = {0};

	/* 11d is per radio setting. Get primary ifname from nv_ifname to build nvram */
	if (hapd_wpasupp_get_primary_ifce(nv_ifname, wl_pri_ifname, sizeof(wl_pri_ifname)) < 0) {
		dprintf("Err: rc: %d: fetching primary iface name for %s\n", __LINE__, nv_ifname);
		return -1;
	}

	/* build primary iface specific nvram - wlX_nvram */
	snprintf(nv_name, sizeof(nv_name), "%s_%s", wl_pri_ifname, cfg_arr_nvname);

	snprintf(out_val, out_sz, "%s", HAPD_SUPPORTED);

	return 0;
}

/* Callback fn to fill 11h parameters */
static int
hapd_11h_conv_fn(char *nv_ifname, char *cfg_arr_nvname,
		char **placeholder, char *out_val, int out_sz)
{
	char nv_name[HAPD_MAX_BUF] = {0}, wl_pri_ifname[IFNAMSIZ] = {0};

	/* 11h is per radio setting. Get primary ifname from nv_ifname to build nvram */
	if (hapd_wpasupp_get_primary_ifce(nv_ifname, wl_pri_ifname, sizeof(wl_pri_ifname)) < 0) {
		dprintf("Err: rc: %d: fetching primary iface name for %s\n", __LINE__, nv_ifname);
		return -1;
	}

	/* build  primary iface specific nvram - wlX_nvram */
	snprintf(nv_name, sizeof(nv_name), "%s_%s", wl_pri_ifname, cfg_arr_nvname);

	snprintf(out_val, out_sz, "%s", HAPD_SUPPORTED);

	return 0;
}

static int
hapd_spp_amsdu_conv_fn(char *nv_ifname, char *cfg_arr_nvname, char **ph,
	char *out_val, int out_sz)
{
	wlc_rev_info_t rev;
	char nv_name[HAPD_MAX_BUF] = {0};

	if (!hapd_is_cap_set(nv_ifname, "spp")) {
		cprintf("Err: rc: %d: SPP AMSDU not supported in cap \n", __LINE__);
		return -1;
	}

	memset(&rev, 0, sizeof(rev));
	wl_ioctl(nv_ifname, WLC_GET_REVINFO, &rev, sizeof(rev));

	if (rev.corerev < 129) {
		cprintf("Err: rc: %d: SPP AMSDU not supported by corerev %d"
				"in corerev < 129 \n", __LINE__, rev.corerev);
		return -1;
	}

	/* build interface/bss specific nvram - wlX_nvram or wlX.Y_nvram */
	snprintf(nv_name, sizeof(nv_name), "%s_%s", nv_ifname, cfg_arr_nvname);

	if (nvram_match(nv_name, "0")) {
		snprintf(out_val, out_sz, "%d", SPP_AMSDU_DISABLED);
	} else if (nvram_match(nv_name, "1")) {
		snprintf(out_val, out_sz, "%d", SPP_AMSDU_CAPABLE);
	} else if (nvram_match(nv_name, "2")) {
		snprintf(out_val, out_sz, "%d", SPP_AMSDU_REQUIRED);
	 } else if (nvram_match(nv_name, "3")) {
		snprintf(out_val, out_sz, "%d", SPP_AMSDU_CAPABLE_AND_REQUIRED);
	} else {
		/* Default disabled */
		snprintf(out_val, out_sz, "%d", SPP_AMSDU_DISABLED);
	}
	return 0;
}

#ifdef RDKB
/* Callback fn to fill rdk_greylist parameters */
static int
hapd_rdk_radius_greylist_conv_fn(char *nv_ifname, char *cfg_arr_nvname,
		char **placeholder, char *out_val, int out_sz)
{
	char nv_name[HAPD_MAX_BUF] = {0};

	snprintf(nv_name, sizeof(nv_name), "%s_%s", nv_ifname, cfg_arr_nvname);
	if (!nvram_match(nv_name, "1")) {
		// skip following vlan_id field
		return 1;
	}
	else {
		snprintf(out_val, out_sz, "%s", HAPD_SUPPORTED);
	}
	return 0;
}

/* Callback fn to fill brcm_hs20 parameters */
static int
hapd_brcm_hs20_conv_fn(char *nv_ifname, char *cfg_arr_nvname,
		char **placeholder, char *out_val, int out_sz)
{
	char nv_name[HAPD_MAX_BUF] = {0};

	snprintf(nv_name, sizeof(nv_name), "%s_hspot", nv_ifname);
	if (!nvram_match(nv_name, "1"))
		return BRCM_HOTSPOT_FIELDS_NUM - 1; //skip hs20_release

	snprintf(nv_name, sizeof(nv_name), "%s_%s", nv_ifname, "hsflag");
	if (!nvram_match_bitflag(nv_name, 0, "1")) //#define HSFLG_HS_EN 0
		return BRCM_HOTSPOT_FIELDS_NUM - 1; //skip hs20_release

	snprintf(out_val, out_sz, "1");

	return 0;
}

/* Callback fn to fill hs20_release parameters */
static int
hapd_hs20_release_conv_fn(char *nv_ifname, char *cfg_arr_nvname,
		char **placeholder, char *out_val, int out_sz)
{
	char nv_name[HAPD_MAX_BUF] = {0};
	char *nv_value = NULL;

	snprintf(nv_name, sizeof(nv_name), "%s_%s", nv_ifname, cfg_arr_nvname);
	nv_value = nvram_get(nv_name);
	if (!nv_value)
		return -1;

	snprintf(out_val, out_sz, "%d", atoi(nv_value) + 1);
	return 0;
}
#endif /* RDKB */

/* If generational capability is disabled using nvram, return FALSE(default enabled) */
static bool wpa_supp_is_gen_cap_supported(char *nv_ifname, char *cfg_arr_nvname)
{
	char nv_name[HAPD_MAX_BUF] = {0};
	char *nv_val = NULL;

	/* build interface/bss specific nvram - wlX_nvram or wlX.Y_nvram */
	snprintf(nv_name, sizeof(nv_name), "%s_%s", nv_ifname, cfg_arr_nvname);
	nv_val = nvram_safe_get(nv_name);
	if ((nv_val[0] == '\0') || (atoi(nv_val) == 0))
		return TRUE;
	else
		return FALSE;
}

/* The certified generations needs to be fed to nvram.
 * Default is 0(not certified), even length hex string */
static int
wpa_supp_gen_cap_cert_conv_fn(char *nv_ifname, char *cfg_arr_nvname,
		char **placeholder, char *out_val, int out_sz)
{
	char nv_name[HAPD_MAX_BUF] = {0};
	char *nv_val = NULL;

	if (wpa_supp_is_gen_cap_supported(WPASUPP_GEN_CAP_SUPPORT, cfg_arr_nvname)) {

		/* build interface/bss specific nvram - wlX_nvram or wlX.Y_nvram */
		snprintf(nv_name, sizeof(nv_name), "%s_%s", nv_ifname, cfg_arr_nvname);
		nv_val = nvram_safe_get(nv_name);
		if ((nv_val[0] == '\0'))
			snprintf(out_val, out_sz, "00");
		else
			snprintf(out_val, out_sz, nv_val);
	}
	return 0;
}

/* The supported generations needs NOT be fed to nvram. If not passed to conf, supp will
 * calculate from its state variables */
static int
wpa_supp_gen_cap_supp_conv_fn(char *nv_ifname, char *cfg_arr_nvname,
		char **placeholder, char *out_val, int out_sz)
{
	char nv_name[HAPD_MAX_BUF] = {0};
	char *nv_val = NULL;

	/* build interface/bss specific nvram - wlX_nvram or wlX.Y_nvram */
	snprintf(nv_name, sizeof(nv_name), "%s_%s", nv_ifname, cfg_arr_nvname);
	nv_val = nvram_safe_get(nv_name);
	if ((nv_val[0] != '\0'))
		snprintf(out_val, out_sz, nv_val);

	return 0;
}

static int
wpa_supp_gen_cap_suport_conv_fn(char *nv_ifname, char *cfg_arr_nvname,
		char **placeholder, char *out_val, int out_sz)
{
	if (wpa_supp_is_gen_cap_supported(nv_ifname, cfg_arr_nvname)) {
		/* 2=>WFA_GEN_CAPA_UNPROTECTED=> indicate Wi-Fi generational capability to the AP
		 * Association Request frame
		 */
		snprintf(out_val, out_sz, "2");
	}
	else {
		snprintf(out_val, out_sz, "0");
	}
	return 0;
}

static int
wpa_supp_eht_features_conv_fn(char *nv_ifname, char *cfg_arr_nvname,
		char **placeholder, char *out_val, int out_sz)
{
	char nv_name[HAPD_MAX_BUF] = {0};
	char *nv_val = NULL;

	snprintf(nv_name, sizeof(nv_name), "%s_eht_features", nv_ifname);
	nv_val = nvram_safe_get(nv_name);
	if ((nv_val[0] == '\0') || (atoi(nv_val) == 0)) {
		snprintf(out_val, out_sz, "1");
	}
	else {
		snprintf(out_val, out_sz, "0");
	}
	return 0;
}

#ifdef CONFIG_DRIVER_BRCM_MLO
static int
hapd_wpasupp_eht_features_conv_fn(char *nv_ifname, char *cfg_arr_nvname,
		char **placeholder, char *out_val, int out_sz)
{
	char wl_ifname[IFNAMSIZ] = {0}; // wdsX.Y.Z -> wlX
	char nv_name[HAPD_MAX_BUF] = {0};
	char *nv_val = NULL;

	snprintf(nv_name, sizeof(nv_name), "%s_eht_bssehtmode", nv_ifname);
	nv_val = nvram_safe_get(nv_name);
	if (!nv_val[1] && (nv_val[0] == '0' || nv_val[0] == '1')) {
		snprintf(out_val, out_sz, nv_val);
	} else {
		if (hapd_wpasupp_get_primary_ifce(nv_ifname, wl_ifname, sizeof(wl_ifname)) < 0) {
			dprintf("Err: rc: %d: converting WDS ifname %s into wl ifname\n",
				__LINE__, nv_ifname);
			return -1;
		}
		snprintf(nv_name, sizeof(nv_name), "%s_eht_features", wl_ifname);
		nv_val = nvram_safe_get(nv_name);
		if ((nv_val[0] != '\0') && atoi(nv_val)) {
			snprintf(out_val, out_sz, "1");
		}
	}
	return 0;
}

static int
hapd_wpasupp_link_config_conv_fn(char *nv_ifname, char *cfg_arr_nvname,
		char **placeholder, char *out_val, int out_sz)
{
	int link_id = MLO_INVALID, mld_id = MLO_INVALID;

	if (hapd_is_cap_set(nv_ifname, "mlo") == FALSE) {
		return (BRCM_MLO_FIELDS_NUM - 1);
	}

	if (wl_iovar_get(nv_ifname, "mld_unit", &mld_id, sizeof(int))) {
		return (BRCM_MLO_FIELDS_NUM - 1);
	}

	if (mld_id == MLO_INVALID || mld_id == MLO_PSEUDO_MLD_ID) {
		return (BRCM_MLO_FIELDS_NUM - 1);
	}

	if (wl_iovar_get(nv_ifname, "mlo_unit", &link_id, sizeof(int))) {
		return (BRCM_MLO_FIELDS_NUM - 1);
	}

	snprintf(out_val, out_sz, "%d", link_id);
	return 0;
}

static int
hapd_wpasupp_ap_scan_config_conv_fn(char *nv_ifname, char *cfg_arr_nvname,
		char **placeholder, char *out_val, int out_sz)
{
	int link_id = MLO_INVALID, mld_id = MLO_INVALID;

	if (hapd_is_cap_set(nv_ifname, "mlo") == FALSE) {
		return -1;
	}

	if (wl_iovar_get(nv_ifname, "mld_unit", &mld_id, sizeof(int))) {
		return -1;
	}

	if (mld_id == MLO_INVALID || mld_id == MLO_PSEUDO_MLD_ID) {
		return -1;
	}

	if (wl_iovar_get(nv_ifname, "mlo_unit", (void *)&link_id, sizeof(int))) {
		return -1;
	}

	if (link_id > 0)
		snprintf(out_val, out_sz, "%d", 0);

	return 0;
}

/* Add the preferred link(s) to start an association */
static int
hapd_wpasupp_connect_pref_link_config_conv_fn(char *nv_ifname, char *cfg_arr_nvname,
		char **placeholder, char *out_val, int out_sz)
{
	char *pref_links = NULL, *next = NULL;
	char link[HAPD_MIN_BUF] = {0};
	uint link_bits = 0;
	int mld_id = MLO_INVALID;

	if (hapd_is_cap_set(nv_ifname, "mlo") == FALSE) {
		return -1;
	}

	if (wl_iovar_get(nv_ifname, "mld_unit", &mld_id, sizeof(int))) {
		return -1;
	}

	if (mld_id == MLO_INVALID || mld_id == MLO_PSEUDO_MLD_ID) {
		return -1;
	}

	pref_links = nvram_safe_get(cfg_arr_nvname);

	if (pref_links)
	{
		foreach(link, pref_links, next) {
			link_bits |= 1 << (uint)strtoul(link, NULL, 0);
		}
	}
	if (link_bits == 0) {
		/* Set the BIT(Main Link - 0) by default */
		link_bits = 1 << 0;
	}
	snprintf(out_val, out_sz, "%d", link_bits);
	return 0;
}

#endif /* CONFIG_DRIVER_BRCM_MLO */

/* Settings deferred flag skips particular setting to config file */
static void
hapd_wpasupp_set_deferred(int cur_pos, int count)
{
	int idx = 0;
	while (cfg_arr[cur_pos + idx].nv_name != NULL && idx < count) {
		cfg_arr[cur_pos + idx].flags |= HAPD_CFG_DEFER;
		idx++;
	}
}

/* Fills the nvram settings to the config file */
static void
hapd_fill_nvrams_to_config_file(FILE *fp, char *nv_ifname, uint32 flags)
{
	int idx, buflen;
	char *buf;
	char **ph;
	char nvram_name[HAPD_MAX_BUF] = {0};

	buflen = HAPD_MAX_BUF * 8;
	buf = calloc(1, buflen);
	if (!buf) {
		cprintf("Err: rc: %d: failed to allocate memory of size %d\n", __LINE__, buflen);
		return;
	}

	for (idx = 0; cfg_arr[idx].nv_name != NULL; idx++) {
		ph = &(cfg_arr[idx].placeholder);
		char *val = NULL, *val2 = NULL, cb_out[HAPD_MAX_BUF] = {0};
		if (!(cfg_arr[idx].flags & flags)) {
			continue;
		}
		// If defer flag is set, first clear it than continue.
		if (cfg_arr[idx].flags & HAPD_CFG_DEFER) {
			cfg_arr[idx].flags &= (~HAPD_CFG_DEFER);
			continue;
		}
		if (cfg_arr[idx].flags & HAPD_CFG_USEDEFAULT) {
			val = cfg_arr[idx].def_val;
		} else {
			int len = 0;
			 // If large buf is set allocate dynamic memory.
			if (cfg_arr[idx].flags & HAPD_CFG_LRG_BUF) {
				val2 = (char *) malloc((8 * (sizeof(char)) * HAPD_MAX_BUF));
				if (val2 != NULL) {
					memset(val2, 0, 8 * HAPD_MAX_BUF);
					len = 8 * HAPD_MAX_BUF;
					val = val2;
				}
			} else {
				val = cb_out;
				len = sizeof(cb_out);
			}
			cfg_arr[idx].flags &= (~HAPD_CFG_DEFER);
			if (cfg_arr[idx].cb_fn != NULL) {
				/* ph repalced with "wpa_psk" in key_hndlr() fn if key is PSK. */
				int ret = cfg_arr[idx].cb_fn(nv_ifname, cfg_arr[idx].nv_name,
						ph, val, len);
			       if (ret < 0) {
					if (ret != BCME_UNSUPPORTED)
						cprintf("Err: rc: %d: conversion fn returned err"
							" for %s in iface %s\n", __LINE__,
							cfg_arr[idx].nv_name, nv_ifname);
					goto free_mem;
				}
				// A +ve means we need to set the defered flags for next ret vals
				if (ret > 0) {
					hapd_wpasupp_set_deferred(idx + 1, ret);
				}
			} else {
				if (cfg_arr[idx].flags & HAPD_CFG_PERBSS) {
					snprintf(nvram_name, sizeof(nvram_name), "%s_%s",
						nv_ifname, cfg_arr[idx].nv_name);
				} else if (cfg_arr[idx].flags & HAPD_CFG_PERRADIO) {
					char *pCh = NULL, *primary_nv_ifname;

					primary_nv_ifname = strdup(nv_ifname);
					if (!primary_nv_ifname) {
						cprintf("Err: rc: %d: conversion fn returned err"
							" for %s in iface %s\n", __LINE__,
							cfg_arr[idx].nv_name, nv_ifname);
						goto free_mem;
					}
					pCh = strchr(primary_nv_ifname, '.');
					if (pCh)
						primary_nv_ifname[pCh - primary_nv_ifname] = '\0';
					snprintf(nvram_name, sizeof(nvram_name), "%s_%s",
						primary_nv_ifname, cfg_arr[idx].nv_name);
					free(primary_nv_ifname);
				} else {
					snprintf(nvram_name, sizeof(nvram_name), "%s",
						cfg_arr[idx].nv_name);
				}
				val = nvram_safe_get(nvram_name);

				if (val[0] == '\0') {
					// Use default value if not exist in nvram
					val = cfg_arr[idx].def_val;
				}
			}
		}

		/* Default value in cfg_arr can be NULL */
		if (!val || val[0] == '\0') {
			goto free_mem;
		}

		memset(buf, 0, buflen);

		/*
		 * Prevent newline injection into hostapd.conf (CWE-93).
		 * Truncate val at the first CR or LF so an NVRAM value
		 * containing embedded newlines cannot inject new config
		 * directives that override security parameters.
		 */
		{
			int safe_len = (int)strcspn(val, "\r\n");

			snprintf(buf, buflen, "%s=%.*s\n", *ph, safe_len, val);
		}

		/* Explicitly terminate the buffer with '\n\0' */
		buf[buflen - 2] = '\n';
		buf[buflen - 1] = '\0';

		fprintf(fp, "%s",  buf);
free_mem:
		if (val2) {
			free(val2);
		}
	} /* for */

	free(buf);
}

/* Append the fixed settings to the config file */
static void
hapd_fixed_strs_to_config_file(FILE *fp)
{
	fprintf(fp, "## General configurations\n");
	fprintf(fp, "driver=nl80211\n");
	fprintf(fp, "ctrl_interface_group=0\n");
}

/* File filename and flags based on the interface name */
static int
hapd_get_config_filename(char *nv_ifname, char *out_filename, int size, uint32 *out_flags, int mode)
{
	int unit = -1, subunit = -1;
	uint32 flags = HAPD_CFG_IFR;

	if (get_ifname_unit(nv_ifname, &unit, &subunit)) {
		dprintf("Err: rc: %d: get_ifname_unit %s \n", __LINE__, nv_ifname);
		return -1;
	}

	if (unit >= MAX_RADIO_NUM) {
		dprintf("Err: rc: %d: invalid radio unit %d, MAX_RADIO_NUM is %d \n",
				__LINE__, unit, MAX_RADIO_NUM);
		return -1;
	}
	if (subunit <= 0 && mode == HAPD_ON_APMLO_IFACE) {
		radio_params_set[unit] = TRUE;
	}

	if (subunit > 0 && mode == HAPD_ON_PRIMARY_IFACE) {
		flags = HAPD_CFG_BSS;
	}

	if (subunit > 0 && mode != HAPD_ON_PRIMARY_IFACE) { /* repeater mode */
		if (radio_params_set[unit] == FALSE) { /* radio params not set initially */
			/*  hostapd.conf file of the form - wlX.Y_hapd.conf */
			snprintf(out_filename, size, "%s/wl%d.%d_%s",
				HAPD_FILE_DIR, unit, subunit, HAPD_FILENAME_SUFFIX);

			/* Set flags to fill the radio params - interface, hw_mode, channel,
			 * only for the first virtual interface in the virtual iflist while
			 * populating hostapd.conf file.
			 */
			flags = HAPD_CFG_IFR;
			radio_params_set[unit] = TRUE;
		} else {
			flags = HAPD_CFG_BSS;
		}

	} else {
		snprintf(out_filename, size, "%s/wl%d_%s",
			HAPD_FILE_DIR, unit, HAPD_FILENAME_SUFFIX);
	}

	if (out_flags != NULL) {
		*out_flags = flags;
	}

	return 0;
}

/* Creates the hostapd config file for nv_ifname */
static int
hapd_create_config_file(char *nv_ifname, char *filename, uint32 flags)
{
	char *mode = "w";
	FILE *fp = NULL;

	if (flags == HAPD_CFG_BSS) {
		mode = "a";
	}

	fp = fopen(filename, mode);
	if (fp == NULL) {
		cprintf("Err: rc: %d: failed to open the file %s \n", __LINE__, filename);
		return -1;
	}

	if (flags & HAPD_CFG_IFR) {
		hapd_fixed_strs_to_config_file(fp);
	}

	if (flags & HAPD_CFG_IFR) {
		fprintf(fp, "## Interface configurations\n");
	} else if (flags & HAPD_CFG_BSS) {
		fprintf(fp, "## BSS configurations\n");
	}

	hapd_fill_nvrams_to_config_file(fp, nv_ifname, flags);

	fclose(fp);

	return 0;
}

/* Pass an ifce (primary/virtual/WDS) of the form wlX/wlX.Y/wdsX.Y.Z to get corresponding
 * primary ifce wlX.
 */
static int
hapd_wpasupp_get_primary_ifce(char *nv_ifname, char *wl_pri_ifname, int sz)
{
	int unit = -1;
	char wl_ifname[IFNAMSIZ] = {0};

	if (!nv_ifname || !wl_pri_ifname) {
		dprintf("Err: rc: %d: Empty buffer\n", __LINE__);
		return -1;
	}

	if (get_ifname_unit(nv_ifname, &unit, NULL) < 0) {
		dprintf("Err: rc: %d: get_ifname_unit %s\n", __LINE__, nv_ifname);
		return -1;
	}

	if (unit < 0 || unit >= MAX_RADIO_NUM) {
		dprintf("Err: rc: %d: unit %d out of range for %s\n", __LINE__, unit, nv_ifname);
		return -1;
	}

	if (*ifname_arr[unit] == '\0') {
		snprintf(wl_ifname, sizeof(wl_ifname), "wl%d", unit);
		memcpy(ifname_arr[unit], wl_ifname, sizeof(wl_ifname));
		ifname_arr[unit][sizeof(wl_ifname) - 1] = '\0';
	}

	memset(wl_pri_ifname, 0, sz);

	strncpy(wl_pri_ifname, ifname_arr[unit], MIN(IFNAMSIZ, sz) -  1);
	wl_pri_ifname[MIN(IFNAMSIZ, sz) - 1] = '\0';

	return 0;
}

/* Check if interface is primary or not */
static bool
hapd_wpasupp_is_primary_ifce(const char *ifname)
{
	int unit = -1, subunit = -1;
	char nv_ifname[IFNAMSIZ] = {0};

	if (osifname_to_nvifname(ifname, nv_ifname, sizeof(nv_ifname))) {
		dprintf("Err: rc: %d: converting os ifname %s to nv ifname\n", __LINE__, ifname);
		return FALSE;
	}

	if (get_ifname_unit(nv_ifname, &unit, &subunit) < 0) {
		dprintf("Err: rc: %d: get_ifname_unit %s\n", __LINE__, nv_ifname);
		return FALSE;
	}

	if (subunit > 0) {
		dprintf("Err: rc: %d: Non primary interface %s\n", __LINE__, nv_ifname);
		return FALSE;
	}

	return TRUE;
}

static bool
hapd_wpasupp_is_bss_enabled(const char* ifname)
{
	char nv_ifname[IFNAMSIZ] = {0};
	char nvram_name[HAPD_MAX_BUF] = {0};
	bool ret = FALSE;

	if (osifname_to_nvifname(ifname, nv_ifname, sizeof(nv_ifname))) {
		dprintf("Err: rc: %d: converting os ifname %s to nv ifname\n", __LINE__, ifname);
		return -1;
	}

	snprintf(nvram_name, sizeof(nvram_name),  "%s_bss_enabled", nv_ifname);

	ret =  nvram_match(nvram_name, "1");

	return ret;
}

/* Given a list of ifnames, the fn returns two lists - one containing ap radio ifces
 * and other containing sta ifces.
 */
static void
hapd_wpasupp_get_ap_sta_iflist(char *filtered_list,
	char *ap_iflist, char *sta_iflist, int listsz)
{
	char ifname[IFNAMSIZ] = {0}, *next;

	foreach(ifname, filtered_list, next) {
		((hapd_wpasupp_is_ifce_ap(ifname) == TRUE) ?
			add_to_list(ifname, ap_iflist, listsz) :
			add_to_list(ifname, sta_iflist, listsz));
	}
}

/* Given a list of ifnames, the fn returns two lists - one containing primary radio ifces
 * and other containing secondary (virtual) ifces.
 */
static void
hapd_wpasupp_get_primary_virtual_iflist(char *filtered_list,
	char *pr_iflist, char *sec_iflist, int listsz)
{
	char ifname[IFNAMSIZ] = {0}, *next;

	foreach(ifname, filtered_list, next) {
		((hapd_wpasupp_is_primary_ifce(ifname) == TRUE) ?
			add_to_list(ifname, pr_iflist, listsz) :
			add_to_list(ifname, sec_iflist, listsz));
	}
}

/* Given a list of ifnames, the fn returns a filtered list of wireless interfaces on
 * which BSS is enabled.
 */
static void
hapd_wpasupp_get_filtered_ifnames_list(char *ifnames_list, char *filtered_list, int flist_sz)
{
	char pr_ifname[IFNAMSIZ+1] = {0}; /* primary ifname */
	char ifname[IFNAMSIZ] = {0}, tmp_list[HAPD_MAX_BUF] = {0};
	char *next;

	foreach(ifname, ifnames_list, next) {
		if (!wl_probe(ifname)) { /* only wireless interfaces */
			if (hapd_wpasupp_is_primary_ifce(ifname) == TRUE) {
				/* copy primary BSS ifname */
				strncpy(pr_ifname, ifname, IFNAMSIZ);
			} else { /* add all vritual BSS' to temporary list */
				add_to_list(ifname, tmp_list, HAPD_MAX_BUF);
			}
		}
	}

	/* if BSS on primary ifce is enabled, add it to filtered list */
	if (hapd_wpasupp_is_bss_enabled(pr_ifname)) {
		add_to_list(pr_ifname, filtered_list, flist_sz);
	}

	/* Check virtual BSS'. If any of the virtual BSS' enabled, then, blindly
	 * add the primary BSS to the filtered list even if it is not enabled.
	 */
	foreach(ifname, tmp_list, next) {
		if (hapd_wpasupp_is_bss_enabled(ifname)) {
			add_to_list(ifname, filtered_list, flist_sz);
		}
	}
}

static bool
hapd_wpasupp_is_ifce_ap(const char *ifname)
{
	char nv_ifname[IFNAMSIZ] = {0}, nvram_name[HAPD_MAX_BUF] = {0};
	bool ret = FALSE;

	if (osifname_to_nvifname(ifname, nv_ifname, sizeof(nv_ifname))) {
		dprintf("Err: rc: %d: converting os ifname %s to nv ifname\n", __LINE__, ifname);
		return -1;
	}

	snprintf(nvram_name, sizeof(nvram_name),  "%s_mode", nv_ifname);

	ret = nvram_match(nvram_name, "ap");

	return ret;
}

static bool
hapd_wpasupp_is_ifce_monitormode(const char *ifname)
{
	char nv_ifname[IFNAMSIZ] = {0}, nvram_name[HAPD_MAX_BUF] = {0};
	bool ret = FALSE;

	if (osifname_to_nvifname(ifname, nv_ifname, sizeof(nv_ifname))) {
		dprintf("Err: rc: %d: converting os ifname %s to nv ifname\n", __LINE__, ifname);
		return -1;
	}

	snprintf(nvram_name, sizeof(nvram_name),  "%s_mode", nv_ifname);
	ret = nvram_match(nvram_name, "monitor");
	return ret;
}

/* A new saepk password is needed if:
 * 1. nvram var 'sae_password' is not present.
 * 2. sae_password is present, but ssid or sae group or pw length is modified.
 *
 * @param nv_ifname	wireless interface name
 * @param[in] ssid_nvram	to get ssid from nvram
 * @param[in] pgrp	to get sae_group from nvram
 * @param[out] psae_grp		place holder of sae_group selected
 * @param[out] sae_group	integer value of psae_group
 * @param[in] pw_len	to get saepk password len from nvram
 * @param[out] plambda	place holder of pw length selected
 */
static bool is_new_saepk_pw_needed(char *nv_ifname, char *ssid_nvram,
	char *pgrp, char *psae_grp, uint *sae_group, char *pw_len, char *plambda)
{
	char nv_name[HAPD_MAX_BUF] = {0};
	char *pssid = NULL;
	bool ret = FALSE;
	char *psaepk_pw = NULL;
	bool is_ssid_changed = FALSE;
	bool is_saegrp_changed = FALSE;
	bool is_pw_len_changed = FALSE;

	/* Get the new ssid */
	snprintf(nv_name, sizeof(nv_name), "%s_ssid", nv_ifname);
	pssid = nvram_get(nv_name);

	if (pssid && (strlen(pssid) <= DOT11_MAX_SSID_LEN)) {
		strlcpy(ssid_nvram, pssid, DOT11_MAX_SSID_LEN + 1);
	} else {
		cprintf("Err: ssid not available!!\n");
		/* cleanup saepk credentials so when a valid ssid
		 * is set, new saepk password gen will start with
		 * new updated credentials
		*/
		hapd_cleanup_saepk_config(nv_ifname);
		return FALSE;
	}
	/* Check whether nvram variable of pw group and pw len
	 * are set before sae-pk is enabled, if not update those
	 * nvram variables with default value as sae-password generation
	 * starts when sae-pk is enabled
	 */
	if (pgrp && (strlen(pgrp) < HAPD_SAE_GROUP_NVRAM_MAX_LEN)) {
		strlcpy(psae_grp, pgrp, HAPD_SAE_GROUP_NVRAM_MAX_LEN);
		*sae_group = atoi(pgrp);
	}
	else {
		memset(nv_name, 0x0, HAPD_MAX_BUF);
		snprintf(nv_name, sizeof(nv_name), "%s_%s", nv_ifname, HAPD_SAEPK_PW_GROUP);
		nvram_set(nv_name, HAPD_SAEPK_PW_GROUP_DEFAULT);
		memcpy(psae_grp, HAPD_SAEPK_PW_GROUP_DEFAULT, HAPD_SAE_GROUP_NVRAM_MAX_LEN);
		*sae_group = HAPD_SAEPK_PW_GROUP_DEFAULT_INT;
		ret = TRUE;
	}

	if (pw_len && (strlen(pw_len) < HAPD_SAEPK_PW_NVRAM_MAX_LEN)) {
		strlcpy(plambda, pw_len, HAPD_SAEPK_PW_NVRAM_MAX_LEN);
	}
	else {
		memset(nv_name, 0x0, HAPD_MAX_BUF);
		snprintf(nv_name, sizeof(nv_name), "%s_%s", nv_ifname, HAPD_SAEPK_PW_LEN);
		nvram_set(nv_name, HAPD_SAEPK_PW_LEN_DEFAULT);
		memcpy(plambda, HAPD_SAEPK_PW_LEN_DEFAULT, HAPD_SAEPK_PW_NVRAM_MAX_LEN - 1);
		ret = TRUE;
	}

	memset(nv_name, 0x0, HAPD_MAX_BUF);
	snprintf(nv_name, sizeof(nv_name), "%s_sae_password", nv_ifname);
	psaepk_pw = nvram_safe_get(nv_name);
	/* nvram var sae_password is present => security is saepk and not changed */
	if (psaepk_pw && (strlen(psaepk_pw) >= HAPD_SAEPK_PW_MIN_LEN)) {
		/* If ssid,group and pw len are not changed, dont generate a new saepk pw */
		/* Get the ssid of to the last stored (ssid, saepk_pw) pair */
		memset(nv_name, 0x0, HAPD_MAX_BUF);
		snprintf(nv_name, sizeof(nv_name), "%s_%s", nv_ifname, HAPD_SAEPK_PW_SSID_BACKUP);
		is_ssid_changed = !nvram_match(nv_name, ssid_nvram);

		/* Get the value of to the last stored group in group_backup */
		memset(nv_name, 0x0, HAPD_MAX_BUF);
		snprintf(nv_name, sizeof(nv_name), "%s_%s", nv_ifname, HAPD_SAEPK_PW_GROUP_BACKUP);
		is_saegrp_changed = !nvram_match(nv_name, psae_grp);

		/* Get the value of to the last stored pw len in pw_len_backup */
		memset(nv_name, 0x0, HAPD_MAX_BUF);
		snprintf(nv_name, sizeof(nv_name), "%s_%s", nv_ifname, HAPD_SAEPK_PW_LEN_BACKUP);
		is_pw_len_changed = !nvram_match(nv_name, plambda);

		if (is_ssid_changed || is_saegrp_changed ||
			is_pw_len_changed)
			ret = TRUE;
	}
	else {
		/* saepk_password is not set, generate a new one */
		ret = TRUE;
		cprintf("SAE-PK password is not set, generate a new one !!\n");
	}
	return ret;
}

/* Protocol limits wpa-psk length to 64 char string,
 * hence limiting sae password also to a string of not
 * more than 64 characters. This can later be modified
 * if the protocol for wpa-psk length is increased to
 * max allowable sae password length
 */
static uint is_saepk_pw_len_in_wpapsk_range(uint len)
{
	/* Length of a sae password = lambda + no of '-' in between 4 digit pw sub-string
	 * lambda = pw len specified in nvram variable
	 * eg: In group = 19, for pw len(lambda) = 48
	 * pw = 3p2d-scsk-x436-5fm6-y76t-7mdv-3pnn-vgjq-srf3-ycub-5dui-qg3n
	 * From the above pw, Length of a sae password = 48 + 11 = 59
	 */
	if (len + ((len - 1) / 4) < HAPD_WPA2_PSK_HEXLEN)
		return len;
	else
		return HAPD_SAEPK_PW_MAXLEN_SAE_G19_INT;
}

/* Check the saepk pw len selected in nvram is in correct range */
static uint is_saepk_pw_len_valid(uint len, uint group)
{
	uint ret = 0;

	if ((len % 4) != 0)
		return HAPD_SAEPK_PW_LEN_DEFAULT_INT;

	switch (group)
	{
	case 19:
		if (len <= HAPD_SAEPK_PW_MAXLEN_SAE_G19_INT)
			ret = len;
		break;
	case 20:
		if (len <= HAPD_SAEPK_PW_MAXLEN_SAE_G20_INT)
			ret = len;
		break;
	case 21:
		if (len <= HAPD_SAEPK_PW_MAXLEN_SAE_G21_INT)
			ret = len;
		break;
	default:
		ret = HAPD_SAEPK_PW_LEN_DEFAULT_INT;
		break;
	}

	if (ret == 0)
		ret = HAPD_SAEPK_PW_LEN_DEFAULT_INT;

	ret = is_saepk_pw_len_in_wpapsk_range(ret);
	return ret;
}

static bool hapd_store_saepk_config(char *saepk, char *nv_ifname, char *pgrp, char *plambda)
{
	char nv_name[HAPD_MAX_BUF] = {0};
	char *pw_start = NULL;
	char *pw_end = NULL;
	char *pw_select = NULL;
	char * temp = NULL;
	char *saepk_pw = NULL;
	char *pssid = NULL;
	char *pk = NULL;
	uint len = 0;
	uint lambda_recvd = 0;
	uint lambda = 0;
	uint group = 0;
	uint loop = 0;
	uint t_strlen = 0;
	bool ret;

	/* Get the pw len value for saepk_pw */
	lambda_recvd = atoi(plambda);
	group = atoi(pgrp);
	lambda = is_saepk_pw_len_valid(lambda_recvd, group);

	/* Update plambda value before backing up */
	if (lambda != lambda_recvd) {
		if (lambda == HAPD_SAEPK_PW_LEN_DEFAULT_INT)
			memcpy(plambda, HAPD_SAEPK_PW_LEN_DEFAULT, HAPD_SAEPK_PW_NVRAM_MAX_LEN - 1);
		else if (lambda == HAPD_SAEPK_PW_MAXLEN_SAE_G19_INT)
			memcpy(plambda, HAPD_SAEPK_PW_MAXLEN_SAE_G19, HAPD_SAE_GROUP_NVRAM_MAX_LEN);
	}

	if (lambda == 12) {
		/* Extract the sae_password string */
		pw_start = strstr(saepk, "sae_password=");
		pw_start = strtok(pw_start, "#");
	} else {
		/* Extract the sae_password string */
		pw_start = strstr(saepk, "sae_password=");
		if (pw_start == NULL) {
			cprintf("\n unable to token out the pk string.\n");
			return FALSE;
		}
		pw_end = strstr(pw_start, "#");
		if (pw_end == NULL) {
			cprintf("\n unable to token out the pk string.\n");
			return FALSE;
		}

		/* To point to next char after '#' in string */
		++pw_end;

		/* separate the pk string that will be concatenated later */
		temp = strstr(pw_start, "|");
		temp = strtok(temp, "#");
		if (temp == NULL) {
			cprintf("\n unable to token out the pk string.\n");
			return FALSE;
		}
		len = strlen(temp);
		pk = malloc(len + 1);
		if (pk == NULL)
		{
			cprintf("Err: %s Memory alloc failed \n", __FUNCTION__);
			return FALSE;
		}
		memset(pk, 0, len + 1);
		memcpy(pk, temp, len);

		/* Find the loop value to iterate through saepk and select
		 *  the valid pw for pw length provided through nvram
		 */
		loop = ((lambda - 16) / 4) + 2;
		for (int i = 0; i < loop; i++) {
			pw_select = pw_end;
			pw_end = strstr(pw_select, "#");
			if (pw_end == NULL) {
				cprintf("\n unable to token out the pk string.\n");
				free(pk);
				return FALSE;
			}
			++pw_end;
		}

		/* To skip a space character in string */
		++pw_select;
		t_strlen = strlen(pw_select);

		/* Token out the selected pw for given pw length */
		temp = strtok(pw_select, "#");
		if (temp == NULL) {
			cprintf("\n unable to token out selected pw.\n");
			free(pk);
			return FALSE;
		}
		len = strlen(temp);
		if (len != t_strlen)
			len = len - 1;
		/* Replace the newline with end of string */
		temp[len] = '\0';

		/* Concatenate the selected pw and pk string */
		strcpy(pw_start + strlen("sae_password="), temp);
		strcat(pw_start, pk);
		free(pk);
	}
	pw_start += strlen("sae_password=");
	len = strlen(pw_start);

	/* Replace the newline with end of string */
	pw_start[len - 1] = '\0';

	/* Store back the sae_password to nvram */
	memset(nv_name, 0x0, HAPD_MAX_BUF);
	snprintf(nv_name, sizeof(nv_name), "%s_sae_password", nv_ifname);
	ret = nvram_set(nv_name, pw_start);

	/* Store the ssid,sae group and pw length corresponding to this saepk pw */
	if (!ret) {
		memset(nv_name, 0x0, HAPD_MAX_BUF);
		snprintf(nv_name, sizeof(nv_name), "%s_%s", nv_ifname, HAPD_SAEPK_PW_LEN);
		nvram_set(nv_name, plambda);

		memset(nv_name, 0x0, HAPD_MAX_BUF);
		snprintf(nv_name, sizeof(nv_name), "%s_%s", nv_ifname, HAPD_SAEPK_PW_LEN_BACKUP);
		nvram_set(nv_name, plambda);

		memset(nv_name, 0x0, HAPD_MAX_BUF);
		snprintf(nv_name, sizeof(nv_name), "%s_ssid", nv_ifname);
		pssid = nvram_get(nv_name);

		memset(nv_name, 0x0, HAPD_MAX_BUF);
		snprintf(nv_name, sizeof(nv_name), "%s_%s", nv_ifname, HAPD_SAEPK_PW_SSID_BACKUP);
		nvram_set(nv_name, pssid);

		memset(nv_name, 0x0, HAPD_MAX_BUF);
		snprintf(nv_name, sizeof(nv_name), "%s_%s", nv_ifname, HAPD_SAEPK_PW_GROUP_BACKUP);
		nvram_set(nv_name, pgrp);
	}

	/* Extract the sae_password string for STA, and store as psk */
	pw_end = strstr(pw_start, "|");
	len = pw_end - pw_start + 1;

	saepk_pw = malloc(len);
	if (saepk_pw == NULL) {
		cprintf("Err: %s Memory alloc failed \n", __FUNCTION__);
		return FALSE;
	}
	memset(saepk_pw, 0, len);

	memcpy(saepk_pw, pw_start, len-1);
	/* Replace the newline with end of string */
	saepk_pw[len-1] = '\0';

	memset(nv_name, 0x0, HAPD_MAX_BUF);
	snprintf(nv_name, sizeof(nv_name), "%s_wpa_psk", nv_ifname);
	nvram_set(nv_name, saepk_pw);

	nvram_commit();
	free(saepk_pw);
	return ret;
}

static void hapd_cleanup_saepk_config(char *nv_ifname)
{
	char nv_name[HAPD_MAX_BUF] = {0};

	snprintf(nv_name, sizeof(nv_name), "%s_sae_password", nv_ifname);
	nvram_unset(nv_name);

	memset(nv_name, 0x0, HAPD_MAX_BUF);
	snprintf(nv_name, sizeof(nv_name), "%s_%s", nv_ifname, HAPD_SAEPK_PW_GROUP);
	nvram_unset(nv_name);

	memset(nv_name, 0x0, HAPD_MAX_BUF);
	snprintf(nv_name, sizeof(nv_name), "%s_%s", nv_ifname, HAPD_SAEPK_PW_LEN);
	nvram_unset(nv_name);

	memset(nv_name, 0x0, HAPD_MAX_BUF);
	snprintf(nv_name, sizeof(nv_name), "%s_%s", nv_ifname, HAPD_SAEPK_PW_SSID_BACKUP);
	nvram_unset(nv_name);

	memset(nv_name, 0x0, HAPD_MAX_BUF);
	snprintf(nv_name, sizeof(nv_name), "%s_%s", nv_ifname, HAPD_SAEPK_PW_GROUP_BACKUP);
	nvram_unset(nv_name);

	memset(nv_name, 0x0, HAPD_MAX_BUF);
	snprintf(nv_name, sizeof(nv_name), "%s_%s", nv_ifname, HAPD_SAEPK_PW_LEN_BACKUP);
	nvram_unset(nv_name);

	nvram_commit();

}

static bool hapd_validate_saepk_pw(char *nv_ifname)
{
	char nv_name[HAPD_MAX_BUF] = {0};
	char cmd[HAPD_MAX_BUF * 4] = {0};
	char *nv_value = NULL;

	if (!is_saepk_enabled(nv_ifname)) {
		return TRUE;
	}
	memset(nv_name, 0x0, HAPD_MAX_BUF);
	snprintf(nv_name, sizeof(nv_name), "%s_sae_password", nv_ifname);
	nv_value = nvram_safe_get(nv_name);

	/* nvram var sae_password is absent or invalid */
	if (!nv_value || (strlen(nv_value) < HAPD_SAEPK_PW_MIN_LEN)) {
		hapd_cleanup_saepk_config(nv_ifname);
		eval("killall", "-9", "sae_pk_gen");
		sleep(1);

		memset(cmd, 0x0, sizeof(cmd));
		snprintf(cmd, sizeof(cmd), "rm -f /tmp/sae_pk_password.txt");
		system(cmd);

		memset(cmd, 0, sizeof(cmd));
		snprintf(cmd, sizeof(cmd), "rm -f /tmp/saepk_priv.der");
		system(cmd);

		return FALSE;
	}
	else {
		return TRUE;
	}
}

static uint8 hapd_wait_saepk_gen(int wait_for_saepk_gen_app)
{
	uint8 ret = FALSE;
	int file_size;
	struct stat finfo;

	/* Sleep for 8 sec first, and then poll at every 3 sec for the completion of sae_pk_gen */
	sleep(8);
	wait_for_saepk_gen_app -= 8;

	while (wait_for_saepk_gen_app >= 0) {
		/* Find the file size */
		if (stat("/tmp/sae_pk_password.txt", &finfo) == 0) {
			file_size = finfo.st_size;
			/* The file is written in 1-go after pw is generated */
			if (file_size > HAPD_SAEPK_PW_MAX_LEN) {
				ret = TRUE;
				break;
			}
		}
		sleep(3);
		wait_for_saepk_gen_app -= 3;
	}
	return ret;

}

static char* hapd_read_saepk_pw()
{
	char *saepk = NULL;
	FILE *fd = NULL;
	struct stat finfo;
	int file_size = 0, size_fr = 0;

	if ((fd = fopen("/tmp/sae_pk_password.txt", "r")) != NULL) {
		/* Find the file size again */
		if (fstat(fileno(fd), &finfo))
			goto done;

		file_size = finfo.st_size;
		if (file_size > 0) {
			saepk = malloc(file_size);
			if (saepk == NULL) {
				goto done;
			}
			memset(saepk, 0x0, file_size);
			size_fr = fread(saepk, 1, file_size, fd);
			/* Explicit NULL termination */
			saepk[size_fr-1] = '\0';

			/* If complete pw(file) is not read , ignore */
			if (size_fr != file_size) {
				free(saepk);
				saepk = NULL;
			}
		}
		fclose(fd);
		fd = NULL;
	}
done:
	if (fd)
		fclose(fd);
	return saepk;
}

static void hapd_gen_saepk_pw(char *nv_ifname)
{
	char cmd[HAPD_MAX_BUF * 4] = {0};
	char nv_name[HAPD_MAX_BUF] = {0};
	char ssid[DOT11_MAX_SSID_LEN + 1] = "Broadcom";
	char escaped_ssid[DOT11_MAX_SSID_LEN * 2 + 1];
	char* saepk = NULL;
	char* pgrp = NULL;
	char psae_grp[HAPD_SAE_GROUP_NVRAM_MAX_LEN];
	char *pw_len = NULL;
	char plambda[HAPD_SAEPK_PW_NVRAM_MAX_LEN];
	/* Max wait (in sec) for sae_pk_gen app, found emperically */
	int wait_for_saepk_gen_app = 60;
	uint sae_group = 0;

	if (!is_saepk_enabled(nv_ifname)) {
		hapd_cleanup_saepk_config(nv_ifname);
		return;
	}

	/* Get the sae_group value for saepk_pw */
	snprintf(nv_name, sizeof(nv_name), "%s_%s", nv_ifname, HAPD_SAEPK_PW_GROUP);
	pgrp = nvram_get(nv_name);

	/* Get the pw len value for saepk_pw */
	memset(nv_name, 0x0, HAPD_MAX_BUF);
	snprintf(nv_name, sizeof(nv_name), "%s_%s", nv_ifname, HAPD_SAEPK_PW_LEN);
	pw_len = nvram_get(nv_name);

	if (!is_new_saepk_pw_needed(nv_ifname, ssid, pgrp, psae_grp, &sae_group, pw_len, plambda))
		return;

	/* Clean sae_password every time before generation new saepk password */
	memset(nv_name, 0x0, HAPD_MAX_BUF);
	snprintf(nv_name, sizeof(nv_name), "%s_sae_password", nv_ifname);
	nvram_unset(nv_name);
	nvram_commit();

	/* Generate sae-password according to the sae group selected */
	memset(cmd, 0x0, sizeof(cmd));
	if (sae_group == 21) {
		snprintf(cmd, sizeof(cmd), "openssl ecparam -name secp521r1 -genkey"
			" -outform DER -out /tmp/saepk_priv.der");
	} else if (sae_group == 20) {
		snprintf(cmd, sizeof(cmd), "openssl ecparam -name secp384r1 -genkey"
			" -outform DER -out /tmp/saepk_priv.der");
	} else {
		snprintf(cmd, sizeof(cmd), "openssl ecparam -name prime256v1 -genkey"
			" -outform DER -out /tmp/saepk_priv.der");
	}

	system(cmd);
	memset(cmd, 0x0, sizeof(cmd));
	/* Secure SSID escaping to prevent command injection */
	wl_wlif_shell_escape(ssid, escaped_ssid, sizeof(escaped_ssid));
	snprintf(cmd, sizeof(cmd), "sae_pk_gen /tmp/saepk_priv.der 3 '%s' >"
		" /tmp/sae_pk_password.txt &", escaped_ssid);
	system(cmd);

	if (hapd_wait_saepk_gen(wait_for_saepk_gen_app)) {
		saepk = hapd_read_saepk_pw();
		if (saepk) {
			hapd_store_saepk_config(saepk, nv_ifname, psae_grp, plambda);
			free(saepk);
		}
	}
	memset(cmd, 0x0, sizeof(cmd));
	snprintf(cmd, sizeof(cmd), "rm -f /tmp/sae_pk_password.txt /tmp/saepk_priv.der &");
	system(cmd);
}

#if  !defined(BCA_CPEROUTER_RDK)
void get_hapd_cmd_options(char *filename, bool *dbg_enabled, bool *logfile_enabled)
{
	int ifidx = 0;
	char nv_name[HAPD_MIN_BUF] = {0};
	sscanf(filename, "/tmp/wl%d_hapd.conf", &ifidx);
	memset(nv_name, 0, sizeof(nv_name));
	snprintf(nv_name, sizeof(nv_name), "wl%d_hapd_dbg", ifidx);
	if (nvram_match(nv_name, "1"))
		*dbg_enabled = TRUE;
	else if (nvram_match(nv_name, "2"))
		*logfile_enabled = TRUE;
	else if (nvram_match(nv_name, "3")) {
		*dbg_enabled = TRUE;
		*logfile_enabled = TRUE;
	}
}

/* Get the body of the hostapd command */
void get_hapd_start_command(char *cmd, uint32 *out_sz, bool dbg_enabled,
	bool logfile_enabled, char *logname)
{
	char hapd_logfile[HAPD_MIN_BUF] = {0};
	char cmd1[HAPD_MIN_BUF] = {0};
	if (logfile_enabled == TRUE) {
		memset(hapd_logfile, 0, sizeof(hapd_logfile));
		/* Since file is common for all the links in MLO,
		 * Use the ifidx for wlx_hapd.log with one of the link
		 */
		snprintf(hapd_logfile, sizeof(hapd_logfile), "/tmp/%s_hapd.log", logname);
		snprintf(cmd1, sizeof(cmd1), "-f %s ", hapd_logfile);
		if (*out_sz > (strlen(cmd1) + 2)) {
			strncat(cmd, cmd1, *out_sz);
			*out_sz -= strlen(cmd1);
		}
	}
	if (dbg_enabled == TRUE) {
		/* Size of -dd  and & */
		if (*out_sz > strlen("-dd ") + 2) {
			strncat(cmd, "-dd ", *out_sz);
			*out_sz -= strlen("-dd ");
		}
	}
}
#endif

/* Starts the hostapd.
 * If AP, run hostapd on all fileterd interfaces (ethX, wlX.Y...)
 * If non-AP/repeater, run hostapd on secondary/virtual ifce (wlX.Y).
 * link_count is used to differentiate between MLO and non_MLO.
 * mlo_config should have minimum of 2 links to start in single hostapd.
 */
int
start_hostapd(char *filtered_iflist, char *primary_iflist, char *virtual_iflist, int link_count)
{
	uint32 flags = 0;
	int mode = HAPD_ON_PRIMARY_IFACE;
	char filename[HAPD_MAX_BUF] = {0}, cmd[HAPD_MAX_BUF * 4] = {0};
	int num_primary = 0;
#ifdef CONFIG_DRIVER_BRCM_MLO
	char cmd1[HAPD_MAX_BUF * 4] = {0};
	unsigned int out_sz;
	int link_id = -1;
	char nv_ifname_map[IFNAMSIZ] = {0}; /* wlX, wlX.Y */
	char nv_ifname_fallback[IFNAMSIZ] = {0}; /* fallback if link_id=0 not in filtered_iflist */
#endif
#if  !defined(BCA_CPEROUTER_RDK)
	bool debug_enabled = FALSE, logfile_enabled = FALSE;
#endif
	char ifname[IFNAMSIZ] = {0};
	char nv_ifname[IFNAMSIZ] = {0}; /* wlX, wlX.Y */
	char *next, *filelist;
	char *ifnames_list = filtered_iflist; /* if AP, run hostapd on primary ifces */
	int listsz = HAPD_MAX_BUF * 4, usedsz = 0;
	char nv_name[HAPD_MIN_BUF] = {0};
	char *dpp_role = NULL;
	int peer_idx = 0;

	if (!filtered_iflist || *filtered_iflist == '\0') {
		cprintf("Err: rc: %d: empty filtered iface list\n", __LINE__);
		return -1;
	}

	filelist = (char *)calloc(1, listsz);
	if (!filelist) {
		cprintf("Err: rc: %d: calloc()\n", __LINE__);
		return -1;
	}

#ifdef CONFIG_DRIVER_BRCM_MLO
	if (link_count >= 2) {
		ifnames_list = filtered_iflist; /* run hostapd on all ap ifces */
		mode = HAPD_ON_APMLO_IFACE;
	} else
#endif /* CONFIG_DRIVER_BRCM_MLO */
	{
	foreach(ifname, primary_iflist, next) {
		if (hapd_wpasupp_is_ifce_monitormode(ifname) == TRUE) {
			dprintf("start_hostapd  %d: %s monitor skip hostapd \n",
					__LINE__, ifname);
			free(filelist);
			return -1;
		}
		if (hapd_wpasupp_is_ifce_ap(ifname) == FALSE) { /* non AP mode */
			if (!virtual_iflist || *virtual_iflist == '\0') {
				dprintf("Err: rc: %d: empty secondary ifce list\n", __LINE__);
				free(filelist);
				return -1;
			}
			ifnames_list = virtual_iflist; /* run hostapd on virtual ifces */
			mode = HAPD_ON_VIRTUAL_IFACE;
		}
		num_primary++;
	}

	if (num_primary == 0) {
		/* If primary is not enabled, run hostapd on virtual ifces */
		ifnames_list = virtual_iflist;
		mode = HAPD_ON_VIRTUAL_IFACE;
	}
	}

#ifdef HAPD_WPASUPP_DBG
	cprintf("typing final ifname list\n");
	PRINT_IFLIST(ifnames_list);
#endif /* HAPD_WPASUPP_DBG */

	foreach(ifname, ifnames_list, next) {
		/* convert interface name from eth to wl prefixed */
		if (osifname_to_nvifname(ifname, nv_ifname, sizeof(nv_ifname))) {
			cprintf("Err: rc: %d: converting os ifname %s to nv ifname\n",
					__LINE__, ifname);
			free(filelist);
			return -1;
		}
		hapd_gen_saepk_pw(nv_ifname);
		if (TRUE != hapd_validate_saepk_pw(nv_ifname)) {
			cprintf("Err: rc: Failed to generate saepk password. Try again!! \n");
			free(filelist);
			return -1;
		}

		if (hapd_get_config_filename(nv_ifname, filename,
				sizeof(filename), &flags, mode) < 0) {
			cprintf("Err: rc: %d: get config file name for %s failed. skip\n",
					__LINE__, nv_ifname);
			continue;
		}

		if (hapd_create_config_file(nv_ifname, filename, flags) < 0) {
			cprintf("Err: rc: %d: config file %s creation for %s failed. skip\n",
					__LINE__, filename, nv_ifname);
			continue;
		}

		// Store all the filenames into the list.
		if ((usedsz + strlen(filename) + 1 /* Space */ + 1 /* NULL */) > listsz) {
			char *tmp = (char *)calloc(2, listsz);
			if (!tmp) {
				cprintf("Err: rc: %d: calloc()\n", __LINE__);
				goto end;
			}
			memcpy(tmp, filelist, usedsz);
			free(filelist);
			filelist = tmp;
			listsz *= 2;
		}
		add_to_list(filename, filelist, listsz);
		usedsz = strlen(filelist);
	}
	cprintf("typing final filenames list\n");
	PRINT_IFLIST(filelist);

end:
#ifdef CONFIG_DRIVER_BRCM_MLO
	foreach(ifname, filtered_iflist, next) {
		memset(nv_ifname, 0, sizeof(nv_ifname));
		if (osifname_to_nvifname(ifname, nv_ifname, sizeof(nv_ifname))) {
			dprintf("Err: rc: %d: converting os ifname %s to nv ifname. skip\n",
					__LINE__, ifname);
			continue;
		}

		if ((hapd_is_cap_set(nv_ifname, "mlo") == FALSE) ||
		    wl_iovar_get(nv_ifname, "mlo_unit", (void *)&link_id, sizeof(int)) ||
		    (link_id == -1)) {
			dprintf("Err: %s not a part of mlo config %d\n", nv_ifname, __LINE__);
			continue;
		}
		/* Keep first valid MLO interface as fallback in case link_id=0 is not present */
		if (nv_ifname_fallback[0] == '\0') {
			memcpy(nv_ifname_fallback, nv_ifname, sizeof(nv_ifname_fallback));
		}
		if (link_id == 0) {
			memcpy(nv_ifname_map, nv_ifname, sizeof(nv_ifname));
		}
	}
	/* If link_id=0 radio is absent (e.g. torn down via EasyMesh TearDown),
	 * fall back to first available MLO interface to allow remaining radios
	 * to start hostapd (CS0002450467).
	 */
	if (nv_ifname_map[0] == '\0' && nv_ifname_fallback[0] != '\0') {
		dprintf("Info: rc: %d: link_id=0 not found, using [%s] as nv_ifname_map fallback\n",
				__LINE__, nv_ifname_fallback);
		memcpy(nv_ifname_map, nv_ifname_fallback, sizeof(nv_ifname_map));
	}

	if ((link_count >= 2) && (nv_ifname_map[0] != '\0')) {
		/* proceed with MLO single instance */
		out_sz = HAPD_MAX_BUF * 4;
		dprintf("Info: rc: %d: Running hostapd single instance"
				" for all interfaces\n", __LINE__);
		snprintf(cmd, sizeof(cmd), "hostapd");
		out_sz -= strlen(cmd);
		if (nv_ifname_map[0] == '\0') {
			printf("UNEXPECTED ERROR! hostapd didnt start nv_ifname_map is absent\n");
			free(filelist);
			return 0;
		}

		if (filelist[0] != '\0') {
			foreach(filename, filelist, next) {
				snprintf(cmd1, sizeof(cmd1), " %s ", filename);
#if  !defined(BCA_CPEROUTER_RDK)
				/* Direct the logs to the file if any of the link enabled for it */
				get_hapd_cmd_options(filename, &debug_enabled,
						&logfile_enabled);
#endif
				if (out_sz > (strlen(cmd1) + 2)) {
					strncat(cmd, cmd1, out_sz);
					out_sz -= strlen(cmd1);
				}
			}
#if defined(RDKB) || defined(BCA_CPEROUTER_RDK)
			int len = snprintf(cmd1, sizeof(cmd1), "%s %s",
				(nvram_match("hapd_key", "1") ? "-K" : ""),
/*
 * For now keep RDK the current way.
 * A seperate rb will be created to bring logging
 * in line with the other retail and EAP platforms
 */
#if defined(RDKB) || defined(BCA_CPEROUTER_RDK)
				(nvram_match("hapd_dbg", "1") ? "-ddt" : "-t"));
#else /* OpenBFC-Generic */
				(nvram_match("hapd_dbg", "1") ? "-ddt" : "-t -B"));
#endif /* RDKB || BCA_CPEROUTER_RDK */
			strncat(cmd, cmd1, out_sz);
			out_sz -= len;
#else
			get_hapd_start_command(cmd, &out_sz, debug_enabled,
				logfile_enabled, nv_ifname_map);
			if (!(debug_enabled || logfile_enabled)) {
				if (out_sz > 3) {
					strncat(cmd, "-B", out_sz);
					out_sz -= 3;
				}
			}
#endif
			if (out_sz > 2) {
				strncat(cmd, "&", out_sz);
			}
			cprintf("HOSTAPD CALL:\n %s \n", cmd);
			system(cmd);
			sleep(2);
		}
	} else
#endif /* CONFIG_DRIVER_BRCM_MLO */
	{
	foreach(filename, filelist, next) {
		static int logfile_count = 0;
		char tmp_log[HAPD_MIN_BUF] = {0};
		BCM_REFERENCE(logfile_count);
		BCM_REFERENCE(tmp_log);
		dprintf("Info: rc: %d: Running hostapd instance using %s"
			"configuration\n", __LINE__, filename);
#if defined(RDKB) || defined(BCA_CPEROUTER_RDK)
		snprintf(cmd, sizeof(cmd), "hostapd %s %s %s &",
			(nvram_match("hapd_key", "1") ? "-K" : ""),
/*
 * For now keep RDK the current way.
 * A seperate rb will be created to bring logging
 * in line with the other retail and EAP platforms
 */
#if defined(RDKB) || defined(BCA_CPEROUTER_RDK)
			(nvram_match("hapd_dbg", "1") ? "-ddt" : "-t"), filename);
#else /* OpenBFC-Generic */
			(nvram_match("hapd_dbg", "1") ? "-ddt" : "-t -B"), filename);
#endif /* RDKB || BCA_CPEROUTER_RDK */
#else
		out_sz = sizeof(cmd);

		snprintf(cmd, sizeof(cmd), "hostapd %s ", filename);
		out_sz -= strlen(cmd);

		get_hapd_cmd_options(filename, &debug_enabled,
				&logfile_enabled);

#if CONFIG_DRIVER_BRCM_MLO
		if (link_count >= 2) {
			memset(tmp_log, 0, sizeof(tmp_log));
			snprintf(tmp_log, sizeof(tmp_log), "log%d", logfile_count++);
			get_hapd_start_command(cmd, &out_sz, debug_enabled,
				logfile_enabled, tmp_log);
		} else
#endif /* CONFIG_DRIVER_BRCM_MLO */
		{
			get_hapd_start_command(cmd, &out_sz, debug_enabled,
				logfile_enabled, nv_ifname);
		}

		if (!(debug_enabled || logfile_enabled)) {
			if (out_sz > 3) {
				strncat(cmd, "-B", out_sz);
				out_sz -= 3;
			}
		}
		if (out_sz > 2) {
			strncat(cmd, "&", out_sz);
		}
#endif
		cprintf("LEGACY HOSTAPD CALL:\n %s \n", cmd);
		system(cmd);
	}
	}

	foreach(ifname, ifnames_list, next) {
		peer_idx++;

		if (hapd_wpasupp_is_ifce_ap(ifname) == FALSE)  {
			dprintf("Err: rc: %d: %s non-AP interface. skip\n",
					__LINE__, ifname);
			continue;
		}

		/* convert interface name from eth to wl prefixed */
		if (osifname_to_nvifname(ifname, nv_ifname, sizeof(nv_ifname))) {
			cprintf("Err: rc: %d: converting os ifname %s to nv ifname\n",
					__LINE__, ifname);
			free(filelist);
			return -1;
		}

#ifdef CONFIG_DRIVER_BRCM_MLO
		/* TODO: Temparory hack for MLO bringup with security to be removed lator */
		{
			char *str = NULL;

			memset(nv_name, 0, sizeof(nv_name));
			snprintf(nv_name, sizeof(nv_name), "%s_tmp_data_filter", nv_ifname);
			str = nvram_safe_get(nv_name);
			if (!strcmp(str, "1")) {
				memset(cmd, 0x0, sizeof(cmd));
				snprintf(cmd, sizeof(cmd), "dhd -i %s "
						"tmp_data_filter 1",
						nv_ifname);
				system(cmd);
			}
		}
#endif /* CONFIG_DRIVER_BRCM_MLO */
		memset(nv_name, 0, sizeof(nv_name));
		snprintf(nv_name, sizeof(nv_name), "%s_dpp_role", nv_ifname);
		dpp_role = nvram_safe_get(nv_name);
		if (!strcmp(dpp_role, "configurator") || !strcmp(dpp_role, "enrollee")) {
			char dpp_priv_key[HAPD_MAX_BUF] = {0};
			char mac[HAPD_MAX_BUF] = {0};
			char *cptr = NULL;
			snprintf(nv_name, sizeof(nv_name), "%s_hwaddr", nv_ifname);
			cptr = nvram_safe_get(nv_name);
			if (strlen(cptr) > (HAPD_MAX_BUF-1)) {
				dprintf("Err: rc: %d: Nvram value too long\n", __LINE__);
				free(filelist);
				return -1;
			}
			strncpy(mac, cptr, strlen(cptr));
			mac[strlen(cptr)] = '\0';

			cptr = NULL;

			memset(nv_name, 0, sizeof(nv_name));
			/* Use map_dpp_priv_key for MultiAP DPP onboarding */
			if (strtoul(nvram_safe_get("multiap_mode"), NULL, 0) &&
				strtoul(nvram_safe_get(
				strcat_r_s(nv_ifname, "_map", nv_name, sizeof(nv_name))),
					NULL, 0)) {
				memset(nv_name, 0, sizeof(nv_name));
				WLIF_STRNCPY(nv_name, "map_dpp_priv_key", sizeof(nv_name));
			} else {
				snprintf(nv_name, sizeof(nv_name), "%s_dpp_priv_key", nv_ifname);
			}
			cptr = nvram_safe_get(nv_name);
			if (strlen(cptr) > (HAPD_MAX_BUF-1)) {
				dprintf("Err: rc: %d: Nvram value too long\n", __LINE__);
				free(filelist);
				return -1;
			}
			strncpy(dpp_priv_key, cptr, strlen(cptr));
			dpp_priv_key[strlen(cptr)] = '\0';

			/* Reject keys containing shell metacharacters (CWE-78). */
			if (!hapd_wpasupp_hex_validate(dpp_priv_key)) {
				dprintf("Err: rc: %d: invalid dpp_priv_key for %s\n",
						__LINE__, nv_ifname);
				return -1;
			}

			sleep(2);

			memset(cmd, 0x0, sizeof(cmd));
			/* Generate QR code DPP bootstrap information */
			snprintf(cmd, sizeof(cmd), "hostapd_cli -i %s "
					"dpp_bootstrap_gen type=qrcode mac=%s key=%s",
					nv_ifname, mac, dpp_priv_key);
			system(cmd);
			sleep(2);
			memset(cmd, 0x0, sizeof(cmd));
			/* Store QR code in nvram */
			snprintf(cmd, sizeof(cmd), "hostapd_cli -i %s "
					"dpp_bootstrap_get_uri %d", nv_ifname, peer_idx);
			FILE *fp = popen(cmd, "r");
			char result[256] = {0x0};
			memset(nv_name, 0, sizeof(nv_name));
			snprintf(nv_name, sizeof(nv_name), "%s_dpp_qrcode", nv_ifname);
			while (fgets(result, sizeof(result), fp) != NULL)
				nvram_set(nv_name, result);
			pclose(fp);

			memset(nv_name, 0x0, sizeof(nv_name));
			snprintf(nv_name, sizeof(nv_name), "%s_dpp_role", nv_ifname);
			if (!strcmp(dpp_role, "configurator")) {
				memset(cmd, 0x0, sizeof(cmd));
				/* Add a DPP configurator */
				snprintf(cmd, sizeof(cmd), "hostapd_cli -i %s "
						"dpp_configurator_add key=%s",
						nv_ifname, dpp_priv_key);
				system(cmd);

				memset(cmd, 0x0, sizeof(cmd));
				/* Enable CCE for configurator */
				snprintf(cmd, sizeof(cmd), "hostapd_cli -i %s set "
						"dpp_configurator_connectivity 1",
						nv_ifname);
				system(cmd);
			}
		} else if (!strcmp(dpp_role, "dpp_relay")) {
			memset(cmd, 0x0, sizeof(cmd));
			/* Enable CCE for relay */
			snprintf(cmd, sizeof(cmd), "hostapd_cli -i %s set "
					"dpp_configurator_connectivity 1",
					nv_ifname);
			system(cmd);
		}
	}
	free(filelist);

	return 0;
}

/* Stops the hostapd */
int
stop_hostapd()
{
	int ret = 0, i;
	pid_t pid;
	char cmd[HAPD_MAX_BUF * 2] = {0};

	if (get_hostapd_wpasupp_pid(-1, &pid, "hostapd", sizeof("hostapd")) != BCME_OK) {
		cprintf("Info: %s skipped due to single hostapd instance does not exist\n",
			__FUNCTION__);
			return -1;
	}
	dm_unregister_app_restart_info(pid);

	snprintf(cmd, sizeof(cmd), "wl --all down");
	system(cmd);

	ret = eval("killall", "-9", "hostapd");
	snprintf(cmd, sizeof(cmd), "rm -f /tmp/*_hapd.conf");
	system(cmd);

	memset(cmd, 0, sizeof(cmd));

	snprintf(cmd, sizeof(cmd), "rm -rf /var/run/hostapd");
	system(cmd);

	for (i = 0; i < MAX_RADIO_NUM; i++)
		radio_params_set[i] = FALSE;

	return ret;
}

static void
stop_hostapd_per_radio(int radio_idx)
{
	pid_t pid;
	char nv_ifname[IFNAMSIZ];
	char cmd[HAPD_MAX_BUF * 2] = {0};
	int i = 0;

	snprintf(nv_ifname, sizeof(nv_ifname), "wl%d", radio_idx);
	if (get_hostapd_wpasupp_pid(radio_idx, &pid, "hostapd", sizeof("hostapd")) != BCME_OK) {
		cprintf("Err: %s hostapd instance for %s does not exist\n",
			__FUNCTION__, nv_ifname);
	}
	else {
		dm_unregister_app_restart_info(pid);

		snprintf(cmd, sizeof(cmd), "wl -i %s down", nv_ifname);
		system(cmd);

		dprintf("%s kill hostapd instance %d for %s\n",
			__FUNCTION__, pid, nv_ifname);
		snprintf(cmd, sizeof(cmd), "kill -9 %d", pid);
		system(cmd);
		/* wait for hostapd to exit */
		for (i = 0; i < WAIT_HOSTAPD_MAX_TIME; ++i) {
			if (get_hostapd_wpasupp_pid(radio_idx, &pid, "hostapd",
					sizeof("hostapd")) != BCME_OK) {
				break;
			}
			cprintf("%s hostapd is still alive, pid=%d, radio_idx=%d, "
				"keep waiting\n", __FUNCTION__, pid, radio_idx);
			sleep(1);
		}
		if (WAIT_HOSTAPD_MAX_TIME == i) {
			cprintf("Err: %s exit with hostapd still alive\n", __FUNCTION__);
		}
		else {
			cprintf("%s hostapd on radio %d exited\n",
				__FUNCTION__, radio_idx);
		}
	}

	memset(cmd, 0, sizeof(cmd));
	snprintf(cmd, sizeof(cmd), "rm -f /tmp/%s_hapd.conf", nv_ifname);
	system(cmd);

	memset(cmd, 0, sizeof(cmd));
	snprintf(cmd, sizeof(cmd), "rm -f /tmp/%s.*_hapd.conf", nv_ifname);
	system(cmd);

	memset(cmd, 0, sizeof(cmd));
	snprintf(cmd, sizeof(cmd), "rm -rf /var/run/hostapd/%s", nv_ifname);
	system(cmd);

	memset(cmd, 0, sizeof(cmd));
	snprintf(cmd, sizeof(cmd), "rm -rf /var/run/hostapd/%s.*", nv_ifname);
	system(cmd);

	/* /var/run/hostapd to be removed when it is empty */
	memset(cmd, 0, sizeof(cmd));
	snprintf(cmd, sizeof(cmd), "rmdir /var/run/hostapd");
	system(cmd);

	radio_params_set[radio_idx] = FALSE;

	return;
}

/* Callback funtion to get the wps settings */
static int
wpa_supp_wps_conv_fn(char *nv_ifname, char *cfg_arr_nvname,
		char **placeholder, char *out_val, int out_sz)
{
	if (wl_wlif_is_wps_possible(nv_ifname) == FALSE) {
		/* Skip remaining wps settings. */
		return (WPASUPP_WPS_FIELDS_NUM - 1);
	}

	snprintf(out_val, out_sz, "%s", nvram_safe_get(cfg_arr_nvname));

	return 0;
}

/* Callback fn to fill wps cred processing field */
static int
wpa_supp_wps_cred_processing_conv_fn(char *nv_ifname, char *cfg_arr_nvname,
		char **placeholder, char *out_val, int out_sz)
{
	/*
	 * When multiap is enabled and the enrollee is backhaul sta WPS
	 * should not process the received credentials instead it has to
	 * pass them over to the control interface. In all other cases wps
	 * should process the credentials as well as pass them over to the
	 * control interface for processing to external programs.
	 */
#ifdef MULTIAP
	char tmp[HAPD_MIN_BUF] = {0}, *ptr = NULL;
	uint16 map_mode = 0, map = 0;

	ptr = nvram_safe_get("multiap_mode");
	if (ptr[0] != '\0') {
		map_mode = (uint16)strtoul(ptr, NULL, 0);
	}

	if (map_mode > 0) {
		snprintf(tmp, sizeof(tmp), "%s_map", nv_ifname);
		ptr = nvram_safe_get(tmp);
		if (ptr[0] != '\0') {
			map = (uint16)strtoul(ptr, NULL, 0);
		}
	}

	if (IS_HAPD_MAP_BH_STA(map)) {
		snprintf(out_val, out_sz, "%s",
			HAPD_WPS_DO_NOT_PROCESS_CREDS_PASS_TO_CTRL_INTERFACE);
	} else
#endif /* MULTIAP */
	{
		snprintf(out_val, out_sz, "%s",
			HAPD_WPS_PROCESS_CREDS_AND_PASS_TO_CTRL_INTERFACE);
	}

	return 0;
}

#ifdef CONFIG_PASN
static int
wpa_supp_disable_nw_conv_fn(char *nv_ifname, char *cfg_arr_nvname,
		char **ph, char *out_val, int out_sz)
{

	char nv_name[HAPD_MAX_BUF] = {0}, key_mgmt[HAPD_MAX_BUF] = {0};
	char *akm_val = NULL, *next = NULL;

	snprintf(nv_name, sizeof(nv_name), "%s_%s", nv_ifname, cfg_arr_nvname);
	akm_val = nvram_safe_get(nv_name);
	if (akm_val == NULL)
	{
		return -1;
	}

	foreach(key_mgmt, akm_val, next)
	{
		if (!strncmp(key_mgmt, "pasn", 5))
		{
			snprintf(out_val, out_sz, "1");
			return 0;
		}
	}

	return BCME_UNSUPPORTED;
}

static int wpa_urnm_mfpr_conv_fn(char *nv_ifname, char *cfg_arr_nvname,
		char **placeholder, char *out_val, int out_sz)
{
	char nv_name[HAPD_MAX_BUF] = {0};
	int urnm_mfpr = 0;

	/* build interface/bss specific nvram - wlX_nvram or wlX.Y_nvram */
	snprintf(nv_name, sizeof(nv_name), "%s_%s", nv_ifname, cfg_arr_nvname);

	urnm_mfpr = atoi(nvram_safe_get(nv_name));

	snprintf(out_val, out_sz, "%d", urnm_mfpr);

	return 0;
}

#endif /* CONFIG_PASN */

/*
 * This fn is invoked by nw_cfg_arr.
 */
static int
wpa_supp_group_conv_fn(char *nv_ifname, char *cfg_arr_nvname,
                char **ph, char *out_val, int out_sz)
{
	char nv_name[HAPD_MAX_BUF] = {0};
	char *nvval;
	bool is_gcmp_supported;

	if (!strncmp(cfg_arr_nvname, "grp_crypto", sizeof("grp_crypto"))) {
		is_gcmp_supported = hapd_is_cap_set(nv_ifname, "gcmp");
		nvval = nvram_safe_get(nv_name);
		/* Set group cipher based on crypto */
		snprintf(nv_name, sizeof(nv_name), "%s_%s", nv_ifname, cfg_arr_nvname);
		if (!strncmp(nvval, "tkip", sizeof("tkip"))) {
			snprintf(out_val, out_sz, "%s", HAPD_CIPHER_SUITE_TKIP);
		} else if (!strncmp(nvval, "aes+tkip", sizeof("aes+tkip")) ||
			!strncmp(nvval, "tkip+aes", sizeof("tkip+aes"))) {
			snprintf(out_val, out_sz, "%s %s", HAPD_CIPHER_SUITE_TKIP,
				HAPD_CIPHER_SUITE_CCMP);
		} else if (!strncmp(nvval, "aes+gcmp256", sizeof("aes+gcmp256")) ||
			!strncmp(nvval, "gcmp256+aes", sizeof("gcmp256+aes"))) {
			if (is_gcmp_supported) {
				snprintf(out_val, out_sz, "%s %s", HAPD_CIPHER_SUITE_CCMP,
					HAPD_CIPHER_SUITE_GCMP_256);
			} else {
				snprintf(out_val, out_sz, "%s", HAPD_CIPHER_SUITE_CCMP);
			}
		} else if (!strncmp(nvval, "gcmp256", sizeof("gcmp256"))) {
			if (is_gcmp_supported) {
				snprintf(out_val, out_sz, "%s", HAPD_CIPHER_SUITE_GCMP_256);
			} else {
				cprintf("Err: %s: %s gcmp is not supported but grp_crypto nvram is "
					"configured with gcmp256. Setting group config setting "
					"CCMP for supplicant", __func__, nv_ifname);
				snprintf(out_val, out_sz, "%s", HAPD_CIPHER_SUITE_CCMP);
			}
		} else if (!strncmp(nvval, "aes", sizeof("aes"))) {
			snprintf(out_val, out_sz, "%s", HAPD_CIPHER_SUITE_CCMP);
		}
	}
	return 0;
}

static int
wpa_supp_1x_conv_fn(char *nv_ifname, char *cfg_arr_nvname, char **placeholder,
		char *out_val, int out_sz)
{
	char nv_name[HAPD_MAX_BUF] = {0};
	char *val = NULL;
	int akm = 0;
	hapd_wpasupp_get_security_details_mrsno(nv_ifname, &akm, 0, 0, 0);
	if (akm == HAPD_AKM_WPA3 || akm == HAPD_AKM_WPA3_SUITE_B) {
		memset(nv_name, 0x0, HAPD_MAX_BUF);
		snprintf(nv_name, sizeof(nv_name), "%s_%s",
			nv_ifname, cfg_arr_nvname);
		val = nvram_safe_get(nv_name);
		snprintf(out_val, out_sz, "\"%s\"", val);
	}
	else if (!strcmp(cfg_arr_nvname, "1x_identity")) {
		// skip remaining 5 1x fields
		return (WPASUPP_1X_FIELDS_NUM - 1);
	}
	return 0;
}

static int
wpa_supp_ssid_conv_fn(char *nv_ifname, char *cfg_arr_nvname,
		char **placeholder, char *out_val, int out_sz)
{
	char nvram_name[HAPD_MAX_BUF] = {0};
	char *val = NULL;

	/* build iface/bss specific nvram - wlX_nvram or wlX.Y_nvram */
	snprintf(nvram_name, sizeof(nvram_name), "%s_%s",
			nv_ifname, cfg_arr_nvname);
	val = nvram_safe_get(nvram_name);

	snprintf(out_val, out_sz, "\"%s\"", val);

	return 0;
}

/* Settings deferred flag skips particular setting to config file */
static void
wpa_supp_set_deferred(hapd_nvram_config_t *cfg_arr, int cur_pos, int count)
{
	int idx = 0;
	while (cfg_arr[cur_pos + idx].nv_name != NULL && idx < count) {
		cfg_arr[cur_pos + idx].flags |= HAPD_CFG_DEFER;
		idx++;
	}
}

static void
wpa_supp_fill_nvrams_to_config_file(FILE *fp, char *nv_ifname, uint32 flags,
	hapd_nvram_config_t *cfg_arr)
{
	int idx;
	char tmp[HAPD_MAX_BUF + 4] = {0};
	char nvram_name[HAPD_MAX_BUF] = {0};
	int safe_len;

	for (idx = 0; cfg_arr[idx].nv_name != NULL; idx++) {
		char *val = NULL, cb_out[HAPD_MAX_BUF] = {0};

		if (!(cfg_arr[idx].flags & flags)) {
			continue;
		}

		// If defer flag is set, first clear it than continue.
		if (cfg_arr[idx].flags & HAPD_CFG_DEFER) {
			cfg_arr[idx].flags &= (~HAPD_CFG_DEFER);
			continue;
		}

		if (cfg_arr[idx].flags & HAPD_CFG_USEDEFAULT) {
			val = cfg_arr[idx].def_val;
		} else {
			if (cfg_arr[idx].cb_fn != NULL) {
				/* do something */
				int ret = cfg_arr[idx].cb_fn(
						nv_ifname,
						cfg_arr[idx].nv_name,
						&(cfg_arr[idx].placeholder),
						cb_out,
						sizeof(cb_out));
			       if (ret < 0) {
					if (ret != BCME_UNSUPPORTED)
							cprintf("Err: rc: %d: conversion fn returned err"
								" for %s in ifce %s\n", __LINE__,
								cfg_arr[idx].nv_name, nv_ifname);
					continue;
				}
				val = cb_out;
				// A +ve means we need to set the defered flags for next ret vals
				if (ret > 0) {
					wpa_supp_set_deferred(cfg_arr, idx + 1, ret);
				}
			} else {
				if (cfg_arr[idx].flags & HAPD_CFG_PERBSS) {
					snprintf(nvram_name, sizeof(nvram_name), "%s_%s",
						nv_ifname, cfg_arr[idx].nv_name);
				} else {
					snprintf(nvram_name, sizeof(nvram_name), "%s",
						cfg_arr[idx].nv_name);
				}
				val = nvram_safe_get(nvram_name);
			}
		}

		/*
		 * Prevent newline injection into wpa_supplicant.conf (CWE-93).
		 * Truncate val at the first CR or LF so an NVRAM value
		 * containing embedded newlines cannot inject new config
		 * directives that override security parameters.
		 */
		if (flags == WPA_SUP_CFG_GBL) {
			if (val[0] == '\0') {
				continue;
			}
			safe_len = (int)strcspn(val, "\r\n");
			snprintf(tmp, sizeof(tmp), "%s=%.*s\n",
					cfg_arr[idx].placeholder, safe_len, val);
		} else {
			if (val[0] == '\0') {
				val = cfg_arr[idx].def_val;
				if (!val) {
					continue;
				}
			}
			safe_len = (int)strcspn(val, "\r\n");
			snprintf(tmp, sizeof(tmp), "\t%s=%.*s\n",
					cfg_arr[idx].placeholder, safe_len, val);
		}

		fprintf(fp, "%s", tmp);
	}
}

static int
wpa_supp_get_config_filename(char *nv_ifname, char *out_filename, int size, uint32 *out_flags)
{
	uint32 flags = HAPD_CFG_IFR; /* per radio */

	snprintf(out_filename, size, "%s/%s_%s",
		WPA_SUPP_FILE_DIR, nv_ifname, WPA_SUPP_FILENAME_SUFFIX);

	if (out_flags != NULL) {
		*out_flags = flags;
	}

	return 0;
}

static int
wpa_supp_create_config_file(char *nv_ifname, char *filename, uint32 flags,
		int idx, hapd_wpasupp_wds_info_t *wdsi_ptr)
{
	char *mode = "w";
	FILE *fp = NULL;
	char nv_name[HAPD_MAX_BUF] = {0};
	char tmp[HAPD_MAX_BUF] = {0};

	fp = fopen(filename, mode);
	if (fp == NULL) {
		fprintf(stderr, "Failed to open file: %s\n", filename);
		return -1;
	}

	fprintf(fp, "update_config=1\n");
	fprintf(fp, "ctrl_interface=/var/run/wpa_supplicant\n");
	fprintf(fp, "ctrl_interface_group=0\n");

#ifdef HAPD_WDS_DRAFT
	if (wdsi_ptr == NULL)
#endif /* HAPD_WDS_DRAFT */
	{	/* Non-WDS interface */
		/* Fills the global config values eg: wps config */
		wpa_supp_fill_nvrams_to_config_file(fp, nv_ifname, WPA_SUP_CFG_GBL,
				wpa_supp_cfg_arr);

		snprintf(nv_name, sizeof(nv_name), "%s_ap_scan", nv_ifname);
		if (nvram_match(nv_name, "0")) {
			/* driver performs ap scanning/selection */
			fprintf(fp, "\nap_scan=0\n");
		}

		/* Add extra network block configuration which has some more parameters like bssid,
		 * priority etc. Let it be the first network block so that,
		 * it gets highest priority.
		 */
		if (wpa_supp_is_join_bssid_available(nv_ifname)) {
			fprintf(fp, "\nnetwork={\n");

			wpa_supp_fill_nvrams_to_config_file(fp, nv_ifname, flags,
					wpa_supp_ext_nw_cfg_arr);

			fprintf(fp, "}\n");
		}
	} /* Non-WDS interface */

	/* Add network block in case of DPP, only if dpp configuration is available.
	 * WPA supplicant conf file gets updated automatically once DPP connector
	 * information is received.
	 */
	snprintf(nv_name, sizeof(nv_name), "%s_akm", nv_ifname);
	snprintf(tmp, sizeof(tmp), "%s_dpp_conf_recvd", nv_ifname);
	if (nvram_match(nv_name, "dpp") && !nvram_match(tmp, "1")) {
		fclose(fp);
		return 0;
	}

	/* Add common network block configuration. This network block will be selected if the
	 * above network block fails to connect
	 */
	fprintf(fp, "\nnetwork={\n");

#ifdef HAPD_WDS_DRAFT
	 /* Atlease one or more WDS interface(s) of radio is in SUPPLICANT role.
	  * Fill conf file of the WDS interface
	  */
	if ((wdsi_ptr != NULL) && (wdsi_ptr[idx].wds_if_count >  0)) {
		int radio_idx = -1, bsscfg_idx = -1, wds_idx = -1;
		char wlifname[IFNAMSIZ] = {0};
		char mac_addr_str[ETHER_ADDR_STR_LEN] = {0};

		sscanf(nv_ifname, "wds%d.%d.%d", &radio_idx, &bsscfg_idx, &wds_idx);

		fprintf(fp, "\tbssid=%s\n",
				ether_etoa((unsigned char *)
					wdsi_ptr[idx].wds_peers_mac_arr[wds_idx - 1],
					mac_addr_str));

		/* nv_ifname is of the form wlx.y.z where x is the radio interface idx.
		 * Get the corresponding wl interface name.
		 */
		memset(nv_ifname, '\0', IFNAMSIZ);
		snprintf(wlifname, IFNAMSIZ, "wl%d", idx);
		WLIF_STRNCPY(nv_ifname, wlifname, sizeof(nv_ifname));

		/* Fill the conf file with tuples in WDS cfg arr */
		wpa_supp_fill_nvrams_to_config_file(fp, nv_ifname, flags, wpa_supp_wds_cfg_arr);
	} else
#endif /* HAHD_WDS */
	{
		wpa_supp_fill_nvrams_to_config_file(fp, nv_ifname, flags, wpa_supp_nw_cfg_arr);
	}

	fprintf(fp, "}\n");

	fclose(fp);

	return 0;
}

bool is_wpasupp_dbg_enabled(void)
{
	if (atoi(nvram_safe_get("wpasupp_dbg")) == 1) {
		return TRUE;
	}

	return FALSE;
}

/* create wpa supplicant's log dir */
int create_dir(char *path)
{
	if ((mkdir(path, 0777) < 0) && errno != EEXIST) {
		return -1;
	}
	return 0;
}

/* append wpa supplicant's debug option */
int append_wpasupp_dbg_cmd(char *cmd, char *ifname, int *rem_size)
{
	struct timespec tspec = {0};
	struct tm *tm_info = NULL;
	char log_dir[WPASUPP_LOG_LEN] = {0};
	char sub_cmd[WPASUPP_SUBCMD_LEN] = {0};
	char timestamp[WPASUPP_TIMESTAMP_LEN] = {0};
	int len = 0;

	dprintf("Err: rc: %s:\n", __func__);

	if (create_dir(WPASUPP_LOG_PATH) < 0) {
		dprintf("Err: rc: create_dir failed:%s\n", WPASUPP_LOG_PATH);
		return -1;
	}

	clock_gettime(CLOCK_REALTIME, &tspec);
	tm_info = localtime(&tspec.tv_sec);
	if (tm_info == NULL) {
		dprintf("Err: rc: localtime() failed\n");
		return -1;
	}
	strftime(timestamp, sizeof(timestamp), "%y-%m-%d-%H-%M-%S", tm_info);
	snprintf(log_dir, sizeof(log_dir), "%s", WPASUPP_LOG_PATH);
	len = snprintf(sub_cmd, sizeof(sub_cmd), " -ddK -f %s/wpa_supplicant_%s.log",
		log_dir, timestamp);
	if (*rem_size >= len) {
		snprintf(cmd + strlen(cmd), *rem_size, "%s", sub_cmd);
		*rem_size -= len;
	} else {
		dprintf("Err: rc: cmd buff not sufficent:\n");
		return -1;
	}

	return 0;
}

/* In repeater/non-AP mode, run one instance of wpa_supplicant per primary interface.
 * In WDS mode, run only one instance of wpa_supplicant on all WDS interfaces in SUPPLICANT
 * role with their corresponding conf files.
 */
static int
start_wpa_supplicant(int idx, char *supplicant_iflist, hapd_wpasupp_wds_info_t *wdsi_ptr)
{
	uint32 flags = 0;
	char ifname[IFNAMSIZ] = {0};
	char nv_ifname[IFNAMSIZ] = {0};
	char filename[HAPD_MAX_BUF] = {0}, cmd[HAPD_MAX_BUF * 4] = {0};
	char *next;
	char *lan_ifname = NULL, *lan_ifnames, tmp[32];
	int ret = -1;
	char nv_name[HAPD_MIN_BUF] = {0};
	int i;
	int cmd_size = sizeof(cmd);
	int len = 0;
#ifdef CONFIG_DRIVER_BRCM_MLO
	char new_cmd[HAPD_MAX_BUF*2 + IFNAMSIZ] = {0};
	char ext_cmd[HAPD_MAX_BUF] = {0};
	char non_mlo_cmd[HAPD_MAX_BUF * 4] = {0};
	int non_mlo_cmd_size = sizeof(non_mlo_cmd);
#endif
#ifdef HAPD_WDS_DRAFT
	char wds_conf_files_list[HAPD_MAX_BUF] = {0};
	char cmd_args[HAPD_MAX_BUF * 2] = {0}, tmp[HAPD_MAX_BUF] = {0};
	int wds_if_count = 0;
#endif /* HAPD_WDS_DRAFT */

	if (!supplicant_iflist) {
		dprintf("Err: rc: %d: empty supplicant iflist\n", __LINE__);
		return -1;
	}
#ifdef HAPD_WPASUPP_DBG
	printf("supplicant iflist: ");
	PRINT_IFLIST(supplicant_iflist);
#endif /* HAPD_WPASUPP_DBG */

	foreach(ifname, supplicant_iflist, next) {
#ifdef CONFIG_DRIVER_BRCM_MLO
		int link_id = -1;
		int mld_id = -1;
#endif
		if (hapd_wpasupp_is_ifce_monitormode(ifname) == TRUE) {
			dprintf("start_wpa_supplicant  %d: %s monitor skip wpa_supplicant \n",
					__LINE__, ifname);
			return -1;
		}
		/* skip if interface is non-WDS ifce in AP mode */
		if (
#ifdef HAPD_WDS_DRAFT
			(wdsi_ptr == NULL) &&
#endif /* HAPD_WDS_DRAFT */
			hapd_wpasupp_is_ifce_ap(ifname) == TRUE)  {
			dprintf("Err: rc: %d: %s AP or non-WDS interface. skip\n",
					__LINE__, ifname);
			continue;
		}

		/* convert interface name from eth to wl prefixed */
		if (osifname_to_nvifname(ifname, nv_ifname, sizeof(nv_ifname))) {
			dprintf("Err: rc: %d: converting os ifname %s to nv ifname. skip\n",
					__LINE__, ifname);
			continue;
		}

		if (wpa_supp_get_config_filename(nv_ifname, filename, sizeof(filename), &flags)
				< 0) {
			cprintf("Err: rc: %d: get config file name for %s failed. skip\n",
					__LINE__, nv_ifname);
			continue;
		}

		if (wpa_supp_create_config_file(nv_ifname, filename, flags, idx, wdsi_ptr) < 0) {
			cprintf("Err: rc: %d: wpa_supplicant conf file %s creation for %s failed\n",
					__LINE__, filename, nv_ifname);
			continue;
		}

#ifdef HAPD_WDS_DRAFT
		if ((wdsi_ptr != NULL) && wdsi_ptr[idx].wds_if_count > 0) {
			wds_if_count++;
			snprintf(tmp, sizeof(tmp), "%s -i %s -c %s", (wds_if_count > 1 ? "-N" : ""),
					ifname, filename);
			strlcat_s(cmd_args, tmp, sizeof(tmp));
			add_to_list(filename, wds_conf_files_list, sizeof(wds_conf_files_list));
		}
#endif /* HAPD_WDS_DRAFT */

		for (i = 0; i < HAPD_MAX_BRIDGE_NUM; i++) {
			if (!i) {
				lan_ifnames = nvram_safe_get("lan_ifnames");
			}
			else {
				snprintf(tmp, sizeof(tmp), "lan%x_ifnames", i);
				lan_ifnames = nvram_safe_get(tmp);
			}

			if (lan_ifnames[0] != '\0' && find_in_list(lan_ifnames, ifname)) {
				if (!i)
					snprintf(tmp, sizeof(tmp), "lan_ifname");
				else
					snprintf(tmp, sizeof(tmp), "lan%x_ifname", i);
				lan_ifname = nvram_safe_get(tmp);
			}
		}

		if (lan_ifname == NULL || lan_ifname[0] == '\0') {
			lan_ifname = "br0";
		}

		/*
		 * Validate lan_ifname before embedding in a shell command (CWE-78).
		 * Linux interface names are at most IFNAMSIZ-1 chars and must not
		 * contain shell metacharacters.  Fall back to "br0" if invalid.
		 */
		{
			const char *p = lan_ifname;
			bool valid = (strlen(lan_ifname) < IFNAMSIZ);

			while (valid && *p) {
				if (!isalnum((unsigned char)*p) &&
				    *p != '.' && *p != '-' && *p != '_')
					valid = FALSE;
				p++;
			}
			if (!valid) {
				dprintf("Err: rc: %d: invalid lan_ifname '%s', using br0\n",
						__LINE__, lan_ifname);
				lan_ifname = "br0";
			}
		}

		/* for non WDS interfaces, run one instance of wpa_supplicant for every interface
		 * in the supplicant_list.
		 */
#ifdef HAPD_WDS_DRAFT
		if ((wdsi_ptr == NULL))
#endif /* HAPD_WDS_DRAFT */
		{
			cprintf("Info: rc: %d: running wpa_supplicant instance on ifce %s"
					" using %s configuration\n", __LINE__, ifname, filename);
#ifdef CONFIG_DRIVER_BRCM_MLO
			int mld_unit_iov = -1;
			int mlo_unit_iov = -1;

			if (hapd_is_cap_set(nv_ifname, "mlo")) {
				mld_unit_iov = wl_iovar_get(nv_ifname, "mld_unit",
					&mld_id, sizeof(int));
				mlo_unit_iov = wl_iovar_get(nv_ifname, "mlo_unit",
					&link_id, sizeof(int));
			}
			if ((mld_unit_iov < 0) || (mld_id == MLO_INVALID) ||
					(mld_id == MLO_PSEUDO_MLD_ID) ||
					(mlo_unit_iov < 0) || (link_id == MLO_INVALID)) {
				len = snprintf(non_mlo_cmd, sizeof(non_mlo_cmd),
					"wpa_supplicant -i %s -Dnl80211 -c %s -b %s -B ",
					ifname, filename, lan_ifname);
				non_mlo_cmd_size -= len;
				if (is_wpasupp_dbg_enabled()) {
					if (append_wpasupp_dbg_cmd(non_mlo_cmd, nv_ifname,
						&non_mlo_cmd_size) < 0) {
						return -1;
					}
				}

				if (non_mlo_cmd[0] != '\0') {
					cprintf("LEGACY SUPPLICANT CALL:\n %s \n", cmd);
					if (system(non_mlo_cmd) < 0) {
						dprintf("Err: rc: %d: system()\n", __LINE__);
					}
				}
				continue;
			}

			if (link_id == 0) {
#endif /* CONFIG_DRIVER_BRCM_MLO */
				len = snprintf(cmd, sizeof(cmd),
					"wpa_supplicant -i %s -Dnl80211 -c %s -b %s",
					ifname, filename, lan_ifname);
				cmd_size -= len;
				if (is_wpasupp_dbg_enabled()) {
					if (append_wpasupp_dbg_cmd(cmd, nv_ifname, &cmd_size) < 0) {
						return -1;
					}
				}
#ifdef CONFIG_DRIVER_BRCM_MLO
			}
			/* Update all the link's scan results to MSTA */
			if (link_id >= 0) {
				if (wl_iovar_setint(nv_ifname, "mlo_txrx_evntcmd_s2s", 1)) {
					dprintf("Err: setting iovar %s_mlo_txrx_evntcmd_s2s "
							"faild\n", nv_ifname);
				}
			}
			if (link_id > 0) {
				snprintf(new_cmd, sizeof(new_cmd), " -N -i %s -Dnl80211 -c %s"
					" -b %s", ifname, filename, lan_ifname);
				strlcat_s(ext_cmd, new_cmd, sizeof(ext_cmd));
			}
#endif
		}
	} /* foreach inteface in supplicant_iflist */

	if (cmd[0] != '\0') {
#ifdef CONFIG_DRIVER_BRCM_MLO
		if (ext_cmd[0] != '\0')
			strlcat_s(cmd, ext_cmd, sizeof(cmd));
#endif
		strlcat_s(cmd, " -B", sizeof(cmd));
	}

#ifdef HAPD_WDS_DRAFT
	/* In WDS case, with one or more WDS interfaces in SUPPLICANT role, only one instance of
	 * wpa_supplicant is run per radio ifce  with relavant WDS ifnames and their corresponding
	 * config files as arguments to wpa_supplicant cmd.
	 */
	if ((wdsi_ptr != NULL) && wdsi_ptr[idx].wds_if_count > 0) {
		/* create a wpa_supplicant cmd with relevant WDS ifnames and thier corresponding
		 * config files as arguments.
		 */
		len = snprintf(cmd, (HAPD_MAX_BUF * 2),
			"wpa_supplicant -Dnl80211 %s -b br0 -g /tmp/wpa_wlan0 -B\n", cmd_args);
		cmd_size -= len;
		if (is_wpasupp_dbg_enabled()) {
			if (append_wpasupp_dbg_cmd(cmd, nv_ifname, &cmd_size) < 0) {
				return -1;
			}
		}

		/* wait for 10s for WDS interfaces to be UP before starting wpa_supplicant */
		sleep(10);
	}
#endif /* HAPD_WDS_DRAFT */

	if (cmd[0] != '\0') {
		cprintf("MLO SUPPLICANT CALL:\n %s \n", cmd);
		ret = system(cmd);
	}

	if (ret < 0) {
		dprintf("Err: rc: %d: system()\n", __LINE__);
	}

	foreach(ifname, supplicant_iflist, next) {
		if (hapd_wpasupp_is_ifce_ap(ifname) == TRUE)  {
			dprintf("Err: rc: %d: %s AP interface. skip\n",
					__LINE__, ifname);
			continue;
		}
		/* convert interface name from eth to wl prefixed */
		if (osifname_to_nvifname(ifname, nv_ifname, sizeof(nv_ifname))) {
			dprintf("Err: rc: %d: converting os ifname %s to nv ifname. skip\n",
					__LINE__, ifname);
			continue;
		}
		snprintf(nv_name, sizeof(nv_name), "%s_dpp_role", nv_ifname);
		if (nvram_match(nv_name, "enrollee")) {
			char dpp_priv_key[HAPD_MAX_BUF] = {0};
			char mac[HAPD_MAX_BUF] = {0};
			char *cptr = NULL;
			FILE *fp;
			char result[256] = {0x0};

			memset(nv_name, 0, sizeof(nv_name));
			snprintf(nv_name, sizeof(nv_name), "%s_hwaddr", nv_ifname);
			cptr = nvram_safe_get(nv_name);
			if (strlen(cptr) > (HAPD_MAX_BUF - 1)) {
				dprintf("Err: rc: %d: Nvram value too long\n", __LINE__);
				continue;
			}
			strlcpy(mac, cptr, sizeof(mac));
			mac[strlen(cptr)] = '\0';

			cptr = NULL;

			memset(nv_name, 0, sizeof(nv_name));
			/* Use map_dpp_priv_key for MultiAP DPP onboarding */
			if (strtoul(nvram_safe_get("multiap_mode"), NULL, 0) &&
				strtoul(nvram_safe_get(
				strcat_r_s(nv_ifname, "_map", nv_name, sizeof(nv_name))),
					NULL, 0)) {
				memset(nv_name, 0, sizeof(nv_name));
				WLIF_STRNCPY(nv_name, "map_dpp_priv_key", sizeof(nv_name));
			} else {
				snprintf(nv_name, sizeof(nv_name), "%s_dpp_priv_key", nv_ifname);
			}
			cptr = nvram_safe_get(nv_name);
			if (strlen(cptr) > (HAPD_MAX_BUF - 1)) {
				dprintf("Err: rc: %d: Nvram value too long\n", __LINE__);
				continue;
			}
			strlcpy(dpp_priv_key, cptr, sizeof(dpp_priv_key));
			dpp_priv_key[strlen(cptr)] = '\0';

			/* Reject keys containing shell metacharacters (CWE-78). */
			if (!hapd_wpasupp_hex_validate(dpp_priv_key)) {
				dprintf("Err: rc: %d: invalid dpp_priv_key for %s\n",
						__LINE__, nv_ifname);
				continue;
			}

			sleep(2);
			/* Generate QR code DPP bootstrap information */
			snprintf(cmd, sizeof(cmd), "wpa_cli -i %s dpp_bootstrap_gen"
				" type=qrcode mac=%s key=%s",
				nv_ifname, mac, dpp_priv_key);
			system(cmd);
			sleep(2);
			memset(cmd, 0x0, sizeof(cmd));
			/* Store QR code in nvram */
			snprintf(cmd, sizeof(cmd), "wpa_cli -i %s dpp_bootstrap_get_uri 1",
				nv_ifname);
			fp = popen(cmd, "r");
			memset(nv_name, 0, sizeof(nv_name));
			snprintf(nv_name, sizeof(nv_name), "%s_dpp_qrcode", nv_ifname);
			while (fgets(result, sizeof(result), fp) != NULL)
				nvram_set(nv_name, result);
			pclose(fp);
		}
	} /* foreach inteface in supplicant_iflist */

	return ret;
}

/* Stops the wpa_supplicant */
int
stop_wpa_supplicant()
{
	int ret = 0;
	char cmd[HAPD_MAX_BUF * 2] = {0};
	pid_t pid;

	if (get_hostapd_wpasupp_pid(-1, &pid, "wpa_supplicant",
			sizeof("wpa_supplicant")) == BCME_OK) {
		cprintf("Info: %s unregistering wpa_supplicant from debug monitor\n",
			__FUNCTION__);
		dm_unregister_app_restart_info(pid);
	}

	ret = eval("killall", "-9", "wpa_supplicant");

	snprintf(cmd, sizeof(cmd), "rm -f /tmp/wl*_wpa_supplicant.conf");
	system(cmd);

	memset(cmd, 0, sizeof(cmd));

	snprintf(cmd, sizeof(cmd), "rm -rf /var/run/wl*_wpa_supplicant");
	system(cmd);

#ifdef CONFIG_DRIVER_BRCM_MLO
	/* Disable Updating all the link's scan results to MSTA */
	snprintf(cmd, sizeof(cmd), "wl -p mlo_txrx_evntcmd_s2s 0");
	system(cmd);
#endif /* CONFIG_DRIVER_BRCM_MLO */

	return ret;
}

static void
stop_wpa_supplicant_per_radio(int radio_idx)
{
	DIR *dir;
	struct dirent *ent;
	char path[PATH_MAX];
	FILE *fp = NULL;
	bool bFound = FALSE;
	char nv_ifname[IFNAMSIZ];
	char *pStrTmp = NULL;
	char cmd[HAPD_MAX_BUF * 2] = {0};
	int size = 0;

	snprintf(nv_ifname, sizeof(nv_ifname), "wl%d", radio_idx);

	if ((dir = opendir("/proc")) == NULL) {
		dprintf("Err: rc: %d: fail to open /proc\n", __LINE__);
	}
	else {
		while ((ent = readdir(dir)) != NULL) {
			if (!strspn(ent->d_name, "0123456789"))
				continue;

			path[0] = '\0';
			strlcat_s(path, "/proc/", sizeof(path));
			strlcat_s(path, ent->d_name, sizeof(path));
			strlcat_s(path, "/", sizeof(path));
			strlcat_s(path, "cmdline", sizeof(path));
			fp = fopen(path, "r");
			if (!fp)
				continue;

			if (fgets(cmd, sizeof(cmd), fp) != NULL) {
			/*
			* hexdump -c /proc/4361/cmdline
			* 0000000   w   p   a   _   s   u   p   p   l   i   c   a   n   t  \0  /
			* 0000010   -   i  \0   w   l   0  \0
			*/
				if (!strstr(cmd, "wpa_supplicant")) {
					fclose(fp);
					continue;
				}

				size = ftell(fp);
				pStrTmp = cmd;

				while (pStrTmp < cmd + size) {
					if (!strcmp(pStrTmp, "-i")) {
						break;
					}
					else {
						pStrTmp += strlen(pStrTmp);
						++pStrTmp;
					}
				}

				if (pStrTmp < cmd + size) {
					pStrTmp += strlen(pStrTmp);
					++pStrTmp;

					/* pStrTmp now points to interface name */
					if (!strcmp(pStrTmp, nv_ifname)) {
						bFound = TRUE;
						dprintf("Err: rc: %d kill wpa_supplicant instance",
							__LINE__);
						dprintf(" %s for %s \n", ent->d_name, nv_ifname);
						dm_unregister_app_restart_info(atoi(ent->d_name));
						eval("kill", "-9", ent->d_name);
					}
				}
			}
			fclose(fp);

			if (bFound) {
				break;
			}
		}
		closedir(dir);
	}

	if (!bFound) {
		dprintf("Err: rc: %d: hostapd instance for %s does not exist\n",
				__LINE__, nv_ifname);
	}

	memset(cmd, 0, sizeof(cmd));
	snprintf(cmd, sizeof(cmd), "rm -f /tmp/%s_wpa_supplicant.conf", nv_ifname);
	system(cmd);

	memset(cmd, 0, sizeof(cmd));
	snprintf(cmd, sizeof(cmd), "rm -rf /var/run/wpa_supplicant");
	system(cmd);

	return;
}

/* Fn to fetch the list of primary and virtual interfaces for a radio */
static void
hapd_wpasupp_get_radio_list(char *ifnames_list, char *radio_iflist, int rlistsz, int idx)
{
	char ifname[IFNAMSIZ] = {0}, *next;
	char nv_ifname[IFNAMSIZ] = {0}, nvram_name[HAPD_MAX_BUF] = {0};
	int unit = -1;

	snprintf(nvram_name, sizeof(nvram_name),  "wl%d_radio", idx);

	if ((nvram_match(nvram_name, "0")) == TRUE) {
		cprintf("Err: rc: %d: radio %d disabled\n", __LINE__, idx);
		return;
	}

	foreach(ifname, ifnames_list, next) {
		if (wl_probe(ifname)) {
			dprintf("Err: rc: %d: Skipping %s - non wireless interface\n",
					__LINE__, ifname);
			continue;
		}
		if (osifname_to_nvifname(ifname, nv_ifname, IFNAMSIZ) < 0) {
			cprintf("Err: rc: %d: osname to ifname\n", __LINE__);
			return;
		}
		if (get_ifname_unit(nv_ifname, &unit, NULL) < 0) {
			cprintf("Err: rc: %d: get_ifname_unit\n", __LINE__);
			return;
		}

		if (unit == idx) {
			add_to_list(ifname, radio_iflist, rlistsz);
		} else {
			dprintf("Info: rc: %d: skipped adding %s to radio_iflist[%d]\n",
					__LINE__, ifname, idx);
		}
	} /* foreach */

#ifdef HAPD_WPASUPP_DBG
	printf("radio_iflist[%d]: ", idx);
	PRINT_IFLIST(radio_iflist);
#endif /* HAPD_WPASUPP_DBG */

	return;
}

int
start_hapd_wpasupp_per_radio(int radio_idx)
{
	char *ifnames_list = NULL;  /* concatenated ifnames on br0 and br1 with space in between */
	char *primary_iflist = NULL; /* primary radio interfaces on the board - ethX, ethY... */
	char *filtered_iflist = NULL; /* interfaces on which BSS' are enabled - ethX, wlX.Y... */
	char *virtual_iflist = NULL; /* virtual interfaces  - wlX.Y... */
	char *radio_iflist = NULL; /* primay and virtual ifces on a radio */
	int ifnames_listsz = 0; /* concatenated list size */
	int ret = -1;
	pid_t pid;

	ifnames_listsz = get_all_lanifnames_listsz();
	if (ifnames_listsz <= 0) {
		cprintf("Err: rc: %d:  No interfaces in LAN and GUEST bridges\n", __LINE__);
		return -1;
	}

	ifnames_list = calloc(1, ifnames_listsz);
	if (!ifnames_list) {
		cprintf("Err: rc: %d: calloc()\n", __LINE__);
		goto end;
	}
	filtered_iflist = calloc(1, ifnames_listsz);
	if (!filtered_iflist) {
		cprintf("Err: rc: %d: calloc()\n", __LINE__);
		goto end;
	}
	primary_iflist = calloc(1, ifnames_listsz);
	if (!primary_iflist) {
		cprintf("Err: rc: %d: calloc()\n", __LINE__);
		goto end;
	}
	virtual_iflist = calloc(1, ifnames_listsz);
	if (!virtual_iflist) {
		cprintf("Err: rc: %d: calloc()\n", __LINE__);
		goto end;
	}

	radio_iflist = calloc(1, ifnames_listsz);
	if (!radio_iflist) {
		cprintf("Err: rc: %d: calloc()\n", __LINE__);
		goto end;
	}

	get_all_lanifnames_list(ifnames_list, ifnames_listsz);
	hapd_wpasupp_get_radio_list(ifnames_list, radio_iflist, ifnames_listsz, radio_idx);

	/* Iterate over each radio. Fetch the radio's secondary BSS' */
	if (*radio_iflist == '\0') {
		cprintf("Info: rc: %d: radio_iflist[%d] is empty. continue\n", __LINE__, radio_idx);
		goto end;
	}

	memset(filtered_iflist, 0, ifnames_listsz);
	memset(primary_iflist, 0, ifnames_listsz);
	memset(virtual_iflist, 0, ifnames_listsz);

	hapd_wpasupp_get_filtered_ifnames_list(radio_iflist,
		filtered_iflist, ifnames_listsz);
	hapd_wpasupp_get_primary_virtual_iflist(filtered_iflist, primary_iflist,
		virtual_iflist, ifnames_listsz);

#ifdef HAPD_WPASUPP_DBG
	printf("radio_iflist: ");
	PRINT_IFLIST(radio_iflist);

	printf("filtered_iflist: ");
	PRINT_IFLIST(filtered_iflist);

	printf("primary_iflist: ");
	PRINT_IFLIST(primary_iflist);

	printf("virtual_iflist: ");
	PRINT_IFLIST(virtual_iflist);
#endif /* HAPD_WPASUPP_DBG */

	ret = start_wpa_supplicant(radio_idx, primary_iflist, NULL);
	if (ret == 0) {
		/* if wpa_supp successfully launched, wait before starting hostapd */
		sleep(HAPD_START_DEFER);
	}
	/*
	 * legacy hostapd call
	 */
	ret = start_hostapd(filtered_iflist, primary_iflist, virtual_iflist, 0);

	pid = radio_idx - MAX_RADIO_NUM;
	if (!ret) {
		int i = 0;

		for (i = 0; i < WAIT_HOSTAPD_MAX_TIME; ++i) {
			if (BCME_OK == get_hostapd_wpasupp_pid(radio_idx, &pid,
					"hostapd", sizeof("hostapd"))) {
				break;
			}
			sleep(1);
		}
		if (i >= WAIT_HOSTAPD_MAX_TIME) {
			cprintf("Err: %s Fail to start hostapd, radio_idx=%d\n",
				__FUNCTION__, radio_idx);
		}
		else {
			cprintf("Info: %s hostapd is running pid=%d, radio_idx=%d\n",
				__FUNCTION__, pid, radio_idx);
		}
	}

end:
	if (ifnames_list) {
		free(ifnames_list);
	}
	if (filtered_iflist) {
		free(filtered_iflist);
	}
	if (primary_iflist) {
		free(primary_iflist);
	}
	if (virtual_iflist) {
		free(virtual_iflist);
	}

	if (radio_iflist) {
		free(radio_iflist);
	}

	return ret;
}

#ifdef HAPD_WDS_DRAFT
/* Fn to initialize each per radio wds_info struct */
void
hapd_wpasupp_init_wds_info_arr(hapd_wpasupp_wds_info_t wdsi_arr[])
{
	int idx = -1, i = -1;

	for (idx = 0; idx < MAX_RADIO_NUM; idx++) {
		memset(&wdsi_arr[idx], 0, sizeof(wdsi_arr[idx]));
		wdsi_arr[idx].wds_if_count = 0;

		for (i = 0; i < MAX_WDS_IF; i++) {
			wdsi_arr[idx].wds_idx[i] = 0;
			memset(&(wdsi_arr[idx].wds_ifname), '\0', sizeof(wdsi_arr[idx].wds_ifname));
			memset(&(wdsi_arr[idx].wds_peers_mac_arr[i]), '\0',
					sizeof(wdsi_arr[idx].wds_peers_mac_arr[i]));
		} /* for each WDS interface of the radio */
	} /* for each radio */
}

/* Fn to get the MAC addr of primary interface of the MAX_RADIO_NUM's radios */
int
hapd_wpasupp_get_pr_if_mac_addr(unsigned char pr_if_mac_arr[][ETHER_ADDR_LEN])
{
	int idx = -1;
	char *mac_str = NULL;
	char nv_name[HAPD_MIN_BUF] = {0};

	for (idx = 0; idx < MAX_RADIO_NUM; idx++) {
		snprintf(nv_name, sizeof(nv_name), "wl%d_hwaddr", idx);

		mac_str = nvram_safe_get(nv_name);

		if (mac_str[0] == '\0') {
			dprintf("Info: rc: %d: No MAC address for wl%d interface"
				"- radio might be DISABLED/not present\n",
				__LINE__, idx);
			continue;
		}

		if (!ether_atoe(mac_str, pr_if_mac_arr[idx])) {
			dprintf("Info: rc: %d: ether_atoe() failed for mac (%s) \n",
				__LINE__, mac_str);
			return -1;
		}
	} /* for  each radio/primary ifce */

	return 0;
}

/* Fn to get the MAC address of all the WDS peer(s) of each radio interface */
int
hapd_wpasupp_get_wds_peer_mac_list(unsigned char wds_peer_mac_list_arr[][HAPD_MAX_BUF])
{
	int idx = -1;
	char *next = NULL;
	char nv_name[HAPD_MIN_BUF] = {0};
	char *wds_peer_mac_str_list = NULL; // space separated list of MAC addrs in hex-colons
	char peer_mac_str[ETHER_ADDR_STR_LEN] = {0};

	for (idx = 0; idx < MAX_RADIO_NUM; idx++) {
		snprintf(nv_name, sizeof(nv_name), "wl%d_wds", idx);

		wds_peer_mac_str_list = nvram_safe_get(nv_name);

		if (wds_peer_mac_str_list[0] == '\0') {
			dprintf("Info: rc: %d: No WDS peer(s)for wl%d interface\n", __LINE__, idx);
			continue;
		}

#ifdef HAPD_WDS_DBG
		printf("Info: rc: %d: wl%d_wds = \"%s\"\n", __LINE__, idx, wds_peer_mac_str_list);
#endif /* HAPD_WDS_DBG */

		memset(wds_peer_mac_list_arr[idx], '\0', HAPD_MAX_BUF);

		foreach(peer_mac_str, wds_peer_mac_str_list, next) {
			if (add_to_list(((char *)peer_mac_str),
				((char *)wds_peer_mac_list_arr[idx]), HAPD_MAX_BUF) != 0) {
				dprintf("Err: rc: %d: adding peer_mac to list[%d]\n", __LINE__,
						idx);
			}

		} /* foreach WDS peer MAC address of the radio */
	} /* for each radio interface */

	return 0;
}

int
hapd_wpasupp_cp_peer_mac(const char *a, unsigned char *e)
{
	char *c = (char *) a;
	int i = 0;

	memset(e, 0, ETHER_ADDR_LEN);
	for (;;) {
		e[i++] = (unsigned char) strtoul(c, &c, 16);
		if (!*c++ || i == ETHER_ADDR_LEN)
			break;
	}
	return (i == ETHER_ADDR_LEN);
}

/* Fn to fill the wds_info struct. Check if the WDS ifce is in SUPPLICANT role by
 * comapring the its peer MAC addr with primary ifce MAC addr. If one of more WDS
 * interfaces of the radio is in SUPPLICANT role, then fill its details in the
 * corresponding wds_info struct.
 */
int
hapd_wpasupp_fill_wds_info(hapd_wpasupp_wds_info_t wdsi_arr[],
		unsigned char wds_peer_mac_list_arr[][HAPD_MAX_BUF],
		unsigned char pr_if_mac_arr[][ETHER_ADDR_LEN])
{
	int idx = -1, i = -1;
	char *next = NULL;
	char wds_ifname[IFNAMSIZ] = {0};
	char peer_mac_str[ETHER_ADDR_STR_LEN] = {0};
	unsigned char peer_mac[ETHER_ADDR_LEN] = {0};

	for (idx = 0; idx < MAX_RADIO_NUM; idx++) {
		i = 0;

		foreach(peer_mac_str, ((char *)wds_peer_mac_list_arr[idx]), next) {
			if (*wds_peer_mac_list_arr[idx] == '\0') {
				dprintf("Info: rc: %d: wl%d: No WDS peer(s). skip\n",
						__LINE__, idx);
				continue;
			}

			/* Convert MAC address of WDS peer from hex-colon string to binary */
			if (!ether_atoe(peer_mac_str, peer_mac)) {
				dprintf("Err: rc: ether_atoe() failed for mac (%s)\n",
						__LINE__, peer_mac_str);
				return -1;
			}
			/* Comapre MAC address to decide role of WDS ifce */
			if ((memcmp(peer_mac, &(pr_if_mac_arr[idx]), ETHER_ADDR_LEN)) > 0) {
				/* WDS ifce is in SUPPLICANT role */
				wdsi_arr[idx].wds_if_count++;
				wdsi_arr[idx].wds_idx[i] = (i + 1);

				/* create WDS interface name of form wdsx.y.z */
				snprintf(wds_ifname, IFNAMSIZ, "wds%d.0.%d", idx, (i + 1));
				WLIF_STRNCPY((wdsi_arr[idx].wds_ifname[i]),
						wds_ifname, sizeof(wds_ifname));

				/* Convert MAC addr of WDS peer to binary and cp into wds_info */
				if (!hapd_wpasupp_cp_peer_mac((char *)peer_mac_str,
					(unsigned char *)(&(wdsi_arr[idx].wds_peers_mac_arr[i])))) {
					dprintf("Err: rc: copying peer_mac to wdsi\n", __LINE__);
					return -1;
				}
			} else {
				/* placeholder for WDS ifce in AUTHENTICATOR role */
			}
			i++;
		} /* foreach WDS peer(s) of the radio ifce */
	} /* for each radio interface */

	return 0;
}

/* Fn to retrieve the WDS ifnames from wds_info struct and create a per
 * radio space separated interface list.
 */
void
hapd_wpasupp_get_wds_supplicant_iflist(int idx, char *wds_supplicant_iflist,
		hapd_wpasupp_wds_info_t wdsi_arr[MAX_RADIO_NUM])
{
	int i = -1;

	if (wdsi_arr[idx].wds_if_count == 0) {
		dprintf("Info: rc: %d: wl%d: No WDS interface(s) in supplicant role. skip\n",
				__LINE__, idx);
		return;
	}
	for (i = 0; i < MAX_WDS_IF; i++) {
		if (*wdsi_arr[idx].wds_ifname[i] == '\0') {
			dprintf("Info: rc: %d: wl%d: Empty WDS ifname. skip\n",
					__LINE__, idx);
			continue;
		}
		add_to_list(wdsi_arr[idx].wds_ifname[i],
				wds_supplicant_iflist, HAPD_MAX_BUF);
	} /* for each WDS inteface in wds_info struct */
}

#ifdef HAPD_WDS_DBG
/* Fn to print the MAC address of all WDS peers on all the radio's. */
void
hapd_wpasupp_print_wds_peer_mac_list(unsigned char wds_peer_mac_list_arr[][HAPD_MAX_BUF])
{
	int idx = -1;

	for (idx = 0; idx < MAX_RADIO_NUM; idx++) {
		if (*wds_peer_mac_list_arr[idx] == '\0') {
			dprintf("Info: rc: %d: No WDS peer(s)for wl%d interface.skip\n",
					__LINE__, idx);
			continue;
		}
		printf("wl%d WDS peer(s): ", idx);
		printf("wds_peer_mac_list[%d]: \"%s\"\n", idx,
				(unsigned char *)wds_peer_mac_list_arr[idx]);
	} /* for each radio interface */
}

/* Fn to print the contents of wds_info struct */
int
hapd_wpasupp_print_wds_info(hapd_wpasupp_wds_info_t wdsi_arr[MAX_RADIO_NUM])
{
	int idx = -1, i = -1;
	char ea[ETHER_ADDR_STR_LEN] = {0};

	for (idx = 0; idx < MAX_RADIO_NUM; idx++) {
		printf("====== wl%d: wds_info =====\n", idx);
		printf("%d", wdsi_arr[idx].wds_if_count);
		printf("\n");

		for (i = 0; i < MAX_WDS_IF; i++) {
			printf("%d\t", wdsi_arr[idx].wds_idx[i]);
		}
		printf("\n");

		for (i = 0; i < MAX_WDS_IF; i++) {
			if (wdsi_arr[idx].wds_if_count == 0) {
				printf("-------- ");
				printf("0x**********");
				printf("\n");
				continue;
			}
			if (*wdsi_arr[idx].wds_ifname[i] == '\0')  {
				printf("-------- ");
			} else {
				printf("%s ", wdsi_arr[idx].wds_ifname[i]);
			}
			printf("%s\n", ether_etoa((unsigned char *)
					wdsi_arr[idx].wds_peers_mac_arr[i], ea));
		} /* for each WDS interface */
	} /* for each radio */
	return 0;
}
#endif /* HAPD_WDS_DBG */
#endif /* HAPD_WDS_DRAFT */

/* Get all radio list */
static void hapd_wpasupp_get_radio_ifnames_list(char *radio_iflist[])
{
	char *ifnames_list = NULL; /* concatenated ifnames on br0, br1 etc. with space in between */
	int ifnames_listsz = 0;
	int idx;

	ifnames_listsz = get_all_lanifnames_listsz();
	if (ifnames_listsz <= 0)
		return;

	ifnames_list = calloc(1, ifnames_listsz);
	if (!ifnames_list) {
		dprintf("Err: rc: %d: calloc()\n",  __LINE__);
		return;
	}

	get_all_lanifnames_list(ifnames_list, ifnames_listsz);

	for (idx = 0; idx < MAX_RADIO_NUM; idx++) {
		hapd_wpasupp_get_radio_list(ifnames_list, radio_iflist[idx], ifnames_listsz, idx);
	}

	if (ifnames_list) {
		free(ifnames_list);
	}

	return;
}

void akms_to_dpp_conf(char *akms, char *dpp_conf)
{
	memset(dpp_conf, 0, HAPD_MIN_BUF);
	if (strstr(akms, "psk2"))
		strlcat_s(dpp_conf, "-psk", HAPD_MIN_BUF);
	if (strstr(akms, "sae"))
		strlcat_s(dpp_conf, "-sae", HAPD_MIN_BUF);
	if (strstr(akms, "dpp"))
		strlcat_s(dpp_conf, "-dpp", HAPD_MIN_BUF);
}

void hapd_create_configurator_params(char *nv_ifname, char *params, int params_len)
{
	char nv_name[HAPD_MIN_BUF] = {0};
	char *cptr = NULL;
	char ssid[MAX_SSID_LEN + 1] = {0};
	char ssid_hex[(2*MAX_SSID_LEN) + 1] = {0};
	char pass[WLIF_PSK_MAX_SZ + 1] = {0};
	char pass_hex[2*WLIF_PSK_MAX_SZ + 1] = {0};
	char dpp_conf[HAPD_MIN_BUF];

	snprintf(nv_name, sizeof(nv_name), "%s_ssid", nv_ifname);
	cptr = nvram_safe_get(nv_name);
	memcpy(ssid, cptr, MIN(MAX_SSID_LEN, strlen(cptr)));
	wl_ascii_str_to_hex_str(ssid, sizeof(ssid), ssid_hex,
			sizeof(ssid_hex));

	memset(nv_name, 0x0, sizeof(nv_name));
	snprintf(nv_name, sizeof(nv_name), "%s_wpa_psk", nv_ifname);
	cptr = nvram_safe_get(nv_name);
	memcpy(pass, cptr, MIN(WLIF_PSK_MAX_SZ, strlen(cptr)));
	wl_ascii_str_to_hex_str(pass, sizeof(pass), pass_hex,
			sizeof(pass_hex));

	memset(nv_name, 0x0, sizeof(nv_name));
	snprintf(nv_name, sizeof(nv_name), "%s_akm", nv_ifname);
	cptr = nvram_safe_get(nv_name);

	akms_to_dpp_conf(cptr, dpp_conf);

	/* If AKM is DPP, no need to set passphrase */
	if (!strcmp(cptr, "dpp")) {
		snprintf(params, params_len, "%s ssid=%s ",
			dpp_conf, ssid_hex);
	} else {
		snprintf(params, params_len, "%s ssid=%s pass=%s ",
			dpp_conf, ssid_hex, pass_hex);
	}
}

void hapd_self_configurator(char *nv_ifname, char *netrole_str, char *params)
{
	char cmd[HAPD_MAX_BUF * 2] = {0};

	snprintf(cmd, sizeof(cmd), "hostapd_cli -i %s dpp_configurator_sign "
		"conf=%s%s configurator=1", nv_ifname, netrole_str, params);
	system(cmd);
}

/* AP acting as configurator should provision itself */
int
start_hapd_dpp_self_provision()
{
	char *radio_iflist[MAX_RADIO_NUM]; /* primay and virtual ifces on a radio */
	char *next;
	char ifname[IFNAMSIZ] = {0};
	char *filtered_iflist = NULL; /* interfaces on which BSS' are enabled - ethX, wlX.Y... */
	int ifnames_listsz = 0; /* concatenated list size */
	char nv_ifname[IFNAMSIZ] = {0};
	char nv_name[HAPD_MIN_BUF] = {0};
	int idx;

	ifnames_listsz = get_all_lanifnames_listsz();

	if (ifnames_listsz == 0) {
		cprintf("Info: rc: %d: ifnames list size is zero.\n", __LINE__);
		return 0;
	}

	for (idx = 0; idx < MAX_RADIO_NUM; idx++) {
		radio_iflist[idx] = calloc(1, ifnames_listsz + 1);

		if (!radio_iflist[idx]) {
			cprintf("Err: rc: %d: calloc()\n",  __LINE__);
			return -1;
		}
	}

	hapd_wpasupp_get_radio_ifnames_list(radio_iflist);

	filtered_iflist = calloc(1, ifnames_listsz);
	if (!filtered_iflist) {
		dprintf("Err: rc: %d: calloc()\n",  __LINE__);
		goto end;
	}

	/* Sleep for 2 seconds to allow wps_pbcd to be ready */
	sleep(2);

	/* Iterate over each radio. Fetch the radio's secondary BSS' */
	for (idx = 0; idx < MAX_RADIO_NUM; idx++) {
		memset(filtered_iflist, 0, ifnames_listsz);

		if (*radio_iflist[idx] == '\0') {
			dprintf("Info: rc: %d: radio_iflist[%d] is empty. continue\n",
					__LINE__, idx);
			continue;
		}

		hapd_wpasupp_get_filtered_ifnames_list(radio_iflist[idx],
			filtered_iflist, ifnames_listsz);

		foreach(ifname, filtered_iflist, next) {

			if (hapd_wpasupp_is_ifce_ap(ifname) == FALSE)  {
				cprintf("Err: rc: %d: %s non-AP interface. skip\n",
						__LINE__, ifname);
				continue;
			}

			/* convert interface name from eth to wl prefixed */
			if (osifname_to_nvifname(ifname, nv_ifname, sizeof(nv_ifname))) {
				cprintf("Err: rc: %d: converting os ifname %s to nv ifname\n",
						__LINE__, ifname);
				continue;
			}

			snprintf(nv_name, sizeof(nv_name), "%s_dpp_role", nv_ifname);

			if (nvram_match(nv_name, "configurator")) {
				char params[HAPD_MAX_BUF] = {0};

				hapd_create_configurator_params(nv_ifname, params, sizeof(params));
				hapd_self_configurator(nv_ifname, "ap", params);
			}
		} /* for each filtered list */
	}

end:
	if (filtered_iflist) {
		free(filtered_iflist);
	}
	for (idx = 0; idx < MAX_RADIO_NUM; idx++) {
		if (radio_iflist[idx]) {
			free(radio_iflist[idx]);
		}
	}

	return 0;
}

int
start_hapd_wpasupp()
{
	char *primary_iflist = NULL; /* primary radio interfaces on the board - ethX, ethY... */
	char *filtered_iflist = NULL; /* interfaces on which BSS' are enabled - ethX, wlX.Y... */
	char *virtual_iflist = NULL; /* virtual interfaces  - wlX.Y... */
	char *wpa_supplicant_iflist = NULL; /* list of interfaces to run wpa_supplicant on */
	char *radio_iflist[MAX_RADIO_NUM]; /* primay and virtual ifces on a radio */
	int ifnames_listsz = 0; /* concatenated list size */
	int idx, ret = -1;
	hapd_wpasupp_wds_info_t *wdsi_ptr = NULL;
#ifdef CONFIG_DRIVER_BRCM_MLO
	char *comp_primary_iflist = NULL; /* complete primary radio interfaces - ethX, ethY... */
	char *ap_iflist = NULL; /* complete ap interfaces  - wlX.Y... */
	char *sta_iflist = NULL; /* complete sta interfaces  - wlX.Y... */
	unsigned int link_flag = 0;
	unsigned int link_count = 0;
	int link_id = -1;
	int rem_len = 0;
	char nv_ifname_map[IFNAMSIZ] = {0};
	char *ptr = NULL;
	uint16 map_mode = 0;
	uint16 fbt_enabled = 0;
	char *next;
	char ifname[IFNAMSIZ] = {0};
#endif /* CONFIG_DRIVER_BRCM_MLO */
#ifdef HAPD_WDS_DRAFT
	unsigned char pr_if_mac_arr[MAX_RADIO_NUM][ETHER_ADDR_LEN] = {{0}, {0}};
	unsigned char wds_peer_mac_list_arr[MAX_RADIO_NUM][HAPD_MAX_BUF] = {{0}, {0}};
	hapd_wpasupp_wds_info_t wds_info_arr[MAX_RADIO_NUM]; // array of wds_info
	char *wds_ifnames_list = NULL; //  WDS interfaces in SUPPLICANT role

	/* Initialize the array of wds_info struct */
	hapd_wpasupp_init_wds_info_arr(wds_info_arr);

	/* Get MAC address of the primary ifce for each radio */
	ret = hapd_wpasupp_get_pr_if_mac_addr(pr_if_mac_arr);
	if (ret == -1) {
		goto end;
	}

	/* Get MAC address of WDS peer's of all radio interfaces */
	ret = hapd_wpasupp_get_wds_peer_mac_list(wds_peer_mac_list_arr);
	if (ret == -1) {
		goto end;
	}

#ifdef HAPD_WDS_DBG
	/* Print all WDS peers on each radio */
	hapd_wpasupp_print_wds_peer_mac_list(wds_peer_mac_list_arr);
#endif /* HAPD_WDS_DBG */

	/* Fill per radio wds_info struct with WDS peer(s) and other relavent info */
	hapd_wpasupp_fill_wds_info(wds_info_arr, wds_peer_mac_list_arr, pr_if_mac_arr);

#ifdef HAPD_WDS_DBG
	hapd_wpasupp_print_wds_info(wds_info_arr);
#endif /* HAPD_WDS_DBG */

	wds_ifnames_list = calloc(1, HAPD_MAX_BUF);
	if (!wds_ifnames_list) {
		dprintf("Err: rc: %d: calloc()\n",  __LINE__);
		goto end;
	}
#endif /* HAPD_WDS_DRAFT */

	ifnames_listsz = get_all_lanifnames_listsz();

	for (idx = 0; idx < MAX_RADIO_NUM; idx++) {
		radio_iflist[idx] = calloc(1, ifnames_listsz);

		if (!radio_iflist[idx]) {
			dprintf("Err: rc: %d: calloc()\n",  __LINE__);
			goto end;
		}
	}

	hapd_wpasupp_get_radio_ifnames_list(radio_iflist);
#ifdef CONFIG_DRIVER_BRCM_MLO
	comp_primary_iflist = calloc(1, ifnames_listsz);
	if (!comp_primary_iflist) {
		dprintf("Err: rc: %d: calloc()\n",  __LINE__);
		goto end;
	}
	ap_iflist = calloc(1, ifnames_listsz);
	if (!ap_iflist) {
		dprintf("Err: rc: %d: calloc()\n",  __LINE__);
		goto end;
	}
	sta_iflist = calloc(1, ifnames_listsz);
	if (!sta_iflist) {
		dprintf("Err: rc: %d: calloc()\n",  __LINE__);
		goto end;
	}
#endif /* CONFIG_DRIVER_BRCM_MLO */
	filtered_iflist = calloc(1, ifnames_listsz);
	if (!filtered_iflist) {
		dprintf("Err: rc: %d: calloc()\n",  __LINE__);
		goto end;
	}
	primary_iflist = calloc(1, ifnames_listsz);
	if (!primary_iflist) {
		dprintf("Err: rc: %d: calloc()\n",  __LINE__);
		goto end;
	}
	virtual_iflist = calloc(1, ifnames_listsz);
	if (!virtual_iflist) {
		dprintf("Err: rc: %d: calloc()\n",  __LINE__);
		goto end;
	}
#ifdef CONFIG_DRIVER_BRCM_MLO
	memset(comp_primary_iflist, 0, ifnames_listsz);
	memset(ap_iflist, 0, ifnames_listsz);
	memset(sta_iflist, 0, ifnames_listsz);

	/* Iterate over each radio. Fetch the radio's secondary BSS' */
	for (idx = 0; idx < MAX_RADIO_NUM; idx++) {
		char ifname[IFNAMSIZ] = {0};
		char *next;
		foreach(ifname, radio_iflist[idx], next) {
			char nv_ifname[IFNAMSIZ] = {0};
			if (osifname_to_nvifname(ifname, nv_ifname, sizeof(nv_ifname))) {
				dprintf("Err: rc: %d: converting os ifname %s to nv ifname skip\n",
					__LINE__, ifname);
				continue;
			}

			if ((hapd_is_cap_set(nv_ifname, "mlo") == FALSE) ||
			    wl_iovar_get(nv_ifname, "mlo_unit", (void *)&link_id, sizeof(int)) ||
					(link_id == -1)) {
				dprintf("Err: %s not a part of mlo config %d\n", nv_ifname,
					__LINE__);
				continue;
			} else {
				if (link_flag & (1 << link_id)) {
					dprintf("link:%d already added\n", link_id);
				} else {
					link_count++;
					link_flag |= 1 << link_id;
				}
				if (link_id == 0) {
					memcpy(nv_ifname_map, nv_ifname, sizeof(nv_ifname));
				}
			}
		}
	}
	if ((link_count >= 2) && (nv_ifname_map[0] != '\0')) {
		/* Start MLO_IPC sync phase in Full Dongle */
		if (wl_iovar_setint(nv_ifname_map, "hwa_mlo_start", 1)) {
			dprintf("Err: setting iovar %s_hwa_mlo_start "
					"faild\n", nv_ifname);

			/* If failed try NIC mode */
			if (wl_iovar_setint(nv_ifname_map, "mlc_mlo_start", 1)) {
				dprintf("Err: setting iovar %s_mlc_mlo_start "
						"faild\n", nv_ifname);
			}
			cprintf("HWA_MLO_START CALL:%s:%d \n", __func__, __LINE__);
		} else {
			cprintf("HWA_MLO_START CALL:%s:%d \n", __func__, __LINE__);
		}
		sleep(HAPD_START_DEFER);
		/* required for non_mlo bss interfaces bring up */
		cprintf("FORCE bss_up after HWA_MLO_START CALL:%s:%d \n", __func__, __LINE__);
		system("wl --all up");
	}

#endif /* CONFIG_DRIVER_BRCM_MLO */
	for (idx = 0; idx < MAX_RADIO_NUM; idx++) {
		memset(filtered_iflist, 0, ifnames_listsz);
		memset(primary_iflist, 0, ifnames_listsz);
		memset(virtual_iflist, 0, ifnames_listsz);

		if (*radio_iflist[idx] == '\0') {
			dprintf("Info: rc: %d: radio_iflist[%d] is empty. continue\n",
					__LINE__, idx);
			continue;
		}

		hapd_wpasupp_get_filtered_ifnames_list(radio_iflist[idx],
			filtered_iflist, ifnames_listsz);
		hapd_wpasupp_get_primary_virtual_iflist(filtered_iflist, primary_iflist,
			virtual_iflist, ifnames_listsz);
		hapd_wpasupp_get_ap_sta_iflist(filtered_iflist, ap_iflist, sta_iflist,
			ifnames_listsz);

#ifdef HAPD_WDS_DRAFT
		/* Get per radio WDS ifnames list to run wpa_supplicant. */
		hapd_wpasupp_get_wds_supplicant_iflist(idx, wds_ifnames_list, wds_info_arr);
#endif /* HAPD_WDS_DRAFT */

#ifdef HAPD_WPASUPP_DBG
		printf("radio_iflist[%d]: ", idx);
		PRINT_IFLIST(radio_iflist[idx]);

		printf("filtered_iflist: ");
		PRINT_IFLIST(filtered_iflist);

		printf("primary_iflist: ");
		PRINT_IFLIST(primary_iflist);

		printf("virtual_iflist: ");
		PRINT_IFLIST(virtual_iflist);
#if (defined(HAPD_WDS_DRAFT) && defined(HAPD_WDS_DBG))
		printf("wds_ifnames_list: ");
		PRINT_IFLIST(wds_ifnames_list);
#endif /* HAPD_WDS_DRAFT && HAPD_WDS_DBG */
#endif /* HAPD_WPASUPP_DBG */

#ifdef HAPD_WDS_DRAFT
		if (wds_info_arr[idx].wds_if_count > 0) {
			wpa_supplicant_iflist =  wds_ifnames_list;
			wdsi_ptr = wds_info_arr;
		} else
#endif /* HAPD_WDS_DRAFT */
		{
			wpa_supplicant_iflist =  primary_iflist;
			wdsi_ptr = NULL;
		}

		if (link_count < 2) {
			ret = start_wpa_supplicant(idx, wpa_supplicant_iflist, wdsi_ptr);
		}
#ifdef CONFIG_DRIVER_BRCM_MLO
		rem_len = ifnames_listsz - strlen(comp_primary_iflist);
		if (rem_len > strlen(primary_iflist) + 2) {
			strncat(comp_primary_iflist, primary_iflist,
					rem_len);
			strncat(comp_primary_iflist, " ", 2);
		}
		if (link_count < 2)
#endif /* CONFIG_DRIVER_BRCM_MLO */
		{
		/*
		 * legacy hostapd call
		 */
		ret = start_hostapd(filtered_iflist, primary_iflist, virtual_iflist, 0);
		}
		sleep(2);

	} /* for each radio */
#ifdef CONFIG_DRIVER_BRCM_MLO
	printf("comp_primary_iflist: ");
	PRINT_IFLIST(comp_primary_iflist);
	printf("ap_iflist: ");
	PRINT_IFLIST(ap_iflist);
	printf("sta_iflist: ");
	PRINT_IFLIST(sta_iflist);
	if (link_count >= 2) {
		ret = start_wpa_supplicant(idx, sta_iflist, wdsi_ptr);
		if (ret == 0) {
			/* if wpa_supp successfully launched, wait before starting hostapd */
			sleep(HAPD_START_DEFER);
		}
	}

	/* TODO extend support to run single hostapd only if there are more than 2
	 * interfaces in a given MLD
	 */
	if (link_count >= 2) {
		ret = start_hostapd(ap_iflist, comp_primary_iflist, virtual_iflist, link_count);
	}

	/* Since BSS UP sync is not implemented issues are noticed when BSS goes DOWN on MLD
	 * Hence forcing the BSS UP here
	 */
	foreach(ifname, ap_iflist, next) {
		fbt_enabled = hapd_fbt_enabled(ifname);
		if (fbt_enabled) {
			break;
		}
	}
	ptr = nvram_safe_get("multiap_mode");
	if (ptr[0] != '\0') {
		map_mode = (uint16)strtoul(ptr, NULL, 0);
	}
	if ((map_mode > 0) || fbt_enabled) {
#ifdef BCA_HND_EAP
		sleep(9);
#else /* Non EAP platform */
		sleep(4);
#endif /* BCA_HND_EAP */
		cprintf("FORCE bss_up after supplicant/hostapd start:%s:%d \n", __func__, __LINE__);
		system("wl --all up");
		ENABLE_BSS_IFLIST(ap_iflist);
	}
#endif /* CONFIG_DRIVER_BRCM_MLO */

end:
#ifdef CONFIG_DRIVER_BRCM_MLO
	if (comp_primary_iflist) {
		free(comp_primary_iflist);
	}
	if (ap_iflist) {
		free(ap_iflist);
	}
	if (sta_iflist) {
		free(sta_iflist);
	}
#endif
	if (filtered_iflist) {
		free(filtered_iflist);
	}
	if (primary_iflist) {
		free(primary_iflist);
	}
	if (virtual_iflist) {
		free(virtual_iflist);
	}

#ifdef HAPD_WDS_DRAFT
	if (wds_ifnames_list) {
		free(wds_ifnames_list);
	}
#endif /* HAPD_WDS_DRAFT */

	for (idx = 0; idx < MAX_RADIO_NUM; idx++) {
		if (radio_iflist[idx]) {
			free(radio_iflist[idx]);
		}
	}

	return ret;
}

void
stop_hapd_wpasupp()
{
	stop_hostapd();
	stop_wpa_supplicant();
}

void
stop_hapd_wpasupp_per_radio(int radio_idx)
{
	stop_hostapd_per_radio(radio_idx);
	stop_wpa_supplicant_per_radio(radio_idx);
}

char *hapd_wpasupp_strncpy(char *dest, const char *src, size_t n)
{
	memcpy((char *)dest, (const char *)src, (n - 1));
	dest[n - 1] = '\0';

	return dest;
}

#ifdef HAPD_WDS
static bool
hapd_wpasupp_is_ifce_wds(const char *ifname)
{
	if (strncmp(ifname, WDS_DEV_NAME, strlen(WDS_DEV_NAME)) == 0) {
		return TRUE;
	}

	return FALSE;
}

/* check if a process(hostapd, wpa_supplicant etc) is already running by
 * peeping into the /proc directory
 */
bool
hapd_wpasupp_is_ps_running(const char *ps_name)
{
	DIR *dir;
	struct dirent *ent;
	char path[PATH_MAX] = {0}, cmd[HAPD_MAX_BUF] = {0};
	FILE *fp = NULL;
	bool ps_found = FALSE;

	if ((dir = opendir("/proc")) == NULL) {
		cprintf("Err: rc: %d: fail to open /proc\n", __LINE__);
	} else {
		while ((ent = readdir(dir)) != NULL) {
			if (!strspn(ent->d_name, "0123456789"))
				continue;

			path[0] = '\0';
			strlcat_s(path, "/proc/", sizeof(path));
			strlcat_s(path, ent->d_name, sizeof(path));
			strlcat_s(path, "/", sizeof(path));
			strlcat_s(path, "cmdline", sizeof(path));

			fp = fopen(path, "r");
			if (!fp) {
				continue;
			}

			if (fgets(cmd, sizeof(cmd), fp) != NULL) {
				if ((strstr(cmd, ps_name)) != NULL) {
					ps_found = TRUE;
					fclose(fp);
					break;
				}
			} /* fgets */
			fclose(fp);
		} /* while */
		closedir(dir);
	} /* else */

	dprintf("Info: rc: %d: %s instance is %s running\n", __LINE__, ps_name,
			((ps_found == TRUE) ? "" : "NOT"));

	return ps_found;
}

/* Add interface and enable network from wpa_cli for WDS interface.
 */
void
wpasupp_add_and_enable_network(char *ifname)
{
	FILE *fp = NULL;
	int sz = 0, ret = 0;
	unsigned long int network_id;
	char cmd[HAPD_MAX_BUF] = {0}, ctrl_if[HAPD_MIN_BUF] = {0}, buf[HAPD_MIN_BUF] = {0};
	char nv_name[HAPD_MIN_BUF] = {0}, out_buf[HAPD_MIN_BUF] = {0};
	char wl_ifname[IFNAMSIZ] = {0}; // wdsX.Y.Z -> wlX
	/* 4x shell-escape expansion; sized to fit within cmd[HAPD_MAX_BUF] after
	 * accounting for the fixed format prefix (~72 bytes).  A 63-char PSK with
	 * every character escaped yields at most 252 bytes, which fits here.
	 */
	char escaped[HAPD_MAX_BUF / 2] = {0};

	snprintf(ctrl_if, sizeof(ctrl_if), "%s/wpa_supplicant", CTRL_IF_DIR);

	dprintf("Info: rc: %d: ctrl_if: %s\n", __LINE__, ctrl_if);

	/* Add the WDS interface with its ctrl iface to wpa_supplicant */
	snprintf(cmd, sizeof(cmd), "wpa_cli -g %s interface_add %s \"\" nl80211 %s \"\" br0",
			GLOBAL_CTRL_IF, ifname, ctrl_if);
	dprintf("Info: rc: %d: %s\n", __LINE__, cmd);
	system(cmd);

	/* A regular supplicant interface can have multiple networks added/configured to it.
	 * Each network will have a unique network_id starting from 0. However, In WDS case,
	 * we restirct each WDS interface to have only one network corresponding to the WDS
	 * peer mac to connect to.
	 * List the networks on WDS interface and check if a network with network_id 0 already
	 * exists on the WDS interface
	 */
	snprintf(cmd, sizeof(cmd), "wpa_cli -i %s list_networks | grep ^0", ifname);
	dprintf("Info: rc: %d: %s\n", __LINE__, cmd);

	ret = system(cmd);

	if (ret == 0) {
		dprintf("Info: rc: %d: network 0 already exists on %s. return.\n",
				__LINE__, ifname);
		return;
	}

	/* Add network to wpa_supplicant. prints network_id on terminal.
	 * Fetch the network_id from terminal and save for subsequent use.
	 */
	snprintf(cmd, sizeof(cmd), "wpa_cli -i %s add_network", ifname);
	dprintf("Info: rc: %d: %s\n", __LINE__, cmd);

	fp = popen(cmd, "r");
	if (fp == NULL) {
		fprintf(stderr, "popen(): %s\n", strerror(errno));
		return;
	}

	while (!feof(fp)) {
		sz = sizeof(buf) - 1;
		if (fgets(buf, sz, fp)) {
			buf[strcspn(buf, "\r\n")] = 0;
		}
	}
	pclose(fp);

	network_id = strtoul(buf, NULL, 0);

	dprintf("Info: rc: %d: network_id %lu\n", __LINE__, network_id);

	/* convert ifname wdsX.Y.Z to corresponing primary wl ifname of form wlX.
	 * wlX ifname is passed as 1st arg of key_mgmt functions invoked below.
	 */
	if (hapd_wpasupp_get_primary_ifce(ifname, wl_ifname, sizeof(wl_ifname)) < 0) {
		dprintf("Err: rc: %d: converting WDS ifname %s into wl ifname\n", __LINE__, ifname);
		return;
	}

	snprintf(nv_name, sizeof(nv_name), "%s_ssid", wl_ifname);
	bzero(escaped, sizeof(escaped));
	wl_wlif_shell_escape(nvram_safe_get(nv_name), escaped, sizeof(escaped));
	if (strlen(escaped) >= sizeof(escaped) - 1) {
		dprintf("Err: rc: %d: escaped SSID overran buffer for %s on %s, aborting\n",
				__LINE__, nv_name, ifname);
		return;
	}
	snprintf(cmd, sizeof(cmd), "wpa_cli -i %s set_network %lu ssid \'\"%s\"\'",
			ifname, network_id, escaped);
	dprintf("Info: rc: %d: %s\n", __LINE__, cmd);
	system(cmd);

	wpa_supp_key_mgmt_conv_fn(wl_ifname, "akm", NULL, out_buf, sizeof(out_buf));
	snprintf(cmd, sizeof(cmd), "wpa_cli -i %s set_network %lu key_mgmt %s",
			ifname, network_id, out_buf);
	dprintf("Info: rc: %d: %s\n", __LINE__, cmd);
	system(cmd);

	snprintf(nv_name, sizeof(nv_name), "%s_wpa_psk", wl_ifname);
	bzero(escaped, sizeof(escaped));
	wl_wlif_shell_escape(nvram_safe_get(nv_name), escaped, sizeof(escaped));
	if (strlen(escaped) >= sizeof(escaped) - 1) {
		dprintf("Err: rc: %d: escaped PSK overran buffer for %s on %s, aborting\n",
				__LINE__, nv_name, ifname);
		return;
	}
	snprintf(cmd, sizeof(cmd), "wpa_cli -i %s set_network %lu psk \'\"%s\"\'",
			ifname, network_id, escaped);
	dprintf("Info: rc: %d: %s\n", __LINE__, cmd);
	system(cmd);

	wpa_supp_key_mgmt_conv_fn(wl_ifname, "crypto", NULL, out_buf, sizeof(out_buf));
	snprintf(cmd, sizeof(cmd), "wpa_cli -i %s set_network %lu pairwise %s",
			ifname, network_id, out_buf);
	dprintf("Info: rc: %d: %s\n", __LINE__, cmd);
	system(cmd);

	/* Broadcom WDS is propeitary. So the Group Cipher Suite is NONE for WDS.
	 * The IE field is filled with BCM OUI.
	 * Hence, the below command fails which tries to set Group Cipher SUITE as AES.
	 * snprintf(cmd, sizeof(cmd), "wpa_cli -i %s set_network 0 group AES", ifname);
	 * dprintf("Info: rc: %d: %s\n", __LINE__, cmd);
	 * system(cmd);
	 */

	wpa_supp_key_mgmt_conv_fn(wl_ifname, "proto", NULL, out_buf, sizeof(out_buf));
	snprintf(cmd, sizeof(cmd), "wpa_cli -i %s set_network %lu proto %s",
			ifname, network_id, out_buf);
	dprintf("Info: rc: %d: %s\n", __LINE__, cmd);
	system(cmd);

	/* enable network */
	snprintf(cmd, sizeof(cmd), "wpa_cli -i %s enable_network %lu",
			ifname, network_id);
	dprintf("Info: rc: %d: %s\n", __LINE__, cmd);
	system(cmd);
} /* wlevet_enable_network */

/* get mac address of the passed interface in binary form
 */
static int
hapd_wpasupp_get_mac_addr(char *ifname, unsigned char self_mac[])
{
	char wl_ifname[IFNAMSIZ] = {0}; // wdsX.Y.Z -> wlX
	char nv_name[HAPD_MAX_BUF] = {0};
	char *self_mac_str = NULL;

	/* convert ifname wdsX.X.Y to corresponing primary wl ifname of form wlX, which
	 * is used to get MAC address from nvram
	 */
	if (hapd_wpasupp_get_primary_ifce(ifname, wl_ifname, sizeof(wl_ifname)) < 0) {
		dprintf("Err: rc: %d: converting WDS ifname %s into wl ifname\n", __LINE__, ifname);
		return -1;
	}

	snprintf(nv_name, sizeof(nv_name), "%s_hwaddr", wl_ifname);

	self_mac_str = nvram_safe_get(nv_name);

	if (self_mac_str[0] == '\0') {
		dprintf("Err: rc: %d: MAC address not found for %s\n", __LINE__, wl_ifname);
		return -1;
	}

	if (!ether_atoe(self_mac_str, self_mac)) {
		dprintf("Err: rc: %d: ether_atoe() failed for mac (%s)\n", __LINE__, self_mac_str);
		return -1;
	}

	return 0;
}

/* get WDS role by comparing self mac address with WDS peer's mac address.
 * return role as AUTHENTICATOR if self_wds_mac > peer_wds_mac, else SUPPLICANT.
 */
static int
hapd_wpasupp_get_wds_wpa_role(char *ifname, struct ether_addr wds_peer_ea)
{
	unsigned char self_mac[ETHER_ADDR_LEN] = {0};
	char wds_peer_mac_str[ETHER_ADDR_STR_LEN] = {0};
	int role = WDS_WPA_ROLE_ERR;
	int ret = -1;

	if (ifname == NULL) {
		dprintf("Err: rc: %d: NULL ifname.\n", __LINE__);
		return ret;
	}

	ether_etoa((unsigned char *)wds_peer_ea.octet, wds_peer_mac_str);

	if ((hapd_wpasupp_get_mac_addr(ifname, self_mac)) == -1) {
		dprintf("Err: rc: %d: error getting mac_addr.\n", __LINE__);
		return ret;
	}

	ret = memcmp(self_mac, &(wds_peer_ea.octet), ETHER_ADDR_LEN);

	/* Comapre MAC addresses to decide role of WDS ifce */
	if (ret > 0) {
		dprintf("Info: rc: %d: authenticator.\n", __LINE__);
		role = WDS_WPA_ROLE_AUTH;
	} else if (ret < 0) { /* SUPPLICANT */
		dprintf("Info: rc: %d: supplicant.\n", __LINE__);
		role = WDS_WPA_ROLE_SUP;
	} else {
		dprintf("Err: rc: %d: same mac address comparison.\n", __LINE__);
		role = WDS_WPA_ROLE_ERR;
	}

	return role;
}

void
hapd_wpasupp_wds_hndlr(const char *pkt)
{
	bool ret = FALSE;
	bcm_event_t *dpkt = NULL;
	int  event_type = -1;
	char ifname[IFNAMSIZ] = {0}; // For WDS, ifname is of form wdsx.y.z
	char cmd[HAPD_MIN_BUF] = {0};
	int cmd_size = sizeof(cmd);
	int len = 0;

	if (pkt == NULL) {
		dprintf("Err: rc: %d: pkt NULL.return\n", __LINE__);
		return;
	}

	/* driver event is prepended with interface name on which the event is generated.
	 * copy interface name.
	 */
	hapd_wpasupp_strncpy(ifname, pkt, IFNAMSIZ);
	dprintf("Info: wps_pbcd: %d: ifname: %s\n", __LINE__, ifname);

	/* check if the driver event is generated on WDS interface */
	if (hapd_wpasupp_is_ifce_wds(ifname) == FALSE) {
		dprintf("Info: rc: %d: Non WDS interface %s.\n", __LINE__, ifname);
		return;
	}

	dpkt = (bcm_event_t *)(pkt + IFNAMSIZ);

	event_type = ntohl(dpkt->event.event_type);

	if (event_type != WLC_E_LINK) {
		dprintf("Info: rc: %d:  event_type: %d\n", __LINE__, event_type);
		return;
	}

	if ((hapd_wpasupp_get_wds_wpa_role(ifname, dpkt->event.addr)) != WDS_WPA_ROLE_SUP) {
		dprintf("Info: not a supplicant.\n");
		return;
	}

	/* check if supplicant is already running */
	ret = hapd_wpasupp_is_ps_running(SUPPLICANT_NAME);

	if (ret == FALSE) {
		dprintf("Info: rc: %d: start wpa_supplicant with global cntrl iface.\n", __LINE__);
		len = snprintf(cmd, sizeof(cmd), "wpa_supplicant -Dnl80211 -b br0 -g %s -B",
			GLOBAL_CTRL_IF);
		cmd_size -= len;
		if (is_wpasupp_dbg_enabled()) {
			if (append_wpasupp_dbg_cmd(cmd, ifname, &cmd_size) < 0) {
				return;
			}
		}
		/* start wpa_supplicant on global cntrl interface */
		dprintf("Info: rc: %d: %s\n", __LINE__, cmd);
		system(cmd);
	} else {
		dprintf("Info: rc: %d: wpa_supplicant already running with global cntrl iface %s\n",
				__LINE__, GLOBAL_CTRL_IF);
	}

	wpasupp_add_and_enable_network(ifname);
}
#endif /*  HAPD_WDS */

static int
get_hostapd_wpasupp_pid(int radio_idx, pid_t *pid, char *proc_name, int proc_name_sz)
{
	DIR *dir;
	struct dirent *ent;
	char path[PATH_MAX];
	FILE *fp = NULL;
	char *pStr = NULL, *pStrTmp = NULL;
	char cmdline[HAPD_MAX_BUF] = {0};
	bool bFound = FALSE;
	char nvi_ifname[IFNAMSIZ];

	if (radio_idx != -1)
		snprintf(nvi_ifname, sizeof(nvi_ifname), "wl%d", radio_idx);

	dir = opendir("/proc");
	if (dir == NULL) {
		cprintf("Err: %s fail to open /proc\n", __FUNCTION__);
		return -1;
	}

	/* loops over all dir entries in /proc */
	while (NULL != (ent = readdir(dir))) {
		/* proceed only when dir name is a number, i.e., pid */
		if (strlen(ent->d_name) != strspn(ent->d_name, "0123456789"))
			continue;

		/* open file /proc/<pid>/cmdline */
		snprintf(path, sizeof(path), "/proc/%s/cmdline", ent->d_name);
		fp = fopen(path, "r");
		if (!fp) {
			continue;
		}

		/* read from the file /proc/<pid>/cmdline */
		memset(cmdline, '\0', sizeof(cmdline));
		if (fgets(cmdline, sizeof(cmdline), fp) != NULL) {
			/* go further only if the process name is 'hostapd/wpa_supplicant' */
			if (strncmp(cmdline, proc_name, proc_name_sz)) {
				fclose(fp);
				continue;
			}

			if (radio_idx == -1) {
				*pid = atoi(ent->d_name);
				fclose(fp);
				bFound = TRUE;
				break;
			}

			pStr = cmdline;

			/*
			 * cmdline holds command-line arguments of process seperated by
			 * null byte '\0', loop on each argument here.
			 */
			while (TRUE) {
				if ((pStr >= (cmdline + sizeof(cmdline))) || (*pStr == '\0'))
					break;

				/* keep skipping to the next argument till the one for
				 * hostapd config filename.
				 */
				if (!strstr(pStr, ".conf")) {
					pStr += strlen(pStr);
					/* skip '\0' */
					++pStr;
				}
				else {
					/* proceed if config filename has wl<radio_num> in it */
					pStrTmp = strstr(pStr, nvi_ifname);
					if (!pStrTmp)
						break;
					pStr = pStrTmp + strlen(nvi_ifname);
					/*
					 * hostapd config filename is wlx_hapd.conf or
					 * wlx.y_hapd.conf, pStr points to the character after
					 * wl<radio_num> must be a '.' or '_'
					 */
					if (*pStr == '.' || *pStr == '_') {
						bFound = TRUE;
						*pid = atoi(ent->d_name);
					}
					break;
				}
			}
		}
		fclose(fp);
		if (bFound)
			break;
	}
	closedir(dir);
	return bFound ? BCME_OK : BCME_ERROR;
}
#endif	/* CONFIG_HOSTAPD */
