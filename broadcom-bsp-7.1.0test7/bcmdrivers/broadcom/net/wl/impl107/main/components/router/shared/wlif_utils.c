/*
 * Wireless interface translation utility functions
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
 * $Id: wlif_utils.c 874915 2026-06-23 14:19:38Z $
 */

#include <typedefs.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <errno.h>
#include <unistd.h>
#include <pthread.h>
#include <signal.h>
#include <assert.h>
#include <ctype.h>
#include <md5.h>
#include <sys/socket.h>
#include <netinet/in.h>
#include <arpa/inet.h>
#include <bcmparams.h>
#include <bcmtimer.h>
#include <bcmnvram.h>
#include <bcmutils.h>
#include <bcmendian.h>
#include <netconf.h>
#include <nvparse.h>
#include <shutils.h>
#include <wlutils.h>
#include <common_utils.h>
#include <wlif_utils.h>
#include "bcmstdlib_s.h"
#ifdef BCA_HNDROUTER
#include <sys/types.h>
#include <sys/stat.h>
#include <fcntl.h>
#include <sys/ioctl.h>
#include <board.h>
#endif	/* BCA_HNDROUTER */
#include <wpsdefs.h>

#ifndef MAXBSS
#define MAXBSS		128	/* max # available networks */
#endif /* MAXBSS */

#ifndef MAX_NVPARSE
#define MAX_NVPARSE 255
#endif

#ifndef ARRAYSIZE
#define ARRAYSIZE(a) (sizeof(a) / sizeof(a[0]))
#endif /* ARRAYSIZE */

#define WLIF_MIN_BUF		128
#define	WLIF_BUF_512		512
#define WLIF_DUMP_BUF_LEN	8 * 1024
#define WLIF_MAP_BHSTA_NVVAL	0x4
#define WLIF_SCAN_TRY_COUNT	4
#define HAPD_WPA2_PSK_HEXLEN		64	/* 32 bytes hex-digit PSK */
#define HAPD_PASSPH_MIN_LEN		8	/* passphrase min length */
#define HAPD_PASSPH_MAX_LEN		63	/* passphrase max length */
/* sleep duration in seconds before fetching scanresults */
#define WLIF_SCAN_WAIT		5
#define WLIF_SCAN_WAIT_6G	10

#define WLIFU_MAX_LEN_LAN_IFNAMES	512
#define WLIFU_MAX_LEN_LAN_IFNAME	64
#define WLIFU_MAX_LEN_WAN_IFNAMES	64
#define WLIFU_MAX_LEN_WAN_IFNAME	64

/* IOCTL swapping mode for Big Endian host with Little Endian dongle.  Default to off */
/* The below macros handle endian mis-matches between wl utility and wl driver. */
bool g_swap = FALSE;
#define htod64(i) (g_swap?bcmswap64(i):(uint64)(i))
#define htod32(i) (g_swap?bcmswap32(i):(uint32)(i))
#define htod16(i) (g_swap?bcmswap16(i):(uint16)(i))
#define dtoh64(i) (g_swap?bcmswap64(i):(uint64)(i))
#define dtoh32(i) (g_swap?bcmswap32(i):(uint32)(i))
#define dtoh16(i) (g_swap?bcmswap16(i):(uint16)(i))
#define htodchanspec(i) (g_swap?htod16(i):i)
#define dtohchanspec(i) (g_swap?dtoh16(i):i)
#define htodenum(i) (g_swap?((sizeof(i) == 4) ? htod32(i) : ((sizeof(i) == 2) ? htod16(i) : i)):i)
#define dtohenum(i) (g_swap?((sizeof(i) == 4) ? dtoh32(i) : ((sizeof(i) == 2) ? htod16(i) : i)):i)

/* From wlc_rate.[ch] */
#define MCS_TABLE_SIZE		33

#define WLIFU_MLO_INVALID	-1	/* Invalid Link ID */
#define WLIFU_MLO_MAP_LINKID	0	/* Link ID of Main AP */

#define WPA_PSK_FLAG_IS_WPASUPP			(0)
#define WPA_PSK_FLAG_IS_HAPD			(1 << 0)
#define WPA_PSK_FLAG_IS_SAE_ONLY		(1 << 1)

// Security type
#define	WPA_SUPP_SEC_OPEN_OR_WEP	"NONE"	// Open Security or WEP
#define	WPA_SUPP_SEC_WPA		"WPA"	// IEEE 802.11i/D3.0
#define WPA_SUPP_SEC_WPA2		"WPA2"  // Full  IEEE 802.11i/RSN

#define WPA_SUPP_PROTO_WPA		"WPA"   // WPA/IEEE 802.11i/D3.0
#define WPA_SUPP_PROTO_RSN		"RSN"   // WPA2/IEEE 802.11i

/* nvram lan_ifname/wan_ifname cache */
static int nv_first = 0;
char nv_lan_ifnames[WLIFU_MAX_NO_BRIDGE][WLIFU_MAX_LEN_LAN_IFNAMES];
char nv_lan_ifname[WLIFU_MAX_NO_BRIDGE][WLIFU_MAX_LEN_LAN_IFNAME];
char nv_wan_ifnames[WLIFU_MAX_LEN_WAN_IFNAMES];
char nv_wan_ifname[WLIFU_MAX_LEN_WAN_IFNAMES];

int
get_wlname_by_mac(unsigned char *mac, char *wlname)
{
	char eabuf[18];
	char tmptr[] = "wlXXXXX_hwaddr_";
	char *wl_hw;
	int i, j;

	ether_etoa(mac, eabuf);
	/* find out the wl name from mac */
	for (i = 0; i < MAX_NVPARSE; i++) {
		sprintf(wlname, "wl%d", i);
		sprintf(tmptr, "wl%d_hwaddr", i);
		wl_hw = nvram_get(tmptr);
		if (wl_hw) {
			if (!strncasecmp(wl_hw, eabuf, sizeof(eabuf)))
				return 0;
		}

		for (j = 1; j < WL_MAXBSSCFG; j++) {
			sprintf(wlname, "wl%d.%d", i, j);
			sprintf(tmptr, "wl%d.%d_hwaddr", i, j);
			wl_hw = nvram_get(tmptr);
			if (wl_hw) {
				if (!strncasecmp(wl_hw, eabuf, sizeof(eabuf)))
					return 0;
			}
		}
	}

	return -1;
}

bool
wl_wlif_is_psta(char *ifname)
{
	int32 psta = FALSE;

#ifndef PSTA
	/* PSTA not defined */
	return psta;
#else

	if (wl_probe(ifname) < 0)
		return FALSE;

	if (wl_iovar_getint(ifname, "psta_if", &psta) < 0)
		return FALSE;

	return psta ? TRUE : FALSE;
#endif /* !PSTA */
}

bool
wl_wlif_is_dwds(char *ifname)
{
	int32 wds_type = FALSE;

	if (wl_probe(ifname) < 0)
		return FALSE;

	return (!wl_iovar_getint(ifname, "wds_type", &wds_type) && wds_type == WL_WDSIFTYPE_DWDS);
}

bool
wl_wlif_is_wet_ap(char *ifname)
{
	int wet = 0, ap = 0;

#ifdef __CONFIG_DHDAP__
	if (!dhd_probe(ifname)) {
		wl_iovar_getint(ifname, "wet_enab", &wet);
	} else
#endif /* __CONFIG_DHDAP__ */
	{
		wl_iovar_getint(ifname, "wet", &wet);
	}

	if (wl_probe(ifname) < 0)
		return FALSE;

	wl_iovar_getint(ifname, "ap", &ap);

	return (wet && ap);
}

void get_ifname_by_wlmac_prep(void)
{
	int i;
	char if_name[16], if_names[16];

	memset(nv_lan_ifnames, 0, sizeof(nv_lan_ifnames));
	memset(nv_lan_ifname, 0, sizeof(nv_lan_ifname));
	memset(nv_wan_ifnames, 0, sizeof(nv_wan_ifnames));
	memset(nv_wan_ifname, 0, sizeof(nv_wan_ifname));

	for (i = 0; i < WLIFU_MAX_NO_BRIDGE; i++) {
		if (i == 0) {
			snprintf(if_names, sizeof(if_names), "lan_ifnames");
			snprintf(if_name, sizeof(if_name), "lan_ifname");
		}
		else {
			snprintf(if_names, sizeof(if_names), "lan%d_ifnames", i);
			snprintf(if_name, sizeof(if_name), "lan%d_ifname", i);
		}

		strlcpy(nv_lan_ifnames[i], nvram_safe_get(if_names), WLIFU_MAX_LEN_LAN_IFNAMES);
		strlcpy(nv_lan_ifname[i], nvram_safe_get(if_name), WLIFU_MAX_LEN_LAN_IFNAME);
	}
	strlcpy(nv_wan_ifnames, nvram_safe_get("wan_ifnames"), WLIFU_MAX_LEN_WAN_IFNAMES);
	strlcpy(nv_wan_ifname, nvram_safe_get("wan0_ifname"), WLIFU_MAX_LEN_WAN_IFNAME);
	return;
}

/*
 * Get LAN or WAN ifname by wl mac
 * NOTE: We pass ifname in case of same mac in vifs (like URE TR mode)
 */
char *
get_ifname_by_wlmac(unsigned char *mac, char *name)
{
	char nv_name[16], os_name[16];
	char *ifnames, *ifname;
	int i;

	if (!nv_first) {
		nv_first = 1;
		get_ifname_by_wlmac_prep();
	}

	/*
	  * In case of URE mode, wl0.1 and wl0 have same mac,
	  * we need extra identity (name).
	  */
	if (name && !strncmp(name, "wl", 2))
		snprintf(nv_name, sizeof(nv_name), "%s", name);
	else if (get_wlname_by_mac(mac, nv_name))
		return 0;

	if (nvifname_to_osifname(nv_name, os_name, sizeof(os_name)) < 0)
		return 0;

	if (osifname_to_nvifname(os_name, nv_name, sizeof(nv_name)) < 0)
		return 0;

	/* find for lan */
	for (i = 0; i < WLIFU_MAX_NO_BRIDGE; i++) {

		ifnames = nv_lan_ifnames[i];
		ifname = nv_lan_ifname[i];
		if (ifname[0]) {
			/* the name in ifnames may nvifname or osifname */
			if (find_in_list(ifnames, nv_name) ||
				find_in_list(ifnames, os_name))
				return ifname;
		}
	}

	/* find for wan  */
	ifnames = nv_wan_ifnames;
	ifname = nv_wan_ifname;
	/* the name in ifnames may nvifname or osifname */
	if (find_in_list(ifnames, nv_name) ||
	    find_in_list(ifnames, os_name))
		return ifname;

	return 0;
}

#define CHECK_NAS(mode) ((mode) & (WPA_AUTH_UNSPECIFIED | WPA_AUTH_PSK | \
				   WPA2_AUTH_UNSPECIFIED | WPA2_AUTH_PSK | WPA2_AUTH_FT))
#define CHECK_PSK(mode) ((mode) & (WPA_AUTH_PSK | WPA2_AUTH_PSK | WPA2_AUTH_FT))
#define CHECK_RADIUS(mode) ((mode) & (WPA_AUTH_UNSPECIFIED | WLIFU_AUTH_RADIUS | \
				      WPA2_AUTH_UNSPECIFIED))

/* Get wireless security setting by interface name */
int
get_wsec(wsec_info_t *info, unsigned char *mac, char *osifname)
{
	int i, unit, wds = 0, wds_wsec = 0;
	char nv_name[16], os_name[16], wl_prefix[16], comb[32], key[8];
	char wds_role[8], wds_ssid[48] = {0}, wds_psk[80], wds_akms[16], wds_crypto[16],
	        remote[ETHER_ADDR_LEN];
	char akm[16], *akms, *akmnext, *value, *infra;

	if (info == NULL || mac == NULL)
		return WLIFU_ERR_INVALID_PARAMETER;

	if (nvifname_to_osifname(osifname, os_name, sizeof(os_name))) {
		if (get_wlname_by_mac(mac, nv_name))
			return WLIFU_ERR_INVALID_PARAMETER;
		else if (nvifname_to_osifname(nv_name, os_name, sizeof(os_name)))
			return WLIFU_ERR_INVALID_PARAMETER;
	}
	else if (osifname_to_nvifname(os_name, nv_name, sizeof(nv_name)))
			return WLIFU_ERR_INVALID_PARAMETER;

	/* check if i/f exists and retrieve the i/f index */
	if (wl_probe(os_name) ||
		wl_ioctl(os_name, WLC_GET_INSTANCE, &unit, sizeof(unit)))
		return WLIFU_ERR_NOT_WL_INTERFACE;

	/* get wl_prefix.
	 *
	 * Due to DWDS and WDS may be enabled at the same time,
	 * checking whether this is WDS interface in order to
	 * get per WDS interface security settings from NVRAM.
	 */
	if (strstr(os_name, "wds") && (wl_wlif_is_dwds(os_name) == FALSE)) {
		/* the wireless interface must be configured to run NAS */
		snprintf(wl_prefix, sizeof(wl_prefix), "wl%d", unit);
		wds = 1;
	}
	else if (wl_wlif_is_psta(os_name))
		snprintf(wl_prefix, sizeof(wl_prefix), "wl%d", unit);
	else if (osifname_to_nvifname(os_name, wl_prefix, sizeof(wl_prefix)))
		return WLIFU_ERR_INVALID_PARAMETER;

	strlcat_s(wl_prefix, "_", sizeof(wl_prefix));
	memset(info, 0, sizeof(wsec_info_t));

	/* get wds setting */
	if (wds) {
		/* remote address */
		if (wl_ioctl(os_name, WLC_WDS_GET_REMOTE_HWADDR, remote, ETHER_ADDR_LEN))
			return WLIFU_ERR_WL_REMOTE_HWADDR;
		memcpy(info->remote, remote, ETHER_ADDR_LEN);

		/* get per wds settings */
		for (i = 0; i < MAX_NVPARSE; i ++) {
			char macaddr[18];
			uint8 ea[ETHER_ADDR_LEN];

			if (get_wds_wsec(unit, i, macaddr, wds_role, wds_crypto, wds_akms, wds_ssid,
			                 wds_psk) &&
			    ((ether_atoe(macaddr, ea) && !bcmp(ea, remote, ETHER_ADDR_LEN)) ||
			     ((mac[0] == '*') && (mac[1] == '\0')))) {
			     /* found wds settings */
			     wds_wsec = 1;
			     break;
			}
		}
	}

	/* interface unit */
	info->unit = unit;
	/* interface os name */
	strlcpy(info->osifname, os_name, sizeof(info->osifname));
	/* interface address */
	memcpy(info->ea, mac, ETHER_ADDR_LEN);
	/* ssid */
	if (wds && wds_wsec) {
		memcpy(info->ssid, wds_ssid, sizeof(info->ssid));
		info->ssid[MAX_SSID_LEN] = '\0';
	} else {
		value = nvram_safe_get(strcat_r_s(wl_prefix, "ssid", comb, sizeof(comb)));
		strlcpy(info->ssid, value, sizeof(info->ssid));
	}
	/* auth */
	if (nvram_match(strcat_r_s(wl_prefix, "auth", comb, sizeof(comb)), "1"))
		info->auth = 1;
	/* nas auth mode */
	value = nvram_safe_get(strcat_r_s(wl_prefix, "auth_mode", comb, sizeof(comb)));
	info->akm = !strcmp(value, "radius") ? WLIFU_AUTH_RADIUS : 0;
	if (wds && wds_wsec)
		akms = wds_akms;
	else
		akms = nvram_safe_get(strcat_r_s(wl_prefix, "akm", comb, sizeof(comb)));
	foreach(akm, akms, akmnext) {
		if (!strcmp(akm, "wpa"))
			info->akm |= WPA_AUTH_UNSPECIFIED;
		if (!strcmp(akm, "psk"))
			info->akm |= WPA_AUTH_PSK;
		if (!strcmp(akm, "wpa2"))
			info->akm |= WPA2_AUTH_UNSPECIFIED;
		if (!strcmp(akm, "psk2"))
			info->akm |= WPA2_AUTH_PSK;
		if (!strcmp(akm, "psk2ft"))
			info->akm |= WPA2_AUTH_PSK | WPA2_AUTH_FT;
	}
	/* wsec encryption */
	value = nvram_safe_get(strcat_r_s(wl_prefix, "wep", comb, sizeof(comb)));
	info->wsec = !strcmp(value, "enabled") ? WEP_ENABLED : 0;
	if (wds && wds_wsec)
		value = wds_crypto;
	else
		value = nvram_safe_get(strcat_r_s(wl_prefix, "crypto", comb, sizeof(comb)));
	if (CHECK_NAS(info->akm)) {
		if (!strcmp(value, "tkip"))
			info->wsec |= TKIP_ENABLED;
		else if (!strcmp(value, "aes"))
			info->wsec |= AES_ENABLED;
		else if (!strcmp(value, "tkip+aes"))
			info->wsec |= TKIP_ENABLED|AES_ENABLED;
	}
	/* nas role setting, may overwrite later in wds case */
	value = nvram_safe_get(strcat_r_s(wl_prefix, "mode", comb, sizeof(comb)));
	infra = nvram_safe_get(strcat_r_s(wl_prefix, "infra", comb, sizeof(comb)));
	if (!strcmp(value, "ap")) {
		info->flags |= WLIFU_WSEC_AUTH;
	}
	else if (!strcmp(value, "sta") || !strcmp(value, "wet") ||
	         !strcmp(value, "psr") || !strcmp(value, "psta")) {
		if (!strcmp(infra, "0")) {
			/* IBSS, so we must act as Authenticator and Supplicant */
			info->flags |= WLIFU_WSEC_AUTH;
			info->flags |= WLIFU_WSEC_SUPPL;
			/* Adhoc Mode */
			info->ibss = TRUE;
		}
		else {
			info->flags |= WLIFU_WSEC_SUPPL;
		}
	}
	else if (!strcmp(value, "wds")) {
		;
	}
	else {
		/* Unsupported network mode */
		return WLIFU_ERR_NOT_SUPPORT_MODE;
	}
	/* overwrite flags */
	if (wds) {
		char buf[32];
		unsigned char *ptr, lrole;

		/* did not find WDS link configuration, use wireless' */
		if (!wds_wsec)
			strlcpy(wds_role, "auto", sizeof(wds_role));

		/* get right role */
		if (!strcmp(wds_role, "sup"))
			lrole = WL_WDS_WPA_ROLE_SUP;
		else if (!strcmp(wds_role, "auth"))
			lrole = WL_WDS_WPA_ROLE_AUTH;
		else /* if (!strcmp(wds_role, "auto")) */
			lrole = WL_WDS_WPA_ROLE_AUTO;

		strlcpy(buf, "wds_wpa_role", sizeof(buf));
		ptr = (unsigned char *)buf + strlen(buf) + 1;
		bcopy(info->remote, ptr, ETHER_ADDR_LEN);
		ptr[ETHER_ADDR_LEN] = lrole;
		if (wl_ioctl(os_name, WLC_SET_VAR, buf, sizeof(buf)))
			return WLIFU_ERR_WL_WPA_ROLE;
		else if (wl_ioctl(os_name, WLC_GET_VAR, buf, sizeof(buf)))
			return WLIFU_ERR_WL_WPA_ROLE;
		lrole = *buf;

		/* overwrite these flags */
		info->flags = WLIFU_WSEC_WDS;
		if (lrole == WL_WDS_WPA_ROLE_SUP) {
			info->flags |= WLIFU_WSEC_SUPPL;
		}
		else if (lrole == WL_WDS_WPA_ROLE_AUTH) {
			info->flags |= WLIFU_WSEC_AUTH;
		}
		else {
			/* unable to determine WPA role */
			return WLIFU_ERR_WL_WPA_ROLE;
		}
	}
	/* user-supplied psk passphrase */
	if (CHECK_PSK(info->akm)) {
		if (wds && wds_wsec) {
			strlcpy((char *)info->psk, wds_psk, sizeof(info->psk));
		}
		else {
			value = nvram_safe_get(strcat_r_s(wl_prefix, "wpa_psk", comb,
				sizeof(comb)));
			strlcpy((char *)info->psk, value, sizeof(info->psk));
		}
	}
	/* user-supplied radius server secret */
	if (CHECK_RADIUS(info->akm)) {
		info->secret = nvram_safe_get(strcat_r_s(wl_prefix, "radius_key", comb,
			sizeof(comb)));
	}
	/* AP specific settings */
	value = nvram_safe_get(strcat_r_s(wl_prefix, "mode", comb, sizeof(comb)));
	if (!strcmp(value, "ap")) {
		/* gtk rekey interval */
		if (CHECK_NAS(info->akm)) {
			value = nvram_safe_get(strcat_r_s(wl_prefix, "wpa_gtk_rekey", comb,
				sizeof(comb)));
			info->gtk_rekey_secs = (int)strtoul(value, NULL, 0);
		}
		/* wep key */
		if (info->wsec & WEP_ENABLED) {
			/* key index */
			value = nvram_safe_get(strcat_r_s(wl_prefix, "key", comb, sizeof(comb)));
			info->wep_index = (int)strtoul(value, NULL, 0);
			/* key */
			snprintf(key, sizeof(key), "key%s",
				nvram_safe_get(strcat_r_s(wl_prefix, "key", comb, sizeof(comb))));
			info->wep_key = nvram_safe_get(strcat_r_s(wl_prefix, key, comb,
				sizeof(comb)));
		}
		/* radius server host/port */
		if (CHECK_RADIUS(info->akm)) {
			/* update radius server address */
			info->radius_addr = nvram_safe_get(strcat_r_s(wl_prefix, "radius_ipaddr",
				comb, sizeof(comb)));
			value = nvram_safe_get(strcat_r_s(wl_prefix, "radius_port", comb,
				sizeof(comb)));
			info->radius_port = htons((int)strtoul(value, NULL, 0));
			/* 802.1x session timeout/pmk cache duration */
			value = nvram_safe_get(strcat_r_s(wl_prefix, "net_reauth", comb,
				sizeof(comb)));
			info->ssn_to = (int)strtoul(value, NULL, 0);
		}
	}
	/* preauth */
	value = nvram_safe_get(strcat_r_s(wl_prefix, "preauth", comb, sizeof(comb)));
	info->preauth = (int)strtoul(value, NULL, 0);

	/* verbose */
	value = nvram_safe_get(strcat_r_s(wl_prefix, "nas_dbg", comb, sizeof(comb)));
	info->debug = (int)strtoul(value, NULL, 0);

	/* get mfp setting */
	info->mfp = atoi(nvram_safe_get(strcat_r_s(wl_prefix, "mfp", comb, sizeof(comb))));

	return WLIFU_WSEC_SUCCESS;
}

/* get the Max NSS */
int
wl_wlif_get_max_nss(wl_bss_info_t *bi_in)
{
	int i = 0, mcs_idx = 0;
	int mcs = 0, isht = 0;
	int nss = 0;
	wl_bss_info_v109_1_t *bi = (wl_bss_info_v109_1_t *)bi_in;

	if (dtoh32(bi->version) != LEGACY_WL_BSS_INFO_VERSION && (bi->n_cap || bi->he_cap)) {
		if (bi->he_cap) {
			uint mcs_cap = 0;

			for (i = 1; i <= HE_CAP_MCS_MAP_NSS_MAX; i++) {
				mcs_cap = HE_CAP_MAX_MCS_NSS_GET_MCS(i,
					dtoh16(bi->he_sup_bw80_tx_mcs));
				if (mcs_cap != HE_CAP_MAX_MCS_NONE) {
					nss++; /* Calculate the number of streams */
				}
			}
			if (nss) {
				return nss;
			}
		}
		if (bi->vht_cap) {
			uint mcs_cap = 0;

			for (i = 1; i <= VHT_CAP_MCS_MAP_NSS_MAX; i++) {
				mcs_cap = VHT_MCS_MAP_GET_MCS_PER_SS(i,
					dtoh16(bi->vht_txmcsmap));
				if (mcs_cap != VHT_CAP_MCS_MAP_NONE) {
					nss++; /* Calculate the number of streams */
				}
			}

			if (nss) {
				return nss;
			}
		}

		/* For 802.11n networks, use MCS table */
		for (mcs_idx = 0; mcs_idx < (MCSSET_LEN * 8); mcs_idx++) {
			if (isset(bi->basic_mcs, mcs_idx) && mcs_idx < MCS_TABLE_SIZE) {
				mcs = mcs_idx;
				isht = 1;
			}
		}

		if (isht) {
			int nss = 0;

			if (mcs > 32) {
				printf("MCS is Out of range \n");
			} else if (mcs == 32) {
				nss = 1;
			} else {
				nss = 1 + (mcs / 8);
			}

			return nss;
		}
	}

	return nss;
}

#ifdef __CONFIG_RSDB__
int
wl_wlif_get_rsdb_mode()
{
	char *mode;
	int rsdb_mode = WLIF_RSDB_MODE_2X2; /* default rsdb_mode is mimo */

	mode = nvram_get("rsdb_mode");
	if (mode)
		rsdb_mode = atoi(mode);
	return rsdb_mode;
}
#endif /* __CONFIG_RSDB__ */

/* Generic utility function to check for a known capability */
int
wl_wlif_get_chip_cap(char *ifname, char *cap)
{
	char caps[WLC_IOCTL_MEDLEN], var[WLC_IOCTL_SMLEN], *next;

	if (wl_iovar_get(ifname, "cap", (void *)caps, sizeof(caps)) != BCME_OK)
		return FALSE;

	foreach(var, caps, next) {
		if (strncmp(var, cap, sizeof(var)) == 0)
			return TRUE;
	}

	return FALSE;
}

int
get_bridge_by_ifname(char* ifname, char** brname)
{
	char name[IFNAMSIZ] = {0}, *next = NULL;
	char nv_name[16] = {0};
	char *br_ifnames = NULL;
	int i, found = 0;

	/* Search in LAN network */
	br_ifnames = nvram_safe_get("lan_ifnames");
	foreach(name, br_ifnames, next) {
		if (!strcmp(name, ifname)) {
			found = 1;
			break;
		}
	}

	if (found) {
		*brname = nvram_safe_get("lan_ifname");
		return 0;
	}

	/* Search in GUEST networks */
	for (i = 1; i < WLIFU_MAX_NO_BRIDGE; i++) {
		snprintf(nv_name, 16, "lan%d_ifnames", i);
		br_ifnames = nvram_safe_get(nv_name);
		foreach(name, br_ifnames, next) {
			if (!strcmp(name, ifname)) {
				found = 1;
				break;
			}
		}
		if (found) {
			snprintf(nv_name, 16, "lan%d_ifname", i);
			*brname = nvram_safe_get(nv_name);
			return 0;
		}
	}

	return -1;
}

/* Get associated AP ifname for WDS link */
int
wl_wlif_wds_ap_ifname(char *ifname, char *apname)
{
	int ret;
	char wdsap_nvifname[IFNAMSIZ] = {0};

	if (wl_probe(ifname) < 0) {
		return -1;
	}

	/* Get associated AP ifname and convert it to OS ifname */
	ret = wl_iovar_get(ifname, "wds_ap_ifname", (void *)wdsap_nvifname, IFNAMSIZ);

	if (!ret) {
		ret = nvifname_to_osifname(wdsap_nvifname, apname, IFNAMSIZ);
	} else {
		printf("Err: get %s wds_ap_ifname fails %d\n", ifname, ret);
	}

	return ret;
}

/* Helper function to get size of all lan_ifname */
int
get_all_lanifname_sz(void)
{
	char tmp[WLIF_MIN_BUF];
	int ifnames_sz = 0;
	int i;

	for (i = 0; i < WLIFU_MAX_NO_BRIDGE; ++i) {
		char *p = NULL;

		if (i == 0) {
			snprintf(tmp, sizeof(tmp), "lan_ifname");
		} else {
			snprintf(tmp, sizeof(tmp), "lan%d_ifname", i);
		}

		if ((p = nvram_get(tmp)) != NULL) {
			ifnames_sz += strlen(p) + 1; /* 1 for space */
		}
	}

	if (ifnames_sz == 0) {
		return 0;
	}

	ifnames_sz++; /* For null termination */
	return ifnames_sz;
}

/*
 * This function checks whether the bridge
 * interface used by get_all_lanifname
 * really exists.
 */
int
does_interface_exist(char *brname)
{
	int sockfd;
	struct ifreq ifr;

	sockfd = socket(AF_INET, SOCK_DGRAM, 0);
	if (sockfd < 0) {
		fprintf(stderr, "%s: can't up AF_INET socket, bail!\n", __FUNCTION__);
	}

	strncpy(ifr.ifr_name, brname, IFNAMSIZ - 1);
	ifr.ifr_name[IFNAMSIZ - 1] = 0;

	if (ioctl(sockfd, SIOCGIFINDEX, &ifr) < 0) {
		fprintf(stderr, "%s: interface %s does not exist\n", __FUNCTION__, brname);
		close(sockfd);
		return(0);
	}

	close(sockfd);
	return(1);
}

/* Helper function to get concatenated lan_ifname */
int
get_all_lanifname(char *ifnames, int ifnames_sz)
{
	char tmp[WLIF_MIN_BUF];
	int i;

	ifnames[0] = 0;
	for (i = 0; i < WLIFU_MAX_NO_BRIDGE; ++i) {
		char *p = NULL;

		if (i == 0) {
			snprintf(tmp, sizeof(tmp), "lan_ifname");
		} else {
			snprintf(tmp, sizeof(tmp), "lan%d_ifname", i);
		}

		if ((p = nvram_get(tmp)) != NULL) {
			/* Check whether the nvram ifname bridge really exists */
			if (does_interface_exist(p)) {
				if (strlen(p) + strlen(ifnames) < (ifnames_sz-1)) {
					strcat(ifnames, p);
					strcat(ifnames, " ");
				}
			}
		}
	}

	return strlen(ifnames);
}

/* Helper function to get size of all lan_ifnames (list) */
int
get_all_lanifnames_listsz(void)
{
	char tmp[WLIF_MIN_BUF];
	int ifnames_listsz = 0;
	int i;

	for (i = 0; i < WLIFU_MAX_NO_BRIDGE; ++i) {
		char *p = NULL;

		if (i == 0) {
			snprintf(tmp, sizeof(tmp), "lan_ifnames");
		} else {
			snprintf(tmp, sizeof(tmp), "lan%d_ifnames", i);
		}

		if ((p = nvram_get(tmp)) != NULL) {
			ifnames_listsz += strlen(p) + 1; /* 1 for space */
		}
	}

	if (ifnames_listsz == 0)
		return 0;

	ifnames_listsz ++; /* For null termination */

	return ifnames_listsz;
}

/* Helper function to get concatenated lan_ifnames (list) */
int
get_all_lanifnames_list(char *ifnames_list, int ifnames_listsz)
{
	char tmp[WLIF_MIN_BUF];
	int i;

	ifnames_list[0] = 0;
	for (i = 0; i < WLIFU_MAX_NO_BRIDGE; ++i) {
		char *p = NULL;

		if (i == 0) {
			snprintf(tmp, sizeof(tmp), "lan_ifnames");
		} else {
			snprintf(tmp, sizeof(tmp), "lan%d_ifnames", i);
		}

		p = nvram_get(tmp);
		if (!p || (strlen(p) <= 0)) {
			continue;
		}

		if (strlen(p) + strlen(ifnames_list) < (ifnames_listsz-1)) {
			strcat(ifnames_list, p);
			strcat(ifnames_list, " ");
		}
	}
	return strlen(ifnames_list);
}

#if defined(CONFIG_HOSTAPD) && defined(BCA_HNDROUTER)
#define WLIF_WPS_LED_OFFSET			0
#define WLIF_WPS_LED_MASK			0x03L
#define WLIF_WPS_LED_STATUS_OFFSET		8
#define WLIF_WPS_LED_STATUS_MASK		0x0000ff00L
#define WLIF_WPS_LED_EVENT_OFFSET		16
#define WLIF_WPS_LED_EVENT_MASK			0x00ff0000L
#define WLIF_WPS_LED_BLINK_OFFSET		24
#define WLIF_WPS_LED_BLINK_MASK			0xff000000L

/* WPS led states */
#define WLIF_WPS_LED_OFF			0
#define WLIF_WPS_LED_ON				1
#define WLIF_WPS_LED_BLINK			2

/* WPS SM State */
#define WLIF_WPS_STATE_IDLE			0
#define WLIF_WPS_STATE_WAITING			1
#define WLIF_WPS_STATE_SUCC			2
#define WLIF_WPS_STATE_TIMEOUT			3
#define WLIF_WPS_STATE_FAIL			4
#define WLIF_WPS_STATE_OVERLAP			5

#define WLIF_WPS_EVENT_START			2
#define WLIF_WPS_EVENT_IDLE			(WLIF_WPS_STATE_IDLE + WLIF_WPS_EVENT_START)
#define WLIF_WPS_EVENT_WAITING			(WLIF_WPS_STATE_WAITING + WLIF_WPS_EVENT_START)
#define WLIF_WPS_EVENT_SUCC			(WLIF_WPS_STATE_SUCC + WLIF_WPS_EVENT_START)
#define WLIF_WPS_EVENT_TIMEOUT			(WLIF_WPS_STATE_TIMEOUT + WLIF_WPS_EVENT_START)
#define WLIF_WPS_EVENT_FAIL			(WLIF_WPS_STATE_FAIL + WLIF_WPS_EVENT_START)
#define WLIF_WPS_EVENT_OVERLAP			(WLIF_WPS_STATE_OVERLAP + WLIF_WPS_EVENT_START)

/* Sets the wps led status */
static void
wl_wlif_wps_led_set(int board_fp, int led_action, int led_blink_type,
	int led_event, int led_status)
{
	BOARD_IOCTL_PARMS ioctl_parms = {0};

	led_action &= WLIF_WPS_LED_MASK;
	led_action |= ((led_status << WLIF_WPS_LED_STATUS_OFFSET) & WLIF_WPS_LED_STATUS_MASK);
	led_action |= ((led_event << WLIF_WPS_LED_EVENT_OFFSET) & WLIF_WPS_LED_EVENT_MASK);
	led_action |= ((led_blink_type << WLIF_WPS_LED_BLINK_OFFSET) & WLIF_WPS_LED_BLINK_MASK);

	ioctl_parms.result = -1;
	ioctl_parms.string = (char *)&led_action;
	ioctl_parms.strLen = sizeof(led_action);
	if (ioctl(board_fp, BOARD_IOCTL_SET_SES_LED, &ioctl_parms) < 0) {
		cprintf("Set wps led status failed, errno is %d ", errno);
		cprintf("%s\n", strerror(errno));
	}
	return;
}

/* Routine for changing wps led status */
void
wl_wlif_wps_gpio_led_blink(int board_fp, wlif_wps_blinktype_t blinktype)
{
	if (board_fp <= 0) {
		return;
	}

	switch ((int)blinktype) {
		case WLIF_WPS_BLINKTYPE_STOP:
			wl_wlif_wps_led_set(board_fp, WLIF_WPS_LED_OFF, 0, 0, 0);
			break;

		case WLIF_WPS_BLINKTYPE_INPROGRESS:
			wl_wlif_wps_led_set(board_fp, WLIF_WPS_LED_BLINK,
				kLedStateUserWpsInProgress, WLIF_WPS_EVENT_WAITING, 0);
			break;

		case WLIF_WPS_BLINKTYPE_ERROR:
			wl_wlif_wps_led_set(board_fp, WLIF_WPS_LED_BLINK,
				kLedStateUserWpsError, WLIF_WPS_EVENT_FAIL, 0);
			break;

		case WLIF_WPS_BLINKTYPE_OVERLAP:
			wl_wlif_wps_led_set(board_fp, WLIF_WPS_LED_BLINK,
				kLedStateUserWpsSessionOverLap, WLIF_WPS_EVENT_OVERLAP, 0);
			break;

		case WLIF_WPS_BLINKTYPE_SUCCESS:
			wl_wlif_wps_led_set(board_fp, WLIF_WPS_LED_ON,
				kLedStateOn, WLIF_WPS_EVENT_SUCC, 0);
			break;

		default:
			wl_wlif_wps_led_set(board_fp, WLIF_WPS_LED_OFF, 0, 0, 0);
			break;
	}
}

/* wps gpio init fn */
int
wl_wlif_wps_gpio_init(void)
{

	int board_fp = open("/dev/brcmboard", O_RDWR);

	if (board_fp < 0) {
		cprintf("shared: Info %s %d failed to open /dev/brcmboard\n", __func__, __LINE__);
		return -1;
	}

	return board_fp;
}

/* wps gpio cleanup fn */
void
wl_wlif_wps_gpio_cleanup(int board_fp)
{
	if (board_fp > 0) {
		close(board_fp);
	}
}
#endif	/* CONFIG_HOSTAPD && BCA_HNDROUTER */

/* convert ascii string to hex string */
void wl_ascii_str_to_hex_str(char *ascii_str, uint16 ascii_len, char *hex_str, uint16 hex_len)
{
	int i = 0;

	if (!ascii_str || !hex_str || !ascii_len || !hex_len) {
		return;
	}

	while (ascii_str[i] != '\0' && i < (ascii_len - 1) && (i * 2) < (hex_len - 1)) {
		sprintf((hex_str + i*2), "%02X", ascii_str[i]);
		i = i + 1;
	}
	hex_str[hex_len - 1] = '\0';
	return;
}

#ifdef CONFIG_HOSTAPD

#define WLIF_HAPD_DIR		"/var/run/hostapd"

#ifdef MULTIAP
/* Struct to hold the list of type wlif_bss_t */
typedef struct wlif_bss_list {
	int count;
	wlif_bss_t bss[WL_MAXBSSCFG];
} wlif_bss_list_t;

// Struct to pass backhaul credentials to hostapd using cli cmd
typedef struct wlif_bh_creds_hapd_clicmd_data {
	char ssid[WLIF_SSID_MAX_SZ];	// SSID
	char key[WLIF_PSK_MAX_SZ];	// PSK
	char auth[16];			// Auth can be WPAPSK/WPA2PSK/OPEN
	char encr[16];			// Encr	can be TKIP/CCMP/NONE
} wlif_bh_creds_hapd_clicmd_data_t;

static void wl_wlif_update_hapd_bh_creds(char *wps_ifname, char *bh_ifname);
static int wl_wlif_fill_bh_creds_from_nvram(char *nvifname, wlif_bh_creds_hapd_clicmd_data_t *cmd);
#endif	/* MULTIAP */
static uint8 wl_wlif_get_wifi7_caps(char *ifname, wlif_dpp_creds_t *dpp_creds);

static void wl_wlif_wpa_supplicant_update_ap_scan(char *ifname, char *nvifname, int val);

// WPS Status id and code value pairs
typedef struct wlif_wps_status {
	wlif_wps_ui_status_code_id_t idx;
	char *val;
} wlif_wps_ui_status_t;

// Array of wps ui status codes
static wlif_wps_ui_status_t wlif_wps_ui_status_arr[] =
{
	{WLIF_WPS_UI_INIT, "0"},
	{WLIF_WPS_UI_FINDING_PBC_STA, "1"},
	{WLIF_WPS_UI_OK, "2"},
	{WLIF_WPS_UI_ERR, "3"},
	{WLIF_WPS_UI_TIMEOUT, "4"},
	{WLIF_WPS_UI_PBCOVERLAP, "8"},
	{WLIF_WPS_UI_FIND_PBC_AP, "9"},
	{WLIF_WPS_UI_FIND_PIN_AP, "11"}
};

/* Updates the wps_proc_status nvram to reflect the wps status in wps.asp page */
void
wl_wlif_update_wps_ui(wlif_wps_ui_status_code_id_t idx)
{
	if (idx < 0 || idx >= ARRAYSIZE(wlif_wps_ui_status_arr)) {
		return;
	}

	nvram_set("wps_proc_status", wlif_wps_ui_status_arr[idx].val);
}

/* Updates the dpp_status nvram to reflect the dpp status in dpp.asp page */
void
wl_wlif_update_dpp_ui(DPP_UI_SCSTATE idx, char *ifname)
{
	char nv_name[WLIF_MIN_BUF] = {0};
	char buffer[32] = {0};

	if (idx < 0 || idx > DPP_UI_DISASSOCIATED) {
		return;
	}

	snprintf(nv_name, sizeof(nv_name), "%s_dpp_status", ifname);
	snprintf(buffer, sizeof(buffer), "%d", idx);
	nvram_set(nv_name, buffer);
}

/* Gets the status code from the wps_proc_status nvram value */
int
wl_wlif_get_wps_status_code(void)
{
	wlif_wps_ui_status_code_id_t idx = WLIF_WPS_UI_INIT;
	char *nvval = nvram_safe_get("wps_proc_status");

	if (nvval[0] == '\0') {
		return -1;
	}

	for (idx = 0; idx < ARRAYSIZE(wlif_wps_ui_status_arr); idx++) {
		if (!strcmp(nvval, wlif_wps_ui_status_arr[idx].val)) {
			return idx;
		}
	}

	return -1;
}

static int wl_wlif_hexstr2number(char ch)
{
	if (ch >= 'a' && ch <= 'f')
		return ch - 'a' + 10;
	if (ch >= 'A' && ch <= 'F')
		return ch - 'A' + 10;
	if (ch >= '0' && ch <= '9')
		return ch - '0';
	return -1;
}

int wl_wlif_hexstr2byte(const char *hex)
{
	int x, y;
	x = wl_wlif_hexstr2number(*hex++);
	if (x < 0)
		return -1;
	y = wl_wlif_hexstr2number(*hex++);
	if (y < 0)
		return -1;
	return (x << 4) | y;
}

int wl_wlif_hexstr2ascii(const char *hex_str, unsigned char *buf, size_t len)
{
	size_t i;
	int x;
	unsigned char *buf_ptr = buf;
	const char *hex_ptr = hex_str;

	for (i = 0; i < len; i++) {
		x = wl_wlif_hexstr2byte(hex_ptr);
		if (x < 0)
			return -1;
		*buf_ptr++ = x;
		hex_ptr += 2;
	}
	return 0;
}

static int
wl_wlif_apply_mfp_nvram(wlif_bss_t *bss, wlif_dpp_creds_t *dpp_creds)
{
	char nv_name[WLIF_MIN_BUF] = {0};
	char *prefix;

	if (!bss || !dpp_creds) {
		cprintf("Err: shared %s bss and credentials can not be null \n", __func__);
		return -1;
	}

	prefix = bss->nvifname;

	snprintf(nv_name, sizeof(nv_name), "%s_mfp", prefix);

	if (!strcmp(dpp_creds->akm, DPP_AKM) ||
		!strcmp(dpp_creds->akm, SAE_AKM) ||
		!strcmp(dpp_creds->akm, DPP_SAE_AKM)) {
		nvram_set(nv_name, "2");
	} else if (!strcmp(dpp_creds->akm, PSK_AKM) ||
		!strcmp(dpp_creds->akm, PSK_SAE_AKM) ||
		!strcmp(dpp_creds->akm, DPP_PSK_SAE_AKM)) {
		nvram_set(nv_name, "1");
	}

	return 0;
}

/* Apply the DPP credentials to radio interface received from the wps session */
int
wl_wlif_apply_dpp_creds(wlif_bss_t *bss, wlif_dpp_creds_t *dpp_creds)
{
	char nv_name[WLIF_MIN_BUF] = {0};
	int ret = -1;
	char *prefix;
	bool ap = 0, dpp_ret = 0;

	if (!bss || !dpp_creds) {
		cprintf("Err: shared %s bss and credentials can not be null \n", __func__);
		return -1;
	}

	snprintf(nv_name, sizeof(nv_name), "%s_mode", bss->nvifname);
	ap = nvram_match(nv_name, "ap");

	if (dpp_creds->netrole == DPP_NETROLE_MAPAGENT) {
		prefix = "map_agt";
	} else {
		prefix = bss->nvifname;
	}

	dprintf("Info: shared %s received credentials after dpp:"
		"\nssid = [%s] akm = [%s] for ifname = [%s] netrole [%d]\n",
		__func__, dpp_creds->ssid, dpp_creds->akm, prefix, dpp_creds->netrole);

	/* On AP interface if the AKM is not DPP no need to apply the credentials */
	if (ap && strcmp(dpp_creds->akm, DPP_AKM)) {
		dprintf("Info: shared %s ifname = [%s] is AP interface and the AKM is not DPP "
			"So, no need to apply the credentials\n",
			__func__, prefix);
		return wl_wlif_apply_mfp_nvram(bss, dpp_creds);
	}

	if (dpp_creds->netrole != DPP_NETROLE_MAPAGENT) {
		// ssid
		memset(nv_name, 0, sizeof(nv_name));
		snprintf(nv_name, sizeof(nv_name), "%s_ssid", prefix);
		if (!nvram_match(nv_name, dpp_creds->ssid)) {
			nvram_set(nv_name, dpp_creds->ssid);
			ret = 0;
		}

		// akm
		memset(nv_name, 0, sizeof(nv_name));
		snprintf(nv_name, sizeof(nv_name), "%s_akm", prefix);
		if (!nvram_match(nv_name, dpp_creds->akm)) {
			nvram_set(nv_name, dpp_creds->akm);
			ret = 0;
		}

		/* crypto */
		memset(nv_name, 0, sizeof(nv_name));
		snprintf(nv_name, sizeof(nv_name), "%s_crypto", prefix);
		if (wl_wlif_get_chip_cap(bss->ifname, "gcmp")) {
			nvram_set(nv_name, "aes+gcmp256");
		} else {
			nvram_set(nv_name, "aes");
		}

		// mld
		if (dpp_creds->mld_bsta_cfg_rcvd) {
			char *mld_val;
			uint8 wifi7_caps = wl_wlif_get_wifi7_caps(bss->ifname, dpp_creds);

			mld_val	= (wifi7_caps & WLIF_WIFI7_MODE_STR) ? "0" : "-1";
			memset(nv_name, 0, sizeof(nv_name));
			snprintf(nv_name, sizeof(nv_name), "%s_mld_unit", prefix);
			if (!nvram_match(nv_name, mld_val)) {
				nvram_set(nv_name, mld_val);
				ret = 0;
			}
		}

		/* mfp */
		wl_wlif_apply_mfp_nvram(bss, dpp_creds);
	}

	// set dpp specific nvrams which will come in DPP config response for all the AKMs.

	/* dpp_connector */
	memset(nv_name, 0, sizeof(nv_name));
	snprintf(nv_name, sizeof(nv_name), "%s_dpp_connector", prefix);
	if (!nvram_match(nv_name, dpp_creds->dpp_connector)) {
		nvram_set(nv_name, dpp_creds->dpp_connector);
		dpp_ret = 1;
	}

	/* dpp_csign */
	memset(nv_name, 0, sizeof(nv_name));
	snprintf(nv_name, sizeof(nv_name), "%s_dpp_csign", prefix);
	if (!nvram_match(nv_name, dpp_creds->dpp_csign)) {
		nvram_set(nv_name, dpp_creds->dpp_csign);
		dpp_ret = 1;
	}

	/* dpp_netaccess_key */
	memset(nv_name, 0, sizeof(nv_name));
	snprintf(nv_name, sizeof(nv_name), "%s_dpp_netaccess_key", prefix);
	if (!nvram_match(nv_name, dpp_creds->dpp_netaccess_key)) {
		nvram_set(nv_name, dpp_creds->dpp_netaccess_key);
		dpp_ret = 1;
	}

	if (!ap) {
		/* dpp_pp_key */
		memset(nv_name, 0, sizeof(nv_name));
		snprintf(nv_name, sizeof(nv_name), "%s_dpp_pp_key", prefix);
		if (!nvram_match(nv_name, dpp_creds->dpp_pp_key)) {
			nvram_set(nv_name, dpp_creds->dpp_pp_key);
			dpp_ret = 1;
		}
	}

	if (dpp_ret && (dpp_creds->netrole == DPP_NETROLE_MAPAGENT)) {
		char cmd[128] = {0};

		snprintf(cmd, sizeof(cmd), "wb_cli -s hsreload");
		cprintf("Info: shared %s cmd[%s]\n", __func__, cmd);
		system(cmd);

		ret = 0;
	}

	/* Set AKM */
	if (!strcmp(dpp_creds->akm, PSK_AKM) ||
			!strcmp(dpp_creds->akm, SAE_AKM) ||
			!strcmp(dpp_creds->akm, PSK_SAE_AKM) ||
			!strcmp(dpp_creds->akm, DPP_SAE_AKM) ||
			!strcmp(dpp_creds->akm, DPP_PSK_SAE_AKM)) {
		if (!strcmp(dpp_creds->akm, DPP_PSK_SAE_AKM)) {
			// adjust the akm
			memset(nv_name, 0, sizeof(nv_name));
			snprintf(nv_name, sizeof(nv_name), "%s_akm", prefix);
			nvram_set(nv_name, "psk2 psk2sha256 sae sae-ext dpp");
		} else if (!strcmp(dpp_creds->akm, DPP_SAE_AKM)) {
			// adjust the akm
			memset(nv_name, 0, sizeof(nv_name));
			snprintf(nv_name, sizeof(nv_name), "%s_akm", prefix);
			nvram_set(nv_name, "sae sae-ext dpp");
		} else if (!strcmp(dpp_creds->akm, PSK_SAE_AKM)) {
			// adjust the akm
			memset(nv_name, 0, sizeof(nv_name));
			snprintf(nv_name, sizeof(nv_name), "%s_akm", prefix);
			nvram_set(nv_name, "psk2 psk2sha256 sae sae-ext");
		} else if (!strcmp(dpp_creds->akm, PSK_AKM)) { /* psk */
			// adjust the akm
			memset(nv_name, 0, sizeof(nv_name));
			snprintf(nv_name, sizeof(nv_name), "%s_akm", prefix);
			nvram_set(nv_name, "psk2 psk2sha256");
		} else if (!strcmp(dpp_creds->akm, SAE_AKM)) { /* sae */
			// adjust the akm
			memset(nv_name, 0, sizeof(nv_name));
			snprintf(nv_name, sizeof(nv_name), "%s_akm", prefix);
			nvram_set(nv_name, "sae sae-ext");
		}

		/* wpa_psk */
		memset(nv_name, 0, sizeof(nv_name));
		snprintf(nv_name, sizeof(nv_name), "%s_wpa_psk", prefix);
		nvram_set(nv_name, (char *)(dpp_creds->dpp_psk));

		ret = 0;
	}

	if (!ret) {
		/* dpp_conf_recvd */
		memset(nv_name, 0, sizeof(nv_name));
		snprintf(nv_name, sizeof(nv_name), "%s_dpp_conf_recvd", prefix);
		dprintf("Set nv_name:%s to 1\n", nv_name);
		nvram_set(nv_name, "1");
		nvram_commit();
	}

	return ret;
}

/* Apply the network credentials to radio interface received from the wps session */
int
wl_wlif_apply_creds(wlif_bss_t *bss, wlif_wps_nw_creds_t *creds)
{
	char nv_name[WLIF_MIN_BUF] = {0};
	char *val = "";
	bool wps_v2 = FALSE;
	int ret = -1;
	char *prefix;
	int add_sae = 0;

	if (!bss || !creds) {
		cprintf("Err: shared %s bss and credentials can not be null \n", __func__);
		return -1;
	}

	dprintf("Info: shared %s received credentials after wps:"
		"\nssid = [%s] \nakm = [%d] \nencr = [%d] \npsk = [%s]\n",
		__func__, creds->ssid, creds->akm, creds->encr, creds->nw_key);

	if (creds->ssid[0] == '\0' || creds->invalid) {
		cprintf("Info: shared %s invalid credentials are provided \n", __func__);
		return -1;
	}

	prefix = bss->nvifname;
	// ssid
	snprintf(nv_name, sizeof(nv_name), "%s_ssid", prefix);
	if (!nvram_match(nv_name, creds->ssid)) {
		nvram_set(nv_name, creds->ssid);
		ret = 0;
	}

	val = nvram_safe_get("wps_version2");
	if (!strcmp(val, "enabled")) {
		wps_v2 = TRUE;
	}

	snprintf(nv_name, sizeof(nv_name), "%s_wps_cred_add_sae", prefix);
	add_sae = nvram_match(nv_name, "1");

	// for wps version 2 force psk2 if psk1 is provided.
	if (wps_v2 == TRUE) {
		if (creds->akm & WLIF_WPA_AKM_PSK) {
			creds->akm |= WLIF_WPA_AKM_PSK2;
		}
		if (creds->encr & WLIF_WPA_ENCR_TKIP) {
			creds->encr |= WLIF_WPA_ENCR_AES;
		}
	}

	// akm
	val = "";
	snprintf(nv_name, sizeof(nv_name), "%s_akm", prefix);
	if (add_sae && creds->akm & WLIF_WPA_AKM_PSK2) {
		creds->encr = WLIF_WPA_ENCR_AES;
		val = "psk2 sae";
	} else {
		switch (creds->akm) {
			case WLIF_WPA_AKM_PSK:
				val = "psk";
			break;

			case WLIF_WPA_AKM_PSK2:
				val = "psk2";
			break;

			case (WLIF_WPA_AKM_PSK | WLIF_WPA_AKM_PSK2):
				val = "psk psk2";
			break;
		}
	}
	if (!nvram_match(nv_name, val)) {
		nvram_set(nv_name, val);
		ret = 0;
	}

	// crypto
	snprintf(nv_name, sizeof(nv_name), "%s_crypto", prefix);
	val = "";
	switch (creds->encr) {
		case WLIF_WPA_ENCR_TKIP:
			val = "tkip";
		break;

		case WLIF_WPA_ENCR_AES:
			val = "aes";
		break;

		case (WLIF_WPA_ENCR_TKIP | WLIF_WPA_ENCR_AES):
			val = "tkip+aes";
		break;
	}
	if (!nvram_match(nv_name, val)) {
		nvram_set(nv_name, val);
		ret = 0;
	}

	snprintf(nv_name, sizeof(nv_name), "%s_wpa_psk", prefix);
	if (!nvram_match(nv_name, creds->nw_key)) {
		nvram_set(nv_name, creds->nw_key);
		ret = 0;
	}

	if (!ret) {
		nvram_commit();
	}

	return ret;
}

/* Returns configuration state of ap */
bool
wl_wlif_does_ap_needs_to_be_configured(char *ifname)
{
	char *lan_ifnames = nvram_safe_get("lan_ifnames");
	char *lan1_ifnames = nvram_safe_get("lan1_ifnames");

	if (find_in_list(lan_ifnames, ifname)) {
		if (nvram_match("lan_wps_oob", "disabled")) {
			return FALSE;
		}
	} else if (find_in_list(lan1_ifnames, ifname)) {
		if (nvram_match("lan1_wps_oob", "disabled")) {
			return FALSE;
		}
	}

	return TRUE;
}

/* Sets the AP state to configured */
void
wl_wlif_set_ap_as_configured(char *ifname)
{
	char *lan_ifnames = nvram_safe_get("lan_ifnames");
	char *lan1_ifnames = nvram_safe_get("lan1_ifnames");

	if (find_in_list(lan_ifnames, ifname)) {
		nvram_set("lan_wps_oob", "disabled");
	} else if (find_in_list(lan1_ifnames, ifname)) {
		nvram_set("lan1_wps_oob", "disabled");
	}

	nvram_commit();
}

// Routine to create a joinable/detached thread
int
wl_wlif_create_thrd(pthread_t *thread_id, wlif_thrd_func fptr, void *arg, bool is_detached)
{
	pthread_attr_t attr;
	int ret = -1;

	if (!fptr || !thread_id) {
		cprintf("Err : shared %s invalid thread params \n", __func__);
		goto exit;
	}

	if (is_detached) {
		ret = pthread_attr_init(&attr);
		if (ret != 0) {
			cprintf("Err : shared %s pthread_attr_init failed \n", __func__);
			goto exit;
		}

		ret = pthread_attr_setdetachstate(&attr, PTHREAD_CREATE_DETACHED);
		if (ret != 0) {
			cprintf("Err : shared %s %d shared pthread_attr_setdetachstat failed\n",
				__func__, __LINE__);
			pthread_attr_destroy(&attr);
			goto exit;
		}
	}

	if ((ret = pthread_create(thread_id, is_detached ? &attr : NULL, fptr, arg)) != 0) {
		cprintf("Err : shared %s %d pthread_create failed \n", __func__, __LINE__);
	}

	if (is_detached) {
		pthread_attr_destroy(&attr);
	}

exit:
	return ret;
}

/* Get the mlo_unit. If check_mld_unit is TRUE, then get the mlo_unit only if the mld_unit is
 * not 255 (pseudo MLO). This is because there may be case where the primary STA can be pseudo MLO
 * and virtual BSS can be MLO (part of MLD).
 */
static int
wl_wlif_get_mlo_linkid(char *ifname, bool check_mld_unit)
{
	int link_id = WLIFU_MLO_INVALID, mld_unit;

	if (check_mld_unit) {
		if (wl_iovar_get(ifname, "mld_unit", &mld_unit, sizeof(mld_unit)) ||
			(mld_unit == 0xff)) {
			return link_id;
		}
	}

	if (wl_iovar_get(ifname, "mlo_unit", (void *)&link_id, sizeof(link_id))) {
		link_id = WLIFU_MLO_INVALID;
	}

	return link_id;
}

/* Invokes the hostapd/wpa_supplicant pbc cli to the provided interface.
 * In case caller does specify any interface, first wireless interface will be taken
 * from the lan_ifnames nvram for wps operation.
 * If bh_ifname is non null than the backhaul credentials will be updated with the
 * settings of bh_ifname.
 */
int
wl_wlif_wps_pbc_hdlr(char *wps_ifname, char *bh_ifname)
{
	char cmd[WLIF_MAX_BUF];
	char mode[WLIF_MIN_BUF] = {0};
	char nvifname[IFNAMSIZ] = {0};
	wlif_wps_ui_status_code_id_t status_code;
	int ret = -1;
	int multi_ap = 0;
#ifndef RDKB_ONE_WIFI
	int ieee1905_tk = 0;
#endif
	char *ptr;

	BCM_REFERENCE(ptr);

	if (!wps_ifname) {
		cprintf("Err: shared %s ifname can not be null\n", __func__);
		goto end;
	}

	if (bh_ifname) {
		cprintf("Info: shared inside %s wps ifname %s backhaul ifname %s\n",
			__func__, wps_ifname, bh_ifname);
	} else {
		cprintf("Info: shared inside %s wps ifname %s\n", __func__, wps_ifname);
	}

	if (osifname_to_nvifname(wps_ifname, nvifname, sizeof(nvifname))) {
		cprintf("Err: shared %s osifname_to_nvifname failed for %s\n",
			__func__, wps_ifname);
		goto end;
	}

#ifdef MULTIAP
	if (bh_ifname) {
		wl_wlif_update_hapd_bh_creds(wps_ifname, bh_ifname);
	}

	multi_ap = wl_wlif_is_map_onboarding(nvifname) ? 1 : 0;
	ptr = nvram_get("map_secured");
#ifndef RDKB_ONE_WIFI
	if (ptr != NULL) {
		ieee1905_tk = (int)strtoul(ptr, NULL, 0);
	}
#endif
#endif	/* MULTIAP */

	snprintf(mode, sizeof(mode), "%s_mode", nvifname);
	if (nvram_match(mode, "ap")) {
#if defined(RDKB_ONE_WIFI)
#define HAL_AP_NUM_APS_PER_RADIO        8
#define WL_DRIVER_TO_AP_IDX(idx, subidx) ((idx < 2) ? \
	((subidx == 0) ? (2 * (HAL_AP_NUM_APS_PER_RADIO - 1) + idx + 1) : \
		(idx  + (subidx - 1) * 2 + 1)) : \
		((idx * HAL_AP_NUM_APS_PER_RADIO) + (subidx ? subidx : HAL_AP_NUM_APS_PER_RADIO)))
		char dmcli_cmd[] = "dmcli eRT setv "
			"Device.WiFi.AccessPoint.%d.WPS.X_CISCO_COM_ActivatePushButton"
			" bool true";
		int idx = 0, subidx = 0;
		if (!get_ifname_unit(wps_ifname, &idx, &subidx)) {
			if (subidx < 0)
				subidx = 0;
			snprintf(cmd, sizeof(cmd), dmcli_cmd,
				WL_DRIVER_TO_AP_IDX(idx, subidx));
		} else {
			goto end;
		}
#else
		snprintf(cmd, sizeof(cmd), "hostapd_cli -p %s -i %s wps_pbc ieee1905_tk=%d",
			WLIF_HAPD_DIR, wps_ifname, ieee1905_tk);
#endif /* RDKB_ONE_WIFI */
		status_code = WLIF_WPS_UI_FINDING_PBC_STA;
	} else {
		int link_id = WLIFU_MLO_INVALID;
		char tmp[IFNAMSIZ], *next, *bhsta_ifnames = nvram_safe_get("map_bhsta_ifnames");

		/* Stop DPP chirp */
		if (bhsta_ifnames[0] != '\0') {
			foreach(tmp, bhsta_ifnames, next) {
				snprintf(cmd, sizeof(cmd), "wpa_cli -i %s dpp_stop_chirp", tmp);
				cprintf("Info: shared %s cmd[%s]\n", __func__, cmd);
				system(cmd);
			}
		}

		/* Before starting WPS set ap_scan parameter to 1 in supplicant.
		 * For mlo case set it only in the main link.
		 */
		link_id = wl_wlif_get_mlo_linkid(wps_ifname, TRUE);

		if (link_id == WLIFU_MLO_MAP_LINKID || link_id == WLIFU_MLO_INVALID) {
			wl_wlif_wpa_supplicant_update_ap_scan(wps_ifname, nvifname, 1);
		} else if (bhsta_ifnames[0] != '\0') {
			foreach(tmp, bhsta_ifnames, next) {
				link_id = wl_wlif_get_mlo_linkid(tmp, TRUE);
				if (link_id == WLIFU_MLO_MAP_LINKID) {
					char tmp_nvifname[IFNAMSIZ] = {0};

					if (osifname_to_nvifname(tmp, tmp_nvifname,
							sizeof(tmp_nvifname))) {
						cprintf("Err: Failed to get nvram ifname "
							"for ifname[%s] which has mld unit 0\n",
							tmp);
						continue;
					}
					wl_wlif_wpa_supplicant_update_ap_scan(tmp, tmp_nvifname, 1);
					break;
				}
			}
		}

		snprintf(cmd, sizeof(cmd), "wpa_cli -i %s wps_pbc multi_ap=%d",
				wps_ifname, multi_ap);
		status_code = WLIF_WPS_UI_FIND_PBC_AP;
	}

	cprintf("Info: shared %s cmd[%s]\n", __func__, cmd);
	if ((ret = system(cmd)) != 0) {
		cprintf("Err: shared %s cli cmd %s failed for interface %s in %s mode\n", __func__,
			cmd, wps_ifname, nvram_safe_get(mode));
	}

	wl_wlif_update_wps_ui(status_code);
end:
	return ret;
}

// Stops the ongoing wps session for the interface provided in wps_ifname
int
wl_wlif_wps_stop_session(char *wps_ifname, bool bUpdateUI)
{
	char cmd[WLIF_MAX_BUF] = {0};
	char mode[WLIF_MIN_BUF] = {0};
	char nvifname[IFNAMSIZ] = {0};
	int ret = -1;

	if (!wps_ifname) {
		cprintf("Err: shared %s ifname can not be null\n", __func__);
		goto end;
	}

	if ((ret = osifname_to_nvifname(wps_ifname, nvifname, sizeof(nvifname)))) {
		cprintf("Err: shared %s osifname_to_nvifname failed for %s ret = %d\n",
			__func__, wps_ifname, ret);
		goto end;
	}

	snprintf(mode, sizeof(mode), "%s_mode", nvifname);
	if (nvram_match(mode, "ap")) {
		snprintf(cmd, sizeof(cmd), "hostapd_cli -p %s -i %s wps_cancel",
			WLIF_HAPD_DIR, wps_ifname);
	} else {
		snprintf(cmd, sizeof(cmd), "wpa_cli -i %s wps_cancel", wps_ifname);
	}

	if ((ret = system(cmd)) != 0) {
		dprintf("Info: shared %s cli cmd %s failed for interface %s ret = %d\n", __func__,
			cmd, wps_ifname, ret);
	}

	if (bUpdateUI) {
		wl_wlif_update_wps_ui(WLIF_WPS_UI_INIT);
	}
end:
	return ret;
}

// Update the ap_scan parameter for wpa-supplicant
static void
wl_wlif_wpa_supplicant_update_ap_scan(char *ifname, char *nvifname, int val)
{
	char cmd[WLIF_MIN_BUF] = {0};

	if (val < 0 || val > 2) {
		cprintf("Err: %s invalid value %d is provided for ap scan parameter\n",
			__func__, val);
		return;
	}

	snprintf(cmd, sizeof(cmd), "wpa_cli -i %s ap_scan %d",
		ifname, val);
	system(cmd);
}

/* Retrieves wifi7 capabilities from the dpp credentials */
static uint8
wl_wlif_get_wifi7_caps(char *ifname, wlif_dpp_creds_t *dpp_creds)
{
	int idx = 0;

	for (idx = 0; idx < dpp_creds->bsta_mld_cfg.link_count && idx < WLIF_MAX_NUM_BSTA; idx++) {
		if (!strncmp(ifname, dpp_creds->bsta_mld_cfg.bsta_objs[idx].ifname,
				sizeof(dpp_creds->bsta_mld_cfg.bsta_objs[idx].ifname))) {
			return dpp_creds->bsta_mld_cfg.bsta_objs[idx].wifi7_caps;
		}
	}

	return 0;
}

// Helper function to get the band type for wireless interface
int
wl_wlif_get_band_type(char *ifname)
{
	int band_type = 0;

	wl_ioctl(ifname, WLC_GET_BAND, &band_type, sizeof(band_type));

	// If band type is auto than update band type from band list
	if (band_type == WLC_BAND_AUTO) {
		int list[3]; // list[0] is the count, values at index 1 and 2 contain band type
		int j;

		wl_ioctl(ifname, WLC_GET_BANDLIST, list, sizeof(list));
		if (list[0] > 2) {
			list[0] = 2;
		}
		band_type = 0;
		for (j = 1; j <= list[0]; j++) {
			if (list[j] == WLC_BAND_5G || list[j] == WLC_BAND_2G) {
				band_type |= list[j];
			}
		}
	} else if (band_type == WLC_BAND_6G) {
		band_type = 0;
	}

	dprintf("Info: rc: %d: wps: ifname %s band type %d\n", __LINE__, ifname, band_type);

	return band_type;
}

/*
 * Escape a string for safe embedding inside single-quoted shell arguments.
 * A single quote in the input is replaced by the four-character sequence '\''
 * (close-quote, backslash-escaped quote, re-open-quote) per POSIX sh rules.
 * The output is always NUL-terminated.
 *
 * USAGE: escape the value, then wrap the result in '...' in the format string:
 *   wl_wlif_shell_escape(src, buf, sizeof(buf));
 *   snprintf(cmd, sizeof(cmd), "prog '%s'", buf);
 */
void
wl_wlif_shell_escape(const char *input, char *output, size_t output_size)
{
	const char *src = input;
	char *dst = output;
	size_t remaining = output_size;

	if (input == NULL || output == NULL || output_size == 0) {
		if (output && output_size > 0)
			output[0] = '\0';
		return;
	}

	while (*src && remaining > 1) {
		if (*src == '\'') {
			if (remaining < 4)
				break;
			*dst++ = '\'';
			*dst++ = '\\';
			*dst++ = '\'';
			*dst++ = '\'';
			remaining -= 4;
		} else {
			*dst++ = *src;
			remaining--;
		}
		src++;
	}
	*dst = '\0';
}

/* Apply the credentials on the supplicant */
void
wl_wlif_apply_creds_to_supplicant(char *ifname, unsigned long int network_id,
	wpa_connection_type_t connection_type)
{
	char nv_name[WLIF_MIN_BUF], *nv_val;
	char cmd[2*WLIF_BUF_512] = {0}, out_buf[WLIF_MIN_BUF] = {0};
	/* Worst-case: every byte of a WLIF_MIN_BUF-sized NVRAM value is a
	 * single-quote, expanding to 4 bytes each.
	 */
	char escaped[WLIF_MIN_BUF * 4] = {0};
	char nvifname[IFNAMSIZ] = {0};
	bool is_sae = FALSE;
	int link_id = WLIFU_MLO_INVALID;

	if (osifname_to_nvifname(ifname, nvifname, sizeof(nvifname))) {
		cprintf("Err: %s osifname_to_nvifname failed for %s\n",
			__func__, ifname);
		return;
	}

	if (connection_type == WPA_CONNECTION_TYPE_WPS) {
		snprintf(cmd, sizeof(cmd), "wpa_cli -i %s dpp_stop_chirp", ifname);
		dprintf("Info: rc: %d: %s\n", __LINE__, cmd);
		system(cmd);
	}

	snprintf(nv_name, sizeof(nv_name), "%s_ssid", nvifname);
	bzero(escaped, sizeof(escaped));
	wl_wlif_shell_escape(nvram_safe_get(nv_name), escaped, sizeof(escaped));
	snprintf(cmd, sizeof(cmd), "wpa_cli -i %s set_network %lu ssid \'\"%s\"\'",
			ifname, network_id, escaped);
	dprintf("Info: rc: %d: %s\n", __LINE__, cmd);
	system(cmd);

	wpa_supp_key_mgmt_conv_fn(nvifname, "akm", NULL, out_buf, sizeof(out_buf));
	if (find_in_list(out_buf, HAPD_KEY_MGMT_SAE)) {
		is_sae = TRUE;
	}
	snprintf(cmd, sizeof(cmd), "wpa_cli -i %s set_network %lu key_mgmt %s",
		ifname, network_id, out_buf);
	dprintf("Info: rc: %d: %s\n", __LINE__, cmd);
	system(cmd);

	snprintf(nv_name, sizeof(nv_name), "%s_wpa_psk", nvifname);
	bzero(escaped, sizeof(escaped));
	wl_wlif_shell_escape(nvram_safe_get(nv_name), escaped, sizeof(escaped));
	snprintf(cmd, sizeof(cmd), "wpa_cli -i %s set_network %lu psk \'\"%s\"\'",
		ifname, network_id, escaped);
	dprintf("Info: rc: %d: %s\n", __LINE__, cmd);
	system(cmd);

	/* If the AKM has SAE, update the sae_password field also */
	if (is_sae) {
		snprintf(nv_name, sizeof(nv_name), "%s_wpa_psk", nvifname);
		bzero(escaped, sizeof(escaped));
		wl_wlif_shell_escape(nvram_safe_get(nv_name), escaped, sizeof(escaped));
		snprintf(cmd, sizeof(cmd),
			"wpa_cli -i %s set_network %lu sae_password \'\"%s\"\'",
			ifname, network_id, escaped);
		dprintf("Info: rc: %d: %s\n", __LINE__, cmd);
		system(cmd);
	}

	wpa_supp_key_mgmt_conv_fn(nvifname, "crypto", NULL, out_buf, sizeof(out_buf));
	snprintf(cmd, sizeof(cmd), "wpa_cli -i %s set_network %lu pairwise %s",
		ifname, network_id, out_buf);
	dprintf("Info: rc: %d: %s\n", __LINE__, cmd);
	system(cmd);

	wpa_supp_key_mgmt_conv_fn(nvifname, "proto", NULL, out_buf, sizeof(out_buf));
	snprintf(cmd, sizeof(cmd), "wpa_cli -i %s set_network %lu proto %s",
		ifname, network_id, out_buf);
	dprintf("Info: rc: %d: %s\n", __LINE__, cmd);
	system(cmd);

	hapd_mfp_conv_fn(nvifname, "mfp", NULL, out_buf, sizeof(out_buf));
	snprintf(cmd, sizeof(cmd), "wpa_cli -i %s set_network %lu ieee80211w %s",
		ifname, network_id, out_buf);
	dprintf("Info: rc: %d: %s\n", __LINE__, cmd);
	system(cmd);

	/* DPP related settings */
	if (connection_type == WPA_CONNECTION_TYPE_DPP) {
		/* dpp_connector: base64url JWT - validate then single-quote-escape
		 * before embedding in the wpa_cli command (CWE-78).
		 */
		snprintf(nv_name, sizeof(nv_name), "%s_dpp_connector", nvifname);
		nv_val = nvram_safe_get(nv_name);
		if (nv_val[0] != '\0') {
			if (!wl_wlif_dpp_connector_validate(nv_val)) {
				dprintf("Err: rc: %d: invalid dpp_connector rejected\n",
					__LINE__);
			} else {
				bzero(escaped, sizeof(escaped));
				wl_wlif_shell_escape(nv_val, escaped, sizeof(escaped));
				snprintf(cmd, sizeof(cmd),
					"wpa_cli -i %s set_network %lu"
					" dpp_connector \'\"%s\"\'",
					ifname, network_id, escaped);
				dprintf("Info: rc: %d: %s\n", __LINE__, cmd);
				system(cmd);
			}
		}

		/* dpp_csign/dpp_netaccesskey/dpp_pp_key: hex-encoded keys - validate
		 * hex characters before embedding (CWE-78).
		 */
		snprintf(nv_name, sizeof(nv_name), "%s_dpp_csign", nvifname);
		nv_val = nvram_safe_get(nv_name);
		if (nv_val[0] != '\0') {
			if (!hapd_wpasupp_hex_validate(nv_val)) {
				dprintf("Err: rc: %d: invalid dpp_csign rejected\n",
					__LINE__);
			} else {
				snprintf(cmd, sizeof(cmd),
					"wpa_cli -i %s set_network %lu dpp_csign %s",
					ifname, network_id, nv_val);
				dprintf("Info: rc: %d: %s\n", __LINE__, cmd);
				system(cmd);
			}
		}

		snprintf(nv_name, sizeof(nv_name), "%s_dpp_netaccess_key", nvifname);
		nv_val = nvram_safe_get(nv_name);
		if (nv_val[0] != '\0') {
			if (!hapd_wpasupp_hex_validate(nv_val)) {
				dprintf("Err: rc: %d: invalid dpp_netaccess_key rejected\n",
					__LINE__);
			} else {
				snprintf(cmd, sizeof(cmd),
					"wpa_cli -i %s set_network %lu dpp_netaccesskey %s",
					ifname, network_id, nv_val);
				dprintf("Info: rc: %d: %s\n", __LINE__, cmd);
				system(cmd);
			}
		}

		snprintf(nv_name, sizeof(nv_name), "%s_dpp_pp_key", nvifname);
		nv_val = nvram_safe_get(nv_name);
		if (nv_val[0] != '\0') {
			if (!hapd_wpasupp_hex_validate(nv_val)) {
				dprintf("Err: rc: %d: invalid dpp_pp_key rejected\n",
					__LINE__);
			} else {
				snprintf(cmd, sizeof(cmd),
					"wpa_cli -i %s set_network %lu dpp_pp_key %s",
					ifname, network_id, nv_val);
				dprintf("Info: rc: %d: %s\n", __LINE__, cmd);
				system(cmd);
			}
		}
	}

	/* save the config */
	snprintf(cmd, sizeof(cmd), "wpa_cli -i %s save_config", ifname);
	dprintf("Info: rc: %d: %s\n", __LINE__, cmd);
	system(cmd);

	/* disable network only for WPS case. For DPP case supplicant itself will apply the
	 * credentials on the network block where it receives the credentials. So, disabling
	 * here is not required.
	 */
	if (connection_type == WPA_CONNECTION_TYPE_WPS) {
		snprintf(cmd, sizeof(cmd), "wpa_cli -i %s disable_network %lu",
			ifname, network_id);
		dprintf("Info: rc: %d: %s\n", __LINE__, cmd);
		system(cmd);
	}

	/* enable network */
	snprintf(cmd, sizeof(cmd), "wpa_cli -i %s enable_network %lu",
		ifname, network_id);
	dprintf("Info: rc: %d: %s\n", __LINE__, cmd);
	system(cmd);

	/* For WPS case, we should set ap_scan to 1 and issue reconnect because during scan we
	 * called disconnect. Without calling reconnect it will not try to connect.
	 * For MLO case issue ap_scan and reconnect commands in main link only.
	 */
	link_id = wl_wlif_get_mlo_linkid(ifname, TRUE);

	if (connection_type == WPA_CONNECTION_TYPE_WPS &&
			(link_id == WLIFU_MLO_INVALID || link_id == WLIFU_MLO_MAP_LINKID)) {
		/* set ap_scan to 1 */
		snprintf(cmd, sizeof(cmd), "wpa_cli -i %s ap_scan 1", ifname);
		dprintf("Info: rc: %d: %s\n", __LINE__, cmd);
		system(cmd);

		/* reconnect */
		snprintf(cmd, sizeof(cmd), "wpa_cli -i %s reconnect", ifname);
		dprintf("Info: rc: %d: %s\n", __LINE__, cmd);
		system(cmd);
	}

	/* Once network block created, trigger scan command for connection */
	if ((link_id == WLIFU_MLO_INVALID) || (link_id == WLIFU_MLO_MAP_LINKID)) {
		snprintf(cmd, sizeof(cmd), "wpa_cli -i %s scan", ifname);
		dprintf("Info: rc: %d: %s\n", __LINE__, cmd);
		system(cmd);
	}
}

#ifdef MULTIAP
/* Retrieves the backhaul credentials from the nvram */
static int
wl_wlif_fill_bh_creds_from_nvram(char *nvifname, wlif_bh_creds_hapd_clicmd_data_t *cmd)
{
	char *ptr, tmp[WLIF_MIN_BUF] = {0};
	char *next;
	bool psk_required = FALSE, sae = FALSE;

	snprintf(tmp, sizeof(tmp), "%s_wep", nvifname);
	ptr = nvram_safe_get(tmp);
	if (!strcmp(ptr, "enabled")) {
		cprintf("Info: shared %s wep is enabled for %s skiping update of "
			"backhaul credentials\n", __func__, nvifname);
		return -1;
	}

	snprintf(tmp, sizeof(tmp), "%s_ssid", nvifname);
	ptr = nvram_safe_get(tmp);
	WLIF_STRNCPY(cmd->ssid, ptr, sizeof(cmd->ssid));

	snprintf(tmp, sizeof(tmp), "%s_akm", nvifname);
	ptr = nvram_safe_get(tmp);
	foreach(tmp, ptr, next) {
		if (!strcmp(tmp, "psk")) {
			WLIF_STRNCPY(cmd->auth, "WPAPSK", sizeof(cmd->encr));
			psk_required = TRUE;
		}

		if (!strcmp(tmp, "psk2")) {
			WLIF_STRNCPY(cmd->auth, "WPA2PSK", sizeof(cmd->encr));
			psk_required = TRUE;
		}

		if (!strcmp(tmp, "sae")) {
			WLIF_STRNCPY(cmd->auth, "WPA2PSK", sizeof(cmd->encr));
			sae = psk_required = TRUE;
		}
	}

	if (psk_required) {
		/* force crypto to CCMP for sae or sae-transition mode */
		if (sae) {
			WLIF_STRNCPY(cmd->encr, "CCMP", sizeof(cmd->encr));
		} else {
			snprintf(tmp, sizeof(tmp), "%s_crypto", nvifname);
			ptr = nvram_safe_get(tmp);
			if (!strcmp(ptr, "tkip")) {
				WLIF_STRNCPY(cmd->encr, "TKIP", sizeof(cmd->encr));
			} else if (!strcmp(ptr, "aes") || !strcmp(ptr, "tkip+aes")) {
				WLIF_STRNCPY(cmd->encr, "CCMP", sizeof(cmd->encr));
			} else {
				cprintf("Info: shared %s uknown crypto type (%s) for ifname %s\n",
					__func__, ptr, nvifname);
				return -1;
			}
		}
		snprintf(tmp, sizeof(tmp), "%s_wpa_psk", nvifname);
		ptr = nvram_safe_get(tmp);
		WLIF_STRNCPY(cmd->key, ptr, sizeof(cmd->key));
	} else {
		WLIF_STRNCPY(cmd->auth, "OPEN", sizeof(cmd->encr));
		WLIF_STRNCPY(cmd->encr, "NONE", sizeof(cmd->encr));
	}

	cprintf("Info: shared inside %s bh_ssid[%s] bh_auth[%s] bh_encr[%s] bh_psk[%s]\n",
		__func__, cmd->ssid, cmd->auth, cmd->encr, cmd->key);
	return 0;
}

/* Updates the hostapd backhaul credentials with settings of bh_ifname by
 * invoking hostapd wps_mapbh_config cli cmd.
 */
static void
wl_wlif_update_hapd_bh_creds(char *wps_ifname, char *bh_ifname)
{
	wlif_bh_creds_hapd_clicmd_data_t clidata;
	char nvifname[IFNAMSIZ] = {0};
	char cmd[WLIF_MIN_BUF * 2] = {0};

	cprintf("Info: shared inside %s wps_ifname %s bh_ifname %s\n",
		__func__, wps_ifname, bh_ifname);
	if (osifname_to_nvifname(bh_ifname, nvifname, sizeof(nvifname))) {
		cprintf("Info: shared %s osifname_to_nvifname failed for %s\n",
			__func__, bh_ifname);
		return;
	}

	memset(&clidata, 0, sizeof(clidata));
	if (wl_wlif_fill_bh_creds_from_nvram(nvifname, &clidata) == 0) {
		if (clidata.key[0] != '\0') {
			snprintf(cmd, sizeof(cmd), "hostapd_cli -p %s -i %s wps_mapbh_config "
				"%s %s %s %s", WLIF_HAPD_DIR, wps_ifname, clidata.ssid,
				clidata.auth, clidata.encr, clidata.key);
		} else {
			snprintf(cmd, sizeof(cmd), "hostapd_cli -p %s -i %s wps_mapbh_config "
				"%s %s %s", WLIF_HAPD_DIR, wps_ifname, clidata.ssid,
				clidata.auth, clidata.encr);
		}

		if (system(cmd)) {
			cprintf("Info: shared %s cli cmd %s failed for interface %s\n", __func__,
				cmd, wps_ifname);
		}
	}
}

/* Fn to check whether present wps session for multiap onboarding */
bool
wl_wlif_is_map_onboarding(char *prefix)
{
	char map[WLIF_MIN_BUF] = {0}, *ptr = NULL;
	uint16 map_val = 0, multiap_mode = 0;
	bool ret;

	ptr = nvram_safe_get("multiap_mode");
	if (ptr[0] != '\0') {
		multiap_mode = (uint16)strtoul(ptr, NULL, 0);
	}
	if (multiap_mode == 0) {
		dprintf("dbg: %s multiap_mode is %d \n", __func__, multiap_mode);
		return FALSE;
	}

	snprintf(map, sizeof(map), "%s_map", prefix);
	ptr = nvram_safe_get(map);
	if (ptr[0] != '\0') {
		map_val = (uint16)strtoul(ptr, NULL, 0);
	}

	ret = (map_val & WLIF_MAP_BHSTA_NVVAL) ? TRUE : FALSE;

	dprintf("dbg: %s prefix[%s] nvname[%s] map_val[%d] ret[%d]\n",
		__func__, prefix, map, map_val, ret);

	return ret;
}

/* Checks whether given interface is operabe on particular channel or not */
static bool
wl_wlif_is_ifr_operable_on_channel(char *ifname, uint8 channel)
{
	wl_uint32_list_t *list = NULL;
	uint32 buf[WL_NUMCHANNELS + 1] = {0};
	int idx = 0;

	list = (wl_uint32_list_t *)buf;
	list->count = htod32(WL_NUMCHANNELS);
	if (wl_ioctl(ifname, WLC_GET_VALID_CHANNELS, buf, sizeof(buf)) < 0) {
		cprintf("Err: shared %s ifname %s get valid channels iovar is failed \n",
			__func__, ifname);
		goto end;
	}

	list->count = dtoh32(list->count);

	for (idx = 0; idx < list->count; idx++) {
		if (channel == list->element[idx]) {
			return TRUE;
		}
	}

end:
	return FALSE;
}

/* Fn to get the channel from scanresults filtered using ssid */
static uint8
wl_wlif_get_channel_from_scanresults(char *ifname, char *ssid)
{
	wl_scan_results_t *list = NULL, *buf;
	wl_bss_info_t *bi;
	int idx, ret;
	uint8 channel = 0;
	uint32 count, buf_len = MAXBSS * sizeof(wl_scan_results_t);

	buf = calloc(1, buf_len);
	if (buf == NULL) {
		cprintf("Err: shared %s calloc failed for len %d\n", __func__, buf_len);
		return -1;
	}

	list = (wl_scan_results_t*)buf;
	list->buflen = htod32(buf_len);

	ret = wl_ioctl(ifname, WLC_SCAN_RESULTS, list, buf_len);
	if (ret) {
		cprintf("Err: shared %s ifname %s iovar call to get scan results failed ret = %d\n",
			__func__, ifname, ret);
		goto end;
	}

	count = dtoh32(list->count);
	if (count == 0) {
		cprintf("Info: shared %s ifname %s scan did not find any results for ssid %s \n",
			__func__, ifname, ssid);
		goto end;
	}

	bi = list->bss_info;
	for (idx = 0; idx < count; idx++) {
		if (!strncmp(ssid, (char *)bi->SSID, bi->SSID_len)) {
			channel = wf_chspec_ctlchan(dtoh16(bi->chanspec));
			break;
		}
		bi = (wl_bss_info_t*)((int8*)bi + bi->length);
	}

end:
	free(buf);
	return channel;
}

/* Fn to issue the scan cmd */
static int
wl_wlif_scan(char *ifname, char *ssid)
{
	wl_scan_params_t* params;
	int params_size = WL_SCAN_PARAMS_FIXED_SIZE + WL_NUMCHANNELS * sizeof(uint16);
	int ret = 0;
	size_t ssid_len;

	params = (wl_scan_params_t*)malloc(params_size);
	if (params == NULL) {
		cprintf("Err: shared %s malloc of %d bytes failed for scan params\n",
			__func__, params_size);
		return -1;
	}

	bzero(params, params_size);
	if (ssid != NULL) {
		ssid_len = strlen(ssid);
		if (memcpy_s(params->ssid.SSID, sizeof(params->ssid.SSID), ssid, ssid_len)
			== BCME_OK) {
			params->ssid.SSID_len = ssid_len;
		}
	}

	params->bss_type = DOT11_BSSTYPE_ANY;
	eacopy(&ether_bcast, &params->bssid);
	params->scan_type = 0; // Do active scan
	params->nprobes = -1;
	params->active_time = -1;
	params->passive_time = -1;
	params->home_time = -1;
	params->channel_num = 0;

	if ((ret = wl_ioctl(ifname, WLC_SCAN, params, params_size))) {
		cprintf("Err: shared %s ifname %s scan command for SSID %s failed ret = %d\n",
			__func__, ifname, ssid ? ssid : "empty", ret);
	}

	free(params);

	return ret;
}

/* Selects the backhaul sta interface from bss list.
 * 1: For each interface scan the backhaul ssid.
 * 2: Fetch the channel from the scanresults.
 * 3: Check whether the interface is operable on the channel if yes than copy it to bh_ifname.
 */
static void
wl_wlif_select_bhsta_from_bsslist(wlif_bss_list_t *bss_list, char *bh_ssid,
	char *bh_ifname, int bh_ifname_sz)
{
	int idx = 0, scan_wait_tm, count = 0;
	uint8 channel = 0;
	wlif_bss_t *bss_6g = &bss_list->bss[0];
	wlif_bss_t *bss;
	bool scan_in_progress = FALSE;

	/* In case 6G radio is present scan wait time will be 10 seconds otherwise 5 seconds */
	scan_wait_tm = (bss_6g->ifname[0] != '\0') ? WLIF_SCAN_WAIT_6G : WLIF_SCAN_WAIT;

	while (count++ < WLIF_SCAN_TRY_COUNT) {
		for (idx = 0; idx < bss_list->count; idx++) {
			char cmd[WLIF_MIN_BUF] = {0};

			bss = &bss_list->bss[idx];
			if (bss->ifname[0] == '\0') {
				continue;
			}
			/*
			 * Before doing wl scan set ap_scan parameter to 0 in supplicant. So that
			 * supplicant avoids performing join-scan.Additionally call abort_scan and
			 * disconnect to cancel any ongoing join-scan.
			 */
			wl_wlif_wpa_supplicant_update_ap_scan(bss->ifname, bss->nvifname, 0);
			snprintf(cmd, sizeof(cmd), "wpa_cli -i %s abort_scan", bss->ifname);
			system(cmd);
			snprintf(cmd, sizeof(cmd), "wpa_cli -i %s disconnect", bss->ifname);
			system(cmd);

			(void)wl_wlif_scan(bss->ifname, bh_ssid);
			scan_in_progress = TRUE;
		}

		/* In enet onboarding case all the primary radios can be operating in AP mode and
		 * we are not issuing any scan cmds. So in that case just break from the loop.
		 */
		if (scan_in_progress == FALSE) {
			break;
		}

		sleep(scan_wait_tm);

		for (idx = 0; idx < bss_list->count; idx++) {
			bss = &bss_list->bss[idx];
			if (bss->ifname[0] == '\0') {
				continue;
			}
			channel = wl_wlif_get_channel_from_scanresults(bss->ifname, bh_ssid);
			if (channel <= 0) {
				dprintf("Info: shared %s iteration %d did not find any scanresults "
					"for ssid %s in interface %s\n",
					__func__, count, bh_ssid, bss->ifname);
				continue;
			}
			if (wl_wlif_is_ifr_operable_on_channel(bss->ifname, channel)) {
				WLIF_STRNCPY(bh_ifname, bss->ifname, bh_ifname_sz);
				break;
			}
		}

		/* Backhaul is found based on the scan results so break from the while loop */
		if (bh_ifname[0] != '\0') {
			break;
		}
	}
}

/* Gets the candidate multiap backhaul stations list from the lan_ifnames and copies them
 * into bss_list. In bss_lis the ifnames are stored in predefined order based on the band
 * as following:
 * bss_list_arr[0] : Stores interface operating on 6G
 * bss_list_arr[1] : Stores interface operating on 5GH
 * bss_list_arr[2] : Stores interface operating on 5GL
 * bss_list_arr[3] : Stores interface operating on 2G
 */
static void
wl_wlif_map_get_candidate_bhsta_bsslist(wlif_bss_list_t *bss_list)
{
	char *lan_ifnames = nvram_safe_get("lan_ifnames");
	char ifname[IFNAMSIZ] = {0}, os_name[IFNAMSIZ] = {0}, tmp[WLIF_MIN_BUF] = {0};
	char *next = NULL, *ptr = NULL;
	char prefix[] = "wlxxxxxxxxxxxxxx_";
	wlif_bss_t *bss_6g, *bss_5gh, *bss_5gl, *bss_2g;

	if (lan_ifnames[0] == '\0') {
		cprintf("Err: shared %s empty lan ifnames\n", __func__);
		return;
	}

	assert(bss_list);
	assert(WL_MAXBSSCFG >= 4);

	bss_6g  = &bss_list->bss[0];
	bss_5gh = &bss_list->bss[1];
	bss_5gl = &bss_list->bss[2];
	bss_2g  = &bss_list->bss[3];
	bss_list->count = 4;

	foreach(ifname, lan_ifnames, next) {
		uint16 map = 0;
		uint32 chspec = 0;
		int band_type = 0;
		wlif_bss_t *bss;

		if (nvifname_to_osifname(ifname, os_name, sizeof(os_name))) {
			continue;
		}

		if (wl_probe(os_name)) {
			continue;
		}

		if (osifname_to_nvifname(os_name, prefix, sizeof(prefix))) {
			continue;
		}

		snprintf(tmp, sizeof(tmp), "%s_%s", prefix, "radio");
		if (nvram_match(tmp, "0")) {
			continue;
		}

		snprintf(tmp, sizeof(tmp), "%s_%s", prefix, "mode");
		if (!nvram_match(tmp, "sta")) {
			continue;
		}

		snprintf(tmp, sizeof(tmp), "%s_%s", prefix, "map");
		ptr = nvram_safe_get(tmp);
		if (ptr[0] != '\0') {
			map = (uint16) strtoul(ptr, NULL, 0);
		}
		if (!(map & WLIF_MAP_BHSTA_NVVAL)) {
			continue;
		}

		if (wl_iovar_getint(os_name, "chanspec", (int*)&chspec)) {
			cprintf("Info: shared %s ifname %s failed to get chanspec\n",
				__func__, os_name);
			continue;
		}
		chspec = dtoh32(chspec);
		band_type = CHSPEC_BANDTYPE(chspec);

		switch (band_type) {
			case WLC_BAND_6G:
				bss = bss_6g;
				break;

			case WLC_BAND_5G:
				if (CHSPEC_CHANNEL(chspec) >= 100) {
					bss = bss_5gh;
				} else {
					bss = bss_5gl;
				}
				break;

			case WLC_BAND_2G:
				bss = bss_2g;
				break;

			default:
				cprintf("Err: shared %s invalid band value[%d] for ifname %s "
					"chanspec 0x%x \n", __func__, band_type, ifname, chspec);
				assert(0);
				break;
		}

		if (bss->ifname[0] != '\0') {
			cprintf("Info: shared %s failed to add %s band[%d] to backhaul sta "
				"candidates list as there is already another entry of %s is "
				"present\n", __func__, os_name, band_type, bss->ifname);
			continue;
		}

		WLIF_STRNCPY(bss->ifname, os_name, sizeof(bss->ifname));
		WLIF_STRNCPY(bss->nvifname, prefix, sizeof(bss->nvifname));
	}
}

/* Apply the network credentials received from wps session to the bss */
static void
wl_wlif_apply_map_backhaul_creds(wlif_bss_t *bss, wlif_wps_nw_creds_t *creds)
{
	char nv_name[WLIF_MIN_BUF] = {0};
	char *val = "", *prefix;
	bool wps_v2 = FALSE, akm_has_sae = FALSE, is_band_6g;
	char bh_sta_list[NVRAM_MAX_VALUE_LEN] = {0};

	prefix = bss->nvifname;

	is_band_6g = (wl_wlif_get_band_type(bss->ifname) == 0);

	/* ssid */
	snprintf(nv_name, sizeof(nv_name), "%s_ssid", prefix);
	nvram_set(nv_name, creds->ssid);

	val = nvram_safe_get("wps_version2");
	if (!strcmp(val, "enabled")) {
		wps_v2 = TRUE;
	}

	/* for wps version 2 force psk2 if psk1 is provided. */
	if (wps_v2 == TRUE) {
		if (creds->akm & WLIF_WPA_AKM_PSK) {
			creds->akm |= WLIF_WPA_AKM_PSK2;
		}
		if (creds->encr & WLIF_WPA_ENCR_TKIP) {
			creds->encr |= WLIF_WPA_ENCR_AES;
		}
	}

	/* akm */
	snprintf(nv_name, sizeof(nv_name), "%s_akm", prefix);
	if (creds->akm_str[0] != '\0') {
		akm_has_sae = (strstr(creds->akm_str, "sae") != NULL);
		nvram_set(nv_name, creds->akm_str);
	} else {
		val = "";
		switch (creds->akm) {
			case WLIF_WPA_AKM_PSK2:
				if (is_band_6g) {
					val = "sae sae-ext";
				} else {
					val = "psk2 sae sae-ext";
				}
				akm_has_sae = TRUE;
				break;

			case WLIF_WPA_AKM_PSK | WLIF_WPA_AKM_PSK2:
				val = "psk psk2";
				break;

			default:
				dprintf("Received akm %d \n", creds->akm);
				break;
		}
		nvram_set(nv_name, val);
	}

	/* crypto */
	snprintf(nv_name, sizeof(nv_name), "%s_crypto", prefix);
	if (creds->encr_str[0] != '\0') {
		nvram_set(nv_name, creds->encr_str);
	} else {
		/* Force crypto to aes for sae transition mode */
		if (akm_has_sae) {
			if (wl_wlif_get_chip_cap(bss->ifname, "gcmp")) {
				val = "aes+gcmp256";
			} else {
				val = "aes";
			}
		} else {
			val = "";
		}

		if (!akm_has_sae) {
			switch (creds->encr) {
			case WLIF_WPA_ENCR_AES:
				val = "aes";
				break;

			case WLIF_WPA_ENCR_TKIP | WLIF_WPA_ENCR_AES:
				val = "tkip+aes";
				break;

			default:
				dprintf("Received encr %d \n", creds->encr);
				break;
			}
		}
		nvram_set(nv_name, val);
	}

	/* wpa-psk */
	snprintf(nv_name, sizeof(nv_name), "%s_wpa_psk", prefix);
	nvram_set(nv_name, creds->nw_key);

	/* Add ifname to map_bhsta_ifnames, if not already */
	val = nvram_safe_get("map_bhsta_ifnames");
	if (!find_in_list(val, bss->ifname)) {
		strncpy_n(bh_sta_list, val, sizeof(bh_sta_list));
		/* If add_to_list is sucessfull set the NVRAM */
		if (add_to_list(bss->ifname, bh_sta_list, sizeof(bh_sta_list)) == 0) {
			nvram_set("map_bhsta_ifnames", bh_sta_list);
		}
	}

	nvram_commit();
}

/* Configuration of multiap backhaul station interface from the credentials received using wps
 * 1: Get the candidate multiap backhaul sta list from the lan_ifnames nvram.
 * 2: If nvram map_bhsta_ifnames is defined than apply the credentials to each interface listed
 *    in the nvram.
 * 3: If nvram map_bhsta_ifnames is not defined than backhaul sta selection is done by checking for
 *    backhaul connectivity using backhaul ssid scan. The scan is perfomed sequentially on each
 *    radio using band order (6G radio followed by 5G radio and 2G radio).
 * 4: Apply the settings on selected backhaul sta interface.
 *
 */
int
wl_wlif_map_configure_backhaul_sta_interface(wlif_bss_t *bss_in, void *creds, bool is_dpp)
{
	char *bh_sta_list = nvram_safe_get("map_bhsta_ifnames");
	wlif_bss_list_t	bss_list;
	wlif_bss_t *bss = NULL;
	int idx = 0, ret = -1;
	char bh_ifname[IFNAMSIZ] = {0};
	char tmp[WLIF_MIN_BUF] = {0};
	char *ssid = NULL;

	if (is_dpp) {
		ssid = ((wlif_dpp_creds_t *)creds)->ssid;
	} else {
		ssid = ((wlif_wps_nw_creds_t *)creds)->ssid;
	}

	if (ssid[0] == '\0') {
		cprintf("Err: shared %s empty backhaul ssid received after wps\n", __func__);
		return -1;
	}

	memset(&bss_list, 0, sizeof(bss_list));

	wl_wlif_map_get_candidate_bhsta_bsslist(&bss_list);

	/* If the backhaul STA list is present, just apply the backhaul STA credentials in all the
	 * interfaces in the list
	 */
	if (strlen(bh_sta_list) > 0) {
		cprintf("Info: shared %s apply backhaul SSID %s in ifnames %s\n", __func__,
			ssid, bh_sta_list);
		for (idx = 0; idx < bss_list.count; idx++) {
			bss = &bss_list.bss[idx];
			if (bss->ifname[0] == '\0') {
				continue;
			}
			if (find_in_list(bh_sta_list, bss->ifname)) {
				wl_wlif_update_backhaul_sta_settings(bss, creds, is_dpp);
			} else {
				// unset map nvram and change mode from sta to AP
				nvram_unset(strcat_r_s(bss->nvifname, "_map", tmp, sizeof(tmp)));
				nvram_set(strcat_r_s(bss->nvifname, "_mode", tmp, sizeof(tmp)),
					"ap");
			}
		}
		ret = 0;
	} else if (is_dpp) {
		if (!bss_in) {
			cprintf("Err: shared %s bss cannot be NULL in DPP\n", __func__);
			return -1;
		}

		dprintf("Info: shared %s apply the settings received from DPP to ifname %s\n",
			__func__, bss_in->ifname);
		wl_wlif_apply_dpp_creds(bss_in, creds);
		nvram_set("map_onboarded", "1");

		// unset map nvram and change mode from sta to AP for all other bSTA interfaces
		for (idx = 0; idx < bss_list.count; idx++) {
			bss = &bss_list.bss[idx];
			if (bss->ifname[0] == '\0') {
				continue;
			}
			if (strcmp(bss->ifname, bss_in->ifname)) {
				nvram_set(strcat_r_s(bss->nvifname, "_mode", tmp,
					sizeof(tmp)), "ap");
				nvram_unset(strcat_r_s(bss->nvifname, "_map", tmp,
					sizeof(tmp)));
			}
		}
		ret = 0;
	} else {
		wl_wlif_select_bhsta_from_bsslist(&bss_list, ssid, bh_ifname,
			sizeof(bh_ifname));
		if (bh_ifname[0] != '\0') {
			cprintf("Info: shared %s selected backhaul station ifname "
				"%s for backhaul ssid %s\n", __func__, bh_ifname, ssid);
			for (idx = 0; idx < bss_list.count; idx++) {
				bss = &bss_list.bss[idx];
				if (bss->ifname[0] == '\0') {
					continue;
				}
				if (!strcmp(bss->ifname, bh_ifname)) {
					// apply the settings received from wps;
					wl_wlif_apply_map_backhaul_creds(bss, creds);
					nvram_set("map_onboarded", "1");
					nvram_unset("wps_on_sta");
				} else {
					// unset map nvram and change mode from sta to AP
					nvram_set(strcat_r_s(bss->nvifname, "_mode", tmp,
						sizeof(tmp)), "ap");
					nvram_unset(strcat_r_s(bss->nvifname, "_map", tmp,
						sizeof(tmp)));
				}
			}
			ret = 0;
		} else {
			cprintf("Err: shared %s multiap backhaul ifname not found for "
				"backhaul ssid = %s \n", __func__, ssid);
			// In case of failure restore ap_scan parameter to 1 in supplicant.
			for (idx = 0; idx < bss_list.count; idx++) {
				bss = &bss_list.bss[idx];
				if (bss->ifname[0] != '\0') {
					wl_wlif_wpa_supplicant_update_ap_scan(bss->ifname,
						bss->nvifname, 1);
				}
			}
			ret = -1;
		}
	}

	return ret;
}

/* Updates the bsta  settings will be applied to the provided bss pointer only */
int
wl_wlif_update_backhaul_sta_settings(wlif_bss_t *bss_in, void *creds, bool is_dpp)
{
	assert(bss_in);
	if (is_dpp) {
		// apply the settings received from dpp
		wl_wlif_apply_dpp_creds(bss_in, creds);
	} else {
		// apply the settings received from wps;
		wl_wlif_apply_map_backhaul_creds(bss_in, creds);
	}
	nvram_set("map_onboarded", "1");
	nvram_unset("wps_on_sta");
	return 0;
}

int
wl_wlif_map_wps_configure_backhaul_sta_interface(wlif_bss_t *bss_in, wlif_wps_nw_creds_t *creds)
{
	return wl_wlif_map_configure_backhaul_sta_interface(bss_in, creds, 0);
}

int
wl_wlif_map_dpp_configure_backhaul_sta_interface(wlif_bss_t *bss_in, wlif_dpp_creds_t *creds)
{
	return wl_wlif_map_configure_backhaul_sta_interface(bss_in, creds, 1);
}

/* Check whether the network block with particular ID exist in the supplicant or not */
static int
wl_wlif_wpa_supp_is_network_id_exists(char *ifname, unsigned long int network_id)
{
	FILE *fp;
	char cmd[2*WLIF_BUF_512] = {0};
	char nvifname[IFNAMSIZ] = {0}, result[256] = {0x0};
	bool found = FALSE;

	if (osifname_to_nvifname(ifname, nvifname, sizeof(nvifname))) {
		cprintf("Err: %s osifname_to_nvifname failed for %s\n",
			__func__, ifname);
		return found;
	}

	snprintf(cmd, sizeof(cmd), "wpa_cli -i %s get_network %lu ssid",
		ifname, network_id);
	dprintf("Info: rc: %d: %s\n", __LINE__, cmd);
	fp = popen(cmd, "r");
	if (fgets(result, sizeof(result), fp) != NULL) {
		if (strncmp(result, "FAIL\n", sizeof(result))) {
			found = TRUE;
		}
	}

	pclose(fp);

	return found;
}

/* Apply the credentials on all the supplicants except from the one where it got the DPP
 * credentials. Because, the supplicant applies it on the one which it got the credentials. This is
 * to support the case where the STA gets DPP credentials on STA interface but the backhaul BSS
 * is not present on that band.
 *
 * Also for WPS case, ifname will be NULL, so we need to apply it on all the supplicants
 */
void
wpa_supp_map_apply_creds_to_all_supp(char *ifname, wpa_connection_type_t connection_type)
{
	char *bh_sta_list = nvram_safe_get("map_bhsta_ifnames");
	char bhsta_ifname[IFNAMSIZ] = {0}, *next;

	if (strlen(bh_sta_list) == 0) {
		return;
	}

	foreach(bhsta_ifname, bh_sta_list, next) {

		/* Skip the ifname if provided. This is from where the DPP credentials received */
		if (ifname && (strncmp(bhsta_ifname, ifname, sizeof(bhsta_ifname)) == 0)) {
			dprintf("\n%s: %d skip ifname %s\n", __func__, __LINE__, ifname);
			continue;
		}

		wl_wlif_apply_creds_to_supplicant(bhsta_ifname, 0, connection_type);

		/* if the second network ID present, apply there as well.
		 * This will be present in case of SmartMesh where we have one network block
		 * with BSSID and one without
		 */
		if (wl_wlif_wpa_supp_is_network_id_exists(bhsta_ifname, 1)) {
			wl_wlif_apply_creds_to_supplicant(bhsta_ifname, 1, connection_type);
		}
	}
}

#endif	/* MULTIAP */
#endif	/* CONFIG_HOSTAPD */

/* Supported rate bitmap control feature initially requested by LGI, but make it a common feature
 * Supported rate bitmap definition
 * b19b18b17b16b15b14b13b12b11b10b9b8b1b7b6b5b4b3b2b1b0
 * mcs7mcs6mcs5mcs4mcs3mcs2mcs1mcs054Mbps48Mbps36Mbps24Mbps18Mbps12Mpbs9Mbps6Mbps11Mbps5.5Mbps2Mps
 * 1Mbps
 */

static bit2rate_map_t tbl_2g[] = {
	{BIT0, 2},      /* 1 Mbps */
	{BIT1, 4},      /* 2 Mbps */
	{BIT2, 11},     /* 5.5 Mbps */
	{BIT4, 12},     /* 6 Mbps */
	{BIT5, 18},     /* 9 Mbps */
	{BIT3, 22},     /* 11  Mbps */
	{BIT6, 24},     /* 12 Mbps */
	{BIT7, 36},     /* 18 Mbps */
	{BIT8, 48},     /* 24 Mbps */
	{BIT9, 72},     /* 36 Mbps */
	{BIT10, 96},    /* 48 Mbps */
	{BIT11, 108},   /* 54 Mbps */
	{BIT12, 0},     /* MCS 0 */
	{BIT13, 1},     /* MCS 1 */
	{BIT14, 2},     /* MCS 2 */
	{BIT15, 3},     /* MCS 3 */
	{BIT16, 4},     /* MCS 4 */
	{BIT17, 5},     /* MCS 5 */
	{BIT18, 6},     /* MCS 6 */
	{BIT19, 7},     /* MCS 7 */
};

static bit2rate_map_t tbl_5g[] = {
	{BIT0, 12},     /* 6 Mbps */
	{BIT1, 18},     /* 9 Mbps */
	{BIT2, 24},     /* 12 Mbps */
	{BIT3, 36},     /* 18 Mbps */
	{BIT4, 48},     /* 24 Mbps */
	{BIT5, 72},     /* 36 Mbps */
	{BIT6, 96},     /* 48 Mbps */
	{BIT7, 108},    /* 54 Mbps */
	{BIT8, 0},      /* MCS 0 */
	{BIT9, 1},      /* MCS 1 */
	{BIT10, 2},     /* MCS 2 */
	{BIT11, 3},     /* MCS 3 */
	{BIT12, 4},     /* MCS 4 */
	{BIT13, 5},     /* MCS 5 */
	{BIT14, 6},     /* MCS 6 */
	{BIT15, 7},     /* MCS 7 */
};

#define BASIC_RATES_BITS_COUNT_2G	12
#define BASIC_RATES_BITS_COUNT_5G	8
#define SUPPORTED_RATES_BITS_COUNT_2G	20	/* 12 legacy rates + 8 ht rates */
#define SUPPORTED_RATES_BITS_COUNT_5G	16	/* 8 legacy rate + 8 ht rates */

int
wl_rateset_get_bitmap_index(bit2rate_map_t *tbl, int tbl_sz, int i, int *l)
{
	if (!(tbl && l))
		return -1;

	for (*l = 0; *l < tbl_sz; (*l)++) {
		 if (i == tbl[*l].bit) {
			 return 0;
		 }
	}

	/* if we are out out the for loop, then nothing was found. */
	return -2;
}

/* function from wlu_common.c of same name */
void
wl_rateset_init_fields(wl_rateset_args_u_t* rs, int rsver)
{
	switch (rsver) {
		case RATESET_ARGS_V1:
			/* NO version support. */
			break;
		case RATESET_ARGS_V2:
			rs->rsv2.version = rsver;
			break;
			/* add new versions here */
		default:
			/* nothing needed here */
			break;
	}
}

/* function from wlu_common.c of same name */
void
wl_rateset_get_fields(wl_rateset_args_u_t *rs, int rsver, uint32 **rscount, uint8 **rsrates,
		uint8 **rsmcs, uint16 **rsvht_mcs, uint16 **rshe_mcs)
{
	switch (rsver) {
		case RATESET_ARGS_V1:
			if (rscount)
				*rscount = &rs->rsv1.count;
			if (rsrates)
				*rsrates = rs->rsv1.rates;
			if (rsmcs)
				*rsmcs = rs->rsv1.mcs;
			if (rsvht_mcs)
				*rsvht_mcs = rs->rsv1.vht_mcs;
			break;
		case RATESET_ARGS_V2:
			if (rscount)
				*rscount = &rs->rsv2.count;
			if (rsrates)
				*rsrates = rs->rsv2.rates;
			if (rsmcs)
				*rsmcs = rs->rsv2.mcs;
			if (rsvht_mcs)
				*rsvht_mcs = rs->rsv2.vht_mcs;
			if (rshe_mcs)
				*rshe_mcs = rs->rsv2.he_mcs;
			break;
			/* add new length returning here */
		default:
			/* nothing needed here */
			break;
	}
}

/* code modified based on wl_get_rateset_args_info from wlu_common.c */
int
wl_rateset_get_args_info(void *wl, int *rs_len, int *rs_ver)
{
	int err = 0;
	wl_wlc_version_t wlc_ver;
	wl_rateset_args_v2_t wlrs;
	wl_rateset_args_v2_t *wlrs2;
	char buf[WLC_IOCTL_MEDLEN] = {0};

	memset(&wlc_ver, 0, sizeof(wlc_ver));
	err = wl_iovar_get(wl, "wlc_ver", &wlc_ver, sizeof(wl_wlc_version_t));
	if (err == BCME_OK) {
		/* rateset args query is available from wlc_ver_major >= 9 */
		if ((wlc_ver.wlc_ver_major >= 9)) {
			/* Now, query the wl_rateset_args_t version, by giving version=0 and
			 * length as 4 bytes ssizeof(int32).
			 */
			memset(&wlrs, 0, sizeof(wlrs));
			err = wl_iovar_getbuf(wl, "rateset", &wlrs, sizeof(int32), buf,
					sizeof(buf));
			if (err == BCME_OK) {
				wlrs2 = (wl_rateset_args_v2_t *)buf;
				*rs_ver = wlrs2->version;
				switch (*rs_ver) {
					case RATESET_ARGS_V2:
						*rs_len = sizeof(wl_rateset_args_v2_t);
						break;
						/* add new length returning here */
					default:
						*rs_len = 0; /* ERROR */
						err = BCME_UNSUPPORTED;
				}
			}
		} else {
			*rs_ver = RATESET_ARGS_V1;
			*rs_len = sizeof(struct wl_rateset_args_v1);
		}
	} else {
		/* for old branches which doesn't even support wlc_ver */
		*rs_ver = RATESET_ARGS_V1;
		*rs_len = sizeof(wl_rateset_args_v1_t);
		err = BCME_OK;
	}

	return err;
}

bool
rateset_overwrite_by_supportedRatesBitmap(char *name, char *prefix)
{
	bool rateControlBitmap = FALSE;
	char *sr_bitmap_str, *br_bitmap_str;
	uint16 br_bitmap = 0;
	uint32 sr_bitmap = 0xffffffff;
	char *ptr;
	int i, j, l, k, bandtype, ret, bitlen, srbitlen, tbl_sz, rslen = 0, rsver = 0;
	uint8 *rsrates = NULL, *rsmcs = NULL;
	uint32 *rscount = NULL;
	bit2rate_map_t *tbl;
	char tmp[100];
	wl_rateset_args_u_t defrs;

	rateControlBitmap = (atoi(nvram_safe_get(WLIF_NVRAM_SUPPORT_RATE_BITMAP)) == 1) ?
			TRUE : FALSE;

	if (!rateControlBitmap)
		return FALSE;

	sr_bitmap_str = nvram_safe_get(strcat_r_s(prefix, "supported_rates_bitmap", tmp,
		sizeof(tmp)));
	br_bitmap_str = nvram_safe_get(strcat_r_s(prefix, "basic_rates_bitmap", tmp,
		sizeof(tmp)));
	sr_bitmap = (uint32) strtoul(sr_bitmap_str, &ptr, 16);
	br_bitmap = (uint16) strtoul(br_bitmap_str, &ptr, 16);

	printf("%s: sr_bitmap_str: %s (%x) br_bitmap_str: %s (%x)\n",
		__FUNCTION__, sr_bitmap_str, sr_bitmap, br_bitmap_str, br_bitmap);

	if ((sr_bitmap == 0) || (br_bitmap == 0)) {
		printf("%s: either one or both nvram for sr_bitmap and br_bitmap are missing\n",
				__FUNCTION__);
		return FALSE;
	}

	/* Read it back, and set bandtype accordingly */
	wl_ioctl(name, WLC_GET_BAND, &bandtype, sizeof(bandtype));

	if (bandtype == WLC_BAND_2G) {
		tbl = tbl_2g;
		tbl_sz = sizeof(tbl_2g) / sizeof(bit2rate_map_t);
		srbitlen = SUPPORTED_RATES_BITS_COUNT_2G;
		bitlen = BASIC_RATES_BITS_COUNT_2G;
	} else {
		tbl = tbl_5g;
		tbl_sz = sizeof(tbl_5g) / sizeof(bit2rate_map_t);
		srbitlen = SUPPORTED_RATES_BITS_COUNT_5G;
		bitlen = BASIC_RATES_BITS_COUNT_5G;
	}

	if ((ret = wl_rateset_get_args_info(name, &rslen, &rsver)) < 0) {
		printf("%s: wl_rateset_get_args_info failed\n", __FUNCTION__);
		return FALSE;
	}
	wl_rateset_init_fields(&defrs, rsver);

	if ((ret = wl_iovar_get(name, "rateset", &defrs, rslen)) < 0) {
		printf("%s: wl_iovar_get rateset failed\n", __FUNCTION__);
		return FALSE;
	}
	wl_rateset_get_fields(&defrs, rsver, &rscount, &rsrates, &rsmcs, NULL, NULL);

	for (j = i = 0; i < bitlen; i++) {
		if (!(sr_bitmap & (1 << i)) && (br_bitmap & (1 << i))) {
			printf("%s: %d bit from sr_bitmap (%x) and br_bitmap (%x) don't match\n",
					__FUNCTION__, i, sr_bitmap, br_bitmap);
			return FALSE;
		}
		if (sr_bitmap & (1 << i)) {
			if (wl_rateset_get_bitmap_index(tbl, tbl_sz, i, &l) < 0) {
				printf("%s: can't find bit %d in bitmap table\n", __FUNCTION__, i);
				return FALSE;
			}
			rsrates[j] = tbl[l].rate;
			rsrates[j] = (br_bitmap & (1 << i)) ?
					(rsrates[j] | 0x80) : (rsrates[j] & ~0x80);
			j++;
		}
	}

	for (i = 0; i < srbitlen - bitlen; i++) {
		(sr_bitmap & (1 << (i + bitlen))) ? setbit(rsmcs, i) :
			clrbit(rsmcs, i);
	}

	/* check for no basic rates */
	j = 0;	/* number of basic rate count */
	k = 0;	/* number of rate count */
	for (i = 0; i < bitlen; i++) {
		if (rsrates[i]) {
			k++;
			if (rsrates[i] & 0x80)
				j++;
		}
	}

	if (j == 0) {
		printf("%s: missing basic rate\n", __FUNCTION__);
		return FALSE;
	}

	*rscount = k;

	if (wl_iovar_set(name, "rateset", &defrs, rslen) < 0) {
		printf("%s: wl_iovar_set rateset failed\n", __FUNCTION__);
		return FALSE;
	}

	return TRUE;
}

int
wl_interface_find(char *ifname)
{
	char *proc_net_dev = "/proc/net/dev";
	FILE *fp = NULL;
	char buf[400];
	char *c, *name;
	int ret = -1;

	if (!ifname)
		return ret;

	/* eat first two lines */
	if (!(fp = fopen(proc_net_dev, "r")) ||
			!fgets(buf, sizeof(buf), fp) ||
			!fgets(buf, sizeof(buf), fp)) {
		goto exit;
	}

	while (fgets(buf, sizeof(buf), fp)) {
		c = buf;
		while (isspace(*c))
			c++;
		if (!(name = strsep(&c, ":")))
			continue;
		if (!strcmp(ifname, name)) {
			ret = 0;
			break;
		}
	}
exit:
	if (fp)
		fclose(fp);

	return ret;
}

/* Utility function to get a space separated string listing primary WLAN radio interface OS names
 * matching the band_needle.
 * For available band_needle types, see macros around WLC_BAND_2G, WLC_BAND_5G, WLC_BAND_6G.
 * Pass WLC_BAND_ALL to get all WLAN interface names.
 *
 * Return value is the number of WLAN radio interfaces meeting the criteria.
 *
 * If ret_buf is NULL or ret_buf_len is zero, the returned number is still valid.
 * If ret_buf_len is insufficient, the list may be incomplete.
 */
int
wl_wlif_get_wlan_ifnames(char *ret_buf, size_t ret_buf_len, int band_needle)
{
	int ret = 0;
	size_t remaining_len = ret_buf_len;
	char nv_ifname[80], *next, *lan_ifnames = nvram_safe_get("lan_ifnames");

	if (ret_buf && ret_buf_len) {
		bzero(ret_buf, ret_buf_len);
	}
	foreach(nv_ifname, lan_ifnames, next) {
		char os_ifname[80];
		size_t os_ifname_len;

		nvifname_to_osifname(nv_ifname, os_ifname, sizeof(os_ifname));
		if (wl_probe(os_ifname) != 0) {
			/* not a WLAN interface */
			continue;
		}
		if (band_needle == WLC_BAND_2G || band_needle == WLC_BAND_5G ||
				band_needle == WLC_BAND_6G) {
			int ifname_band = WLC_BAND_INVALID;
			if (wl_ioctl(os_ifname, WLC_GET_BAND, &ifname_band, sizeof(ifname_band))) {
				ifname_band = dtoh32(ifname_band);
			}
			if (ifname_band != band_needle) {
				/* band type mismatch */
				continue;
			}
		}
		ret++;	/* increment count of matching WLAN interface */
		os_ifname_len = strnlen(os_ifname, sizeof(os_ifname));
		if (!ret_buf || (remaining_len < (os_ifname_len + 2))) {
			/* no buffer to write the ifname into */
			continue;
		}
		if (ret > 1) {
			strncat(ret_buf, " ", ret_buf_len);
			remaining_len -= 1;
		}
		strncat(ret_buf, os_ifname, ret_buf_len);
		remaining_len -= os_ifname_len;
	}

	return ret;
}

#ifdef CONFIG_HOSTAPD

/* Helper fn to check for ftsae support based on corerev */
bool
hapd_wpasupp_is_ftsae_supported(char *nv_ifname)
{
	wlc_rev_info_t rev;
	char *ifname, tmp[WLIF_MAX_BUF] = {0};

	ifname = nvram_safe_get(strcat_r_s(nv_ifname, "_ifname", tmp, sizeof(tmp)));
	memset(&rev, 0, sizeof(rev));
	wl_ioctl(ifname, WLC_GET_REVINFO, &rev, sizeof(rev));

	return (rev.corerev < 128) ? FALSE : TRUE;
}

/* Wrapper fn to get security info */
void
hapd_wpasupp_get_security_details(char *nv_ifname, int *out_akm)
{
	hapd_wpasupp_get_security_details_mrsno(nv_ifname, out_akm, 0, 0, 0);
}

/* Helper fn to get security info */
void
hapd_wpasupp_get_security_details_mrsno(char *nv_ifname, int *out_akm,
		int mrsno, bool rsno, bool rsnop)
{
	char nv_name[WLIF_MAX_BUF] = {0}, tmp[WLIF_MAX_BUF] = {0}, *akm_val, *next;
	int akm = HAPD_AKM_OPEN;
	bool is_band_6g = FALSE;

	// Check for wep security
	snprintf(nv_name, sizeof(nv_name), "%s_wep", nv_ifname);
	if (!strcmp(nvram_safe_get(nv_name), "enabled")) {
		akm = HAPD_AKM_WEP;
	} else {
		snprintf(nv_name, sizeof(nv_name), "%s_akm", nv_ifname);
		akm_val = nvram_safe_get(nv_name);

		is_band_6g = (wl_wlif_get_band_type(nv_ifname) == 0);

		foreach(tmp, akm_val, next) {
			if (!mrsno || (!is_band_6g && !rsno && !rsnop))
			{
#ifndef RDKB
				if (akm < HAPD_AKM_WPA && !strcmp(tmp, "psk")) { /* WPA-PSK */
					akm |= HAPD_AKM_PSK;
				}
#endif /* RDKB */
				if (akm < HAPD_AKM_WPA && !strcmp(tmp, "psk2")) { /* WPA2-PSK */
					akm |= HAPD_AKM_PSK2;
				}
				/* WPA-EAP/1x */
				if (!strcmp(tmp, "wpa") && (!akm || akm == HAPD_AKM_WPA2)) {
					akm |= HAPD_AKM_WPA;
				}
				/* WPA2-EAP/1x */
				if (!strcmp(tmp, "wpa2") &&
				(!akm || akm == HAPD_AKM_WPA || akm == HAPD_AKM_WPA3)) {
					akm |= HAPD_AKM_WPA2;
				}
				if (!strcmp(tmp, "psk2ft")) {
					akm |= HAPD_AKM_PSK2_FT;
				}
				if (!strcmp(tmp, "psk2sha256")) {
					akm |= HAPD_AKM_PSK2_SHA256;
				}
				if (!strcmp(tmp, "osen")) {
					akm = HAPD_AKM_WPA2_OSEN;
				}
			}
			if (!mrsno || (rsno && !rsnop) ||
					(is_band_6g && !rsno && !rsnop)) {
				if (!strcmp(tmp, "wpa3")) {
					akm |= HAPD_AKM_WPA3;
				}
				if (!strcmp(tmp, "sae")) {
					akm |= HAPD_AKM_WPA3_SAE;
				}
				if (!strncmp(tmp, "saeft", sizeof("saeft")) &&
					hapd_wpasupp_is_ftsae_supported(nv_ifname)) {
					akm |= HAPD_AKM_WPA3_SAE_FT;
				}
				if (!strcmp(tmp, "dpp")) {
					akm |= HAPD_AKM_WPA3_DPP;
				}
				if (!strcmp(tmp, "owe")) {
					akm = HAPD_AKM_OWE;
				}
				if (!strcmp(tmp, "suite-b")) {
					akm |= HAPD_AKM_WPA3_SUITE_B;
				}
				if (!strcmp(tmp, "suite-b ")) {
					akm |= HAPD_AKM_WPA3_SUITE_B;
				}
			}
			if (!mrsno || (!rsno && rsnop)) {
				if (!strcmp(tmp, "sae-ext")) {
					akm |= HAPD_AKM_WPA3_SAE_EXT;
				}
				if (!strcmp(tmp, "saeft-ext") &&
						hapd_wpasupp_is_ftsae_supported(nv_ifname)) {
					akm |= HAPD_AKM_WPA3_SAE_FT_EXT;
				}
			}
#ifdef CONFIG_PASN
			if (!strcmp(tmp, "pasn")) {
				akm |= HAPD_AKM_PASN;
			}
#endif /* CONFIG_PASN */
		}
	}

#ifdef CONFIG_PASN
	if ((akm & HAPD_AKM_PASN) && !(akm & HAPD_AKM_WPA3_SAE)) {
		/* Disable PASN if SAE is not enabled */
		akm = HAPD_AKM_WPA3_SAE;
	}
#endif /* CONFIG_PASN */

	/* WFA cert req: WPA, PSK should not supported when SAE enabled.
	 * So clear  WPA, PSK bits to disable TKIP
	 */
	if ((akm & HAPD_AKM_WPA3_SAE) ||
		(akm & HAPD_AKM_WPA3_SUITE_B)) {
		dprintf("Info: rc: %d: WPA3-Ent/SAE set: Unset WPA/PSK to disable TKIP\n",
			__LINE__);
		if (akm & HAPD_AKM_WPA)
			akm &= ~HAPD_AKM_WPA;
		if (akm & HAPD_AKM_PSK)
			akm &= ~HAPD_AKM_PSK;
	}

	*out_akm = akm;
}

/* Helper fn To check if fbt is enabled in AP */
int hapd_fbt_enabled(char *nv_ifname)
{
	char nv_name[WLIF_MAX_BUF] = {0};
	int fbt = 0, fbt_ap = 0, wbd_fbt = 0;
	int fbt_enabled = 0;
	int map_mode = 0;
	char *ptr = NULL;

	map_mode = (int)strtol(nvram_safe_get("multiap_mode"), NULL, 0);

	if (map_mode > 0) {
		/* WBD enabled. FBT by WBD */
		snprintf(nv_name, sizeof(nv_name), "%s_wbd_fbt", nv_ifname);
		ptr  = nvram_safe_get(nv_name);
		if (ptr != NULL) {
			wbd_fbt = atoi(ptr);
		}
	}

	snprintf(nv_name, sizeof(nv_name), "%s_fbt", nv_ifname);
	ptr  = nvram_safe_get(nv_name);
	if (ptr != NULL) {
		fbt = atoi(ptr);
	}

	snprintf(nv_name, sizeof(nv_name), "%s_fbt_ap", nv_ifname);
	ptr = nvram_safe_get(nv_name);
	if (ptr != NULL) {
		fbt_ap = atoi(ptr);
	}

	if ((wbd_fbt || fbt) && fbt_ap) {
		fbt_enabled = 1;
	}

	return fbt_enabled;
}

/* Helper fn to get key mgmt info */
void
hapd_wpasupp_get_key_mgmt(char *nv_ifname, int fbt_enabled, int akm, char *key_mgmt)
{
	char nv_name[WLIF_MAX_BUF] = {0};
	size_t key_mgmt_sz = WLIF_MAX_BUF;

	snprintf(nv_name, sizeof(nv_name), "%s_mfp", nv_ifname);
	bool mfp_required = nvram_match(nv_name, "2");
	bool mfp_capable = nvram_match(nv_name, "1");

	snprintf(nv_name, sizeof(nv_name),  "%s_mode", nv_ifname);
	bool ap_mode = nvram_match(nv_name, "ap");

	if (mfp_required) { /* MFP is REQUIRED */
		if (akm == HAPD_AKM_WPA || akm == HAPD_AKM_WPA2 ||
				(akm == (HAPD_AKM_WPA | HAPD_AKM_WPA2))) {
			/* wpa, wpa2 and mixed mode enterprise security */
			snprintf(key_mgmt, WLIF_MAX_BUF, "%s",
				(fbt_enabled ? HAPD_KEY_MGMT_EAP_FT : HAPD_KEY_MGMT_EAP_SHA256));
		} else if (akm == HAPD_AKM_PSK || akm == HAPD_AKM_PSK2 ||
				(akm == (HAPD_AKM_PSK | HAPD_AKM_PSK2)) ||
				(akm == (HAPD_AKM_PSK2_SHA256 | HAPD_AKM_PSK2)) ||
				(akm == (HAPD_AKM_PSK2 | HAPD_AKM_PSK2_FT)) ||
				(akm == (HAPD_AKM_PSK2 | HAPD_AKM_PSK2_FT |
				HAPD_AKM_PSK2_SHA256)) ||
				(akm == (HAPD_AKM_PSK2_FT | HAPD_AKM_PSK2_SHA256)) ||
				(akm == HAPD_AKM_PSK2_FT)) {
			/* wpa, wpa2 and mixed mode psk security */
			if (ap_mode) { /* AP mode */
				snprintf(key_mgmt, WLIF_MAX_BUF, "%s",
					(fbt_enabled ? HAPD_KEY_MGMT_WPA_PSK_FT :
					HAPD_KEY_MGMT_WPA_SHA256));
			} else { /* non AP mode */
				snprintf(key_mgmt, WLIF_MAX_BUF, "%s",
					(fbt_enabled ? HAPD_KEY_MGMT_WPA_PSK_FT :
					HAPD_KEY_MGMT_WPA_SHA256_PSK));
			}
		}
	} else {
		if (akm == HAPD_AKM_WPA || akm == HAPD_AKM_WPA2 ||
				(akm == (HAPD_AKM_WPA | HAPD_AKM_WPA2))) {
			/* wpa, wpa2 and mixed mode enterprise security */
			snprintf(key_mgmt, WLIF_MAX_BUF, "%s",
				(fbt_enabled ? HAPD_KEY_MGMT_EAP_FT : HAPD_KEY_MGMT_EAP));
		} else if (akm == HAPD_AKM_PSK || akm == HAPD_AKM_PSK2 ||
				(akm == (HAPD_AKM_PSK | HAPD_AKM_PSK2)) ||
				(akm == (HAPD_AKM_PSK2 | HAPD_AKM_PSK2_SHA256)) ||
				(akm == (HAPD_AKM_PSK2 | HAPD_AKM_PSK2_FT)) ||
				(akm == (HAPD_AKM_PSK2_SHA256 | HAPD_AKM_PSK2_FT)) ||
				(akm == (HAPD_AKM_PSK2 | HAPD_AKM_PSK2_FT |
				HAPD_AKM_PSK2_SHA256)) ||
				(akm == HAPD_AKM_PSK2_FT)) {
			/* wpa, wpa2 and mixed mode psk security */
			if (ap_mode) { /* AP mode */
				snprintf(key_mgmt, WLIF_MAX_BUF, "%s",
					(fbt_enabled ? HAPD_KEY_MGMT_WPA_PSK_FT :
					HAPD_KEY_MGMT_WPA));
			} else {
				snprintf(key_mgmt, WLIF_MAX_BUF, "%s",
					(fbt_enabled ? HAPD_KEY_MGMT_WPA_PSK_FT : (mfp_capable ?
					HAPD_KEY_MGMT_WPA_SHA256_PSK : HAPD_KEY_MGMT_WPA)));
			}
		} else if (akm == HAPD_AKM_WPA2_OSEN) {
			snprintf(key_mgmt, WLIF_MAX_BUF, "%s", HAPD_KEY_MGMT_OSEN);
		}
	}
	if (akm & HAPD_AKM_WPA3_SAE) {
		if (akm & HAPD_AKM_PSK2) {
			if (mfp_required) {
				add_to_list(HAPD_KEY_MGMT_WPA_SHA256, key_mgmt, key_mgmt_sz);
			} else {
				add_to_list(HAPD_KEY_MGMT_WPA, key_mgmt, key_mgmt_sz);
			}
			if ((akm & HAPD_AKM_PSK2_FT) && fbt_enabled) {
				add_to_list(HAPD_KEY_MGMT_FT_PSK, key_mgmt, key_mgmt_sz);
			}
		}

		add_to_list(HAPD_KEY_MGMT_SAE, key_mgmt, key_mgmt_sz);
		if ((akm & HAPD_AKM_WPA3_SAE_FT) && fbt_enabled) {
			add_to_list(HAPD_KEY_MGMT_FT_SAE, key_mgmt, key_mgmt_sz);
		}

		if (akm & HAPD_AKM_WPA3_DPP) {
			add_to_list(HAPD_KEY_MGMT_DPP, key_mgmt, key_mgmt_sz);
		}
	}
	if (akm == HAPD_AKM_WPA3_SAE_FT) {
		/* WPA3FTSAE */
		snprintf(key_mgmt, WLIF_MAX_BUF, "%s", HAPD_KEY_MGMT_FT_SAE);
	}
	if (akm & HAPD_AKM_WPA3_SAE_EXT) {
		if (akm & HAPD_AKM_WPA3_SAE) {
			add_to_list(HAPD_KEY_MGMT_SAE, key_mgmt, key_mgmt_sz);
		}
		if (akm & HAPD_AKM_PSK2) {
			if (mfp_required) {
				add_to_list(HAPD_KEY_MGMT_WPA_SHA256, key_mgmt, key_mgmt_sz);
			} else {
				add_to_list(HAPD_KEY_MGMT_WPA, key_mgmt, key_mgmt_sz);
			}
		}
		if ((akm & HAPD_AKM_WPA3_SAE_FT_EXT) && fbt_enabled) {
			add_to_list(HAPD_KEY_MGMT_FT_SAE_EXT, key_mgmt, key_mgmt_sz);
		}
		add_to_list(HAPD_KEY_MGMT_SAE_EXT, key_mgmt, key_mgmt_sz);
	}
	if (akm == HAPD_AKM_WPA3_SAE_FT_EXT) {
		/* WPA3FTSAE */
		snprintf(key_mgmt, WLIF_MAX_BUF, "%s", HAPD_KEY_MGMT_FT_SAE_EXT);
	}
	if (akm & HAPD_AKM_WPA3_SUITE_B) {
		/* WPA3 SUITE-B overrides other combinations */
		snprintf(key_mgmt, WLIF_MAX_BUF, "%s", HAPD_KEY_MGMT_SUITE_B);
	}

	if (akm == HAPD_AKM_WPA3_DPP) {
		/* WPA3DPP */
		snprintf(key_mgmt, WLIF_MAX_BUF, "%s", HAPD_KEY_MGMT_DPP);
	}
	if (akm == HAPD_AKM_OWE) {
		/* OWE */
		snprintf(key_mgmt, WLIF_MAX_BUF, "%s", HAPD_KEY_MGMT_OWE);
	}
	if (akm == HAPD_AKM_WPA3) {
		snprintf(key_mgmt, WLIF_MAX_BUF, "%s",
		(fbt_enabled ? HAPD_KEY_MGMT_EAP_SHA256_FT : HAPD_KEY_MGMT_EAP_SHA256));
	}
	if (akm == (HAPD_AKM_WPA2 | HAPD_AKM_WPA3)) {
		snprintf(key_mgmt, WLIF_MAX_BUF, "%s",
		(fbt_enabled ? HAPD_KEY_MGMT_EAP_FT_EAP_SHA256 : HAPD_KEY_MGMT_EAP_EAP_SHA256));
	}

	if (akm & HAPD_AKM_PSK2_SHA256) {
		if (!(strstr(key_mgmt, HAPD_KEY_MGMT_WPA_SHA256))) {
			strncat(key_mgmt, " "HAPD_KEY_MGMT_WPA_SHA256,
					strlen(HAPD_KEY_MGMT_WPA_SHA256) + 2);
		}
	}
#ifdef CONFIG_PASN
	if (akm == (HAPD_AKM_WPA3_SAE | HAPD_AKM_PASN))
		snprintf(key_mgmt, WLIF_MAX_BUF, "%s", HAPD_KEY_MGMT_SAE_PASN);
	if (akm == (HAPD_AKM_WPA3_SAE | HAPD_AKM_WPA3_SAE_EXT | HAPD_AKM_PASN))
		snprintf(key_mgmt, WLIF_MAX_BUF, "%s", HAPD_KEY_MGMT_SAE_EXT_PASN);
#endif /* CONFIG_PASN */
}

int
wl_wlif_find_out_mfp_cap_mrsno(int akm, int nv_mfp, int mrsno, bool rsno, bool rsnop,
		bool is_band_6g, bool mbo)
{
	if (mrsno) {
		if (is_band_6g) {
			return HAPD_MFP_REQ;
		} else {
			/* RSNO IEs */
			if (rsno || rsnop) {
				return HAPD_MFP_REQ;
			/* RSNE IE */
			} else {
				/* MFP should be set to capable, when MBO is enabled */
				if (mbo) {
					return HAPD_MFP_CAP;
				} else {
					return HAPD_MFP_OFF;
				}
			}
		}
	}

	if (akm & (HAPD_AKM_WPA3_SAE | HAPD_AKM_WPA3_SAE_FT | HAPD_AKM_WPA3_DPP |
			HAPD_AKM_OWE | HAPD_AKM_WPA3 | HAPD_AKM_WPA3_SUITE_B |
			HAPD_AKM_WPA3_SAE_EXT)) {
		if (akm & (HAPD_AKM_WEP | HAPD_AKM_PSK)) {
			/* Do not allow SAE combination with these modes */
			dprintf("Err: rc: %d: wrong akm setting\n", __LINE__);
			return -1;
		}
		if ((akm & (HAPD_AKM_PSK2 | HAPD_AKM_WPA2)) && nv_mfp != HAPD_MFP_REQ) {
			/* In mixed SAE case, set MFP to be capable,
			 * if MFP is not set to required.
			 */
			return HAPD_MFP_CAP;
		}
		/* In other cases, MFP should be required */
		return HAPD_MFP_REQ;
	}
	/* In case of pure WPA-PSK/WPA-Enterprise, MFP should be disabled */
	if ((akm == HAPD_AKM_PSK) || (akm == HAPD_AKM_WPA)) {
		return HAPD_MFP_OFF;
	}

	if (akm == HAPD_AKM_OPEN || akm == HAPD_AKM_WEP) {
		/* wps_cred_add_sae: do not add ieee80211w for open/wep */
		return -1;
	}
	return nv_mfp;
}

int
wl_wlif_find_out_mfp_cap(int akm, int nv_mfp)
{
	return wl_wlif_find_out_mfp_cap_mrsno(akm, nv_mfp, 0, 0, 0, 0, 1);
}

void
hapd_wpasupp_fill_pairwise(char *nv_ifname, char *cfg_arr_nvname, char *out_val, int out_sz)
{
	char nv_name[WLIF_MAX_BUF] = {0};
	char tmp_nv_name[WLIF_MAX_BUF] = {0};
	char *str;
	int mrsno = 0;
	int is_gcmp_supported;
	char ifname[IFNAMSIZ] = {0};
	bool ap_mode = 0;

	if (!nv_ifname || !cfg_arr_nvname || !out_val || (out_sz <= 0)) {
		dprintf("Err: %s wrong input\n", __FUNCTION__);
		return;
	}

	if (nvifname_to_osifname(nv_ifname, ifname, sizeof(ifname))) {
		cprintf("Err: %s failed to convert nvifname(%s) to osifname\n",
			__FUNCTION__, nv_ifname);
		return;
	}

	is_gcmp_supported = wl_wlif_get_chip_cap(ifname, "gcmp");

	/* build interface/bss specific nvram - wlX_nvram or wlX.Y_nvram */
	snprintf(nv_name, sizeof(nv_name), "%s_%s", nv_ifname, cfg_arr_nvname);

	if (nvram_match(nv_name, "tkip")) {
		snprintf(out_val, out_sz, "%s", HAPD_CIPHER_SUITE_TKIP);
	}
#ifdef RDKB
	else if (strstr(nvram_safe_get(nv_name), "aes")) {
		snprintf(out_val, out_sz, "%s", HAPD_CIPHER_SUITE_CCMP);
	}
#else /* RDKB */
	else if (nvram_match(nv_name, "aes")) {
		snprintf(out_val, out_sz, "%s", HAPD_CIPHER_SUITE_CCMP);
	} else if (nvram_match(nv_name, "tkip+aes") || nvram_match(nv_name, "aes+tkip")) {
		snprintf(out_val, out_sz, "%s %s", HAPD_CIPHER_SUITE_TKIP, HAPD_CIPHER_SUITE_CCMP);
	}
#endif /* RDKB */
	else if (nvram_match(nv_name, "gcmp256")) {
		if (is_gcmp_supported) {
			snprintf(out_val, out_sz, "%s", HAPD_CIPHER_SUITE_GCMP_256);
		} else {
			cprintf("Err: %s %s gcmp256 is not supported but crypto nvram is "
				"configured with gcmp256. So setting CCMP as pairwise to "
				"config file\n", __FUNCTION__, nv_ifname);
			snprintf(out_val, out_sz, "%s", HAPD_CIPHER_SUITE_CCMP);
		}
	}
	else if ((nvram_match(nv_name, "aes+gcmp256")) ||
			(nvram_match(nv_name, "gcmp256+aes"))) {
		snprintf(tmp_nv_name, sizeof(tmp_nv_name), "%s_mrsno", nv_ifname);
		str = nvram_safe_get(tmp_nv_name);

		if (str[0] != '\0') {
			mrsno = atoi(str);
		}

		snprintf(tmp_nv_name, sizeof(tmp_nv_name),  "%s_mode", nv_ifname);
		ap_mode = nvram_match(tmp_nv_name, "ap");

		if (!mrsno || !ap_mode) {
			if (is_gcmp_supported) {
				snprintf(out_val, out_sz, "%s %s",
					HAPD_CIPHER_SUITE_CCMP, HAPD_CIPHER_SUITE_GCMP_256);
			} else {
				snprintf(out_val, out_sz, "%s", HAPD_CIPHER_SUITE_CCMP);
			}
		} else {
			snprintf(out_val, out_sz, "%s", HAPD_CIPHER_SUITE_CCMP);
		}
	}
	else if (nvram_match(nv_name, "suite-b")) {
		snprintf(out_val, out_sz, "%s", HAPD_CIPHER_SUITE_SUITE_B);
	}
	else if (nvram_match(nv_name, "suite-b ")) {
		snprintf(out_val, out_sz, "%s", HAPD_CIPHER_SUITE_SUITE_B);
	}
	else {
		cprintf("Err: %s %s = '%s'\n", __FUNCTION__, nv_name, nvram_safe_get(nv_name));
	}

}

int
wl_wlif_prepare_r0kh_string(char *nv_ifname, char *out_val, int out_sz)
{
	char nv_name[WLIF_MAX_BUF] = {0};
	char fbt_name[WLIF_MIN_BUF], tar_name[WLIF_MIN_BUF];
	char *fbt_aps, *next;
	char r0kh[WLIF_MAX_BUF * 8];
	int r0kh_len = 0;
	int rem_len = sizeof(r0kh) - 1;
	int repeat = 0;
	char *fbt_r0_key, fbt_r0_hex_key[33];
	char *addr, *r0kh_id;

	/*
	 * Preparing the r0kh string
	 */
	snprintf(nv_name, sizeof(nv_name), "%s_fbt_aps", nv_ifname);
	fbt_aps = nvram_safe_get(nv_name);

	memset(fbt_name, 0, sizeof(fbt_name));
	memset(r0kh, 0, sizeof(r0kh));

	foreach(fbt_name, fbt_aps, next)
	{
		memset(tar_name, 0, sizeof(tar_name));
		memcpy(tar_name, fbt_name, sizeof(tar_name));
		memset(nv_name, 0, sizeof(nv_name));
		memset(fbt_r0_hex_key, 0, sizeof(fbt_r0_hex_key));
		/*
		 * r0kh
		 */
		snprintf(nv_name, sizeof(nv_name), "%s_addr", tar_name);
		if (nvram_safe_get(nv_name) == NULL) {
			continue;
		}

		snprintf(nv_name, sizeof(nv_name), "%s_addr", tar_name);
		addr = nvram_safe_get(nv_name);

		snprintf(nv_name, sizeof(nv_name), "%s_r0kh_id", tar_name);
		r0kh_id = nvram_safe_get(nv_name);

		snprintf(nv_name, sizeof(nv_name), "%s_r0kh_key", tar_name);
		fbt_r0_key = nvram_safe_get(nv_name);

		if (addr == NULL || r0kh_id == NULL || fbt_r0_key == NULL) {
			continue;
		}

		r0kh_len += strlen(addr);
		r0kh_len += strlen(r0kh_id);
		/* Considering the spaces used between the fields */
		r0kh_len += strlen("  ");
		if (repeat) {
			r0kh_len += strlen("\nr0kh=");
		}

		/* Considering the length of fbt_r0_hex_key */
		if (r0kh_len >= (rem_len - sizeof(fbt_r0_hex_key))) {
			cprintf("Err: rc: %d, r0kh limit is reached, cannot use all\n", __LINE__);
			break;
		}

		if (repeat) {
			strncat(r0kh, "\nr0kh=", rem_len);
			rem_len -= strlen("\nr0kh=");
		}

		strncat(r0kh, addr, rem_len);
		rem_len -= strlen(addr);

		strncat(r0kh, " ", rem_len);
		rem_len--;

		strncat(r0kh, r0kh_id, rem_len);
		rem_len -= strlen(r0kh_id);

		strncat(r0kh, " ", rem_len);
		rem_len--;

		if ((fbt_r0_key != NULL) && (strlen(fbt_r0_key) == 16)) {
			bytes_to_hex((uchar *) fbt_r0_key, strlen(fbt_r0_key),
					(uchar *) fbt_r0_hex_key, sizeof(fbt_r0_hex_key));
			strncat(r0kh, fbt_r0_hex_key, rem_len);
			r0kh_len += strlen(fbt_r0_hex_key);
			rem_len -= strlen(fbt_r0_hex_key);
		}
		repeat++;
	}

	snprintf(out_val, out_sz, "%s", r0kh);
	return 0;
}

int
wl_wlif_prepare_r1kh_string(char *nv_ifname, char *out_val, int out_sz)
{
	char nv_name[WLIF_MAX_BUF] = {0};
	char fbt_name[WLIF_MIN_BUF], tar_name[WLIF_MIN_BUF];
	char *fbt_aps, *next;
	char r1kh[WLIF_MAX_BUF * 8];
	int r1kh_len = 0;
	int rem_len = sizeof(r1kh) - 1;
	int repeat = 0;
	char *fbt_r1_key, fbt_r1_hex_key[33];
	char *addr, *r1kh_id;

	/*
	 * Preparing the r1kh string
	 */
	snprintf(nv_name, sizeof(nv_name), "%s_fbt_aps", nv_ifname);
	fbt_aps = nvram_safe_get(nv_name);

	memset(fbt_name, 0, sizeof(fbt_name));
	memset(r1kh, 0, sizeof(r1kh));

	foreach(fbt_name, fbt_aps, next)
	{
		memset(tar_name, 0, sizeof(tar_name));
		memcpy(tar_name, fbt_name, sizeof(tar_name));
		memset(nv_name, 0, sizeof(nv_name));
		memset(fbt_r1_hex_key, 0, sizeof(fbt_r1_hex_key));
		/*
		 * r1kh
		 */
		snprintf(nv_name, sizeof(nv_name), "%s_addr", tar_name);
		addr = nvram_safe_get(nv_name);

		snprintf(nv_name, sizeof(nv_name), "%s_r1kh_id", tar_name);
		r1kh_id = nvram_safe_get(nv_name);

		snprintf(nv_name, sizeof(nv_name), "%s_r1kh_key", tar_name);
		fbt_r1_key = nvram_safe_get(nv_name);

		if (addr == NULL || r1kh_id == NULL || fbt_r1_key == NULL) {
			continue;
		}

		r1kh_len += strlen(addr);
		r1kh_len += strlen(r1kh_id);
		/* Considering the spaces used between the fields */
		r1kh_len += strlen("  ");
		if (repeat) {
			r1kh_len += strlen("\nr1kh=");
		}

		/* Considering the length of fbt_r1_hex_key */
		if (r1kh_len >= (rem_len - sizeof(fbt_r1_hex_key))) {
			cprintf("Err: rc: %d, r1kh limit is reached, cannot use all\n", __LINE__);
			break;
		}

		if (repeat) {
			strncat(r1kh, "\nr1kh=", rem_len);
			rem_len -= strlen("\nr1kh=");
		}

		strncat(r1kh, addr, rem_len);
		rem_len -= strlen(addr);

		strncat(r1kh, " ", rem_len);
		rem_len--;

		strncat(r1kh, r1kh_id, rem_len);
		rem_len -= strlen(r1kh_id);

		strncat(r1kh, " ", rem_len);
		rem_len--;

		if ((fbt_r1_key != NULL) && (strlen(fbt_r1_key) == 16)) {
			bytes_to_hex((uchar *) fbt_r1_key, strlen(fbt_r1_key),
					(uchar *) fbt_r1_hex_key, sizeof(fbt_r1_hex_key));
			strncat(r1kh, fbt_r1_hex_key, rem_len);
			r1kh_len += strlen(fbt_r1_hex_key);
			rem_len -= strlen(fbt_r1_hex_key);
		}
		repeat++;
	}

	snprintf(out_val, out_sz, "%s", r1kh);

	return 0;
}

/* Helper function to check possiblity of wps on the interface */
bool
wl_wlif_is_wps_possible(char *nv_ifname)
{
	char wps_mode[WLIF_MIN_BUF] = {0}, tmp[WLIF_MIN_BUF] = {0};
	int akm = 0, closed_nw = 0;

	closed_nw = atoi(nvram_safe_get(strcat_r_s(nv_ifname, "_closed", tmp, sizeof(tmp))));
	snprintf(wps_mode, sizeof(wps_mode), "%s_wps_mode", nv_ifname);

	/* Wps is not allowed if network type is closed or wps mode is not enabled */
	if (closed_nw || !nvram_match(wps_mode, "enabled")) {
		return FALSE;
	}

	hapd_wpasupp_get_security_details(nv_ifname, &akm);

	/* Wps is supported when security is set to either open or contains psk/psk2 */
	if ((akm == HAPD_AKM_OPEN) || (akm & (HAPD_AKM_PSK |
		HAPD_AKM_PSK2 | HAPD_AKM_PSK2_SHA256))) {
		return TRUE;
	}

	return FALSE;
}

/* Helper fn to get the wps state */
int
wl_wlif_get_wps_state(char *nv_ifname, char *out_val, int out_sz)
{
	char tmp[WLIF_MAX_BUF] = {0};
	char *lan_ifnames[WLIFU_MAX_NO_BRIDGE];
	uint8 wps_state = 0;
	char *wl_name;
	int i;

	wl_name = nvram_safe_get(strcat_r_s(nv_ifname, "_ifname", tmp, sizeof(tmp)));

	for (i = 0; i < WLIFU_MAX_NO_BRIDGE; ++i) {
		if (i == 0) {
			snprintf(tmp, sizeof(tmp), "lan_ifnames");
		} else {
			snprintf(tmp, sizeof(tmp), "lan%d_ifnames", i);
		}

		lan_ifnames[i] = nvram_safe_get(tmp);

		if (find_in_list(lan_ifnames[i], wl_name)) {
			if (i == 0) {
				snprintf(tmp, sizeof(tmp), "lan_wps_oob");
			} else {
				snprintf(tmp, sizeof(tmp), "lan%d_wps_oob", i);
			}

			if (nvram_match(tmp, "disabled")) {
				wps_state = HAPD_WPS_CONFIGURED;
			} else {
				wps_state = HAPD_WPS_UNCONFIGURED;
			}
			break;
		}
	}

	snprintf(out_val, out_sz, "%d", wps_state);

	return 0;
}

/* Helper function to get wps config method */
int
wl_wlif_get_wpsconfig_method(char *nvname, char *out_val, int out_sz)
{
	uint16 config_methods = 0;
	char *ptr;
	int rem_len, method_len;

	ptr = nvram_safe_get(nvname);

	if (ptr[0] == '\0') {
		if (nvram_match("wps_version2", "enabled")) {
			snprintf(out_val, out_sz, "display virtual_push_button "
				"physical_push_button push_button virtual_display");
		} else {
			snprintf(out_val, out_sz, "%s", "display push_button");
		}

		return 0;
	}

	config_methods = (uint16)strtoul(ptr, NULL, 16);
	rem_len = out_sz - 1;

	method_len = strlen(HAPD_WPS_CONFIG_LABEL_STR);
	if (rem_len >= method_len &&
		(HAPD_WPS_CONFIG_LABEL == (config_methods & HAPD_WPS_CONFIG_LABEL))) {
		strncat(out_val, HAPD_WPS_CONFIG_LABEL_STR, rem_len);
		rem_len -= method_len;
	}

	method_len = strlen(HAPD_WPS_CONFIG_DISPLAY_STR);
	if (rem_len >= method_len &&
		(HAPD_WPS_CONFIG_DISPLAY == (config_methods & HAPD_WPS_CONFIG_DISPLAY))) {
		strncat(out_val, HAPD_WPS_CONFIG_DISPLAY_STR, rem_len);
		rem_len -= method_len;
	}

	method_len = strlen(HAPD_WPS_CONFIG_PBC_STR);
	if (rem_len >= method_len &&
		(HAPD_WPS_CONFIG_PBC == (config_methods & HAPD_WPS_CONFIG_PBC))) {
		strncat(out_val, HAPD_WPS_CONFIG_PBC_STR, rem_len);
		rem_len -= method_len;
	}

	method_len = strlen(HAPD_WPS_CONFIG_KEYPAD_STR);
	if (rem_len >= method_len &&
		(HAPD_WPS_CONFIG_KEYPAD == (config_methods & HAPD_WPS_CONFIG_KEYPAD))) {
		strncat(out_val, HAPD_WPS_CONFIG_KEYPAD_STR, rem_len);
		rem_len -= method_len;
	}

	method_len = strlen(HAPD_WPS_CONFIG_VPBC_STR);
	if (rem_len >= method_len &&
		(HAPD_WPS_CONFIG_VPBC == (config_methods & HAPD_WPS_CONFIG_VPBC))) {
		strncat(out_val, HAPD_WPS_CONFIG_VPBC_STR, rem_len);
		rem_len -= method_len;

	}

	method_len = strlen(HAPD_WPS_CONFIG_PHYPBC_STR);
	if (rem_len >= method_len &&
		(HAPD_WPS_CONFIG_PHYPBC == (config_methods & HAPD_WPS_CONFIG_PHYPBC))) {
		strncat(out_val, HAPD_WPS_CONFIG_PHYPBC_STR, rem_len);
		rem_len -= method_len;
	}

	method_len = strlen(HAPD_WPS_CONFIG_VPIN_STR);
	if (rem_len >= method_len &&
		(HAPD_WPS_CONFIG_VPIN == (config_methods & HAPD_WPS_CONFIG_VPIN))) {
		strncat(out_val, HAPD_WPS_CONFIG_VPIN_STR, rem_len);
		rem_len -= method_len;
	}

	method_len = strlen(HAPD_WPS_CONFIG_PHYPIN_STR);
	if (rem_len >= method_len &&
		(HAPD_WPS_CONFIG_PHYPIN == (config_methods & HAPD_WPS_CONFIG_PHYPIN))) {
		strncat(out_val, HAPD_WPS_CONFIG_PHYPIN_STR, rem_len);
		rem_len -= method_len;
	}

	if (!(config_methods &
		(HAPD_WPS_CONFIG_LABEL | HAPD_WPS_CONFIG_DISPLAY | HAPD_WPS_CONFIG_KEYPAD)))
		return 1; //skip wps_device_pin if no PIN method is enabled
	else
		return 0;
}

/* Function to generate the wps device pin */
int
wl_wlif_wps_generate_device_pin(unsigned char *rand_bytes,
	char *device_pin, int device_pin_len)
{
	unsigned long PIN;
	unsigned long int accum = 0;
	int digit;
	char temp_pin[HAPD_WPS_DEVICE_PIN_LEN + 1];

	snprintf(temp_pin, sizeof(temp_pin), "%08u", *(uint32 *)rand_bytes);
	temp_pin[HAPD_WPS_DEVICE_PIN_LEN - 1] = '\0';
	PIN = strtoul(temp_pin, NULL, 10);

	PIN *= 10;
	accum += 3 * ((PIN / 10000000) % 10);
	accum += 1 * ((PIN / 1000000) % 10);
	accum += 3 * ((PIN / 100000) % 10);
	accum += 1 * ((PIN / 10000) % 10);
	accum += 3 * ((PIN / 1000) % 10);
	accum += 1 * ((PIN / 100) % 10);
	accum += 3 * ((PIN / 10) % 10);

	digit = (accum % 10);
	accum = (10 - digit) % 10;

	PIN += accum;
	snprintf(temp_pin, sizeof(temp_pin), "%08u", (unsigned int)PIN);
	temp_pin[HAPD_WPS_DEVICE_PIN_LEN] = '\0';

	/* Output result */
	WLIF_STRNCPY(device_pin, temp_pin, device_pin_len);

	return 0;
}

/* Helper function to get wps device PIN */
int
wl_wlif_get_wps_device_pin(char *nvname, unsigned char *rand_bytes,
	char *out_val, int out_sz)
{
	char *ptr;
	char wps_device_pin[HAPD_WPS_DEVICE_PIN_LEN +  2] = {0};

	ptr = nvram_safe_get(nvname);

	// If wps_device_pin nvram is not present or it contains default value
	// Than generate the pin and update the same in nvram.
	if (ptr[0] == '\0' || !strncmp(ptr, HAPD_WPS_DEVICE_PIN_DEFAULT_VAL,
		sizeof(HAPD_WPS_DEVICE_PIN_DEFAULT_VAL))) {
		wl_wlif_wps_generate_device_pin(rand_bytes,
			wps_device_pin, sizeof(wps_device_pin));
		snprintf(out_val, out_sz, "%s", wps_device_pin);
		nvram_set(nvname, wps_device_pin);
		nvram_commit();
		return 0;
	}

	snprintf(out_val, out_sz, "%s", ptr);

	return 0;
}

static int
wpa_supp_fbt_enabled(char *nv_ifname)
{
	char nv_name[WLIF_BUF_512] = {0};
	int fbt = 0;
	char *ptr = NULL;

	snprintf(nv_name, sizeof(nv_name), "%s_fbt", nv_ifname);
	ptr  = nvram_safe_get(nv_name);
	if (ptr != NULL) {
		fbt = atoi(ptr);
	}

	return fbt;
}

int
is_saepk_enabled(char *nv_ifname)
{
	char nv_name[WLIF_BUF_512] = {0};

	snprintf(nv_name, sizeof(nv_name), "%s_saepk_enable", nv_ifname);
	return nvram_match(nv_name, "1");
}

/* Common fn to validate and fill WPA pre-shared key for WPA-PSK for both hostapd and
 * wpa_supplicant in resepctive conf files. The key can be ASCII passhrase of 8..63 characters
 * (inclusive) or a 64 hex-digit PSK (of 32 bytes). In hostapd conf file,the placeholder is
 * "wpa_passphrase" for passphrase and "wpa_psk" for hex-digit PSK. In wpa_supplicant conf file,
 * the placeholder is same - "psk" for both passphrase and PSK but passphrase is quoted and
 * hex PSK is unquoted.
 * @param hapd: TRUE if called from hostapd context, FALSE for wpa_supplicant.
 */

void
hapd_wpasupp_psk_key_hndlr(char *nv_ifname, char *nv_name, char **placeholder,
	char *out_val, int out_sz, int flags)
{
	char *key = NULL;
	size_t length = 0;      // key length
	bool hapd = flags & WPA_PSK_FLAG_IS_HAPD;
	bool saepk;

	key = nvram_safe_get(nv_name);
	saepk = is_saepk_enabled(nv_ifname);
	if (key[0] != '\0') {
		length = strlen(key);
		*placeholder = "psk";
		if (flags & WPA_PSK_FLAG_IS_SAE_ONLY) {
			/* If saepk is ON, ignore nvram var wpa_psk */
			if (!saepk) {
				*placeholder = "sae_password";
				snprintf(out_val, out_sz, (hapd ? "%s": "\"%s\""), key);
			}
		} else if ((length >= HAPD_PASSPH_MIN_LEN) && (length <= HAPD_PASSPH_MAX_LEN)) {
			/* ASCII passphrase */
			if (hapd) {
				*placeholder = "wpa_passphrase";
			}
				snprintf(out_val, out_sz, (hapd ? "%s": "\"%s\""), key);
		} else if (length == HAPD_WPA2_PSK_HEXLEN && hapd_wpasupp_hex_validate(key)) {
				/* 64 hex-digit PSK(of 32 bytes) */
				if (hapd) {
					*placeholder = "wpa_psk";
				}
				snprintf(out_val, out_sz, "%s", key);
		} else {
				cprintf("Err: rc: %d, Invalid key %s, length %zu\n",
					__LINE__, key, length);
		}
	} else {
		cprintf("Err: rc: %d, Empty key\n", __LINE__);
	}
}

/* Fn to check if the string (without 0x prefix) represents a
 * hexadecimal number. Returns TRUE for valid hex number.
 */
bool
hapd_wpasupp_hex_validate(const char *s)
{
	int i;

	for  (i = 0; i < strlen(s); i++) {
		if (!isxdigit(s[i]))
			break;
	}

	return (i < strlen(s) ? FALSE : TRUE);
}

/* Validate a DPP connector (base64url-encoded JWT): only A-Za-z0-9, '-', '_',
 * '=', and '.' are permitted.  None of these are shell metacharacters, so a
 * connector that passes this check is safe to embed in a shell command.
 */
bool
wl_wlif_dpp_connector_validate(const char *s)
{
	const char *p;

	if (s == NULL || s[0] == '\0')
		return FALSE;

	for (p = s; *p != '\0'; p++) {
		if (!isalnum((unsigned char)*p) &&
		    *p != '-' && *p != '_' && *p != '=' && *p != '.')
			return FALSE;
	}
	return TRUE;
}

/* Callback fn to fill mfp parameters */
int
hapd_mfp_conv_fn(char *nv_ifname, char *cfg_arr_nvname, char **ph, char *out_val, int out_sz)
{
	char nv_name[WLIF_BUF_512] = {0}, os_ifname[IFNAMSIZ] = {0}, *str, *mbo_str;
	int akm = 0;
	int nv_mfp, mfp;
	bool rsno = FALSE, rsnop = FALSE;
	int mrsno = 0;
	bool is_band_6g = FALSE;
	bool mbo = TRUE; /* by default enable */
	int mbo_enable = -1;

	/* build interface/bss specific nvram - wlX_nvram or wlX.Y_nvram */
	snprintf(nv_name, sizeof(nv_name), "%s_%s", nv_ifname, cfg_arr_nvname);
	if (nvram_match(nv_name, "0")) {
		nv_mfp = HAPD_MFP_OFF;
	} else if (nvram_match(nv_name, "2")) {
		nv_mfp = HAPD_MFP_REQ;
	} else { /* PMF Capable by default */
		nv_mfp = HAPD_MFP_CAP;
	}

	is_band_6g = (wl_wlif_get_band_type(nv_ifname) == 0);
	if (!strncmp(cfg_arr_nvname, "rsn_override_mfp", sizeof("rsn_override_mfp"))) {
		if (is_band_6g) {
			return BCME_UNSUPPORTED;
		}
		rsno = TRUE;
	}

	if (!strncmp(cfg_arr_nvname, "rsn_override_mfp_2", sizeof("rsn_override_mfp_2"))) {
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

	if (!nvifname_to_osifname(nv_ifname, os_ifname, sizeof(os_ifname))) {
		mbo_enable = wl_iovar_xtlv_getint(os_ifname, "mbo", WL_MBO_IOV_VERSION,
			WL_MBO_CMD_AP_ENAB, WL_MBO_XTLV_AP_ENAB, BCM_XTLV_OPTION_ALIGN32);

		if (mbo_enable != -1) {
			mbo = (mbo_enable != 0);
		}
	}

	if (mbo_enable == -1) {
		snprintf(nv_name, sizeof(nv_name), "%s_mbo_enable", nv_ifname);
		mbo_str = nvram_safe_get(nv_name);
		if (mbo_str[0] != '\0') {
			mbo = atoi(mbo_str);
		}
	}

	hapd_wpasupp_get_security_details_mrsno(nv_ifname, &akm, mrsno, rsno, rsnop);

	mfp = wl_wlif_find_out_mfp_cap_mrsno(akm, nv_mfp, mrsno, rsno, rsnop, is_band_6g, mbo);

	if (mfp < 0) {
		dprintf("Err: rc: %d: wrong akm setting for %s\n", __LINE__, nv_ifname);
		return -1;
	}

	snprintf(out_val, out_sz, "%d", mfp);

	return 0;
}

/* This fn is invoked by new_cfg_arr, wds_cfg_arr, map_new_cfg_arr etc.
 * So be catious while modifying this fn as non-zero positive return value
 * indicates the array tuples to be skipped. Chances of exceeding array bounds
 * if return values is > no of array entries.
 */
int
wpa_supp_key_mgmt_conv_fn(char *nv_ifname, char *cfg_arr_nvname,
		char **ph, char *out_val, int out_sz)
{
	char nv_name[WLIF_BUF_512] = {0}, key_mgmt[WLIF_BUF_512] = {0};
	int akm = 0, ret = 0;
	bool psk_required;
	int fbt_enabled = 0;
	int flags = WPA_PSK_FLAG_IS_WPASUPP;

	hapd_wpasupp_get_security_details_mrsno(nv_ifname, &akm, 0, 0, 0);

	psk_required = ((akm & HAPD_AKM_PSK2) || (akm & HAPD_AKM_PSK) || (akm & HAPD_AKM_PSK2_FT) ||
			(akm & HAPD_AKM_WPA3_SAE) || (akm & HAPD_AKM_WPA3_SAE_FT) ||
			(akm & HAPD_AKM_WPA3_SAE_EXT) ||
			(akm & HAPD_AKM_WPA3_SAE_FT_EXT)) ? TRUE : FALSE;

	fbt_enabled = wpa_supp_fbt_enabled(nv_ifname);

	hapd_wpasupp_get_key_mgmt(nv_ifname, fbt_enabled, akm, key_mgmt);

	switch (akm) {
		/* open | wep security in both the cases wpa should be 0 */
		case HAPD_AKM_OPEN:
		case HAPD_AKM_WEP:
			if (!strncmp(cfg_arr_nvname, "akm", sizeof("akm"))) {
				snprintf(out_val, out_sz, "%s",
					WPA_SUPP_SEC_OPEN_OR_WEP);
			}
			// skip akm, crypto, wpa_psk and mfp
			ret = 3;
			break;

		/* HAPD_SEC_WPA */
		case HAPD_AKM_PSK:
			if (!strncmp(cfg_arr_nvname, "akm", sizeof("akm"))) {
				snprintf(out_val, out_sz, "%s", key_mgmt);
			} else if (!strncmp(cfg_arr_nvname, "proto", sizeof("proto"))) {
				snprintf(out_val, out_sz, "%s",
					WPA_SUPP_SEC_WPA);
			} else if (!strncmp(cfg_arr_nvname, "crypto", sizeof("crypto"))) {
				// pairwise based on crypto
				hapd_wpasupp_fill_pairwise(nv_ifname,
					cfg_arr_nvname, out_val, out_sz);
			} else if (psk_required &&
					!strncmp(cfg_arr_nvname, "wpa_psk", sizeof("wpa_psk"))) {
				/* build iface/bss specific nvram -
				 * wlX_nvram or wlX.Y_nvram.
				 */
				snprintf(nv_name, sizeof(nv_name),
					"%s_%s", nv_ifname, cfg_arr_nvname);
				if (ph) {
					hapd_wpasupp_psk_key_hndlr(nv_ifname, nv_name, ph,
						out_val, out_sz, flags);
				}
			}
			break;

			/* WPA2-PSK */
		case HAPD_AKM_PSK2:
		case HAPD_AKM_PSK2_FT:
		case (HAPD_AKM_PSK2 | HAPD_AKM_PSK2_SHA256):
			if (!strncmp(cfg_arr_nvname, "akm", sizeof("akm"))) {
				snprintf(out_val, out_sz, "%s", key_mgmt);
			} else if (!strncmp(cfg_arr_nvname, "proto", sizeof("proto"))) {
				snprintf(out_val, out_sz, "%s",
						WPA_SUPP_PROTO_RSN);
			} else if (!strncmp(cfg_arr_nvname, "crypto", sizeof("crypto"))) {
				// Set pairwise based on crypto
				hapd_wpasupp_fill_pairwise(nv_ifname,
					cfg_arr_nvname, out_val, out_sz);
			} else if (psk_required &&
					!strncmp(cfg_arr_nvname, "wpa_psk", sizeof("wpa_psk"))) {
				/* build iface/bss specific nvram -
				 * wlX_nvram or wlX.Y_nvram.
				 */
				snprintf(nv_name, sizeof(nv_name),
					"%s_%s", nv_ifname, cfg_arr_nvname);
				if (ph) {
					hapd_wpasupp_psk_key_hndlr(nv_ifname, nv_name, ph,
						out_val, out_sz, flags);
				}
			}
			break;

			/* Mixed Mode: (WPA-PSK + WPA2-PSK) */
		case (HAPD_AKM_PSK | HAPD_AKM_PSK2):
			if (!strncmp(cfg_arr_nvname, "akm", sizeof("akm"))) {
				snprintf(out_val, out_sz, "%s", key_mgmt);
			} else if (!strncmp(cfg_arr_nvname, "proto", sizeof("proto"))) {
				snprintf(nv_name, sizeof(nv_name),
						"%s_crypto", nv_ifname);
				if (nvram_match(nv_name, "aes")) {
					snprintf(out_val, out_sz, "%s",
							WPA_SUPP_PROTO_RSN);
				} else {  /* default */
					snprintf(out_val, out_sz, "%s",
						WPA_SUPP_PROTO_WPA" "
						WPA_SUPP_PROTO_RSN);
				}
			} else if (!strncmp(cfg_arr_nvname, "crypto", sizeof("crypto"))) {
				// Set pairwise based on crypto
				hapd_wpasupp_fill_pairwise(nv_ifname,
					cfg_arr_nvname, out_val, out_sz);
			} else if (psk_required &&
					!strncmp(cfg_arr_nvname, "wpa_psk", sizeof("wpa_psk"))) {
				/* build iface/bss specific nvram -
				 * wlX_nvram or wlX.Y_nvram.
				 */
				snprintf(nv_name, sizeof(nv_name), "%s_%s",
					nv_ifname, cfg_arr_nvname);
				if (ph) {
					hapd_wpasupp_psk_key_hndlr(nv_ifname, nv_name, ph,
						out_val, out_sz, flags);
				}
			}
			break;

		case HAPD_AKM_WPA3_DPP:
			if (!strncmp(cfg_arr_nvname, "akm", sizeof("akm"))) {
				snprintf(out_val, out_sz, "%s", key_mgmt);
			} else if (!strncmp(cfg_arr_nvname, "proto", sizeof("proto"))) {
				snprintf(out_val, out_sz, "%s",
						WPA_SUPP_PROTO_RSN);
			} else if (!strncmp(cfg_arr_nvname, "crypto", sizeof("crypto"))) {
				// Set pairwise based on crypto
				/* build iface/bss specific nvram -
				 * wlX_nvram or wlX.Y_nvram.
				 */
				snprintf(nv_name, sizeof(nv_name),
					"%s_%s", nv_ifname, cfg_arr_nvname);
				if (!strncmp(nvram_safe_get(nv_name), "aes", sizeof("aes"))) {
					snprintf(out_val, out_sz, "%s", HAPD_CIPHER_SUITE_CCMP);
				} else {
					cprintf("Err: %d: unsupported crypto for DPP\n", __LINE__);
				}
			}
			break;

		case HAPD_AKM_OWE:
			if (!strncmp(cfg_arr_nvname, "wpa", sizeof("wpa"))) {
			    snprintf(out_val, out_sz, "%d", HAPD_SEC_WPA2);
			} else if (!strncmp(cfg_arr_nvname, "crypto", sizeof("crypto"))) {
			    hapd_wpasupp_fill_pairwise(nv_ifname, cfg_arr_nvname, out_val, out_sz);
			} else if (!strncmp(cfg_arr_nvname, "akm", sizeof("akm"))) {
			    snprintf(out_val, out_sz, "%s", key_mgmt);
			}
			break;

		case HAPD_AKM_WPA3:
			if (!strncmp(cfg_arr_nvname, "crypto", sizeof("crypto"))) {
				hapd_wpasupp_fill_pairwise(nv_ifname,
					cfg_arr_nvname, out_val, out_sz);
			} else if (!strncmp(cfg_arr_nvname, "akm", sizeof("akm")))
				snprintf(out_val, out_sz, "%s", key_mgmt);
			break;

		case HAPD_AKM_WPA3_SUITE_B:
			if (!strncmp(cfg_arr_nvname, "crypto", sizeof("crypto"))) {
				hapd_wpasupp_fill_pairwise(nv_ifname,
					cfg_arr_nvname, out_val, out_sz);
			} else if (!strncmp(cfg_arr_nvname, "akm", sizeof("akm")))
				snprintf(out_val, out_sz, "%s", key_mgmt);
			break;

		default:
			if (!HAPD_AKM_HAS_SAE(akm)) {
				return -1;
			}
			break;
	};

	if (HAPD_AKM_HAS_SAE(akm)) {
		if (!strncmp(cfg_arr_nvname, "akm", sizeof("akm"))) {
			if (akm & HAPD_AKM_PASN) {
				snprintf(out_val, out_sz, "%s", HAPD_KEY_MGMT_SAE);
			} else {
				snprintf(out_val, out_sz, "%s", key_mgmt);
			}
		} else if (!strncmp(cfg_arr_nvname, "proto", sizeof("proto"))) {
			snprintf(out_val, out_sz, "%s", WPA_SUPP_PROTO_RSN);
		} else if (!strncmp(cfg_arr_nvname, "crypto", sizeof("crypto"))) {
			// Set pairwise based on crypto
			hapd_wpasupp_fill_pairwise(nv_ifname,
					cfg_arr_nvname, out_val, out_sz);
		} else if (psk_required && !strncmp(cfg_arr_nvname, "wpa_psk", sizeof("wpa_psk"))) {
			/* build iface/bss specific nvram - wlX_nvram or wlX.Y_nvram. */
			snprintf(nv_name, sizeof(nv_name), "%s_%s", nv_ifname, cfg_arr_nvname);
			if (ph) {
				if ((akm == HAPD_AKM_WPA3_SAE) ||
					(akm == HAPD_AKM_WPA3_SAE_EXT) ||
					(akm == (HAPD_AKM_WPA3_SAE | HAPD_AKM_WPA3_SAE_EXT)) ||
					(akm == (HAPD_AKM_WPA3_SAE | HAPD_AKM_PASN))) {
					flags |= WPA_PSK_FLAG_IS_SAE_ONLY;
				}
				hapd_wpasupp_psk_key_hndlr(nv_ifname, nv_name, ph,
						out_val, out_sz, flags);
			}
		}
	}

	if (out_val[0] == '\0') {
		return -1;
	}

	return ret;
}
#endif	/* CONFIG_HOSTAPD */

static int cmp_int(const void *a, const void *b)
{
        int x, y;

        x = *((int *) a);
        y = *((int *) b);
        return (x - y);
}

/* Helper function to get median value from a uint32 array
 * API used by wldm
 */
int
get_median_value(uint32 *arr, int arrsz, uint32 *median)
{
	uint32 *sorted = NULL;

	if (arrsz <= 0) {
		cprintf("%s: invalid arrsz\n", __FUNCTION__);
		return -1;
	}
	sorted = malloc(arrsz * sizeof(uint32));
	if (!sorted) {
		cprintf("%s: malloc sorted failed \n", __FUNCTION__);
		return -1;
	}
	if (memcpy_s(sorted, arrsz * sizeof(uint32), arr, arrsz * sizeof(uint32)) != BCME_OK) {
		cprintf("%s: memcpy_s failed \n", __FUNCTION__);
		free(sorted);
		return -1;
	}
	qsort(sorted, arrsz, sizeof(uint32), cmp_int);
	*median = sorted[arrsz/2];
	free(sorted);

	return 0;
}

/* Helper function to check whether any AP bssid is provided for sta to join */
bool
wpa_supp_is_join_bssid_available(char *nv_ifname)
{

	char tmp[WLIF_MIN_BUF] = {0}, *ptr = NULL;
	unsigned char bssid[ETHER_ADDR_LEN] = {0};

	snprintf(tmp, sizeof(tmp), "%s_bssid", nv_ifname);
	ptr = nvram_safe_get(tmp);
	if (strlen(ptr) < 17 || !ether_atoe(ptr, bssid)) {
		dprintf("Err: shared: %s: ifname[%s] NVRAM[%s=%s].No valid BSSID\n",
				__func__, nv_ifname, tmp, ptr);
		return FALSE;
	}

	return TRUE;
}
