/*
 * Wireless Network Adapter Configuration Utility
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
 * <<Broadcom-WL-IPTag/Proprietary>>
 *
 * $Id: wlconf.c 865887 2025-12-31 01:18:49Z $
 */

#include <typedefs.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <assert.h>
#include <bcmnvram.h>
#include <bcmutils.h>
#include <bcmparams.h>
#include <bcmdevs.h>
#include <shutils.h>
#include <wlutils.h>
#include <wlioctl.h>
#include <802.1d.h>
#include <bcmconfig.h>
#include <bcmwifi_channels.h>
#include <bcmwifi_rspec.h>
#include <bcmendian.h>
#include <netconf.h>
#include <nvparse.h>
#include <arpa/inet.h>
#include <errno.h>

#ifdef BCA_CPEROUTER
#pragma GCC diagnostic push
#pragma GCC diagnostic ignored "-Wstrict-prototypes"
#include <wlcsm_lib_api.h>
#pragma GCC diagnostic pop
#endif

#if defined(linux)
#include <sys/utsname.h>
#include <fcntl.h>
#endif
#include <wlif_utils.h>
#include <qosmap_utils.h>
#include <bcm_pcap.h>
#include <ftm_ioctl.h>
#include <bcmstdlib_s.h>

#include "wbd_rc_shared.h"

#ifdef WL_ANTGAIN6G
#include <dirent.h>
#endif /* WL_ANTGAIN6G */

/* phy types */
#define	PHY_TYPE_A		0
#define	PHY_TYPE_B		1
#define	PHY_TYPE_G		2
#define	PHY_TYPE_N		4
#define	PHY_TYPE_LP		5
#define PHY_TYPE_SSN		6
#define	PHY_TYPE_HT		7
#define	PHY_TYPE_LCN		8
#define PHY_TYPE_AC		11
#define	PHY_TYPE_NULL		0xf

/* how many times to attempt to bring up a virtual i/f when
 * we are in APSTA mode and IOVAR set of "bss" "up" returns busy
 */
#define MAX_BSS_UP_RETRIES 5

/* parts of an idcode: */
#define	IDCODE_MFG_MASK		0x00000fff
#define	IDCODE_MFG_SHIFT	0
#define	IDCODE_ID_MASK		0x0ffff000
#define	IDCODE_ID_SHIFT		12
#define	IDCODE_REV_MASK		0xf0000000
#define	IDCODE_REV_SHIFT	28

/*
 * Debugging Macros
 */
#define WLCONF_DBG(fmt, arg...)
#define WL_IOCTL(name, cmd, buf, len)			(ret = wl_ioctl(name, cmd, buf, len))
#define WL_SETINT(name, cmd, val)			(ret = wlconf_setint(name, cmd, val))
#define WL_GETINT(name, cmd, pval)			(ret = wlconf_getint(name, cmd, pval))
#define WL_IOVAR_SET(ifname, iovar, param, paramlen)	(ret = wl_iovar_set(ifname, iovar, \
							param, paramlen))
#define WL_IOVAR_GET(ifname, iovar, param, paramlen)	(ret = wl_iovar_get(ifname, iovar, \
							param, paramlen))
#define WL_IOVAR_SETINT(ifname, iovar, val)		(ret = wl_iovar_setint(ifname, iovar, val))
#define WL_IOVAR_GETINT(ifname, iovar, val)		(ret = wl_iovar_getint(ifname, iovar, val))
#define WL_BSSIOVAR_SETBUF(ifname, iovar, bssidx, param, paramlen, buf, buflen) \
		(ret = wl_bssiovar_setbuf(ifname, iovar, bssidx, param, paramlen, buf, buflen))
#define WL_BSSIOVAR_SET(ifname, iovar, bssidx, param, paramlen) \
		(ret = wl_bssiovar_set(ifname, iovar, bssidx, param, paramlen))
#define WL_BSSIOVAR_GET(ifname, iovar, bssidx, param, paramlen) \
		(ret = wl_bssiovar_get(ifname, iovar, bssidx, param, paramlen))
#define WL_BSSIOVAR_SETINT(ifname, iovar, bssidx, val)	(ret = wl_bssiovar_setint(ifname, iovar, \
			bssidx, val))
#define WL_HEIOVAR_SETINT(ifname, iovar, subcmd, val) \
		(ret = wl_heiovar_setint(ifname, iovar, subcmd, val))
#define WL_EHTIOVAR_SETINT(ifname, iovar, subcmd, val) \
		(ret = wl_ehtiovar_setint(ifname, iovar, subcmd, val))
#define WL_MLOIOVAR_SETINT(ifname, iovar, subcmd, val) \
		(ret = wl_mloiovar_setint(ifname, iovar, subcmd, val))
#define WL_TWTIOVAR_SETINT(ifname, iovar, subcmd, val) \
		(ret = wl_twtiovar_setint(ifname, iovar, subcmd, val))
#define WL_MSCHED_IOVAR_SETINT(ifname, iovar, subcmd, val) \
		(ret = wl_msched_iovar_setint(ifname, iovar, subcmd, val))
#define WL_MSCHED_IOVAR_SETMAXN(ifname, iovar, subcmd, bw, val) \
		(ret = wl_msched_iovar_setmaxn(ifname, iovar, subcmd, bw, val))
#define WL_TAFIOVAR_SETINT(ifname, subcmd, val) \
		(ret = wl_tafiovar_setint(ifname, subcmd, val))
#ifdef __CONFIG_DHDAP__
#define DHD_BSSIOVAR_SETINT(ifname, iovar, bssidx, val)	(ret = dhd_bssiovar_setint(ifname, iovar, \
			bssidx, val))
#endif
#define WL_IOVAR_XTLV_SETINT(ifname, iovar, val, version, cmd_id, xtlv_id)	\
	(ret = wl_iovar_xtlv_setint(ifname, iovar, val, version, cmd_id, xtlv_id))
#define WL_IOVAR_XTLV_SET(ifname, iovar, param, paramlen, version, cmd_id, xtlv_id, opts)	\
	(ret = wl_iovar_xtlv_set(ifname, iovar, param, paramlen, version, cmd_id, xtlv_id, opts))

#define CHECK_PSK(mode) ((mode) & (WPA_AUTH_PSK | WPA2_AUTH_PSK | WPA2_AUTH_FT))

#ifdef MFP
#define WL_MFP_DISABLE		0X00
#define WL_MFP_CAPABLE		0X01
#define WL_MFP_REQUIRED		0X02
#endif /* ifdef MFP */

#define WL_CHSPEC_DEF_2G	0x1001		/* Default 2G chanspec on channel 1 */
#define WL_CHSPEC_DEF_5G_L	0xD024		/* Default 5GL chanspec on channel 36 */
#define WL_CHSPEC_DEF_5G_H	0xD095		/* Default 5GH chanspec on channel 149 */
#define WL_CHSPEC_DEF_6G	0x5001		/* Default 6G chanspec on channel 1 */
#define WL_CHSPEC_DEF_6G_H	0x5081          /* Default 6G High chanspec on channel 129 */
#define WL_RADIO_CHAN_5GL	0x0018
#define WL_RADIO_CHAN_5GH	0x0007

#define IS_FIRST_WET_BSSIDX	0
#define IS_URE_GUEST_STA(idx, name)	(((idx) == IS_FIRST_WET_BSSIDX) ? 0 : \
		!strncmp(nvram_safe_get(strcat_r_s(name, "_mode", tmp, sizeof(tmp))), "wet", 3))

#if defined(MULTIAP) || defined(BCM_WBD)
#define NVRAM_MAP_MODE	"multiap_mode"
#define NVRAM_MAP_UAP	"map_uap"
#define NVRAM_MAP	"map"

/* MulitAP Modes */
#define MAP_MODE_FLAG_DISABLED		0x0000	/* Disabled */
#define MAP_MODE_FLAG_CONTROLLER	0x0001	/* Controller */
#define MAP_MODE_FLAG_AGENT		0x0002	/* Agent */

#define MAP_IS_DISABLED(mode)	((mode) <= MAP_MODE_FLAG_DISABLED)	/* Is Disabled */
#define MAP_IS_CONTROLLER(mode)	((mode) & MAP_MODE_FLAG_CONTROLLER)	/* Is Controller */
#define MAP_IS_AGENT(mode)	((mode) & MAP_MODE_FLAG_AGENT)		/* Is Agent */

#define MAP_BACKHAUL_STA		4u				/* Backhaul STA */
#define MAP_IS_BACKHAUL_STA(map)	((map) == MAP_BACKHAUL_STA)
#define MAP_DEF_BHSTA_BSSID             "00:00:00:00:00:00"     /* Default bssid value for backhaul
								 * sta when wlx_bssid is empty
								 */
#endif /* defined(MULTIAP) || defined(BCM_WBD) */

#define DEFAULT_MAP_BCN_TIMEOUT 3
#define PSPRETEND_DEFAULT_THRESHOLD 5

#define DPSTA_PRIMARY_AP_IDX (IS_FIRST_WET_BSSIDX + 1)

#define WLCONF_WARN_BANNER(fmt, arg...) do {						\
	printf("**************************************************************\n");	\
	printf("* WLCONF_WARNING: "fmt, ##arg); printf(" *\n");				\
	printf("**************************************************************\n");	\
} while (0)

#define MBSSID_ENAB(mbssid, mbssid_band) \
	(((mbssid == -1) && (mbssid_band == WLC_BAND_6G)) || mbssid == 1)

#define CONFIG_WLCONF_DSPS_CONTROL

#define WLCONF_BUF_LEN_100	100
#define WLCONF_BUF_LEN_32	32
#define WLCONF_BUF_LEN_64	64

/* prototypes */
static struct bsscfg_list *wlconf_get_bsscfgs(char* ifname, char* prefix);
static int wlconf(char *name);
static int wlconf_start(char *name);
static int wlconf_down(char *name);
static int wlconf_forceup(char *name);
static int wlconf_fips(char *name);
static void wlconf_fips_setup(char *name);
static int wlconf_fips_cleanup(char *name);
#ifdef WL_EAP_FIPS_LOOPBACK
static int wlconf_fips_checkoutput(char *name, char *known, int maxlen);
#endif /* WL_EAP_FIPS_LOOPBACK */
#if defined(linux)
static int wlconf_security(char *name);
#endif
#ifdef WL_NEW_NVRAM_MLD_CONFIG
static int wlconf_validate_mlo_config(int8 *intf_link_id);
static int wlconf_validate_mld_configs(int8 *intf_link_id);
#endif
#if defined(BCA_CPEROUTER) && defined(BRCM_ENGR_ONLY)
static void wlconf_post_defaults(int unit);
#endif /* BCA_CPEROUTER && BRCM_ENGR_ONLY */
static int
wlconf_set_wep_key(char *name, char *prefix, int bsscfg_idx, int i);
static int wlconf_akm_options(char *prefix);
static void
wlconf_allow_open_for_6g(char *name, uint32 legacy_6g_sec);

#if defined(CONFIG_WLCONF_DSPS_CONTROL)
static bool wlconf_dev_in_dsps_power_state(const char *ifname);
static int wlconf_move_dev_to_dsps_power_state(const char *ifname,
	int op_cnt, char *op[], const char *power_down_str);
static int wlconf_move_dev_out_of_dsps_power_state(const char *ifname,
	int op_cnt, char *op[], const char *power_on_str);
#endif /* CONFIG_WLCONF_DSPS_CONTROL */

#if !defined(__CONFIG_STBAP__)
extern int nvram_kset(const char *name, const char *value);
extern char *nvram_kget(const char *name);
extern int nvram_kcommit(void);
static int wlconf_auto_configure_mlo_knvram(void);
static void wlconf_auto_configure_mlo_nvram(void);
#endif /* !__CONFIG_STBAP__ */
static int wlconf_configure_mlo(void);
static int wlconf_configure_defaults(char *name, char *prefix, int unit);
static int wlconf_configure_eht_testbed(const char *name);
static int wlconf_configure_vht_rate_be_plugfest(const char *name);
static int wlconf_configure_he_rate_be_plugfest(const char *name);
static int wlconf_configure_eht_rate_be_plugfest(const char *name);
#ifdef WL_EAP_AP
static void wlconf_auto_configure_pcap_nvram(int unit);
#endif /* WL_EAP_AP */

static bool wlconf_is_cap_set(char *ifname, char *cap_needle);

#if defined(RDKB) || defined(BCA_CPEROUTER_RDK)
static int wlconf_is_multi_link_allowed(void);
#endif /* defined(RDKB) || defined(BCA_CPEROUTER_RDK) */

#ifdef WL_AUX_DRIVER_SUPPORT
static void wlconf_aux_driver_up(char *ifname);
static void wlconf_aux_driver_down(char *ifname);
#endif /* WL_AUX_DRIVER_SUPPORT */

/* Wrapper functions for aux driver up/down */
static int wlconf_auxup(char *ifname);
static int wlconf_auxdown(char *ifname);

bool is_11az = FALSE;

#ifdef WL_ANTGAIN6G
static int wlconf_load_antgain_6g_data(char *ifname);
#endif /* WL_ANTGAIN6G */

static void wlconf_configure_ampdu_ba_wsize_all(struct bsscfg_list *bclist);

#if defined(BCA_CPEROUTER) && defined(BRCM_ENGR_ONLY)
/* for the Broadcom board driver ioctl codes, in bcmdrivers/opensource/include/bcm963xx */
#include <sys/stat.h>
#include "board.h"
#include "bcm_boarddriverctl.h"

static
void wlconf_post_defaults(int unit)
{
	int rc;
	char cmd[1024] = {0};
	struct stat tmp_stat;
	rc = devCtl_boardIoctl(BOARD_IOCTL_FLASH_READ, SCRATCH_PAD, "wlpostconfig",
		0, sizeof(cmd), cmd);
	if (rc >= 0 && stat(cmd, &tmp_stat) == 0)
	{
		/* append the unit as the first argument */
		snprintf(cmd + strlen(cmd), sizeof(cmd) - strlen(cmd), " %d", unit);
		printf("%s: running postconfig command: '%s'\n", __FUNCTION__, cmd);
		system(cmd);
	}
}
#endif /* BCA_CPEROUTER && BRCM_ENGR_ONLY */

static int
wlconf_getint(char* ifname, int cmd, int *pval)
{
	return wl_ioctl(ifname, cmd, pval, sizeof(int));
}

static int
wlconf_setint(char* ifname, int cmd, int val)
{
	return wl_ioctl(ifname, cmd, &val, sizeof(int));
}

static int
wlconf_wds_clear(char *name)
{
	struct maclist maclist;
	int    ret;

	maclist.count = 0;
	WL_IOCTL(name, WLC_SET_WDSLIST, &maclist, sizeof(maclist));

	return ret;
}

/* set WEP key */
static int
wlconf_set_wep_key(char *name, char *prefix, int bsscfg_idx, int i)
{
	wl_wsec_key_t key;
	char wl_key[] = "wlXXXXXXXXXX_keyXXXXXXXXXX";
	char *keystr, hex[] = "XX";
	unsigned char *data = key.data;
	int ret = 0;

	memset(&key, 0, sizeof(key));
	key.index = i - 1;
	sprintf(wl_key, "%skey%d", prefix, i);
	keystr = nvram_safe_get(wl_key);

	switch (strlen(keystr)) {
	case WEP1_KEY_SIZE:
	case WEP128_KEY_SIZE:
		key.len = strlen(keystr);
		strlcpy((char *)key.data, keystr, sizeof(key.data));
		break;
	case WEP1_KEY_HEX_SIZE:
	case WEP128_KEY_HEX_SIZE:
		key.len = strlen(keystr) / 2;
		while (*keystr) {
			/* Extract key in hex, 2 digits by 2 digits */
			memcpy(hex, keystr, (sizeof(hex)-1));
			*data++ = (unsigned char) strtoul(hex, NULL, 16);
			keystr += (sizeof(hex)-1);
		}
		break;
	default:
		key.len = 0;
		break;
	}

	/* Set current WEP key */
	if (key.len && i == atoi(nvram_safe_get(strcat_r_s(prefix, "key",
		wl_key, sizeof(wl_key))))) {
		key.flags = WL_PRIMARY_KEY;
	}

	WL_BSSIOVAR_SET(name, "wsec_key", bsscfg_idx, &key, sizeof(key));

	return ret;
}

static int
wlconf_akm_options(char *prefix)
{
	char comb[WLCONF_BUF_LEN_64];
	char *wl_akm;
	int akm_ret_val = 0;
	char akm[WLCONF_BUF_LEN_32];
	char *next;

	/*
	 * Because the size of "prefix" may be 32 bytes,
	 * The size of "comb" array should be bigger than the size of prefix.
	 */
	wl_akm = nvram_safe_get(strcat_r_s(prefix, "akm", comb,
		sizeof(comb)));

	foreach(akm, wl_akm, next) {
		if (!strcmp(akm, "wpa"))
			akm_ret_val |= WPA_AUTH_UNSPECIFIED;
		if (!strcmp(akm, "psk"))
			akm_ret_val |= WPA_AUTH_PSK;
		if (!strcmp(akm, "wpa2"))
			akm_ret_val |= WPA2_AUTH_UNSPECIFIED;
		if (!strcmp(akm, "psk2"))
			akm_ret_val |= WPA2_AUTH_PSK;
		if (!strcmp(akm, "psk2ft"))
			akm_ret_val |= WPA2_AUTH_PSK | WPA2_AUTH_FT;
		if (!strcmp(akm, "brcm_psk"))
			akm_ret_val |= BRCM_AUTH_PSK;
	}
	return akm_ret_val;
}

/* Set up wsec */
static int
wlconf_set_wsec(char *ifname, char *prefix, int bsscfg_idx)
{
	char tmp[WLCONF_BUF_LEN_100];
	int val = 0;
	int akm_val;
	int ret;

	BCM_REFERENCE(ret);

	/* Set wsec bitvec */
	akm_val = wlconf_akm_options(prefix);
	if (akm_val != 0) {
		if (nvram_match(strcat_r_s(prefix, "crypto", tmp, sizeof(tmp)), "tkip")) {
			val = TKIP_ENABLED;
		} else if (nvram_match(strcat_r_s(prefix, "crypto", tmp, sizeof(tmp)),
			"aes")) {
			val = AES_ENABLED;
		} else if (nvram_match(strcat_r_s(prefix, "crypto", tmp, sizeof(tmp)),
			"tkip+aes")) {
			val = TKIP_ENABLED | AES_ENABLED;
		}
	}
	if (nvram_match(strcat_r_s(prefix, "wep", tmp, sizeof(tmp)), "enabled")) {
		val |= WEP_ENABLED;
	}

	if ((val & WEP_ENABLED) || (val & TKIP_ENABLED)) {
		WLCONF_WARN_BANNER("Setting WEP and/or TKIP is not recommended");
	}

	WL_BSSIOVAR_SETINT(ifname, "wsec", bsscfg_idx, val);
	/* Set wsec restrict if WSEC_ENABLED */
	WL_BSSIOVAR_SETINT(ifname, "wsec_restrict", bsscfg_idx, val ? 1 : 0);

	return 0;
}

static int
wlconf_set_preauth(char *name, int bsscfg_idx, int preauth)
{
	uint cap;
	int ret;

	WL_BSSIOVAR_GET(name, "wpa_cap", bsscfg_idx, &cap, sizeof(uint));
	if (ret != 0) return -1;

	if (preauth)
		cap |= WPA_CAP_WPA2_PREAUTH;
	else
		cap &= ~WPA_CAP_WPA2_PREAUTH;

	WL_BSSIOVAR_SETINT(name, "wpa_cap", bsscfg_idx, cap);

	return ret;
}

static void
wlconf_dfs_pref_chan_options(char *name)
{
	char val[32], *next;
	wl_dfs_forced_t *dfs_frcd = NULL;
	uint ioctl_size;
	chanspec_t chanspec;
	int ret;
	wl_dfs_forced_t inp;
	BCM_REFERENCE(ret);

	dfs_frcd = (wl_dfs_forced_t *) malloc(WL_DFS_FORCED_PARAMS_MAX_SIZE);
	if (!dfs_frcd) {
		return;
	}

	memset(dfs_frcd, 0, WL_DFS_FORCED_PARAMS_MAX_SIZE);
	memset(&inp, 0, sizeof(wl_dfs_forced_t));

	inp.version = DFS_PREFCHANLIST_VER;
	wl_iovar_getbuf(name, "dfs_channel_forced", &inp, sizeof(wl_dfs_forced_t),
		dfs_frcd, WL_DFS_FORCED_PARAMS_MAX_SIZE);

	if (dfs_frcd->version != DFS_PREFCHANLIST_VER) {
		free(dfs_frcd);
		return;
	}

	dfs_frcd->chspec_list.num = 0;
	foreach(val, nvram_safe_get("wl_dfs_pref"), next) {
		if (atoi(val)) {
			chanspec = wf_chspec_aton(val);
			if (dfs_frcd->chspec_list.num > WL_NUMCHANSPECS) {
				free(dfs_frcd);
				return;
			}
			dfs_frcd->chspec_list.list[dfs_frcd->chspec_list.num++] = chanspec;
		}
	}

	ioctl_size = WL_DFS_FORCED_PARAMS_FIXED_SIZE +
		(dfs_frcd->chspec_list.num * sizeof(chanspec_t));
	dfs_frcd->version = DFS_PREFCHANLIST_VER;
	WL_IOVAR_SET(name, "dfs_channel_forced", dfs_frcd, ioctl_size);

	free(dfs_frcd);
	return;
}

static void
wlconf_set_radarthrs(char *name, char *prefix)
{
	wl_radar_thr_t  radar_thr;
	unsigned int  i;
	int ret, len;
	char nv_buf[NVRAM_MAX_VALUE_LEN], *rargs, *v, *endptr;
	char buf[WLC_IOCTL_SMLEN];

	char *version = NULL;
	char *thr0_20_lo = NULL, *thr1_20_lo = NULL;
	char *thr0_40_lo = NULL, *thr1_40_lo = NULL;
	char *thr0_80_lo = NULL, *thr1_80_lo = NULL;
	char *thr0_20_hi = NULL, *thr1_20_hi = NULL;
	char *thr0_40_hi = NULL, *thr1_40_hi = NULL;
	char *thr0_80_hi = NULL, *thr1_80_hi = NULL;
	char *thr0_160_lo = NULL, *thr1_160_lo = NULL;
	char *thr0_160_hi = NULL, *thr1_160_hi = NULL;
	char **locals[] = { &version, &thr0_20_lo, &thr1_20_lo, &thr0_40_lo, &thr1_40_lo,
		&thr0_80_lo, &thr1_80_lo, &thr0_20_hi, &thr1_20_hi,
		&thr0_40_hi, &thr1_40_hi, &thr0_80_hi, &thr1_80_hi,
		&thr0_160_lo, &thr1_160_lo, &thr0_160_hi, &thr1_160_hi
		};

	BCM_REFERENCE(ret);

	rargs = nvram_safe_get(strcat_r_s(prefix, "radarthrs", nv_buf, sizeof(nv_buf)));

	if (!rargs)
		goto err;

	len = strlen(rargs);
	if ((len > NVRAM_MAX_VALUE_LEN) || (len == 0))
		goto err;

	memset(nv_buf, 0, sizeof(nv_buf));
	strlcpy(nv_buf, rargs, sizeof(nv_buf));
	v = nv_buf;
	for (i = 0; i < (sizeof(locals) / sizeof(locals[0])); i++) {
		*locals[i] = v;
		while (*v && *v != ' ') {
			v++;
		}
		if (*v) {
			*v = 0;
			v++;
		}
		if (v >= (nv_buf + len)) /* Check for complete list, if not caught later */
			break;
	}

	/* Start building request */
	memset(buf, 0, sizeof(buf));
	strlcpy(buf, "radarthrs", sizeof(buf));

	/* Retrieve radar thrs parameters */
	if (!version)
		goto err;

	radar_thr.version = atoi(version);
	if (radar_thr.version > WL_RADAR_THR_VERSION)
		goto err;

	/* Retrieve ver 0 params */
	if (!thr0_20_lo)
		goto err;

	radar_thr.thresh0_20_lo = (uint16)strtol(thr0_20_lo, &endptr, 0);

	if (*endptr != '\0')
		goto err;

	if (!thr1_20_lo)
		goto err;

	radar_thr.thresh1_20_lo = (uint16)strtol(thr1_20_lo, &endptr, 0);

	if (*endptr != '\0')
		goto err;

	if (!thr0_40_lo)
		goto err;

	radar_thr.thresh0_40_lo = (uint16)strtol(thr0_40_lo, &endptr, 0);

	if (*endptr != '\0')
		goto err;

	if (!thr1_40_lo)
		goto err;

	radar_thr.thresh1_40_lo = (uint16)strtol(thr1_40_lo, &endptr, 0);

	if (*endptr != '\0')
		goto err;

	if (!thr0_80_lo)
		goto err;

	radar_thr.thresh0_80_lo = (uint16)strtol(thr0_80_lo, &endptr, 0);

	if (*endptr != '\0')
		goto err;

	if (!thr1_80_lo)
		goto err;

	radar_thr.thresh1_80_lo = (uint16)strtol(thr1_80_lo, &endptr, 0);

	if (*endptr != '\0')
		goto err;

	if (!thr0_160_lo)
		goto err;

	radar_thr.thresh0_160_lo = (uint16)strtol(thr0_160_lo, &endptr, 0);

	if (*endptr != '\0')
		goto err;

	if (!thr1_160_lo)
		goto err;

	radar_thr.thresh1_160_lo = (uint16)strtol(thr1_160_lo, &endptr, 0);

	if (*endptr != '\0')
		goto err;

	if (radar_thr.version == 0) {
		/*
		 * Attempt a best effort update of ver 0 to ver 1 by updating
		 * the appropriate values with the specified defaults.  The defaults
		 * are from the reference design.
		 */
		radar_thr.version = WL_RADAR_THR_VERSION; /* avoid driver rejecting it */
		radar_thr.thresh0_20_hi = 0x6ac;
		radar_thr.thresh1_20_hi = 0x6cc;
		radar_thr.thresh0_40_hi = 0x6bc;
		radar_thr.thresh1_40_hi = 0x6e0;
		radar_thr.thresh0_80_hi = 0x6b0;
		radar_thr.thresh1_80_hi = 0x30;
	} else {
		/* Retrieve ver 1 params */
		if (!thr0_20_hi)
			goto err;

		radar_thr.thresh0_20_hi = (uint16)strtol(thr0_20_hi, &endptr, 0);

		if (*endptr != '\0')
			goto err;

		if (!thr1_20_hi)
			goto err;

		radar_thr.thresh1_20_hi = (uint16)strtol(thr1_20_hi, &endptr, 0);

		if (*endptr != '\0')
			goto err;

		if (!thr0_40_hi)
			goto err;

		radar_thr.thresh0_40_hi = (uint16)strtol(thr0_40_hi, &endptr, 0);

		if (*endptr != '\0')
			goto err;

		if (!thr1_40_hi)
			goto err;

		radar_thr.thresh1_40_hi = (uint16)strtol(thr1_40_hi, &endptr, 0);

		if (*endptr != '\0')
			goto err;

		if (!thr0_80_hi)
			goto err;

		radar_thr.thresh0_80_hi = (uint16)strtol(thr0_80_hi, &endptr, 0);

		if (*endptr != '\0')
			goto err;

		if (!thr1_80_hi)
			goto err;

		radar_thr.thresh1_80_hi = (uint16)strtol(thr1_80_hi, &endptr, 0);

		if (*endptr != '\0')
			goto err;

		if (!thr0_160_hi)
			goto err;

		radar_thr.thresh0_160_hi = (uint16)strtol(thr0_160_hi, &endptr, 0);

		if (*endptr != '\0')
			goto err;

		if (!thr1_160_hi)
			goto err;

		radar_thr.thresh1_160_hi = (uint16)strtol(thr1_160_hi, &endptr, 0);

		if (*endptr != '\0')
			goto err;

	}

	/* Copy radar parameters into buffer and plug them to the driver */
	memcpy((char*)(buf + strlen(buf) + 1), (char*)&radar_thr, sizeof(wl_radar_thr_t));
	WL_IOCTL(name, WLC_SET_VAR, buf, sizeof(buf));

	return;

err:
	WLCONF_DBG("Did not parse radar thrs params, using driver defaults\n");
	return;
}

static void
wlconf_set_radarthrs2(char *name, char *prefix)
{
	wl_radar_thr2_t  radar_thr2;
	unsigned int  i;
	int ret, len;
	char nv_buf[NVRAM_MAX_VALUE_LEN], *rargs, *v, *endptr;
	char buf[WLC_IOCTL_SMLEN];

	char *version = NULL;
	char *thr0_sc_20_lo = NULL, *thr1_sc_20_lo = NULL;
	char *thr0_sc_40_lo = NULL, *thr1_sc_40_lo = NULL;
	char *thr0_sc_80_lo = NULL, *thr1_sc_80_lo = NULL;
	char *thr0_sc_20_hi = NULL, *thr1_sc_20_hi = NULL;
	char *thr0_sc_40_hi = NULL, *thr1_sc_40_hi = NULL;
	char *thr0_sc_80_hi = NULL, *thr1_sc_80_hi = NULL;
	char *thr0_sc_160_lo = NULL, *thr1_sc_160_lo = NULL;
	char *thr0_sc_160_hi = NULL, *thr1_sc_160_hi = NULL;
	char *fc_varth_sb = NULL, *fc_varth_bin5_sb = NULL;
	char *notradar_enb = NULL, *max_notradar_lp = NULL;
	char *max_notradar = NULL, *max_notradar_lp_sc = NULL;
	char *max_notradar_sc = NULL, *highpow_war_enb = NULL;
	char *highpow_sp_ratio = NULL, *fm_chk_opt = NULL;
	char *fm_chk_pw = NULL, *fm_var_chk_pw = NULL;
	char *fm_thresh_sp1 = NULL, *fm_thresh_sp2 = NULL;
	char *fm_thresh_sp3 = NULL, *fm_thresh_etsi4 = NULL;
	char *fm_thresh_p1c = NULL, *fm_tol_div = NULL;

	char **locals[] = { &version, &thr0_sc_20_lo, &thr1_sc_20_lo,
		&thr0_sc_40_lo, &thr1_sc_40_lo, &thr0_sc_80_lo, &thr1_sc_80_lo,
		&thr0_sc_20_hi, &thr1_sc_20_hi, &thr0_sc_40_hi, &thr1_sc_40_hi,
		&thr0_sc_80_hi, &thr1_sc_80_hi,	&thr0_sc_160_lo, &thr1_sc_160_lo,
		&thr0_sc_160_hi, &thr1_sc_160_hi, &fc_varth_sb, &fc_varth_bin5_sb,
		&notradar_enb, &max_notradar_lp, &max_notradar, &max_notradar_lp_sc,
		&max_notradar_sc, &highpow_war_enb,
		&highpow_sp_ratio, &fm_chk_opt, &fm_chk_pw, &fm_var_chk_pw,
		&fm_thresh_sp1, &fm_thresh_sp2,	&fm_thresh_sp3, &fm_thresh_etsi4,
		&fm_thresh_p1c, &fm_tol_div
		};

	BCM_REFERENCE(ret);

	rargs = nvram_safe_get(strcat_r_s(prefix, "radarthrs2", nv_buf, sizeof(nv_buf)));
	if (!rargs)
		goto err;

	len = strlen(rargs);
	if ((len > NVRAM_MAX_VALUE_LEN) || (len == 0))
		goto err;

	memset(nv_buf, 0, sizeof(nv_buf));
	strlcpy(nv_buf, rargs, sizeof(nv_buf));
	v = nv_buf;
	for (i = 0; i < (sizeof(locals) / sizeof(locals[0])); i++) {
		*locals[i] = v;
		while (*v && *v != ' ') {
			v++;
		}
		if (*v) {
			*v = 0;
			v++;
		}
		if (v >= (nv_buf + len)) /* Check for complete list, if not caught later */
			break;
	}

	/* Start building request */
	memset(buf, 0, sizeof(buf));
	strlcpy(buf, "radarthrs2", sizeof(buf));

	/* Retrieve radar thrs parameters */
	if (!version)
		goto err;

	radar_thr2.version = atoi(version);
	if (radar_thr2.version > WL_RADAR_THR_VERSION)
		goto err;

	if (!thr0_sc_20_lo)
		goto err;

	radar_thr2.thresh0_sc_20_lo = (uint16)strtol(thr0_sc_20_lo, &endptr, 0);

	if (*endptr != '\0')
		goto err;

	if (!thr1_sc_20_lo)
		goto err;

	radar_thr2.thresh1_sc_20_lo = (uint16)strtol(thr1_sc_20_lo, &endptr, 0);

	if (*endptr != '\0')
		goto err;

	if (!thr0_sc_40_lo)
		goto err;

	radar_thr2.thresh0_sc_40_lo = (uint16)strtol(thr0_sc_40_lo, &endptr, 0);

	if (*endptr != '\0')
		goto err;

	if (!thr1_sc_40_lo)
		goto err;

	radar_thr2.thresh1_sc_40_lo = (uint16)strtol(thr1_sc_40_lo, &endptr, 0);

	if (*endptr != '\0')
		goto err;

	if (!thr0_sc_80_lo)
		goto err;

	radar_thr2.thresh0_sc_80_lo = (uint16)strtol(thr0_sc_80_lo, &endptr, 0);

	if (*endptr != '\0')
		goto err;

	if (!thr1_sc_80_lo)
		goto err;

	radar_thr2.thresh1_sc_80_lo = (uint16)strtol(thr1_sc_80_lo, &endptr, 0);

	if (*endptr != '\0')
		goto err;

	if (!thr0_sc_160_lo)
		goto err;

	radar_thr2.thresh0_sc_160_lo = (uint16)strtol(thr0_sc_160_lo, &endptr, 0);

	if (*endptr != '\0')
		goto err;

	if (!thr1_sc_160_lo)
		goto err;

	radar_thr2.thresh1_sc_160_lo = (uint16)strtol(thr1_sc_160_lo, &endptr, 0);

	if (*endptr != '\0')
		goto err;

	if (!thr0_sc_20_hi)
		goto err;

	radar_thr2.thresh0_sc_20_hi = (uint16)strtol(thr0_sc_20_hi, &endptr, 0);

	if (*endptr != '\0')
		goto err;

	if (!thr1_sc_20_hi)
		goto err;

	radar_thr2.thresh1_sc_20_hi = (uint16)strtol(thr1_sc_20_hi, &endptr, 0);

	if (*endptr != '\0')
		goto err;

	if (!thr0_sc_40_hi)
		goto err;

	radar_thr2.thresh0_sc_40_hi = (uint16)strtol(thr0_sc_40_hi, &endptr, 0);

	if (*endptr != '\0')
		goto err;

	if (!thr1_sc_40_hi)
		goto err;

	radar_thr2.thresh1_sc_40_hi = (uint16)strtol(thr1_sc_40_hi, &endptr, 0);

	if (*endptr != '\0')
		goto err;

	if (!thr0_sc_80_hi)
		goto err;

	radar_thr2.thresh0_sc_80_hi = (uint16)strtol(thr0_sc_80_hi, &endptr, 0);

	if (*endptr != '\0')
		goto err;

	if (!thr1_sc_80_hi)
		goto err;

	radar_thr2.thresh1_sc_80_hi = (uint16)strtol(thr1_sc_80_hi, &endptr, 0);

	if (*endptr != '\0')
		goto err;

	if (!thr0_sc_160_hi)
		goto err;

	radar_thr2.thresh0_sc_160_hi = (uint16)strtol(thr0_sc_160_hi, &endptr, 0);

	if (*endptr != '\0')
		goto err;

	if (!thr1_sc_160_hi)
		goto err;

	radar_thr2.thresh1_sc_160_hi = (uint16)strtol(thr1_sc_160_hi, &endptr, 0);

	if (*endptr != '\0')
		goto err;

	if (!fc_varth_sb)
		goto err;

	radar_thr2.fc_varth_sb = (uint16)strtol(fc_varth_sb, &endptr, 0);

	if (*endptr != '\0')
		goto err;

	if (!fc_varth_bin5_sb)
		goto err;

	radar_thr2.fc_varth_bin5_sb = (uint16)strtol(fc_varth_bin5_sb, &endptr, 0);

	if (*endptr != '\0')
		goto err;

	if (!notradar_enb)
		goto err;

	radar_thr2.notradar_enb = (uint16)strtol(notradar_enb, &endptr, 0);

	if (*endptr != '\0')
		goto err;

	if (!max_notradar_lp)
		goto err;

	radar_thr2.max_notradar_lp = (uint16)strtol(max_notradar_lp, &endptr, 0);

	if (*endptr != '\0')
		goto err;

	if (!max_notradar)
		goto err;

	radar_thr2.max_notradar = (uint16)strtol(max_notradar, &endptr, 0);

	if (*endptr != '\0')
		goto err;

	if (!max_notradar_lp_sc)
		goto err;

	radar_thr2.max_notradar_lp_sc = (uint16)strtol(max_notradar_lp_sc, &endptr, 0);

	if (*endptr != '\0')
		goto err;

	if (!max_notradar_sc)
		goto err;

	radar_thr2.max_notradar_sc = (uint16)strtol(max_notradar_sc, &endptr, 0);

	if (*endptr != '\0')
		goto err;

	if (!highpow_war_enb)
		goto err;

	radar_thr2.highpow_war_enb = (uint16)strtol(highpow_war_enb, &endptr, 0);

	if (*endptr != '\0')
		goto err;

	if (!highpow_sp_ratio)
		goto err;

	radar_thr2.highpow_sp_ratio = (uint16)strtol(highpow_sp_ratio, &endptr, 0);

	if (*endptr != '\0')
		goto err;

	if (!fm_chk_opt)
		goto err;

	radar_thr2.fm_chk_opt = (uint16)strtol(fm_chk_opt, &endptr, 0);

	if (*endptr != '\0')
		goto err;

	if (!fm_chk_pw)
		goto err;

	radar_thr2.fm_chk_pw = (uint16)strtol(fm_chk_pw, &endptr, 0);

	if (*endptr != '\0')
		goto err;

	if (!fm_var_chk_pw)
		goto err;

	radar_thr2.fm_var_chk_pw = (uint16)strtol(fm_var_chk_pw, &endptr, 0);

	if (*endptr != '\0')
		goto err;

	if (!fm_thresh_sp1)
		goto err;

	radar_thr2.fm_thresh_sp1 = (uint16)strtol(fm_thresh_sp1, &endptr, 0);

	if (*endptr != '\0')
		goto err;

	if (!fm_thresh_sp2)
		goto err;

	radar_thr2.fm_thresh_sp2 = (uint16)strtol(fm_thresh_sp2, &endptr, 0);

	if (*endptr != '\0')
		goto err;

	if (!fm_thresh_sp3)
		goto err;

	radar_thr2.fm_thresh_sp3 = (uint16)strtol(fm_thresh_sp3, &endptr, 0);

	if (*endptr != '\0')
		goto err;

	if (!fm_thresh_etsi4)
		goto err;

	radar_thr2.fm_thresh_etsi4 = (uint16)strtol(fm_thresh_etsi4, &endptr, 0);

	if (*endptr != '\0')
		goto err;

	if (!fm_thresh_p1c)
		goto err;

	radar_thr2.fm_thresh_p1c = (uint16)strtol(fm_thresh_p1c, &endptr, 0);

	if (*endptr != '\0')
		goto err;

	if (!fm_tol_div)
		goto err;

	radar_thr2.fm_tol_div = (uint16)strtol(fm_tol_div, &endptr, 0);

	if (*endptr != '\0')
		goto err;

	/* Copy radar parameters into buffer and plug them to the driver */
	memcpy((char*)(buf + strlen(buf) + 1), (char*)&radar_thr2, sizeof(wl_radar_thr2_t));
	WL_IOCTL(name, WLC_SET_VAR, buf, sizeof(buf));

	return;

err:
	WLCONF_DBG("Did not parse radar thrs2 params, using driver defaults\n");
	return;
}

static void
wlconf_set_current_txparam_into_nvram(char *name, char *prefix)
{
	int ret, aci;
	wme_tx_params_t txparams[AC_COUNT];
	char *nv[] = {"wme_txp_be", "wme_txp_bk", "wme_txp_vi", "wme_txp_vo"};
	char data[50], tmp[50];
	BCM_REFERENCE(ret);

	/* get the WME tx parameters */
	WL_IOVAR_GET(name, "wme_tx_params", txparams, sizeof(txparams));

	/* Set nvram accordingly */
	for (aci = 0; aci < AC_COUNT; aci++) {
		sprintf(data, "%d %d %d %d %d", txparams[aci].short_retry,
			txparams[aci].short_fallback,
			txparams[aci].long_retry,
			txparams[aci].long_fallback,
			txparams[aci].max_rate);

		nvram_set(strcat_r_s(prefix, nv[aci], tmp, sizeof(tmp)), data);
	}
}

/* Set up WME */
static void
wlconf_set_wme(char *name, char *prefix)
{
	unsigned int i, k;
	int val, ret, j;
	int phytype, gmode, no_ack;
	edcf_acparam_t *acparams;
	/* Pay attention to buffer length requirements when using this */
	char buf[WLC_IOCTL_SMLEN * 2];
	char *v, *nv_value, nv[WLCONF_BUF_LEN_100];
	char nv_name[] = "%swme_%s_%s";
	const char *ac[] = {"be", "bk", "vi", "vo"};
	char *cwmin, *cwmax, *aifsn, *txop_b, *txop_ag, *admin_forced, *oldest_first;
	char **locals[] = { &cwmin, &cwmax, &aifsn, &txop_b, &txop_ag, &admin_forced,
	                    &oldest_first };
	struct {char *req; char *str;} mode[] = {{"wme_ac_ap", "ap"}, {"wme_ac_sta", "sta"},
	                                         {"wme_tx_params", "txp"}};
	BCM_REFERENCE(ret);

	/* query the phy type */
	WL_IOCTL(name, WLC_GET_PHYTYPE, &phytype, sizeof(phytype));

	/* get gmode */
	gmode = atoi(nvram_safe_get(strcat_r_s(prefix, "gmode", nv, sizeof(nv))));

	/* WME sta setting first */
	for (i = 0; i < 2; i++) {
		/* build request block */
		memset(buf, 0, sizeof(buf));
		strlcpy(buf, mode[i].req, sizeof(buf));
		/* put push wmeac params after "wme-ac" in buf */
		acparams = (edcf_acparam_t *)(buf + strlen(buf) + 1);

		for (j = 0; j < AC_COUNT; j++) {
			/* get packed nvram parameter */
			snprintf(nv, sizeof(nv), nv_name, prefix, mode[i].str, ac[j]);
			nv_value = nvram_safe_get(nv);
			strlcpy(nv, nv_value, sizeof(nv));
			/* unpack it */
			v = nv;
			for (k = 0; k < (sizeof(locals) / sizeof(locals[0])); k++) {
				*locals[k] = v;
				while (*v && *v != ' ')
					v++;
				if (*v) {
					*v = 0;
					v++;
				}
			}

			/* update CWmin */
			acparams->ECW &= ~EDCF_ECWMIN_MASK;
			val = atoi(cwmin);
			for (val++, k = 0; val; val >>= 1, k++);
			acparams->ECW |= (k ? k - 1 : 0) & EDCF_ECWMIN_MASK;
			/* update CWmax */
			acparams->ECW &= ~EDCF_ECWMAX_MASK;
			val = atoi(cwmax);
			for (val++, k = 0; val; val >>= 1, k++);
			acparams->ECW |= ((k ? k - 1 : 0) << EDCF_ECWMAX_SHIFT) & EDCF_ECWMAX_MASK;
			/* update AIFSN */
			acparams->ACI &= ~EDCF_AIFSN_MASK;
			acparams->ACI |= atoi(aifsn) & EDCF_AIFSN_MASK;
			/* update ac */
			acparams->ACI &= ~EDCF_ACI_MASK;
			acparams->ACI |= j << EDCF_ACI_SHIFT;
			/* update TXOP */
			if (phytype == PHY_TYPE_B || gmode == 0)
				val = atoi(txop_b);
			else
				val = atoi(txop_ag);
			acparams->TXOP = val / 32;
			/* update acm */
			acparams->ACI &= ~EDCF_ACM_MASK;
			val = strcmp(admin_forced, "on") ? 0 : 1;
			acparams->ACI |= val << 4;

			/* configure driver */
			WL_IOCTL(name, WLC_SET_VAR, buf, sizeof(buf));
		}
	}

	/* set no-ack */
	v = nvram_safe_get(strcat_r_s(prefix, "wme_no_ack", nv, sizeof(nv)));
	no_ack = strcmp(v, "on") ? 0 : 1;
	WL_IOVAR_SETINT(name, "wme_noack", no_ack);

	/* WME Tx parameters setting */
	{
		wme_tx_params_t txparams[AC_COUNT];
		char *srl, *sfbl, *lrl, *lfbl, *maxrate;
		char **localstx[] = { &srl, &sfbl, &lrl, &lfbl, &maxrate };

		/* build request block */
		memset(txparams, 0, sizeof(txparams));

		for (j = 0; j < AC_COUNT; j++) {
			/* get packed nvram parameter */
			snprintf(nv, sizeof(nv), nv_name, prefix, mode[2].str, ac[j]);
			nv_value = nvram_safe_get(nv);
			strlcpy(nv, nv_value, sizeof(nv));
			/* unpack it */
			v = nv;
			for (k = 0; k < (sizeof(localstx) / sizeof(localstx[0])); k++) {
				*localstx[k] = v;
				while (*v && *v != ' ')
					v++;
				if (*v) {
					*v = 0;
					v++;
				}
			}

			/* update short retry limit */
			txparams[j].short_retry = atoi(srl);

			/* update short fallback limit */
			txparams[j].short_fallback = atoi(sfbl);

			/* update long retry limit */
			txparams[j].long_retry = atoi(lrl);

			/* update long fallback limit */
			txparams[j].long_fallback = atoi(lfbl);

			/* update max rate */
			txparams[j].max_rate = atoi(maxrate);
		}

		/* set the WME tx parameters */
		WL_IOVAR_SET(name, mode[2].req, txparams, sizeof(txparams));
	}

	return;
}

#if defined(linux) || defined(__NetBSD__)
#include <unistd.h>
static void
sleep_ms(const unsigned int ms)
{
	usleep(1000*ms);
}
#elif defined(_RTE_)
#define sleep_ms(ms) hnd_delay(ms*1000)
#else
#error "sleep_ms() not defined for this OS!!!"
#endif /* defined(linux) */

/*
* The following condition(s) must be met when Auto Channel Selection
* is enabled.
*  - the I/F is up (change radio channel requires it is up?)
*  - the AP must not be associated (setting SSID to empty should
*    make sure it for us)
*/
static uint8
wlconf_auto_channel(char *name)
{
	int chosen = 0;
	wl_uint32_list_t request;
	int phytype;
	int ret;
	int i;

	/* query the phy type */
	WL_GETINT(name, WLC_GET_PHYTYPE, &phytype);

	request.count = 0;	/* let the ioctl decide */
	WL_IOCTL(name, WLC_START_CHANNEL_SEL, &request, sizeof(request));
	if (!ret) {
		sleep_ms(phytype == PHY_TYPE_A ? 1000 : 750);
		for (i = 0; i < 100; i++) {
			WL_GETINT(name, WLC_GET_CHANNEL_SEL, &chosen);
			if (!ret)
				break;
			sleep_ms(100);
		}
	}
	WLCONF_DBG("interface %s: channel selected %d\n", name, chosen);
	return chosen;
}

static chanspec_t
wlconf_auto_chanspec(char *name)
{
	chanspec_t chosen = 0;
	int temp = 0;
	wl_uint32_list_t request;
	int ret;
	int i;

	request.count = 0;	/* let the ioctl decide */
	WL_IOCTL(name, WLC_START_CHANNEL_SEL, &request, sizeof(request));
	if (!ret) {
		/* this time needs to be < 1000 to prevent mpc kicking in for 2nd radio */
		sleep_ms(500);
		for (i = 0; i < 100; i++) {
			WL_IOVAR_GETINT(name, "apcschspec", &temp);
			if (!ret)
				break;
			sleep_ms(100);
		}
	}

	chosen = (chanspec_t) temp;
	WLCONF_DBG("interface %s: chanspec selected %04x\n", name, chosen);
	return chosen;
}

/* PHY type/BAND conversion */
#define WLCONF_PHYTYPE2BAND(phy)	((phy) == PHY_TYPE_A ? WLC_BAND_5G : WLC_BAND_2G)
/* PHY type conversion */
#define WLCONF_PHYTYPE2STR(phy)	((phy) == PHY_TYPE_A ? "a" : \
				 (phy) == PHY_TYPE_B ? "b" : \
				 (phy) == PHY_TYPE_LP ? "l" : \
				 (phy) == PHY_TYPE_G ? "g" : \
				 (phy) == PHY_TYPE_SSN ? "s" : \
				 (phy) == PHY_TYPE_HT ? "h" : \
				 (phy) == PHY_TYPE_AC ? "v" : \
				 (phy) == PHY_TYPE_LCN ? "c" : "n")
#define WLCONF_STR2PHYTYPE(ch)	((ch) == 'a' ? PHY_TYPE_A : \
				 (ch) == 'b' ? PHY_TYPE_B : \
				 (ch) == 'l' ? PHY_TYPE_LP : \
				 (ch) == 'g' ? PHY_TYPE_G : \
				 (ch) == 's' ? PHY_TYPE_SSN : \
				 (ch) == 'h' ? PHY_TYPE_HT : \
				 (ch) == 'v' ? PHY_TYPE_AC : \
				 (ch) == 'c' ? PHY_TYPE_LCN : PHY_TYPE_N)

#define PREFIX_LEN 32			/* buffer size for wlXXX_ prefix */

#define WLCONF_PHYTYPE_11N(phy) ((phy) == PHY_TYPE_N 	|| (phy) == PHY_TYPE_SSN || \
				 (phy) == PHY_TYPE_LCN 	|| (phy) == PHY_TYPE_HT || \
				 (phy) == PHY_TYPE_AC)

struct bsscfg_info {
	int idx;			/* bsscfg index */
	char ifname[PREFIX_LEN];	/* OS name of interface (debug only) */
	char prefix[PREFIX_LEN];	/* prefix for nvram params (eg. "wl0.1_") */
};

struct bsscfg_list {
	int count;
	struct bsscfg_info bsscfgs[WL_MAXBSSCFG];
};

static struct bsscfg_list *
wlconf_get_bsscfgs(char* ifname, char* prefix)
{
	char var[WLCONF_BUF_LEN_32];
	char tmp[WLCONF_BUF_LEN_100];
	char *next;

	struct bsscfg_list *bclist;
	struct bsscfg_info *bsscfg;

	bclist = (struct bsscfg_list*)malloc(sizeof(struct bsscfg_list));
	if (bclist == NULL)
		return NULL;

	memset(bclist, 0, sizeof(struct bsscfg_list));

	/* Set up Primary BSS Config information */
	bsscfg = &bclist->bsscfgs[0];
	bsscfg->idx = 0;
	strlcpy(bsscfg->ifname, ifname, PREFIX_LEN);
	strlcpy(bsscfg->prefix, prefix, sizeof(bsscfg->prefix));
	bclist->count = 1;

	/* additional virtual BSS Configs from wlX_vifs */
	foreach(var, nvram_safe_get(strcat_r_s(prefix, "vifs", tmp, sizeof(tmp))), next) {
		if (bclist->count == WL_MAXBSSCFG) {
			WLCONF_DBG("wlconf(%s): exceeded max number of BSS Configs (%d)"
				"in nvram %s\n"
				"while configuring interface \"%s\"\n",
				ifname, WL_MAXBSSCFG, strcat_r_s(prefix, "vifs",
				tmp, sizeof(tmp)), var);
			continue;
		}

		bsscfg = &bclist->bsscfgs[bclist->count];

		if (get_ifname_unit(var, NULL, &bsscfg->idx) != 0) {
			WLCONF_DBG("wlconfg(%s): unable to parse unit.subunit in interface "
				"name \"%s\"\n",
				ifname, var);
			continue;
		}

		strlcpy(bsscfg->ifname, var, sizeof(bsscfg->ifname));
		strcat_r_s(bsscfg->ifname, "_", bsscfg->prefix, sizeof(bsscfg->prefix));

		bclist->count++;
	}

	return bclist;
}

static void
wlconf_config_join_pref(char *name, int bsscfg_idx, int auth_val, int need)
{
	int ret = 0, i = 0;
	BCM_REFERENCE(ret);

	if (need && ((auth_val & (WPA_AUTH_UNSPECIFIED | WPA2_AUTH_UNSPECIFIED)) ||
	    CHECK_PSK(auth_val))) {
		uchar pref[] = {
		/* WPA pref, 14 tuples */
		0x02, 0xaa, 0x00, 0x0e,
		/* WPA2                 AES  (unicast)          AES (multicast) */
		0x00, 0x0f, 0xac, 0x01, 0x00, 0x0f, 0xac, 0x04, 0x00, 0x0f, 0xac, 0x04,
		/* WPA                  AES  (unicast)          AES (multicast) */
		0x00, 0x50, 0xf2, 0x01, 0x00, 0x50, 0xf2, 0x04, 0x00, 0x50, 0xf2, 0x04,
		/* WPA2                 AES  (unicast)          TKIP (multicast) */
		0x00, 0x0f, 0xac, 0x01, 0x00, 0x0f, 0xac, 0x04, 0x00, 0x0f, 0xac, 0x02,
		/* WPA                  AES  (unicast)          TKIP (multicast) */
		0x00, 0x50, 0xf2, 0x01, 0x00, 0x50, 0xf2, 0x04, 0x00, 0x50, 0xf2, 0x02,
		/* WPA2                 AES  (unicast)          WEP-40 (multicast) */
		0x00, 0x0f, 0xac, 0x01, 0x00, 0x0f, 0xac, 0x04, 0x00, 0x0f, 0xac, 0x01,
		/* WPA                  AES  (unicast)          WEP-40 (multicast) */
		0x00, 0x50, 0xf2, 0x01, 0x00, 0x50, 0xf2, 0x04, 0x00, 0x50, 0xf2, 0x01,
		/* WPA2                 AES  (unicast)          WEP-128 (multicast) */
		0x00, 0x0f, 0xac, 0x01, 0x00, 0x0f, 0xac, 0x04, 0x00, 0x0f, 0xac, 0x05,
		/* WPA                  AES  (unicast)          WEP-128 (multicast) */
		0x00, 0x50, 0xf2, 0x01, 0x00, 0x50, 0xf2, 0x04, 0x00, 0x50, 0xf2, 0x05,
		/* WPA2                 TKIP (unicast)          TKIP (multicast) */
		0x00, 0x0f, 0xac, 0x01, 0x00, 0x0f, 0xac, 0x02, 0x00, 0x0f, 0xac, 0x02,
		/* WPA                  TKIP (unicast)          TKIP (multicast) */
		0x00, 0x50, 0xf2, 0x01, 0x00, 0x50, 0xf2, 0x02, 0x00, 0x50, 0xf2, 0x02,
		/* WPA2                 TKIP (unicast)          WEP-40 (multicast) */
		0x00, 0x0f, 0xac, 0x01, 0x00, 0x0f, 0xac, 0x02, 0x00, 0x0f, 0xac, 0x01,
		/* WPA                  TKIP (unicast)          WEP-40 (multicast) */
		0x00, 0x50, 0xf2, 0x01, 0x00, 0x50, 0xf2, 0x02, 0x00, 0x50, 0xf2, 0x01,
		/* WPA2                 TKIP (unicast)          WEP-128 (multicast) */
		0x00, 0x0f, 0xac, 0x01, 0x00, 0x0f, 0xac, 0x02, 0x00, 0x0f, 0xac, 0x05,
		/* WPA                  TKIP (unicast)          WEP-128 (multicast) */
		0x00, 0x50, 0xf2, 0x01, 0x00, 0x50, 0xf2, 0x02, 0x00, 0x50, 0xf2, 0x05,
		/* RSSI pref */
		0x01, 0x02, 0x00, 0x00,
		};

		if (CHECK_PSK(auth_val)) {
			for (i = 0; i < pref[3]; i ++)
				pref[7 + i * 12] = 0x02;
		}

		WL_BSSIOVAR_SET(name, "join_pref", bsscfg_idx, pref, sizeof(pref));
	}
	else {
		/* clear join_pref */
		WL_BSSIOVAR_SET(name, "join_pref", bsscfg_idx, "", 0);
	}

}

#define DEFAULT_UPRFD_PERIOD	20
#define UPR_FD_SW_ENAB		1
#define UPR_FD_UCODE_ENAB	2

/* NBR_AP TBTT OFFSETfield(1) + BSSID(6)+SHORTSSID (4) 11Bytes */
#define NBR_AP_TBTT_BSSID_SHORT_SSID_LEN	11U

#define WL_NEW_NVRAM_MLD_CONFIG			1
/*  NBR_AP TBTT OFFSETfield(1) + BSSID(6)+SHORTSSID (4)+BSS(1) + TPE_PSD(1) 13 BYTES */
#define NBR_AP_TBTT_BSSID_SHORT_SSID_BSS_TPE_LEN	13U
#define WL_MAX_RADIO 4
#define WL_MAX_MLO_LINKS 3
#define WL_MAXMLDUNIT		WL_MAXBSSCFG
#define LINK_TO_TID_MAP(val, link_id)  (val & (0x000000ff << (link_id*8))) >> (link_id*8)
#define IS_NIC_PRIORITY_FLAG_BIT	0x80U
#define IS_NIC_PRIORITY_SHIFT		7
#define BAND_PRIORITY_6G	0
#define BAND_PRIORITY_5G	1
#define BAND_PRIORITY_2G	2
#define PRIORITY_INVALID	255

static void
wlconf_configure_upr_and_fd(char *name, char *prefix, uint8 bandtype, struct bsscfg_list *bclist)
{
	struct bsscfg_info *bsscfg = NULL;
	int upr_fd_period = DEFAULT_UPRFD_PERIOD;
	int upr_fd_val = 0;
	int upr_fd_method = 0;	/* ucode or software driven */
	char tmp[WLCONF_BUF_LEN_100] = {0, };
	char *str = NULL;
	uint8 nbr_discovery_cap = 0;
	int i;
	int ap;
	int rnr_tbtt_len;
	int ret = -1;

	if ((str = nvram_get(strcat_r_s(prefix, "nbr_discovery_cap", tmp,
		sizeof(tmp)))) != NULL) {
		nbr_discovery_cap = atoi(str);
	} else {
		/* If not explicitly, enable RNR by default */
		if (bandtype != WLC_BAND_6G) {
			/* limiting to 2.4g/5g for now */
			nbr_discovery_cap |= WLC_NBR_DISC_MASK_RNR;
		} else {
			int link_id = -1;
			bool cap_mlo = wlconf_is_cap_set(name, "mlo");

			if (cap_mlo) {
				WL_IOVAR_GETINT(name, "mlo_unit", &link_id);
			}
			if (!ret && (link_id != -1)) {
				/* enable nbr_discovery_cap for 6G MLO AP */
				nbr_discovery_cap |= WLC_NBR_DISC_MASK_RNR;
			}
		}
	}

	if ((str = nvram_get(strcat_r_s(prefix, "upr_fd_enable", tmp,
		sizeof(tmp)))) != NULL) {
		upr_fd_val = atoi(str);
	}

	if ((str = nvram_get("rnr_tbtt_len")) != NULL) {
		rnr_tbtt_len = atoi(str);
		if ((rnr_tbtt_len != NBR_AP_TBTT_BSSID_SHORT_SSID_LEN) &&
			(rnr_tbtt_len != NBR_AP_TBTT_BSSID_SHORT_SSID_BSS_TPE_LEN)) {
			/* only 11 or 13 byte TBTT LEN supported */
			rnr_tbtt_len = NBR_AP_TBTT_BSSID_SHORT_SSID_BSS_TPE_LEN;
		}
	} else {
		rnr_tbtt_len = NBR_AP_TBTT_BSSID_SHORT_SSID_BSS_TPE_LEN;
	}

	/* Adjust  */
	switch (upr_fd_val) {
		case 1 :	/* Enable UPR, Disable FD */
			nbr_discovery_cap |= WLC_NBR_DISC_MASK_6G_UPR;
			nbr_discovery_cap &= ~WLC_NBR_DISC_MASK_FILS;
			break;
		case 2 :	/* Enable FD, Disable UPR */
			nbr_discovery_cap |= WLC_NBR_DISC_MASK_FILS;
			nbr_discovery_cap &= ~WLC_NBR_DISC_MASK_6G_UPR;
			break;
		default:
			printf("Invalid option for UPR or FD for %s\n", name);
	}

	if (nvram_get(strcat_r_s(prefix, "upr_fd_period", tmp,
		sizeof(tmp))) != NULL) {
		upr_fd_period = atoi(nvram_safe_get(strcat_r_s(prefix, "upr_fd_period",
			tmp, sizeof(tmp))));
	}

	if ((str = nvram_get(strcat_r_s(prefix, "upr_fd_method", tmp,
		sizeof(tmp)))) != NULL) {
		upr_fd_method = atoi(str);
	} else {
		if (bandtype == WLC_BAND_6G) {
			upr_fd_method = UPR_FD_UCODE_ENAB; /* default: ucode driven for 6G */
		} else {
			upr_fd_method = UPR_FD_SW_ENAB;
		}
	}

	WL_IOVAR_SETINT(name, "nbr_discovery_cap", nbr_discovery_cap);
	WL_IOVAR_SETINT(name, "rnr_tbtt_len", rnr_tbtt_len);
	WL_IOVAR_SETINT(name, "upr_fd_sw", upr_fd_method);
	if (upr_fd_period >= 0) {
		WL_IOVAR_SETINT(name, "fd_prb_rsp_period", upr_fd_period);
	}

	/* If RNR is enabled, we also need to enable RRM to support this */
	if (nbr_discovery_cap & WLC_NBR_DISC_MASK_RNR) {
		for (i = 0; i < bclist->count; i++) {
			int rrm_val = 0;
			bsscfg = &bclist->bsscfgs[i];

			str = nvram_safe_get(strcat_r_s(bsscfg->prefix, "mode", tmp,
				sizeof(tmp)));
			ap = (!strcmp(str, "") || !strcmp(str, "ap"));
			if (ap) {
				WL_BSSIOVAR_GET(name, "rrm", bsscfg->idx, &rrm_val,
					sizeof(rrm_val));
#ifdef RDKB
				str = nvram_safe_get(strcat_r_s(bsscfg->prefix, "rrm",
					tmp, sizeof(tmp)));

				if (((uint32)strtoul(str, NULL, 0)) & 0x02) {
					rrm_val |= 0x02; /* enable rnr */
				} else {
					rrm_val &= ~0x02; /* disable rnr */
				}
#else
				if (bandtype == WLC_BAND_6G) {
					int mld_unit = -1;

					strcat_r_s(bsscfg->prefix, "mld_unit", tmp,
						sizeof(tmp));

					str = nvram_safe_get(tmp);

					if (strcmp(str, "")) {
						mld_unit = atoi(str);
					}

					if ((mld_unit != -1) && (mld_unit < WL_MAXMLDUNIT)) {
						/* enable rnr only for mlo capable 6G */
						rrm_val |= 0x02;
					}
				} else {
					rrm_val |= 0x02; /* enable rnr */
				}
#endif /* RDKB */
				WL_BSSIOVAR_SETINT(name, "rrm", bsscfg->idx, rrm_val);
			} else {
				WL_BSSIOVAR_GET(name, "rrm", bsscfg->idx, &rrm_val,
					sizeof(rrm_val));

				rrm_val &= ~0x02; /* disable rnr */

				WL_BSSIOVAR_SETINT(name, "rrm", bsscfg->idx, rrm_val);
			}
		}
	}
}

static int wlconf_configure_eht_testbed(const char *name)
{
	char tmp[WLCONF_BUF_LEN_100];
	char *str = NULL;
	int val;

	memset(tmp, 0, sizeof(tmp));
	str = nvram_safe_get(strcat_r_s(name, "_pf_eht_testbed", tmp, sizeof(tmp)));
	if (str[0] != '\0') {
		memset(tmp, 0, sizeof(tmp));
		val = atoi(str);
		snprintf(tmp, sizeof(tmp), "wl -i %s eht testbed %d", name, val);
		system(tmp);
	}
	return 0;
}

static int
wlconf_configure_vht_rate_be_plugfest(const char *name)
{
	char tmp[WLCONF_BUF_LEN_100];
	char *str = NULL;

	memset(tmp, 0, sizeof(tmp));
	str = nvram_safe_get(strcat_r_s(name, "_pf_vht_rateset", tmp, sizeof(tmp)));
	if ((str[0] != '\0') && (str[0] != '0')) {
		memset(tmp, 0, sizeof(tmp));
		if ((strlen(str) == 1) && (str[0] == '1')) {
			snprintf(tmp, sizeof(tmp), "wl -i %s rateset -v ff ff", name);
		} else {
			snprintf(tmp, sizeof(tmp), "wl -i %s rateset -v %s", name, str);
		}
		system(tmp);
	}
	return 0;
}

static int
wlconf_configure_he_rate_be_plugfest(const char *name)
{
	char tmp[WLCONF_BUF_LEN_100];
	char *str = NULL;

	memset(tmp, 0, sizeof(tmp));
	str = nvram_safe_get(strcat_r_s(name, "_pf_he_rateset", tmp, sizeof(tmp)));
	if ((str[0] != '\0') && (str[0] != '0')) {
		memset(tmp, 0, sizeof(tmp));
		if ((strlen(str) == 1) && (str[0] == '1')) {
			snprintf(tmp, sizeof(tmp), "wl -i %s rateset -e ff ff", name);
		} else {
			snprintf(tmp, sizeof(tmp), "wl -i %s rateset -e %s", name, str);
		}
		system(tmp);
	}
	return 0;
}

static int
wlconf_configure_eht_rate_be_plugfest(const char *name)
{
	char tmp[WLCONF_BUF_LEN_100];
	char *str = NULL;

	memset(tmp, 0, sizeof(tmp));
	str = nvram_safe_get(strcat_r_s(name, "_pf_eht_rateset", tmp, sizeof(tmp)));
	if ((str[0] != '\0') && (str[0] != '0')) {
		memset(tmp, 0, sizeof(tmp));
		if ((strlen(str) == 1) && str[0] == '1') {
			snprintf(tmp, sizeof(tmp), "wl -i %s rateset -t 3ff 3ff", name);
		} else {
			snprintf(tmp, sizeof(tmp), "wl -i %s rateset -t %s", name, str);
		}
		system(tmp);
	}
	return 0;
}

static void
wlconf_configure_mbo_oce(char *primary_ifname, char *name, char *prefix, int bsscfg_idx)
{
	int ret;
	int mbo_ap_enable = 1; /* by default enable */
	int oce_ap_enable = 0;
	int oce_r2_enable = 0;
	char tmp[WLCONF_BUF_LEN_100];
	char *str = NULL;
	int oce_tx_pwr;
	int i = 0;
	char arr[3];
	uint8 octet[6];
	char *p = NULL;
	BCM_REFERENCE(ret);

	memset(tmp, 0, sizeof(tmp));
	str = nvram_safe_get(strcat_r_s(prefix, "mbo_enable", tmp, sizeof(tmp)));
	if (str[0] != '\0') {
		mbo_ap_enable = atoi(str);
	}

	WL_IOVAR_XTLV_SETINT(name, "mbo", mbo_ap_enable, WL_MBO_IOV_VERSION,
		WL_MBO_CMD_AP_ENAB, WL_MBO_XTLV_AP_ENAB);

	memset(tmp, 0, sizeof(tmp));

	str = NULL;
	str = nvram_safe_get(strcat_r_s(prefix, "oce_enable", tmp, sizeof(tmp)));
	if (str[0] != '\0') {
		oce_ap_enable = atoi(str);
	}

	WL_IOVAR_XTLV_SETINT(name, "oce", oce_ap_enable, WL_OCE_IOV_VERSION,
		WL_OCE_CMD_ENABLE, WL_OCE_XTLV_ENABLE);

	memset(tmp, 0, sizeof(tmp));
	str = NULL;
	str = nvram_safe_get(strcat_r_s(prefix, "oce_r2_enable", tmp, sizeof(tmp)));
	if (str[0] != '\0') {
		oce_r2_enable = atoi(str);
	}

	if (oce_r2_enable == 1)	{
		WL_IOVAR_XTLV_SETINT(name, "oce", oce_r2_enable, WL_OCE_IOV_VERSION,
				WL_OCE_CMD_R2_ENABLE, WL_OCE_XTLV_R2_ENABLE);

		memset(tmp, 0, sizeof(tmp));
		/* check for ip subnet and transmit power */
		str = NULL;
		str = nvram_safe_get(strcat_r_s(prefix, "oce_tx_pwr", tmp, sizeof(tmp)));
		if (str[0] != '\0') {
			oce_tx_pwr = atoi(str);
			WL_IOVAR_XTLV_SETINT(name, "oce", oce_tx_pwr, WL_OCE_IOV_VERSION,
				WL_OCE_CMD_TRANSMIT_PWR, WL_OCE_XTLV_TRANSMIT_PWR);
		}
		memset(tmp, 0, sizeof(tmp));

		str = NULL;
		str = nvram_safe_get(strcat_r_s(prefix, "oce_ip_subnet", tmp, sizeof(tmp)));
		if (str[0] != '\0') {
			arr[0] = 0;
			arr[1] = 0;
			p = str;
			p += 2;
			while (i < 6) {
				arr[2] = '\0';
				strncpy(arr, p, 2);
				octet[i] = (uint8)bcm_strtoul(arr, NULL, 16);
				p += 2;
				i++;
			}
			WL_IOVAR_XTLV_SET(name, "oce", octet, sizeof(octet), WL_OCE_IOV_VERSION,
				WL_OCE_CMD_IP_SUBNET, WL_OCE_XTLV_IP_SUBNET,
				BCM_XTLV_OPTION_ALIGN32);
		}
	}

}

static void
wlconf_configure_6g_securities(char *name, char *prefix, int unit, int n_vifs)
{
	char tmp[WLCONF_BUF_LEN_100], tmp1[WLCONF_BUF_LEN_100], *str;
	int val = 0, ret = 0, i;
	int max_no_vifs = 0;

	BCM_REFERENCE(ret);

	max_no_vifs = n_vifs;

	if ((max_no_vifs > WL_MAXBSSCFG) || (max_no_vifs == 0)) {
		max_no_vifs = WL_MAXBSSCFG;
	}

	str = nvram_get(strcat_r_s(prefix, "phytype", tmp, sizeof(tmp)));
	val = str ? WLCONF_STR2PHYTYPE(str[0]) : PHY_TYPE_G;

	/* For NPHY use band value from NVRAM */
	if (WLCONF_PHYTYPE_11N(val)) {
		str = nvram_get(strcat_r_s(prefix, "nband", tmp, sizeof(tmp)));
		if (str) {
			val = atoi(str);
		} else {
			WL_GETINT(name, WLC_GET_BAND, &val);
		}
	} else {
		val = WLCONF_PHYTYPE2BAND(val);
	}

	WL_SETINT(name, WLC_SET_BAND, val);

	if (val != WLC_BAND_6G) {
		return;
	}

	for (i = 0; i < max_no_vifs; i++) {
		memset(tmp1, 0, sizeof(tmp1));
		memset(tmp, 0, sizeof(tmp));

		if (i == 0) {
			snprintf(tmp1, sizeof(tmp1), "wl%d_", unit);
		} else {
			snprintf(tmp1, sizeof(tmp1), "wl%d.%d_", unit, i);
		}

		nvram_set(strcat_r_s(tmp1, "akm", tmp, sizeof(tmp)), "sae");

		memset(tmp, 0, sizeof(tmp));
		nvram_set(strcat_r_s(tmp1, "crypto", tmp, sizeof(tmp)), "aes");

		memset(tmp, 0, sizeof(tmp));
		nvram_set(strcat_r_s(tmp1, "mfp", tmp, sizeof(tmp)), "2");

		memset(tmp, 0, sizeof(tmp));
		nvram_set(strcat_r_s(tmp1, "wps_mode", tmp, sizeof(tmp)), "disabled");
	}
}

static void
wlconf_configure_airiq(char *name, char *prefix, int unit)
{

	char var_name[100];
#if defined(WL_AIR_IQ) && defined(WL_EAP_AP)
	nvram_set("airiq_custom_scan_enable", "1");

	snprintf(var_name, sizeof(var_name), "wl%d_airiq_app_args", unit);
	nvram_set(var_name, "-phy_mode 4x4 -home");
#else /* WL_AIR_IQ && WL_EAP_AP */
	// unset airiq related nvram
	nvram_unset("airiq_custom_scan_enable");
	snprintf(var_name, sizeof(var_name), "wl%d_airiq_app_args", unit);
	nvram_unset(var_name);
#endif /* WL_AIR_IQ && WL_EAP_AP */
}

static void
wlconf_configure_securities(char *name, char *prefix, int unit, int n_vifs)
{

	char tmp[WLCONF_BUF_LEN_100], tmp1[WLCONF_BUF_LEN_100], *str;
	int val = 0, ret = 0, i;
	int max_no_vifs = 0;
	BCM_REFERENCE(ret);

	max_no_vifs = n_vifs;

	if ((max_no_vifs > WL_MAXBSSCFG) || (max_no_vifs == 0)) {
		max_no_vifs = WL_MAXBSSCFG;
	}

	str = nvram_get(strcat_r_s(prefix, "phytype", tmp, sizeof(tmp)));
	val = str ? WLCONF_STR2PHYTYPE(str[0]) : PHY_TYPE_G;

	/* For NPHY use band value from NVRAM */
	if (WLCONF_PHYTYPE_11N(val)) {
		str = nvram_get(strcat_r_s(prefix, "nband", tmp, sizeof(tmp)));
		if (str) {
			val = atoi(str);
		} else {
			WL_GETINT(name, WLC_GET_BAND, &val);
		}
	} else {
		val = WLCONF_PHYTYPE2BAND(val);
	}

	WL_SETINT(name, WLC_SET_BAND, val);
	for (i = 0; i < max_no_vifs; i++) {
		memset(tmp1, 0, sizeof(tmp1));
		memset(tmp, 0, sizeof(tmp));

		if (i == 0) {
			snprintf(tmp1, sizeof(tmp1), "wl%d_", unit);
		} else {
			snprintf(tmp1, sizeof(tmp1), "wl%d.%d_", unit, i);
		}

		memset(tmp, 0, sizeof(tmp));
		nvram_set(strcat_r_s(tmp1, "crypto", tmp, sizeof(tmp)), "aes+gcmp256");

		if (val == WLC_BAND_6G) {
			memset(tmp, 0, sizeof(tmp));
			nvram_set(strcat_r_s(tmp1, "akm", tmp, sizeof(tmp)), "sae sae-ext");

			memset(tmp, 0, sizeof(tmp));
			nvram_set(strcat_r_s(tmp1, "mfp", tmp, sizeof(tmp)), "2");

			memset(tmp, 0, sizeof(tmp));
			nvram_set(strcat_r_s(tmp1, "sae_pwe", tmp, sizeof(tmp)), "1");

			memset(tmp, 0, sizeof(tmp));
			nvram_set(strcat_r_s(tmp1, "wps_mode", tmp, sizeof(tmp)),
				"disabled");
		} else {
			memset(tmp, 0, sizeof(tmp));
			nvram_set(strcat_r_s(tmp1, "akm", tmp, sizeof(tmp)),
				"sae sae-ext psk2");

			memset(tmp, 0, sizeof(tmp));
			nvram_set(strcat_r_s(tmp1, "mfp", tmp, sizeof(tmp)), "1");

			memset(tmp, 0, sizeof(tmp));
			nvram_set(strcat_r_s(tmp1, "sae_pwe", tmp, sizeof(tmp)), "2");
		}
	}
}

static void
wlconf_allow_open_for_6g(char *name, uint32 legacy_6g_sec)
{
	char iobuff[WLC_IOCTL_MEDLEN];
	uint16 type;
	uint8 tlv_data[4];
	uint16 tlv_data_len = 0;
	wl_wsec_info_t *wsec_info;
	bcm_xtlv_t *wsec_info_tlv;
	uint8 wsec_info_hdr_size = OFFSETOF(wl_wsec_info_t, tlvs);
	uint32 param_len = OFFSETOF(wl_wsec_info_t, tlvs);
	uint32 wsec_info_size = WLC_IOCTL_MEDLEN;

	if ((wsec_info = (wl_wsec_info_t *)malloc(wsec_info_size)) == NULL) {
		WLCONF_DBG("name[%s] Error allocating %d bytes for assoc params\n",
			name, wsec_info_size);
		return;
	}

	/* check for valid 'type' */
	wsec_info->version = WL_WSEC_INFO_VERSION;
	wsec_info_tlv = (bcm_xtlv_t *)((char *)wsec_info + wsec_info_hdr_size);
	type = WL_WSEC_INFO_6G_LEGACY_SEC;

	wsec_info->num_tlvs ++;
	tlv_data_len = sizeof(tlv_data);
	memcpy(tlv_data, &legacy_6g_sec, tlv_data_len);
	bcm_xtlv_pack_xtlv(wsec_info_tlv, type, tlv_data_len, tlv_data, 0);
	param_len += (WL_WSEC_INFO_TLV_HDR_LEN + tlv_data_len);

	WLCONF_DBG("name[%s] set wsec_info 0x10B %d\n", name, legacy_6g_sec);

	wl_iovar_setbuf(name, "wsec_info", wsec_info, param_len,
			iobuff, sizeof(iobuff));

	if (wsec_info) {
		free(wsec_info);
	}
}

static void
wlconf_security_options(char *name, char *prefix, int unit, int bsscfg_idx, bool id_supp,
                        bool check_join_pref, bool security_restore)
{
	int i;
	int val;
	int ret;
	char tmp[WLCONF_BUF_LEN_100];
	int bandtype;
	bool need_join_pref = FALSE;
	bool is_apmode = FALSE;
	char *str;
	char cap[WLC_IOCTL_SMLEN];
	char caps[WLC_IOCTL_MEDLEN];
	bool cap_11be = 0, cap_mlo = 0;
	int max_no_vifs = 0;
	char *next;
	int is_dhd = 0; /* This is required for gtkclassid */

	BCM_REFERENCE(ret);
	if (security_restore) {
		//inititalize the required control variables
		if (wl_iovar_get(name, "cap", (void *)caps, sizeof(caps)))
			return;

		foreach(cap, caps, next) {
			if (!strncmp(cap, "11be", sizeof(cap)))
				cap_11be = 1;
			else if (!strncmp(cap, "mlo", sizeof(cap)))
				cap_mlo = 1;
			else if (!strncmp(cap, "mbss16", sizeof(cap)))
				max_no_vifs = 16;
			else if (!strncmp(cap, "mbss8", sizeof(cap)))
				max_no_vifs = 8;
			else if (!strncmp(cap, "mbss4", sizeof(cap)))
				max_no_vifs = 4;
		}

		if (cap_11be && cap_mlo) {
			wlconf_configure_securities(name, prefix, unit, max_no_vifs);
		} else {
			wlconf_configure_6g_securities(name, prefix, unit, max_no_vifs);
		}
	}
#define AUTOWPA(cfg) \
	(((cfg) & (WPA_AUTH_PSK | WPA2_AUTH_PSK)) == (WPA_AUTH_PSK | WPA2_AUTH_PSK))

	/* Set WSEC */
	/*
	* Need to check errors (card may have changed) and change to
	* defaults since the new chip may not support the requested
	* encryptions after the card has been changed.
	*/
	if (wlconf_set_wsec(name, prefix, bsscfg_idx)) {
		/* change nvram only, code below will pass them on */
		nvram_restore_var(prefix, "auth_mode");
		nvram_restore_var(prefix, "auth");
		/* reset wep to default */
		nvram_restore_var(prefix, "crypto");
		nvram_restore_var(prefix, "wep");
		wlconf_set_wsec(name, prefix, bsscfg_idx);
	}

	val = wlconf_akm_options(prefix);
	if (nvram_match(strcat_r_s(prefix, "mode", tmp, sizeof(tmp)), "ap")) {
		is_apmode = TRUE;
	} else { /* non ap mode */
		need_join_pref = (check_join_pref || id_supp) && AUTOWPA(val);
		is_apmode = FALSE;
	}

	wlconf_config_join_pref(name, bsscfg_idx, val, need_join_pref);

	/* enable in-driver wpa supplicant? */
	if (id_supp && (CHECK_PSK(val))) {
		wsec_pmk_t psk;
		char *key;

		if (((key = nvram_get(strcat_r_s(prefix, "wpa_psk", tmp,
			sizeof(tmp)))) != NULL) &&
			(strlen(key) < WSEC_MAX_PSK_LEN)) {

			psk.key_len = (ushort) strlen(key);
			psk.flags = WSEC_PASSPHRASE;
			strlcpy((char *)psk.key, key, sizeof(psk.key));
			WL_IOCTL(name, WLC_SET_WSEC_PMK, &psk, sizeof(psk));
		}

		if (wl_iovar_setint(name, "sup_wpa", 1)) {
			WLCONF_DBG("(%s):wl_iovar_setint(sup_wpa,1) failed\n", name);
		}
	}

	if (!need_join_pref)
		WL_BSSIOVAR_SETINT(name, "wpa_auth", bsscfg_idx, val);

	/* EAP Restrict if we have an AKM or radius authentication */
	val = ((val != 0) ||
		(nvram_match(strcat_r_s(prefix, "auth_mode", tmp, sizeof(tmp)), "radius")));

	WL_BSSIOVAR_SETINT(name, "eap_restrict", bsscfg_idx, val);

	/* Set WEP keys */
	if (nvram_match(strcat_r_s(prefix, "wep", tmp, sizeof(tmp)), "enabled")) {
		WLCONF_WARN_BANNER("WEP not recommended! Configuring WEP keys ");
		for (i = 1; i <= DOT11_MAX_DEFAULT_KEYS; i++)
			wlconf_set_wep_key(name, prefix, bsscfg_idx, i);
	}

	/* Set 802.11 authentication mode - open/shared */
	val = atoi(nvram_safe_get(strcat_r_s(prefix, "auth", tmp, sizeof(tmp))));
	WL_BSSIOVAR_SETINT(name, "auth", bsscfg_idx, val);
	WL_GETINT(name, WLC_GET_BAND, &bandtype);

#ifdef MFP
	/* Set MFP */
	val = WPA_AUTH_DISABLED;
	WL_BSSIOVAR_GET(name, "wpa_auth", bsscfg_idx, &val, sizeof(val));
	if (val & (WPA2_AUTH_PSK | WPA2_AUTH_UNSPECIFIED | WPA2_AUTH_FT | WPA3_AUTH_SAE_PSK
		| WPA3_AUTH_SAE_FBT | WPA3_AUTH_SUITEB)) {
		int def_mfp;
		char *ptr = NULL;

		def_mfp = (bandtype == WLC_BAND_6G) ? WL_MFP_REQUIRED: WL_MFP_CAPABLE;

		ptr = nvram_safe_get(strcat_r_s(prefix, "mfp", tmp, sizeof(tmp)));

		if (ptr[0] != '\0') {
			/* nvram configured */
			val = atoi(ptr);
		}

		if (ptr[0] && (ptr[0] != '0') && (val == 0)) {
			/* Invalid nvram, default */
			val = def_mfp;

		}

		if (val == -1) {
			val = def_mfp;
		}

		WL_BSSIOVAR_SETINT(name, "mfp", bsscfg_idx, val);
	} else {
		/* For station/repeater, wpa_suplicant will handle the mfp setting
		 * if hostapd enabled
		 */
		if ((nvram_match("hapd_enable", "0")) || (is_apmode == TRUE)) {
			WL_BSSIOVAR_SETINT(name, "mfp", bsscfg_idx, WL_MFP_DISABLE);
		}
	}
#endif /* ifdef MFP */

	str = nvram_safe_get(strcat_r_s(prefix, "beacon_prot", tmp, sizeof(tmp)));

	if (str[0] != '\0') {
		val = atoi(str);
		WL_BSSIOVAR_SETINT(name, "bcnprot_mode", bsscfg_idx, val);
	}

	/* Configure for CLASSID(gtk per classid) here */
	str = nvram_safe_get(strcat_r_s(prefix, "classid_enabled", tmp, sizeof(tmp)));

	if (str[0] != '\0') {
		/* nvram configured */
		val =  atoi(str);
		if (val <= 0) {
			/* Invalid nvram, set default "0" */
			val = 0;
		}
		/* Set  WL IOVAR command */
		WL_BSSIOVAR_SETINT(name, "gtkclassid", bsscfg_idx, val);
		/* Set  DHD IOVAR command */
#ifdef __CONFIG_DHDAP__
		is_dhd = !dhd_probe(name);
		if (is_dhd) {
			(void)dhd_bssiovar_setint(name, "gtkclassid", bsscfg_idx, val);
		}
#endif
	}
	if (bsscfg_idx == 0) { /* for primary interface */
		val = atoi(nvram_safe_get(strcat_r_s(prefix, "cevent", tmp, sizeof(tmp))));
		WL_IOVAR_SETINT(name, "cevent", val);
	}
	/* Enable 6G security connection  only for 6G band.
	 * Enable Open sec is applicable only for STA mode
	 */
	if (!is_apmode && (bandtype == WLC_BAND_6G)) {
		char *allow_open_6g_name = "allow_open_6g";
		str = nvram_safe_get(strcat_r_s(prefix, allow_open_6g_name, tmp,
			sizeof(tmp)));

		uint32 legacy_6g_sec = atoi(str);

		wlconf_allow_open_for_6g(name, legacy_6g_sec);
	}
}

static void
wlconf_set_ampdu_retry_limit(char *name, char *prefix)
{
	int i, j, ret, nv_len;
	struct ampdu_retry_tid retry_limit;
	char *nv_name[2] = {"ampdu_rtylimit_tid", "ampdu_rr_rtylimit_tid"};
	char *iov_name[2] = {"ampdu_retry_limit_tid", "ampdu_rr_retry_limit_tid"};
	char *retry, *v, *nv_value, nv[WLCONF_BUF_LEN_100], tmp[WLCONF_BUF_LEN_100];

	BCM_REFERENCE(ret);

	/* Get packed AMPDU (rr) retry limit per-tid from NVRAM if present */
	for (i = 0; i < 2; i++) {
		nv_value = nvram_safe_get(strcat_r_s(prefix, nv_name[i], tmp, sizeof(tmp)));
		nv_len = strlen(nv_value);
		strlcpy(nv, nv_value, sizeof(nv));

		/* unpack it */
		v = nv;
		for (j = 0; nv_len >= 0 && j < NUMPRIO; j++) {
			retry = v;
			while (*v && *v != ' ') {
				v++;
				nv_len--;
			}
			if (*v) {
				*v = 0;
				v++;
				nv_len--;
			}
			/* set the AMPDU retry limit per-tid */
			retry_limit.tid = j;
			retry_limit.retry = atoi(retry);
			WL_IOVAR_SET(name, iov_name[i], &retry_limit, sizeof(retry_limit));
		}
	}

	return;
}

static void
wlconf_set_traffic_thresh(char *name, char *prefix, int bandtype)
{
	wl_traffic_thresh_t trfdata;
	char tmp[WLCONF_BUF_LEN_100];
	int i, ret;

	BCM_REFERENCE(ret);

	if (bandtype == WLC_BAND_2G) {
		return;
	}

	memset(&trfdata, 0, sizeof(wl_traffic_thresh_t));
	trfdata.mode = WL_TRF_MODE_WL_FEATURE;
	trfdata.enable = 1;

	WL_IOVAR_SET(name, "traffic_thresh", &trfdata, sizeof(wl_traffic_thresh_t));
	trfdata.mode = WL_TRF_MODE_CFG_FEATURE;
	trfdata.enable = 1;

	WL_IOVAR_SET(name, "traffic_thresh", &trfdata, sizeof(wl_traffic_thresh_t));
	trfdata.mode = WL_TRF_MODE_AP;
	trfdata.enable = 1;

	/* enabling interface configuration */
	for (i = 0; i < WL_TRF_MAX_QUEUE; i++) {
		trfdata.type = i;
		if (i == WL_TRF_TO) {
			trfdata.num_secs = atoi(nvram_safe_get(strcat_r_s(prefix,
				"acs_ap_inttrf_total_numsecs", tmp, sizeof(tmp))));
			trfdata.thresh = atoi(nvram_safe_get(strcat_r_s(prefix,
				"acs_ap_inttrf_total_thresh", tmp, sizeof(tmp))));
		} else {
			trfdata.num_secs = atoi(nvram_safe_get(strcat_r_s(prefix,
				"acs_ap_inttrf_numsecs", tmp, sizeof(tmp))));
			trfdata.thresh = atoi(nvram_safe_get(strcat_r_s(prefix,
				"acs_ap_inttrf_thresh", tmp, sizeof(tmp))));
		}
		WL_IOVAR_SET(name, "traffic_thresh", &trfdata, sizeof(wl_traffic_thresh_t));
	}

	trfdata.mode = WL_TRF_MODE_STA;
	trfdata.enable = 1;

	for (i = 0; i < WL_TRF_MAX_QUEUE; i++) {
		trfdata.type = i;
		trfdata.num_secs = atoi(nvram_safe_get(strcat_r_s(prefix,
			"acs_sta_inttrf_numsecs", tmp, sizeof(tmp))));
		trfdata.thresh = atoi(nvram_safe_get(strcat_r_s(prefix,
			"acs_sta_inttrf_thresh", tmp, sizeof(tmp))));
		WL_IOVAR_SET(name, "traffic_thresh", &trfdata, sizeof(wl_traffic_thresh_t));
	}

	return;
}

/* Function to set the Short and the Long retry limits
 */
static void
wlconf_set_retry_limit(char *name, char *prefix)
{
	char *srl, *lrl;
	int srl_val, lrl_val, ret;
	char tmp[WLCONF_BUF_LEN_100];

	BCM_REFERENCE(ret);

	srl = nvram_safe_get(strcat_r_s(prefix, "srl", tmp, sizeof(tmp)));

	if (srl && *srl != '\0') {
		srl_val = atoi(srl);
		if (srl_val) {
			WL_IOCTL(name, WLC_SET_SRL, &srl_val, sizeof(srl_val));
		}
	}

	lrl = nvram_safe_get(strcat_r_s(prefix, "lrl", tmp, sizeof(tmp)));

	if (lrl && *lrl != '\0') {
		lrl_val = atoi(lrl);
		if (lrl_val) {
			WL_IOCTL(name, WLC_SET_LRL, &lrl_val, sizeof(lrl_val));
		}
	}

	return;
}

/*
 * When N-mode is ON, AMPDU, AMSDU are enabled/disabled
 * based on the nvram setting. Only one of the AMPDU or AMSDU options is enabled any
 * time. When N-mode is OFF or the device is non N-phy, AMPDU and AMSDU are turned off.
 *
 * WME/WMM is also set in this procedure as it depends on N.
 *     N ==> WMM is on by default
 *
 * Returns WME setting.
 */
static int
wlconf_ampdu_amsdu_set(char *name, char prefix[PREFIX_LEN], int nmode, int btc_mode)
{
	bool ampdu_valid_option = FALSE;
	bool amsdu_valid_option = FALSE;
	int  val, ampdu_option_val = OFF, amsdu_option_val = OFF;
	int wme_option_val = ON;  /* On by default */
	char caps[WLC_IOCTL_MEDLEN], var[80], *next, *wme_val;
	char buf[WLC_IOCTL_SMLEN];
	int len = (sizeof("amsdu") - 1);
	int ret, phytype;
	wlc_rev_info_t rev;
	int is_dhd = 0;
#ifdef linux
	struct utsname unamebuf;

	uname(&unamebuf);
#endif

#ifdef __CONFIG_DHDAP__
	is_dhd = !dhd_probe(name);
#endif
	WL_IOCTL(name, WLC_GET_REVINFO, &rev, sizeof(rev));

	WL_GETINT(name, WLC_GET_PHYTYPE, &phytype);

	/* First, clear WMM settings to avoid conflicts */
	WL_IOVAR_SETINT(name, "wme", OFF);

	/* Get WME setting from NVRAM if present */
	wme_val = nvram_get(strcat_r_s(prefix, "wme", caps, sizeof(caps)));
	if (wme_val && !strcmp(wme_val, "off")) {
		wme_option_val = OFF;
	}

	/* Set options based on capability */
	WL_IOVAR_GET(name, "cap", (void *)caps, sizeof(caps));
	if (ret == 0) {
		foreach(var, caps, next) {
			char *nvram_str;
			bool amsdu = 0;

			/* Check for the capabilitiy 'amsdutx' */
			if (strncmp(var, "amsdutx", sizeof(var)) == 0) {
				var[len] = '\0';
				amsdu = 1;
			}

			nvram_str = nvram_get(strcat_r_s(prefix, var, buf, sizeof(buf)));

			if (!nvram_str)
				continue;

			if (!strcmp(nvram_str, "on"))
				val = ON;
			else if (!strcmp(nvram_str, "off"))
				val = OFF;
			else if (!strcmp(nvram_str, "auto"))
				val = AUTO;
			else
				continue;

			if (strncmp(var, "ampdu", sizeof(var)) == 0) {
				ampdu_valid_option = TRUE;
				ampdu_option_val = val;
			}

			if (amsdu) {
				amsdu_valid_option = TRUE;
				amsdu_option_val = val;
			}
		}
	}

	if (nmode != OFF) { /* N-mode is ON/AUTO */
		if (ampdu_valid_option) {
			if (ampdu_option_val != OFF) {
				WL_IOVAR_SETINT(name, "amsdu", OFF);
				WL_IOVAR_SETINT(name, "ampdu", ampdu_option_val);
			} else {
				WL_IOVAR_SETINT(name, "ampdu", OFF);
			}

			if (rev.corerev < 40)
				wlconf_set_ampdu_retry_limit(name, prefix);
		}

		if (amsdu_valid_option) {
			if (amsdu_option_val != OFF) { /* AMPDU (above) has priority over AMSDU */
				if (rev.corerev >= 40) {
					WL_IOVAR_SETINT(name, "amsdu", amsdu_option_val);

					/* Set to all AX driver to enhance D/L TPUT */
					if (rev.corerev >= 129) {
						char *aggsf_str;
						int amsdu_aggsf = 8;

						if ((aggsf_str = nvram_get(strcat_r_s(prefix,
							"amsdu_aggsf", caps, sizeof(caps))))
							!= NULL) {

							amsdu_aggsf = (uint32)strtoul(aggsf_str,
								NULL, 0);
						}
						WL_IOVAR_SETINT(name, "amsdu_aggsf", amsdu_aggsf);
					}
				} else if (ampdu_option_val == OFF) {
					WL_IOVAR_SETINT(name, "ampdu", OFF);
					WL_IOVAR_SETINT(name, "amsdu", amsdu_option_val);
				} else if (rev.chipnum == BCM43217_CHIP_ID) {
					/* In 43217, ampdu_mpdu=32 gives good tput with amsdu */
					WL_IOVAR_SETINT(name, "ampdu_mpdu", 32);
				}
			} else {
				WL_IOVAR_SETINT(name, "amsdu", OFF);
#ifdef __CONFIG_DHDAP__
				/* Use default ampdu_mpdu=-1 when amsdu is disabled */
				if (is_dhd)
					WL_IOVAR_SETINT(name, "ampdu_mpdu", -1);
#endif
			}
		} else {
#ifdef __CONFIG_DHDAP__
			/* Use default ampdu_mpdu=-1 when amsdu is disabled */
			if (is_dhd)
				WL_IOVAR_SETINT(name, "ampdu_mpdu", -1);
#endif
		}
	} else {
		/* When N-mode is off or for non N-phy device, turn off AMPDU, AMSDU;
		 */
		WL_IOVAR_SETINT(name, "amsdu", OFF);
		WL_IOVAR_SETINT(name, "ampdu", OFF);
	}

	if (wme_option_val) {
		WL_IOVAR_SETINT(name, "wme", wme_option_val);
		wlconf_set_wme(name, prefix);
	}
	/* Override SRL & LRL if nvram configuration is defined */
	wlconf_set_retry_limit(name, prefix);
	return wme_option_val;
}

/* Get configured bandwidth cap. */
static int
wlconf_bw_cap(char *prefix, int bandtype)
{
	char *str, tmp[WLCONF_BUF_LEN_100];
	int bw_cap = WLC_BW_CAP_20MHZ;
	char *q = NULL;

	if ((str = nvram_get(strcat_r_s(prefix, "bw_cap", tmp,
		sizeof(tmp)))) != NULL) {
		bw_cap = strtol(str, &q, 0);
	} else {
		/* Backward compatibility. Map to bandwidth cap bitmap values. */
		int val = strtol(nvram_safe_get(strcat_r_s(prefix, "nbw_cap", tmp,
			sizeof(tmp))), &q, 0);

		if (((bandtype == WLC_BAND_2G) && (val == WLC_N_BW_40ALL)) ||
		    ((bandtype == WLC_BAND_5G) &&
		     (val == WLC_N_BW_40ALL || val == WLC_N_BW_20IN2G_40IN5G)))
			bw_cap = WLC_BW_CAP_40MHZ;
		else
			bw_cap = WLC_BW_CAP_20MHZ;
	}

	return bw_cap;
}

/* Set up TxBF. Called when i/f is down. */
static void wlconf_set_txbf(char *name, char *prefix, int bandtype, struct bsscfg_list *bclist)
{
	char *str, tmp[WLCONF_BUF_LEN_100];
	wlc_rev_info_t rev;
	uint32 txbf_bfr_cap = 0;
	uint32 txbf_imp = 0;
	uint32 mu_features = 0;
	int ret = 0, i;
	BCM_REFERENCE(ret);

	WL_IOCTL(name, WLC_GET_REVINFO, &rev, sizeof(rev));

	if (rev.corerev < 40) return;	/* TxBF unsupported */

	if ((str = nvram_get(strcat_r_s(prefix, "txbf_bfr_cap", tmp,
		sizeof(tmp)))) != NULL) {
		txbf_bfr_cap = (uint32)strtoul(str, NULL, 0);

		/* cms data model has a default of 2 that should be ignored */
		if (txbf_bfr_cap != 2) {
			if (txbf_bfr_cap) {
				/* Turning TxBF on (order matters) */
				WL_IOVAR_SETINT(name, "txbf_bfr_cap", txbf_bfr_cap);
				WL_IOVAR_SETINT(name, "txbf", 1);
			} else {
				/* Similarly, turning TxBF off in reverse order */
				WL_IOVAR_SETINT(name, "txbf", 0);
				WL_IOVAR_SETINT(name, "txbf_bfr_cap", 0);
			}
		}
	}

	/* Get the list of BSS Configs */
	for (i = 0; i < bclist->count; i++) {
		struct bsscfg_info *bsscfg = &bclist->bsscfgs[i];
		char *var;

		if ((var = nvram_get(strcat_r_s(bsscfg->prefix, "txbf_bfe_cap", tmp,
			sizeof(tmp)))) != NULL) {
			uint32 txbf_bfe_cap = (uint32)strtoul(var, NULL, 0);

			/* cms data model has a default of 2 that should be ignored */
			if (txbf_bfe_cap != 2) {
				WL_BSSIOVAR_SETINT(name, "txbf_bfe_cap", bsscfg->idx, txbf_bfe_cap);
			}
		}
	}

	if ((str = nvram_get(strcat_r_s(prefix, "txbf_imp", tmp, sizeof(tmp)))) != NULL) {
		txbf_imp = (uint32)strtoul(str, NULL, 0);

		WL_IOVAR_SETINT(name, "txbf_imp", txbf_imp);
	}

	if (bandtype == WLC_BAND_2G) {
		/* turning mu_features off not tested in 2G band */
		WL_IOVAR_SETINT(name, "mu_features", 0);
	} else {
		if ((str = nvram_get(strcat_r_s(prefix, "mu_features", tmp,
			sizeof(tmp)))) != NULL) {
			mu_features = (uint32)strtoul(str, NULL, 0);
			WL_IOVAR_SETINT(name, "mu_features", mu_features);
		}
	}
}

/* Set up TxBF timer. Called when i/f is up. */
static void wlconf_set_txbf_timer(char *name, char *prefix)
{
	char *str, tmp[WLCONF_BUF_LEN_100];
	wlc_rev_info_t rev;
	uint32 txbf_timer = 0;
	int ret = 0;

	BCM_REFERENCE(ret);

	WL_IOCTL(name, WLC_GET_REVINFO, &rev, sizeof(rev));

	if (rev.corerev < 40) return;	/* TxBF unsupported */

	if ((str = nvram_get(strcat_r_s(prefix, "txbf_timer", tmp,
		sizeof(tmp)))) != NULL) {
		txbf_timer = (uint32) atoi(str);
		WL_IOVAR_SETINT(name, "txbf_timer", txbf_timer);
	}
}

#ifdef BCM_QOSMGMT
static void
wlconf_set_qosmgmt(struct bsscfg_list *bclist)
{
	struct bsscfg_info *bsscfg = NULL;
	uint8 mybuf[256];
	uint16 mybuf_size = 0;
	char tmp[WLCONF_BUF_LEN_100], *str;
	int enab = 0, ret = BCME_OK, idx;
#ifdef MULTIAP
	int map_mode = 0, map = 0;
#endif /* MULTIAP */
	BCM_REFERENCE(ret);

	for (idx = 0; idx < bclist->count; idx++) {
		bsscfg = &bclist->bsscfgs[idx];

		str = nvram_safe_get(strcat_r_s(bsscfg->prefix, "qosmgmt_enable", tmp,
			sizeof(tmp)));
		if (str[0] == '\0') {
			/* get the default value and update nvram */
			str = nvram_default_get(strcat_r_s(bsscfg->prefix, "qosmgmt_enable",
				tmp, sizeof(tmp)));
		}

		enab = strtoul(str, NULL, 0);
#ifdef BCM_QOSMGMT_MSCS_DISABLED
		enab &= ~(WL_QOSMGMT_MSCS | WL_QOSMGMT_ASR_AUTO_MSCS);
#endif /* BCM_QOSMGMT_MSCS_DISABLED */

#ifdef MULTIAP
		/* On SmartMesh Agent's Backhaul STA, QoSMgmt Capab must be Disabled */
		map_mode = strtol(nvram_safe_get(NVRAM_MAP_MODE), NULL, 0);
		map = strtol(nvram_safe_get(strcat_r_s(bsscfg->prefix, NVRAM_MAP,
			tmp, sizeof(tmp))), NULL, 0);
		if (MAP_IS_AGENT(map_mode) && MAP_IS_BACKHAUL_STA(map)) {
			enab = 0;
		}
#endif /* MULTIAP */

		WL_IOVAR_XTLV_SETINT(bsscfg->ifname, "qosmgmt", enab, WL_QOSMGMT_IOV_VERSION,
				WL_QOSMGMT_CMD_ENABLE, WL_QOSMGMT_XTLV_ENABLE);

		str = nvram_safe_get(strcat_r_s(bsscfg->prefix, "qosmapie", tmp,
			sizeof(tmp)));
		if (str[0] == '\0') {
			/* get the default value and update nvram */
			str = nvram_default_get(strcat_r_s(bsscfg->prefix, "qosmapie", tmp,
				sizeof(tmp)));
		}

		if (strlen(str) > MAX_QOSMAPIE_STRLEN) {
			printf("error: invalid qosmapie entry (%s:%s)\n", tmp, str);
			continue;
		}

		/* Create qosmapie IOVAR Buffer from qosmapie NVRAM String Value */
		qosmapie_create_iovbuf_from_nvram(str, mybuf, &mybuf_size);

		WL_IOVAR_XTLV_SET(bsscfg->ifname, "qosmgmt", mybuf, mybuf_size,
				WL_QOSMGMT_IOV_VERSION,	WL_QOSMGMT_CMD_QOSMAP_IE,
				WL_QOSMGMT_XTLV_QOSMAP_IE, BCM_XTLV_OPTION_ALIGN32);
	}
}
#endif /* BCM_QOSMGMT */

/* Apply Traffic Management filter settings stored in NVRAM */
static void
trf_mgmt_settings(char *prefix, bool dwm_supported)
{
	char buffer[sizeof(trf_mgmt_filter_t)*(MAX_NUM_TRF_MGMT_RULES+1)];
	char iobuff[sizeof(trf_mgmt_filter_t)*(MAX_NUM_TRF_MGMT_RULES+1)+32];
	int i, filterlen, ret = 0;
	trf_mgmt_config_t trf_mgmt_config;
	trf_mgmt_filter_list_t *trf_mgmt_filter_list;
	netconf_trmgmt_t nettrm;
	trf_mgmt_filter_t *trfmgmt;
	char *wlifname;
	struct in_addr ipaddr, ipmask;
	char nvram_ifname[64];
	bool tm_filters_configured = FALSE;
	/* DWM variables */
	bool dwm_filters_configured = FALSE;
	char dscp_filter_buffer[sizeof(trf_mgmt_filter_t)*(MAX_NUM_TRF_MGMT_DWM_RULES)];
	char dscp_filter_iobuff[sizeof(trf_mgmt_filter_t)*(MAX_NUM_TRF_MGMT_DWM_RULES)+
		sizeof("trf_mgmt_filters_add") + OFFSETOF(trf_mgmt_filter_list_t, filter)];
	int dscp_filterlen;
	trf_mgmt_filter_t *trf_mgmt_dwm_filter;
	trf_mgmt_filter_list_t *trf_mgmt_dwm_filter_list = NULL;
	netconf_trmgmt_t nettrm_dwm;
	bool is_dhd = 0;
	BCM_REFERENCE(ret);

	snprintf(nvram_ifname, sizeof(nvram_ifname), "%sifname", prefix);
	wlifname = nvram_get(nvram_ifname);
	if (!wlifname) {
		return;
	}

	trf_mgmt_filter_list = (trf_mgmt_filter_list_t *)buffer;
	trfmgmt = &trf_mgmt_filter_list->filter[0];

	/* Initialize the common parameters */
	memset(buffer, 0, sizeof(buffer));
	memset(&trf_mgmt_config, 0, sizeof(trf_mgmt_config_t));

	/* no-rx packets, local subnet, don't override priority and no-traffic shape */
	trf_mgmt_config.flags = (TRF_MGMT_FLAG_NO_RX |
		TRF_MGMT_FLAG_MANAGE_LOCAL_TRAFFIC |
		TRF_MGMT_FLAG_DISABLE_SHAPING);
	(void) inet_aton("192.168.1.1", &ipaddr);         /* Dummy value */
	(void) inet_aton("255.255.255.0", &ipmask);       /* Dummy value */
	trf_mgmt_config.host_ip_addr = ipaddr.s_addr;     /* Dummy value */
	trf_mgmt_config.host_subnet_mask = ipmask.s_addr; /* Dummy value */
	trf_mgmt_config.downlink_bandwidth = 1;           /* Dummy value */
	trf_mgmt_config.uplink_bandwidth = 1;             /* Dummy value */

	/* Read up to NUM_TFF_MGMT_FILTERS entries from NVRAM */
	for (i = 0; i < MAX_NUM_TRF_MGMT_RULES; i++) {
		if (get_trf_mgmt_port(prefix, i, &nettrm) == FALSE) {
			continue;
		}
		if ((unsigned int)nettrm.match.flags == NETCONF_DISABLED) {
			continue;
		}
		trfmgmt->dst_port = ntohs(nettrm.match.dst.ports[0]);
		trfmgmt->src_port = ntohs(nettrm.match.src.ports[0]);
		trfmgmt->prot = nettrm.match.ipproto;
		if (nettrm.favored) {
			trfmgmt->flags |= TRF_FILTER_FAVORED;
		}
		trfmgmt->priority = nettrm.prio;
		memcpy(&trfmgmt->dst_ether_addr, &nettrm.match.mac, sizeof(struct ether_addr));
		if (nettrm.match.ipproto == IPPROTO_IP) {
			/* Enable MAC filter */
			trf_mgmt_config.flags |= TRF_MGMT_FLAG_FILTER_ON_MACADDR;
			trfmgmt->flags |= TRF_FILTER_MAC_ADDR;
		}
		trf_mgmt_filter_list->num_filters += 1;
		trfmgmt++;
	}
	if (trf_mgmt_filter_list->num_filters)
		tm_filters_configured = TRUE;

	if (dwm_supported) {
		trf_mgmt_dwm_filter_list = (trf_mgmt_filter_list_t *)dscp_filter_buffer;
		trf_mgmt_dwm_filter = &trf_mgmt_dwm_filter_list->filter[0];
		memset(dscp_filter_buffer, 0, sizeof(dscp_filter_buffer));

		/* Read up to NUM_TFF_MGMT_FILTERS entries from NVRAM */
		for (i = 0; i < MAX_NUM_TRF_MGMT_DWM_RULES; i++) {
			if (get_trf_mgmt_dwm(prefix, i, &nettrm_dwm) == FALSE) {
				continue;
			}
			if ((unsigned int)nettrm_dwm.match.flags == NETCONF_DISABLED) {
				continue;
			}

			trf_mgmt_dwm_filter->dscp = nettrm_dwm.match.dscp;
			if (nettrm_dwm.favored)
				trf_mgmt_dwm_filter->flags |= TRF_FILTER_FAVORED;
			trf_mgmt_dwm_filter->flags |= TRF_FILTER_DWM;
			trf_mgmt_dwm_filter->priority = nettrm_dwm.prio;
			trf_mgmt_dwm_filter++;
			trf_mgmt_dwm_filter_list->num_filters += 1;
		}
		if (trf_mgmt_dwm_filter_list->num_filters)
			dwm_filters_configured = TRUE;
	}

#ifdef __CONFIG_DHDAP__
	is_dhd = !dhd_probe(wlifname);
#endif
	if (!is_dhd) {
		/* Disable traffic management module to initial known state */
		trf_mgmt_config.trf_mgmt_enabled = 0;
		WL_IOVAR_SET(wlifname, "trf_mgmt_config", &trf_mgmt_config,
			sizeof(trf_mgmt_config_t));
		/* Add traffic management filter entries */
		if (tm_filters_configured || dwm_filters_configured) {
			/* Enable traffic management module  before adding filter mappings */
			trf_mgmt_config.trf_mgmt_enabled = 1;
			WL_IOVAR_SET(wlifname, "trf_mgmt_config", &trf_mgmt_config,
				sizeof(trf_mgmt_config_t));
			if (tm_filters_configured) {
				/* Configure TM module filters mappings */
				filterlen = trf_mgmt_filter_list->num_filters *
					sizeof(trf_mgmt_filter_t) +
					OFFSETOF(trf_mgmt_filter_list_t, filter);
				wl_iovar_setbuf(wlifname, "trf_mgmt_filters_add",
					trf_mgmt_filter_list,
					filterlen, iobuff, sizeof(iobuff));
			}

			if (dwm_filters_configured) {
				dscp_filterlen =  trf_mgmt_dwm_filter_list->num_filters *
					sizeof(trf_mgmt_filter_t) +
					OFFSETOF(trf_mgmt_filter_list_t, filter);
				wl_iovar_setbuf(wlifname, "trf_mgmt_filters_add",
					trf_mgmt_dwm_filter_list,
					dscp_filterlen, dscp_filter_iobuff,
					sizeof(dscp_filter_iobuff));
			}
		}
	} else {
#ifdef __CONFIG_DHDAP__
		/*
		 * for dhd interfaces we are supporting dwm filters only, dwm filters are for
		 * dscp to wmm prio mapping. The following traffic management functions are not
		 * supported, port and protocol based filters, traffic shaping, RSSI based filters.
		 */

		if (dwm_filters_configured) {
			dscp_filterlen =  trf_mgmt_dwm_filter_list->num_filters *
				sizeof(trf_mgmt_filter_t) +
				OFFSETOF(trf_mgmt_filter_list_t, filter);
			dhd_iovar_setbuf(wlifname, "trf_mgmt_filters_add", trf_mgmt_dwm_filter_list,
				dscp_filterlen, dscp_filter_iobuff, sizeof(dscp_filter_iobuff));
		}
#endif
	}
}

/* Setup phytype/nband */
static void
wlconf_set_current_phytype_nband_into_nvram(char *name, char *prefix)
{
	/* During first system boot up from default setting, if no one update
	 * correct wlX_phytype and wlX_nband before.
	 * The function will prepare the nvram for later use
	 */
	int val, ret, phytype, bandtype;
	char buf[WLC_IOCTL_SMLEN*2];
	char tmp[50], tmp2[50];
	char *str = NULL;

	/* Get current phy type */
	WL_IOCTL(name, WLC_GET_PHYTYPE, &phytype, sizeof(phytype));
	snprintf(buf, sizeof(buf), "%s", WLCONF_PHYTYPE2STR(phytype));
	nvram_set(strcat_r_s(prefix, "phytype", tmp, sizeof(tmp)), buf);

	/* Set band */
	str = nvram_get(strcat_r_s(prefix, "phytype", tmp, sizeof(tmp)));
	val = str ? WLCONF_STR2PHYTYPE(str[0]) : PHY_TYPE_G;
	/* For NPHY use band value from NVRAM */
	if (WLCONF_PHYTYPE_11N(val)) {
		str = nvram_get(strcat_r_s(prefix, "nband", tmp, sizeof(tmp)));
		if (str) {
			val = atoi(str);
		} else {
			WL_GETINT(name, WLC_GET_BAND, &val);
		}
	} else {
		val = WLCONF_PHYTYPE2BAND(val);
	}

	WL_SETINT(name, WLC_SET_BAND, val);

	/* Check errors (card may have changed) */
	if (ret) {
		/* default band to the first band in band list */
		/* Get supported phy types */
		WL_IOCTL(name, WLC_GET_PHYLIST, tmp2, sizeof(tmp2));
		nvram_set(strcat_r_s(prefix, "phytypes", tmp, sizeof(tmp)), tmp2);

		val = WLCONF_STR2PHYTYPE(tmp2[0]);
		val = WLCONF_PHYTYPE2BAND(val);
		WL_SETINT(name, WLC_SET_BAND, val);
	}

	/* Store the resolved bandtype */
	bandtype = val;

	/* Check errors again (will cover band-locked cards) */
	if (ret) {
		int list[3];

		/* default band to the first band in band list */
		wl_ioctl(name, WLC_GET_BANDLIST, list, sizeof(list));
		WL_SETINT(name, WLC_SET_BAND, list[1]);

		/* Read it back, and set bandtype accordingly */
		WL_GETINT(name, WLC_GET_BAND, &bandtype);
	}

	/* update NVRAM with correct "nband" */
	snprintf(tmp2, sizeof(tmp2), "%d", bandtype);
	nvram_set(strcat_r_s(prefix, "nband", tmp, sizeof(tmp)), tmp2);

	return;
}

#ifdef TRAFFIC_MGMT_RSSI_POLICY
static void
trf_mgmt_rssi_policy(char *prefix)
{
	char *wlifname;
	char nvram_ifname[64];
	char rssi_policy[64];
	uint32 rssi_policy_value, ret;
	BCM_REFERENCE(ret);

	/* Get wl interface name */
	snprintf(nvram_ifname, sizeof(nvram_ifname), "%sifname", prefix);
	if ((wlifname = nvram_get(nvram_ifname)) == NULL) {
		return;
	}

	/* Get RSSI policy from NVRAM variable wlx_trf_mgmt_rssi_policy */
	snprintf(rssi_policy, sizeof(rssi_policy), "%strf_mgmt_rssi_policy", prefix);
	if (!nvram_invmatch(rssi_policy, ""))
		return;
	rssi_policy_value = atoi(nvram_get(rssi_policy));

	/* Enable/Disable RSSI policy depending on value of  rssi_policy_value */
	WL_IOVAR_SETINT(wlifname, "trf_mgmt_rssi_policy", rssi_policy_value);
}
#endif /* TRAFFIC_MGMT_RSSI_POLICY */

#ifdef WL_PROXDETECT

static wl_proxd_iov_11mc_t *
wlconf_ftm_alloc_getset_buf_11mc(wl_proxd_method_t method, wl_proxd_session_id_t session_id,
	wl_proxd_cmd_t cmdid, uint16 tlvs_bufsize, uint16 *p_out_bufsize)
{
	wl_proxd_iov_11mc_t *p_proxd_iov = (wl_proxd_iov_11mc_t *) NULL;
	wl_proxd_tlv_t *p_tlv;
	*p_out_bufsize = 0;

	/* calculate the whole buffer size, including one reserve-tlv entry in the header */
	uint16 proxd_iovsize = sizeof(wl_proxd_iov_11mc_t) + tlvs_bufsize;

	p_proxd_iov = calloc(1, proxd_iovsize);
	if (p_proxd_iov == NULL) {
		printf("error: failed to allocate %d bytes of memory\n", proxd_iovsize);
		return NULL;
	}

	/* setup proxd-FTM-method iovar header */
	p_proxd_iov->version = (WL_PROXD_API_VERSION_3);
	p_proxd_iov->len = (proxd_iovsize); /* caller may adjust it based on #of TLVs */
	p_proxd_iov->cmd = (cmdid);
	p_proxd_iov->method = (method);
	p_proxd_iov->sid = (session_id);

	/* initialize the reserved/dummy-TLV in iovar header */
	p_tlv = p_proxd_iov->tlvs;
	p_tlv->id = (WL_PROXD_TLV_ID_NONE);
	p_tlv->len = (0);

	*p_out_bufsize = proxd_iovsize;	/* for caller's reference */

	return p_proxd_iov;
}

static wl_proxd_iov_t *
wlconf_ftm_alloc_getset_buf(wl_proxd_method_t method, wl_proxd_session_id_t session_id,
	uint32 ftm_type, wl_proxd_cmd_t cmdid, uint16 tlvs_bufsize,
	uint16 *p_out_bufsize)
{
	wl_proxd_iov_t *p_proxd_iov = (wl_proxd_iov_t *) NULL;
	*p_out_bufsize = 0;

	/* calculate the whole buffer size, including one reserve-tlv entry in the header */
	uint16 proxd_iovsize = sizeof(wl_proxd_iov_t) + tlvs_bufsize;

	p_proxd_iov = calloc(1, proxd_iovsize);
	if (p_proxd_iov == NULL) {
		printf("error: failed to allocate %d bytes of memory\n", proxd_iovsize);
		return NULL;
	}

	/* setup proxd-FTM-method iovar header */
	p_proxd_iov->version = (WL_PROXD_API_VERSION_3);
	p_proxd_iov->len = (proxd_iovsize); /* caller may adjust it based on #of TLVs */
	p_proxd_iov->cmd = (cmdid);
	p_proxd_iov->method = (method);
	p_proxd_iov->sid = (session_id);
#ifdef FTM
	p_proxd_iov->ftm_type =  ftm_type;
#endif /* FTM */

	*p_out_bufsize = proxd_iovsize;	/* for caller's reference */
	return p_proxd_iov;
}

/* 'wl proxd ftm config' handler */
static int
wlconf_ftm_subcmd_config_tlv(char *name, struct bsscfg_info *bsscfg,
	uint16 cmdid, wl_proxd_method_t method, wl_proxd_session_id_t session_id,
	uint32 ftm_type, uint8 *tlvdata, uint16 tlvlen)
{
	uint16 proxd_iovsize = 0;
	wl_proxd_iov_t *p_proxd_iov = NULL;
	int ret = BCME_OK;
	uint16 bufsize;
	wl_proxd_tlv_t *p_tlv;
	uint16	buf_space_left;
	uint16 all_tlvsize;

	/* allocate a buffer for proxd-ftm config via 'set' iovar */
	p_proxd_iov = wlconf_ftm_alloc_getset_buf(method, session_id,
		ftm_type, cmdid, WLC_IOCTL_MEDLEN, &proxd_iovsize);
	if (p_proxd_iov == NULL || proxd_iovsize == 0) {
		ret = BCME_NOMEM;
		goto done;
	}

	/* setup TLVs */
	bufsize = proxd_iovsize - WL_PROXD_IOV_HDR_SIZE;	/* adjust available size for TLVs */
	p_tlv = &p_proxd_iov->tlvs[0];

	/* TLV buffer starts with a full size, will decrement for each packed TLV */
	buf_space_left = bufsize;

	buf_space_left -= tlvlen;
	ret = memcpy_s(p_tlv, (sizeof(wl_proxd_iov_t) + WLC_IOCTL_MEDLEN),
			tlvdata, tlvlen);
	if (ret != BCME_OK)
		goto done;

	/* update the iov header, set len to include all TLVs + header */
	all_tlvsize = (bufsize - buf_space_left);
	p_proxd_iov->len = (all_tlvsize + WL_PROXD_IOV_HDR_SIZE);
	WL_BSSIOVAR_SET(name, "proxd", bsscfg->idx, p_proxd_iov,
		all_tlvsize + WL_PROXD_IOV_HDR_SIZE);

done:
	/* clean up */
	if (p_proxd_iov != NULL) {
		free((void *)p_proxd_iov);
	}
	return ret;
}

/* does not accept any parameters */
static int
wlconf_ftm_setiov_no_tlv_11mc(char *name, struct bsscfg_info *bsscfg,
	uint16 cmdid, wl_proxd_method_t method, wl_proxd_session_id_t session_id)
{
	/* allocate and initialize a temp buffer for 'set proxd' iovar */
	uint16 proxd_iovsize = 0;
	int ret = 0;
	wl_proxd_iov_11mc_t *p_proxd_iov;

	p_proxd_iov = wlconf_ftm_alloc_getset_buf_11mc(method, session_id,
			cmdid, 0, &proxd_iovsize);

	if (p_proxd_iov == NULL || proxd_iovsize == 0) {
		ret = BCME_NOMEM;
		goto done;
	}

	/* no TLV to pack, simply issue a set-proxd iovar */
	ret = wl_iovar_set(bsscfg->ifname, "proxd",  (void *)p_proxd_iov, proxd_iovsize);

done:
	/* clean up */
	if (p_proxd_iov != NULL) {
		free(p_proxd_iov);
	}
	return ret;
}

/* does not accept any parameters */
static int
wlconf_ftm_setiov_no_tlv(char *name, struct bsscfg_info *bsscfg,
	uint16 cmdid, wl_proxd_method_t method, wl_proxd_session_id_t session_id)
{
	/* allocate and initialize a temp buffer for 'set proxd' iovar */
	uint16 proxd_iovsize = 0;
	int ret = 0;
	wl_proxd_iov_t *p_proxd_iov;

	p_proxd_iov = wlconf_ftm_alloc_getset_buf(method, session_id,
		WL_FTM_TYPE_NONE, cmdid, 0, &proxd_iovsize);

	if (p_proxd_iov == NULL || proxd_iovsize == 0) {
		ret = BCME_NOMEM;
		goto done;
	}

	/* no TLV to pack, simply issue a set-proxd iovar */
	ret = wl_iovar_set(bsscfg->ifname, "proxd",  (void *)p_proxd_iov, proxd_iovsize);

done:
	/* clean up */
	if (p_proxd_iov != NULL) {
		free(p_proxd_iov);
	}
	return ret;
}

/*
* enable FTM method
*/
static int
wlconf_ftm_enable(char *name, struct bsscfg_info *bsscfg, int enable)
{
	if (is_11az) {
		/* issue an iovar call */
		return wlconf_ftm_setiov_no_tlv(name, bsscfg,
			(enable ? WL_PROXD_CMD_ENABLE : WL_PROXD_CMD_DISABLE),
			WL_PROXD_METHOD_FTM, WL_PROXD_SESSION_ID_GLOBAL);
	} else  {
		return wlconf_ftm_setiov_no_tlv_11mc(name, bsscfg,
			(enable ? WL_PROXD_CMD_ENABLE : WL_PROXD_CMD_DISABLE),
			WL_PROXD_METHOD_FTM, WL_PROXD_SESSION_ID_GLOBAL);
	}
}

/*
 * Enable session mask and session flags
 * wl -i wlx ftm ntb config options cmd
 */

static void
ftm_update_session_mask_flags(uint64 *flags_mask,
	uint64 new_mask, uint64 *flags, int bEnable)
{
	/* update flags mask */
	*flags_mask = *flags_mask | new_mask;

	if (bEnable)
		*flags |= new_mask;      /* set the bit on */
	else
		*flags &= ~new_mask;     /* set the bit off */

	return;

}

/* map a specified text-string to a proxd time unit
*
*  return true if succeeds, otherwise return false.
*/
static bool
ftm_get_tmu_from_str(char *str, wl_proxd_tmu_t *p_tmu)
{
	if (strcmp(str, "tu") == 0)
		*p_tmu = WL_PROXD_TMU_TU;
	else if (strcmp(str, "s") == 0)
		*p_tmu = WL_PROXD_TMU_SEC;
	else if (strcmp(str, "ms") == 0)
		*p_tmu = WL_PROXD_TMU_MILLI_SEC;
	else if (strcmp(str, "us") == 0)
		*p_tmu = WL_PROXD_TMU_MICRO_SEC;
	else if (strcmp(str, "ns") == 0)
		*p_tmu = WL_PROXD_TMU_NANO_SEC;
	else if (strcmp(str, "ps") == 0)
		*p_tmu = WL_PROXD_TMU_PICO_SEC;
	else
		return FALSE;

	return TRUE;
}

/*
* parse and pack 'intvl' param-value from a command-line argument
* Input:
*	arg_intvl: a time-intvl string
*	out_intvl: buffer to store the result
*/
static int
ftm_config_parse_intvl(char *arg_intvl, wl_proxd_intvl_t *out_intvl)
{
	wl_proxd_intvl_t	src_data_intvl;
	char *p_end;

	/* initialize */
	memset(out_intvl, 0, sizeof(*out_intvl));

	if (arg_intvl == (char *) NULL) {
		printf("error: time-interval value is not specified\n");
		return BCME_BADARG;
	}

	errno = 0;
	memset(&src_data_intvl, 0, sizeof(src_data_intvl));
	/* time interval e.g. 10ns */
	/* get the number */
	p_end = NULL;
	src_data_intvl.intvl = htol32(strtoul(arg_intvl, &p_end, 10));
	if (errno) {
		printf("error: invalid time interval (errno=%d)\n", errno);
		return BCME_BADARG;
	}

	/* get time-unit */
	src_data_intvl.tmu = WL_PROXD_TMU_TU; /* default */
	if (*p_end != '\0') {
		if (!ftm_get_tmu_from_str(p_end, &src_data_intvl.tmu)) {
			printf("error: invalid time-unit %s\n", p_end);
			return BCME_BADARG;
		}
	}
	src_data_intvl.tmu = htol16(src_data_intvl.tmu);

	/* return to caller */
	memcpy(out_intvl, &src_data_intvl, sizeof(*out_intvl));

	return BCME_OK;
}

/*
 * Enable session mask and session flags
 * wl -i wlx ftm ntb config cmd
 */
static int
wlconf_ftm_set_tb_ntb_config_flags(char *name,
		struct bsscfg_info *bsscfg, char *ftm_type)
{
	char ftm_flags[WLC_IOCTL_SMLEN];
	char *nvval;
	uint8 *tlvs = NULL;
	uint16 buf_space_left;
	uint32 type = 0;
	int ret = BCME_OK;
	wl_proxd_intvl_t src_data_intvl;
	void   *p_src_data;
	uint16 src_data_size;  /* size of data pointed by p_src_data as 'source' */
	uint8 src_data_uint8;
	uint16 src_data_uint16;
	char cmd_name[32];
	wl_proxd_tlv_t *p_tlv;

	(void)memset_s(ftm_flags, WLC_IOCTL_SMLEN, 0, WLC_IOCTL_SMLEN);

	tlvs = (uint8 *) calloc(1, WLC_IOCTL_MEDLEN);

	if (tlvs == NULL) {
		printf("Failed to allocate buffer of %d bytes\n", WLC_IOCTL_MEDLEN);
		ret = BCME_NOMEM;
		goto done;
	}

	p_tlv = (wl_proxd_tlv_t *) tlvs;
	buf_space_left = WLC_IOCTL_MEDLEN;

	(void)memset_s(cmd_name, sizeof(cmd_name), 0, sizeof(cmd_name));
	snprintf(cmd_name, sizeof(cmd_name), "%s_burst_timeout", ftm_type);
	nvval = nvram_safe_get(strcat_r_s(bsscfg->prefix, cmd_name,
			ftm_flags, sizeof(ftm_flags)));

	if (nvval[0] != '\0') {
		ret = ftm_config_parse_intvl(nvval, &src_data_intvl);
		if (ret == BCME_OK) {
			p_src_data = (void *) &src_data_intvl;
			src_data_size = sizeof(src_data_intvl);
			ret = bcm_pack_xtlv_entry((uint8 **) &p_tlv, &buf_space_left,
			WL_FTM_TLV_ID_BURST_TIMEOUT, src_data_size, p_src_data,
			BCM_XTLV_OPTION_ALIGN32);
		}
	}

	(void)memset_s(cmd_name, sizeof(cmd_name), 0, sizeof(cmd_name));
	snprintf(cmd_name, sizeof(cmd_name), "%s_min_delta", ftm_type);
	nvval = nvram_safe_get(strcat_r_s(bsscfg->prefix, cmd_name,
			ftm_flags, sizeof(ftm_flags)));

	if (nvval[0] != '\0') {
		ret = ftm_config_parse_intvl(nvval, &src_data_intvl);
		if (ret == BCME_OK) {
			p_src_data = (void *) &src_data_intvl;
			src_data_size = sizeof(src_data_intvl);
			ret = bcm_pack_xtlv_entry((uint8 **) &p_tlv, &buf_space_left,
			WL_FTM_TLV_ID_BURST_FTM_SEP, src_data_size, p_src_data,
			BCM_XTLV_OPTION_ALIGN32);
		}
	}

	(void)memset_s(cmd_name, sizeof(cmd_name), 0, sizeof(cmd_name));
	snprintf(cmd_name, sizeof(cmd_name), "%s_max_delta", ftm_type);
	nvval = nvram_safe_get(strcat_r_s(bsscfg->prefix, cmd_name,
			ftm_flags, sizeof(ftm_flags)));

	if (nvval[0] != '\0') {
		ret = ftm_config_parse_intvl(nvval, &src_data_intvl);
		if (ret == BCME_OK) {
			p_src_data = (void *) &src_data_intvl;
			src_data_size = sizeof(src_data_intvl);
			ret = bcm_pack_xtlv_entry((uint8 **) &p_tlv, &buf_space_left,
			WL_FTM_TLV_ID_BURST_TIMEOUT, src_data_size, p_src_data,
			BCM_XTLV_OPTION_ALIGN32);
		}
	}

	(void)memset_s(cmd_name, sizeof(cmd_name), 0, sizeof(cmd_name));
	snprintf(cmd_name, sizeof(cmd_name), "%s_ftm_sep", ftm_type);
	nvval = nvram_safe_get(strcat_r_s(bsscfg->prefix, cmd_name,
			ftm_flags, sizeof(ftm_flags)));

	if (nvval[0] != '\0') {
		ret = ftm_config_parse_intvl(nvval, &src_data_intvl);
		if (ret == BCME_OK) {
			p_src_data = (void *) &src_data_intvl;
			src_data_size = sizeof(src_data_intvl);
			ret = bcm_pack_xtlv_entry((uint8 **) &p_tlv, &buf_space_left,
			WL_FTM_TLV_ID_BURST_FTM_SEP, src_data_size, p_src_data,
			BCM_XTLV_OPTION_ALIGN32);
		}
	}

	(void)memset_s(cmd_name, sizeof(cmd_name), 0, sizeof(cmd_name));
	snprintf(cmd_name, sizeof(cmd_name), "%s_format_bw", ftm_type);
	nvval = nvram_safe_get(strcat_r_s(bsscfg->prefix, cmd_name,
			ftm_flags, sizeof(ftm_flags)));

	if (nvval[0] != '\0') {
		src_data_uint8 = atoi(nvval);
		p_src_data = (void *) &src_data_uint8;
		src_data_size = sizeof(uint8);
		ret = bcm_pack_xtlv_entry((uint8 **) &p_tlv, &buf_space_left,
		WL_FTM_TLV_ID_FORMAT_BW, src_data_size, p_src_data,
		BCM_XTLV_OPTION_ALIGN32);
	}

	(void)memset_s(cmd_name, sizeof(cmd_name), 0, sizeof(cmd_name));
	snprintf(cmd_name, sizeof(cmd_name), "%s_max_i2r_rep", ftm_type);
	nvval = nvram_safe_get(strcat_r_s(bsscfg->prefix, cmd_name,
			ftm_flags, sizeof(ftm_flags)));

	if (nvval[0] != '\0') {
		src_data_uint8 = atoi(nvval);
		p_src_data = (void *) &src_data_uint8;
		src_data_size = sizeof(uint8);
		ret = bcm_pack_xtlv_entry((uint8 **) &p_tlv, &buf_space_left,
		WL_FTM_TLV_ID_MAX_I2R_REP, src_data_size, p_src_data,
		BCM_XTLV_OPTION_ALIGN32);
	}

	(void)memset_s(cmd_name, sizeof(cmd_name), 0, sizeof(cmd_name));
	snprintf(cmd_name, sizeof(cmd_name), "%s_max_r2i_rep", ftm_type);
	nvval = nvram_safe_get(strcat_r_s(bsscfg->prefix, cmd_name,
			ftm_flags, sizeof(ftm_flags)));

	if (nvval[0] != '\0') {
		src_data_uint8 = atoi(nvval);
		p_src_data = (void *) &src_data_uint8;
		src_data_size = sizeof(uint8);
		ret = bcm_pack_xtlv_entry((uint8 **) &p_tlv, &buf_space_left,
		WL_FTM_TLV_ID_MAX_R2I_REP, src_data_size, p_src_data,
		BCM_XTLV_OPTION_ALIGN32);
	}

	(void)memset_s(cmd_name, sizeof(cmd_name), 0, sizeof(cmd_name));
	snprintf(cmd_name, sizeof(cmd_name), "%s_num_ftm", ftm_type);

	nvval = nvram_safe_get(strcat_r_s(bsscfg->prefix, cmd_name,
			ftm_flags, sizeof(ftm_flags)));

	if (nvval[0] != '\0') {
		src_data_uint16 = htol16((uint16)atoi(nvval));
		p_src_data = (void *) &src_data_uint16;
		src_data_size = sizeof(uint16);
		ret = bcm_pack_xtlv_entry((uint8 **) &p_tlv, &buf_space_left,
		WL_FTM_TLV_ID_BURST_NUM_MEAS, src_data_size, p_src_data,
		BCM_XTLV_OPTION_ALIGN32);
	}

	if (buf_space_left == WLC_IOCTL_MEDLEN) {
		/* no nvrams found */
		ret = BCME_OK;
		goto done;
	}

	if (strcmp(ftm_type, "ntb") == 0)
		type = WL_FTM_TYPE_NTB;
	else
		type = WL_FTM_TYPE_TB;

	ret = wlconf_ftm_subcmd_config_tlv(name, bsscfg, WL_FTM_CMD_CONFIG,
		WL_PROXD_METHOD_FTM, WL_PROXD_SESSION_ID_GLOBAL, type,
		tlvs,  WLC_IOCTL_MEDLEN - buf_space_left);
done:
	free(tlvs);
	return ret;
}

/*
 * Enable session mask and session flags
 * wl -i wlx ftm tb config options cmd
 */
static int
wlconf_ftm_set_tb_ntb_session_flags(char *name,
	struct bsscfg_info *bsscfg, char *ftm_type)
{
	uint8 *p_flags;
	uint8 *p_flags_mask = NULL;
	char ftm_flags[WLC_IOCTL_SMLEN];
	char *nvval;
	int val = 0;
	uint64 flags = WL_PROXD_FLAG_NONE;
	uint64 flags_mask = WL_PROXD_FLAG_NONE;
	uint32 flags_size = 0, type = 0;
	uint8 *tlvs = NULL;
	bool session_flag_enabled = FALSE;
	int ret = BCME_OK;
	char cmd_name[32];
	uint16 buf_space_left;
	wl_proxd_tlv_t *p_tlv;

	(void)memset_s(ftm_flags, WLC_IOCTL_SMLEN, 0, WLC_IOCTL_SMLEN);
	tlvs = (uint8 *) calloc(1, WLC_IOCTL_MEDLEN);
	if (tlvs == NULL) {
		printf("Failed to allocate buffer of %d bytes\n", WLC_IOCTL_MEDLEN);
		ret = BCME_NOMEM;
		goto done;
	}

	p_tlv = (wl_proxd_tlv_t *) tlvs;

	(void)memset_s(cmd_name, sizeof(cmd_name), 0, sizeof(cmd_name));
	snprintf(cmd_name, sizeof(cmd_name), "%s_i2r_lmr_policy", ftm_type);

	nvval = nvram_safe_get(strcat_r_s(bsscfg->prefix, cmd_name,
			ftm_flags, sizeof(ftm_flags)));

	val = atoi(nvval);

	if (nvval[0] != '\0') {
		session_flag_enabled = TRUE;
		ftm_update_session_mask_flags(&flags_mask,
			WL_FTM_SESSION_FLAG_I2R_LMR_POLICY, &flags, val);
	}

	(void)memset_s(cmd_name, sizeof(cmd_name), 0, sizeof(cmd_name));
	snprintf(cmd_name, sizeof(cmd_name), "%s_initiator_rpt", ftm_type);

	nvval = nvram_safe_get(strcat_r_s(bsscfg->prefix, cmd_name,
			ftm_flags, sizeof(ftm_flags)));

	val = atoi(nvval);

	if (nvval[0] != '\0') {
		session_flag_enabled = TRUE;
		ftm_update_session_mask_flags(&flags_mask,
			WL_FTM_SESSION_FLAG_INITIATOR_RPT, &flags, val);
	}

	(void)memset_s(cmd_name, sizeof(cmd_name), 0, sizeof(cmd_name));
	snprintf(cmd_name, sizeof(cmd_name), "%s_rnm_mfp_req", ftm_type);

	nvval = nvram_safe_get(strcat_r_s(bsscfg->prefix, cmd_name,
			ftm_flags, sizeof(ftm_flags)));

	val = atoi(nvval);

	if (nvval[0] != '\0') {
		session_flag_enabled = TRUE;
		ftm_update_session_mask_flags(&flags_mask,
			WL_FTM_SESSION_FLAG_RNM_MFP_REQ, &flags, val);
	}

	(void)memset_s(cmd_name, sizeof(cmd_name), 0, sizeof(cmd_name));
	snprintf(cmd_name, sizeof(cmd_name), "%s_sec_ltf_required", ftm_type);

	nvval = nvram_safe_get(strcat_r_s(bsscfg->prefix, cmd_name,
			ftm_flags, sizeof(ftm_flags)));

	val = atoi(nvval);

	if (nvval[0] != '\0') {
		session_flag_enabled = TRUE;
		ftm_update_session_mask_flags(&flags_mask,
			WL_FTM_SESSION_FLAG_SEC_LTF_REQUIRED, &flags, val);
	}

	(void)memset_s(cmd_name, sizeof(cmd_name), 0, sizeof(cmd_name));
	snprintf(cmd_name, sizeof(cmd_name), "%s_sec_ltf_supported", ftm_type);

	nvval = nvram_safe_get(strcat_r_s(bsscfg->prefix, cmd_name,
			ftm_flags, sizeof(ftm_flags)));

	val = atoi(nvval);

	if (nvval[0] != '\0') {
		ftm_update_session_mask_flags(&flags_mask,
			WL_FTM_SESSION_FLAG_SEC_LTF_SUPPORTED, &flags, val);
	}

	if (!session_flag_enabled) {
		goto done;
	}

	flags = htol64(flags);
	flags_mask = htol64(flags_mask);
	flags_size = sizeof(uint64);
	p_flags = (uint8 *)&flags;
	p_flags_mask = (uint8 *)&flags_mask;

	buf_space_left = WLC_IOCTL_MEDLEN;
	/* setup session_flags_mask TLV */
	ret = bcm_pack_xtlv_entry((uint8 **)&p_tlv, &buf_space_left,
		WL_FTM_TLV_ID_SESSION_FLAGS_MASK,
		flags_size, p_flags_mask, BCM_XTLV_OPTION_ALIGN32);

	if (ret != BCME_OK) {
		ret = BCME_OK;
		goto done;
	}

	/* setup session_flags TLV */
	ret = bcm_pack_xtlv_entry((uint8 **)&p_tlv, &buf_space_left,
		WL_FTM_TLV_ID_SESSION_FLAGS,
		flags_size, p_flags, BCM_XTLV_OPTION_ALIGN32);

	if (ret != BCME_OK) {
		goto done;
	}

	if (strcmp(ftm_type, "ntb") == 0)
		type = WL_FTM_TYPE_NTB;
	else
		type = WL_FTM_TYPE_TB;

	ret = wlconf_ftm_subcmd_config_tlv(name, bsscfg, WL_FTM_CMD_CONFIG,
		WL_PROXD_METHOD_FTM, WL_PROXD_SESSION_ID_GLOBAL, type,
		tlvs,  WLC_IOCTL_MEDLEN - buf_space_left);
done:
	free(tlvs);
	return ret;
}

/*
* config FTM LCI tx
*/
static int
wlconf_ftm_flags(char *name, struct bsscfg_info *bsscfg, uint32 flags)
{
	int ret = BCME_OK;
	uint8 *tlvs = NULL;
	uint16 buf_space_left;
	uint8  *p_tlv;

	tlvs = (uint8 *) calloc(1, WLC_IOCTL_MEDLEN);
	if (tlvs == NULL) {
		printf("Failed to allocate buffer of %d bytes\n", WLC_IOCTL_MEDLEN);
		ret = BCME_NOMEM;
		goto done;
	}

	p_tlv = tlvs;
	buf_space_left = WLC_IOCTL_MEDLEN;

	/* setup flags_mask TLV to go along with the flags,
	 * this will add flags instead of replacing the current flags
	 */
	ret = bcm_pack_xtlv_entry((uint8 **)&p_tlv, &buf_space_left,
		WL_PROXD_TLV_ID_FLAGS_MASK,
		sizeof(uint32), (uint8 *)&flags, BCM_XTLV_OPTION_ALIGN32);
	if (ret != BCME_OK) {
		printf("%s: bcm_pack_xltv_entry() for flags_mask failed, status=%d\n",
			__FUNCTION__, ret);
		goto done;
	}
	/* setup TLV */
	ret = bcm_pack_xtlv_entry((uint8 **)&p_tlv, &buf_space_left,
		WL_PROXD_TLV_ID_FLAGS, sizeof(uint32), (uint8 *)&flags,
		BCM_XTLV_OPTION_ALIGN32);
	if (ret != BCME_OK) {
		printf("%s: bcm_pack_xltv_entry() for flags_mask failed, status=%d\n",
			__FUNCTION__, ret);
		goto done;
	}
	/* issue an iovar call */
	ret =  wlconf_ftm_subcmd_config_tlv(name, bsscfg, WL_PROXD_CMD_CONFIG,
		WL_PROXD_METHOD_FTM, WL_PROXD_SESSION_ID_GLOBAL, WL_FTM_TYPE_NONE,
		tlvs, (WLC_IOCTL_MEDLEN - buf_space_left));
done:
	free(tlvs);
	return ret;
}

static int
wlconf_rrm_parse_location(char *loc_arg, char *bufptr, int buflen)
{
	int len = 0;
	char *ptr = loc_arg;
	char hex[] = "XX";

	if (!loc_arg) {
		printf("%s: Location data is missing\n", __FUNCTION__);
		len = -1;
		goto done;
	}

	len = strlen(loc_arg)/2;
	if ((len <= 0) || (len > buflen)) {
		len = -1;
		goto done;
	}

	if ((uint16)strlen(ptr) != len*2) {
		printf("%s: Invalid length. Even number of characters expected.\n",
			__FUNCTION__);
		len = -1;
		goto done;
	}

	while (*ptr) {
		strncpy(hex, ptr, 2);
		*bufptr++ = (char) strtoul(hex, NULL, 16);
		ptr += 2;
	}
done:
	return len;
}

static int
wlconf_rrm_self_lci_civic(char *name, struct bsscfg_info *bsscfg, int cmd_id, char *loc)
{
	int ret = BCME_OK;
	int len = 0;
	char *bufptr;
	wl_rrm_config_ioc_t *rrm_config_cmd = NULL;
	int malloc_len = sizeof(*rrm_config_cmd) + TLV_BODY_LEN_MAX -
		DOT11_MNG_IE_MREP_FIXED_LEN;

	rrm_config_cmd = (wl_rrm_config_ioc_t *) calloc(1, malloc_len);
	if (rrm_config_cmd == NULL) {
		printf("Failed to allocate buffer of %d bytes\n", malloc_len);
		ret = BCME_NOMEM;
		goto done;
	}

	rrm_config_cmd->id = (uint16)cmd_id;
	bufptr = (char *)&rrm_config_cmd->data[0];
	len = wlconf_rrm_parse_location(loc, bufptr, TLV_BODY_LEN_MAX -
			DOT11_MNG_IE_MREP_FIXED_LEN);
	if (len <= 0) {
		ret = BCME_USAGE_ERROR;
		goto done;
	}

	rrm_config_cmd->len = (uint16)len;
	WL_BSSIOVAR_SET(name, WL_RRM_CONFIG_NAME, bsscfg->idx, (void *)rrm_config_cmd,
		WL_RRM_CONFIG_MIN_LENGTH + len);
done:
	if (rrm_config_cmd != NULL) {
		free(rrm_config_cmd);
	}
	return ret;
}
#endif /* WL_PROXDETECT */

static int
wlconf_del_brcm_syscap_ie(char *name, int bsscfg_idx, char *oui)
{
	int iebuf_len = 0;
	vndr_ie_setbuf_t *ie_setbuf = NULL;
	int iecount, i;

	char getbuf[2048] = {0};
	vndr_ie_buf_t *iebuf;
	vndr_ie_info_t *ieinfo;
	char *bufaddr;
	int buflen = 0;
	int found = 0;
	uint32 pktflag;
	uint32 frametype;
	int ret = 0;

	frametype = VNDR_IE_BEACON_FLAG;

	WL_BSSIOVAR_GET(name, "vndr_ie", bsscfg_idx, getbuf, 2048);
	iebuf = (vndr_ie_buf_t *)getbuf;

	bufaddr = (char*)iebuf->vndr_ie_list;

	for (i = 0; i < iebuf->iecount; i++) {
		ieinfo = (vndr_ie_info_t *)bufaddr;
		bcopy((char*)&ieinfo->pktflag, (char*)&pktflag, (int)sizeof(uint32));
		if (pktflag == frametype) {
			if (!memcmp(ieinfo->vndr_ie_data.oui, oui, DOT11_OUI_LEN)) {
				found = 1;
				bufaddr = (char*) &ieinfo->vndr_ie_data;
				buflen = (int)ieinfo->vndr_ie_data.len + VNDR_IE_HDR_LEN;
				break;
			}
		}
		bufaddr = (char *)(ieinfo->vndr_ie_data.oui + ieinfo->vndr_ie_data.len);
	}

	if (!found)
		goto err;

	iebuf_len = buflen + sizeof(vndr_ie_setbuf_t) - sizeof(vndr_ie_t);
	ie_setbuf = (vndr_ie_setbuf_t *)malloc(iebuf_len);
	if (!ie_setbuf) {
		WLCONF_DBG("memory alloc failure\n");
		ret = -1;
		goto err;
	}

	memset(ie_setbuf, 0, iebuf_len);

	/* Copy the vndr_ie SET command ("add"/"del") to the buffer */
	strlcpy(ie_setbuf->cmd, "del", sizeof(ie_setbuf->cmd));

	/* Buffer contains only 1 IE */
	iecount = 1;
	memcpy(&ie_setbuf->vndr_ie_buffer.iecount, &iecount, sizeof(int));

	memcpy(&ie_setbuf->vndr_ie_buffer.vndr_ie_list[0].pktflag, &frametype, sizeof(uint32));

	memcpy(&ie_setbuf->vndr_ie_buffer.vndr_ie_list[0].vndr_ie_data, bufaddr, buflen);

	WL_BSSIOVAR_SET(name, "vndr_ie", bsscfg_idx, ie_setbuf, iebuf_len);

err:
	if (ie_setbuf)
		free(ie_setbuf);

	return ret;
}

static int
wlconf_set_brcm_syscap_ie(char *name, int bsscfg_idx, char *oui, uchar *data, int datalen)
{
	vndr_ie_setbuf_t *ie_setbuf = NULL;
	unsigned int pktflag;
	int buflen, iecount;
	int ret = 0;

	pktflag = VNDR_IE_BEACON_FLAG;

	buflen = sizeof(vndr_ie_setbuf_t) + datalen - 1;
	ie_setbuf = (vndr_ie_setbuf_t *)malloc(buflen);
	if (!ie_setbuf) {
		WLCONF_DBG("memory alloc failure\n");
		ret = -1;
		goto err;
	}

	memset(ie_setbuf, 0, buflen);

	/* Copy the vndr_ie SET command ("add"/"del") to the buffer */
	strlcpy(ie_setbuf->cmd, "add", sizeof(ie_setbuf->cmd));

	/* Buffer contains only 1 IE */
	iecount = 1;
	memcpy(&ie_setbuf->vndr_ie_buffer.iecount, &iecount, sizeof(int));

	/* The packet flag bit field indicates the packets that will contain this IE */
	memcpy(&ie_setbuf->vndr_ie_buffer.vndr_ie_list[0].pktflag, &pktflag, sizeof(uint32));

	/* Now, add the IE to the buffer, +1: one byte OUI_TYPE */
	ie_setbuf->vndr_ie_buffer.vndr_ie_list[0].vndr_ie_data.len = DOT11_OUI_LEN + datalen;

	memcpy(&ie_setbuf->vndr_ie_buffer.vndr_ie_list[0].vndr_ie_data.oui[0], oui, DOT11_OUI_LEN);
	if (datalen > 0)
		memcpy(&ie_setbuf->vndr_ie_buffer.vndr_ie_list[0].vndr_ie_data.data[0], data,
		       datalen);

	ret = wlconf_del_brcm_syscap_ie(name, bsscfg_idx, oui);
	if (ret)
		goto err;

	WL_BSSIOVAR_SET(name, "vndr_ie", (int)bsscfg_idx, ie_setbuf, buflen);

err:
	if (ie_setbuf)
		free(ie_setbuf);

	return (ret);
}

/*
 * wlconf_process_sta_config_entry() - process a single sta_config settings entry.
 *
 *	This function processes a single sta_config settings entry by parsing the entry and
 *	calling the appropriate IOVAR(s) to apply the settings in the driver.
 *
 * Inputs:
 *	params	- address of a nul terminated ascii string buffer containing a single sta_config
 *		  settings entry in the form "xx:xx:xx:xx:xx:xx,prio[,steerflag]".
 *
 *	At least the mac address of the station to which the settings are to be applied needs
 *	to be present, with one or more setting values, in a specific order. New settings must
 *	be added at the end. Alternatively, we could allow "prio=<value>,steerflag=<value>" and
 *	so on, but that would take some more parsing and use more nvram space.
 *
 * Outputs:
 *	Driver settings may be updated.
 *
 * Returns:
 *	 This function returns a BCME_xxx status indicating success (BCME_OK) or failure.
 *
 * Side effects: The input buffer is trashed by the strsep() function.
 *
 */
static int
wlconf_process_sta_config_entry(char *ifname, char *param_list)
{
	enum {	/* Parameter index in comma-separated list of settings. */
		PARAM_MACADDRESS = 0,
		PARAM_PRIO	 = 1,
		PARAM_STEERFLAG	 = 2,
		PARAM_COUNT
	} param_idx = PARAM_MACADDRESS;
	char *param;
	struct ether_addr ea;
	char *end;
	uint32 value;

	while ((param = strsep(&param_list, ","))) {
		switch (param_idx) {

		case PARAM_MACADDRESS: /* MAC Address - parse into ea */
			if (!param || !ether_atoe(param, &ea.octet[0])) {
				return BCME_BADADDR;
			}
			break;

		case PARAM_PRIO: /* prio value - parse and apply through "staprio" iovar */
			if (*param) { /* If no value is provided, do not configure the prio */
				wl_staprio_cfg_t staprio_arg;
				int ret;
				BCM_REFERENCE(ret);

				value = strtol(param, &end, 0);
				if (*end != '\0') {
					return BCME_BADARG;
				}
				memset(&staprio_arg, 0, sizeof(staprio_arg));
				memcpy(&staprio_arg.ea, &ea, sizeof(ea));
				staprio_arg.prio = value; /* prio is byte sized, no htod() needed */
				WL_IOVAR_SET(ifname, "staprio", &staprio_arg, sizeof(staprio_arg));
			}
			break;

		case PARAM_STEERFLAG:
			if (*param) {
				value = strtol(param, &end, 0);
				if (*end != '\0') {
					return BCME_BADARG;
				}
			}
			break;

		default:
			/* Future use parameter already set in nvram config - ignore. */
			break;
		}
		++param_idx;
	}

	if (param_idx <= PARAM_PRIO) { /* No mac address and/or no parameters at all, forget it. */
		return BCME_BADARG;
	}

	return BCME_OK;
}

#define VIFNAME_LEN 16

static void
wlconf_set_taf(char *name, int enable)
{
#if defined(__CONFIG_TOAD__)
	static const char toad_ifnames[] = "toad_ifnames";
#endif
	char iobuf[sizeof( "taf" )		/* Need some space for the iovar itself, + nul */
		+ sizeof(wl_taf_define_t)
		+ sizeof("enable")		/* "enable" string + terminating nul byte */
		+ sizeof("0")			/* "0" or "1" string + terminating nul byte */
		+ sizeof("")];			/* Final terminating nul byte */

	wl_taf_define_t *taf_def;
	char *ptr;
	int ret;				/* Variable name "ret" is required by WL_IOCTL() */
	BCM_REFERENCE(ret);

	if (enable == -1) {
		/* -1 is "auto" mode which means use the driver default */
		return;
	}
	memset(iobuf, 0, sizeof(iobuf));
	strlcpy(iobuf, "taf", sizeof(iobuf));

	taf_def = (wl_taf_define_t *)&iobuf[ sizeof("taf") ];
	memset(&taf_def->ea, 0xff, sizeof(taf_def->ea));

	taf_def->version = 1;

	ptr = (char *)taf_def->text;
	ptr += sprintf(ptr, "enable");	/* Set up the command name argument */
	*ptr++ = '\0';			/* add the NUL separator */
	*ptr++ = (enable) ? '1' : '0';	/* enable or disable taf */
	*ptr++ = '\0';			/* add the NUL separator */
	*ptr = '\0';			/* and another NUL to terminate the argument list */

	WL_IOCTL(name, WLC_SET_VAR, iobuf, sizeof(iobuf));

#if defined(__CONFIG_TOAD__)

	/* Update the "toad_ifnames" nvram variable by adding or removing the interface name */

	ptr = nvram_get(toad_ifnames);

	if (!ptr && enable) {		/* Creating nvram with the first ifname */

		nvram_set(toad_ifnames, name);

	} else if (ptr && enable) {	/* Possibly need to add a new ifname */

		if (!strstr(ptr, name)) {
			char *tmp;

			tmp = malloc(strlen(ptr) + sizeof(" ") + strlen(name));

			if (tmp) {
				sprintf(tmp, "%s %s", ptr, name);
				nvram_set(toad_ifnames, tmp);
				free(tmp);
			}
		}

	} else if (ptr && !enable) {	/* Possibly need to remove an existing ifname */

		if (strstr(ptr, name)) {
			int tlen;

			tlen = strlen(ptr) - strlen(name);
			if (tlen == 0) {
				nvram_unset(toad_ifnames);
			} else {
				char *tmp;
				tmp = malloc(tlen + sizeof(""));
				if (tmp) {
					char ifname[VIFNAME_LEN];
					char *next;
					char *cp;

					memset(tmp, 0, tlen + sizeof(""));
					cp = tmp;

					foreach(ifname, ptr, next) {
						if (strcmp(ifname, name) != 0) {
							cp += sprintf(cp, "%s%s",
								(cp == tmp) ? "":" ", name);
						}
					}
					nvram_set(toad_ifnames, tmp);
					free(tmp);
				}
			}
		}
	} /* otherwise this must be (!ptr && !enable), no action needed here. */

#endif /* __CONFIG_TOAD__ */

}

static void
wlconf_set_taf_ul(char *name, int enable)
{
	char iobuf[sizeof( "taf" )		/* Need some space for the iovar itself, + nul */
		+ sizeof(wl_taf_define_t)
		+ sizeof("ul")		/* "enable" string + terminating nul byte */
		+ sizeof("0")			/* "0" or "1" string + terminating nul byte */
		+ sizeof("")];			/* Final terminating nul byte */

	wl_taf_define_t *taf_def;
	char *ptr;
	int ret;				/* Variable name "ret" is required by WL_IOCTL() */
	BCM_REFERENCE(ret);

	if (enable == -1) {
		/* -1 is "auto" mode which means use the driver default */
		return;
	}
	memset(iobuf, 0, sizeof(iobuf));
	strlcpy(iobuf, "taf", sizeof(iobuf));

	taf_def = (wl_taf_define_t *)&iobuf[ sizeof("taf") ];
	memset(&taf_def->ea, 0xff, sizeof(taf_def->ea));

	taf_def->version = 1;

	ptr = (char *)taf_def->text;
	ptr += sprintf(ptr, "ul");	/* Set up the command name argument */
	*ptr++ = '\0';			/* add the NUL separator */
	*ptr++ = (enable) ? '1' : '0';	/* enable or disable taf */
	*ptr++ = '\0';			/* add the NUL separator */
	*ptr = '\0';			/* and another NUL to terminate the argument list */

	WL_IOCTL(name, WLC_SET_VAR, iobuf, sizeof(iobuf));
}

/* Set ampdu TX/RX ba window size */
static void
wlconf_set_ampdu_ba_wsize(char *name, int initiator, int wsize)
{
	char iobuf[sizeof( "ampdu_ba_wsize" ) /* Need some space for the iovar itself, + nul */
		+ sizeof(ampdu_tid_ba_wsize_t)
		+ sizeof("")];			/* Final terminating nul byte */

	ampdu_tid_ba_wsize_t *ampdu_wsize;
	int ret;				/* Variable name "ret" is required by WL_IOCTL() */
	BCM_REFERENCE(ret);

	memset(iobuf, 0, sizeof(iobuf));
	strlcpy(iobuf, "ampdu_ba_wsize", sizeof(iobuf));

	ampdu_wsize = (ampdu_tid_ba_wsize_t*)&iobuf[ sizeof("ampdu_ba_wsize") ];

	/* Fillup ioctl buffer */
	ampdu_wsize->initiator = initiator;
	ampdu_wsize->wsize = wsize;
	ampdu_wsize->tid = -1;

	WL_IOCTL(name, WLC_SET_VAR, iobuf, sizeof(iobuf));
}

/* If mode set to PSTA/PSR
 * unset all the mbss interfaces
 * to create the virtual intefaces in sequence
 */
static void
wlconf_mbss_unset(char* ifname, char* prefix)
{
	char var[80];
	char tmp[WLCONF_BUF_LEN_100], buf[WLCONF_BUF_LEN_100];
	char *next;
	int bsscfg_idx = 1, ret; /* leave primary bsscfg_idx = 0 */

	foreach(var, nvram_safe_get(strcat_r_s(prefix, "vifs", tmp,
		sizeof(tmp))), next) {

		WL_BSSIOVAR_SET(var, "interface_remove", bsscfg_idx, NULL, 0);
		if (ret) {
			WLCONF_DBG("(%s): WL_BSSIOVAR_SET(interface_remove, %d)"
				"failed\n", var, bsscfg_idx);
		}
		nvram_unset(strcat_r_s(var, "_bss_enabled", buf, sizeof(buf)));
		nvram_unset(strcat_r_s(var, "_ifname", buf, sizeof(buf)));
		bsscfg_idx++;
	}
	nvram_unset(tmp);
}

#ifdef __CONFIG_RSDB__
static int
wlconf_setup_rsdb(char *name)
{
	int ret = 0;
	wl_config_t conf;

	/* If the chip is not RSDB capable, do not do anything */
	if (wl_wlif_get_chip_cap(name, "rsdb") != TRUE)
		return BCME_OK;

	/* get the current rsdb mode from nvram and set it */
	conf.config = wl_wlif_get_rsdb_mode();
	if (conf.config == WLIF_RSDB_MODE_AUTO) {
		conf.config = WLIF_RSDB_MODE_RSDB;
	}
	conf.status = 0;
	ret = wl_iovar_set(name, "rsdb_mode", &conf, sizeof(conf));

	/* Disable parallel scan */
	WL_IOVAR_SETINT(name, "scan_parallel", 0);

	return ret;
}
#endif /* __CONFIG_RSDB__ */

#define AMPDU_DENSITY_8USEC 6

#ifdef BCM_WBD

/* Read "wbd_ifnames" NVRAM and get actual ifnames */
extern int wbd_read_actual_ifnames(char *wbd_ifnames1, int len1, bool create);

/* Returns 1 If Device is Downstream AP and wbd is enabled in the current BSS */
static int
wlconf_get_wbd_slave_mode(char *ifname)
{
	char ifnames[64], name[IFNAMSIZ], *next = NULL;
	int map_mode = strtol(nvram_safe_get(NVRAM_MAP_MODE), NULL, 0);
	int map_uap = strtol(nvram_safe_get(NVRAM_MAP_UAP), NULL, 0); /* Upstream AP */

	/* If Upstream AP return 0 */
	if (!MAP_IS_DISABLED(map_mode) && map_uap) {
		WLCONF_DBG("MAP mode[%d] Upstream AP[%d]\n", map_mode, map_uap);
		return 0;
	}

	/* Read "wbd_ifnames" NVRAM and get actual ifnames */
	if (wbd_read_actual_ifnames(ifnames, sizeof(ifnames), FALSE) != 0)
		return 0;

	/* Traverse wbd_ifnames for each ifname */
	foreach(name, ifnames, next) {
		/* If the wbd_ifnames matches with the BSS's ifname return 1 */
		if (strncmp(name, ifname, sizeof(name)) == 0) {
			WLCONF_DBG("ifname[%s] found in wbd_ifnames[%s]\n", ifname, ifnames);
			return 1;
		}
	}
	WLCONF_DBG("ifname[%s] not found in wbd_ifnames[%s]\n", ifname, ifnames);

	return 0;
}

/* Check if a STA interface can use specific BSSID to join. If yes return 1 else return 0.
 * Also fill the bssid in the argument
 */
static int
wlconf_wbd_is_bssid_join_possible(char *ifname, char *prefix, struct ether_addr *bssid)
{
	char *nvval;
	char tmp[WLCONF_BUF_LEN_100];

	/* Get the BSSID */
	nvval = nvram_safe_get(strcat_r_s(prefix, "bssid", tmp, sizeof(tmp)));
	if (!nvval || strlen(nvval) < 17 || !ether_atoe(nvval, (unsigned char *)bssid)) {
		WLCONF_DBG("ifname[%s] NVRAM[%s=%s]. No valid BSSID\n", ifname, tmp, nvval);
		return 0;
	}

	return 1;
}

/* Join the STA to a specified BSSID */
static void
wlconf_wbd_join_sta(char *ifname, char *prefix, struct ether_addr *bssid)
{
	int ret;
	wl_join_params_t *join_params = NULL;
	uint join_params_size;
	char *nvval;
	char tmp[WLCONF_BUF_LEN_100];
	BCM_REFERENCE(ret);

	/* allocate the storage */
	join_params_size = WL_JOIN_PARAMS_FIXED_SIZE;
	if ((join_params = malloc(join_params_size)) == NULL) {
		WLCONF_DBG("ifname[%s] Error allocating %d bytes for assoc params\n",
			ifname, join_params_size);
		return;
	}

#pragma GCC diagnostic push
#pragma GCC diagnostic ignored "-Warray-bounds"

	/* Join SSID with assoc params */
	memset(join_params, 0, join_params_size);

	/* Get SSID from NVRAM */
	strcat_r_s(prefix, "ssid", tmp, sizeof(tmp));
	nvval = nvram_safe_get(tmp);
	join_params->ssid.SSID_len = strlen(nvval);
	if (join_params->ssid.SSID_len > sizeof(join_params->ssid.SSID)) {
		join_params->ssid.SSID_len = sizeof(join_params->ssid.SSID);
	}
	strlcpy((char *)join_params->ssid.SSID, nvval, sizeof(join_params->ssid.SSID));

	memcpy(&join_params->params.bssid, bssid, ETHER_ADDR_LEN);
	join_params->params.bssid_cnt = 0;
	join_params->params.chanspec_num = 0;

	WLCONF_DBG("ifname[%s] Joining SSID: %s BSSID:["MACF"]\n", ifname, join_params->ssid.SSID,
		ETHER_TO_MACF(join_params->params.bssid));

#pragma GCC diagnostic pop
	WL_IOCTL(ifname, WLC_SET_SSID, join_params, join_params_size);

	if (join_params) {
		free(join_params);
	}
}
#endif /* BCM_WBD */

/* Setup to Run FIPS test */
void wlconf_fips_setup(char *name)
{
	char tmp[128];

	/* Setup like mlo down is not interface specific, do this once */
	if (!strcmp(name, "wl0")) {
		system("wl mlo_down");
	}

	/* Prepare for FIPS test by disabling features that may result in other rx pkts */
#ifdef BCM_ESCAND
	snprintf(tmp, sizeof(tmp), "es -i %s mode 0", name);
	system(tmp);
#endif /* BCM_ESCAND */

	snprintf(tmp, sizeof(tmp), "wl -i %s bss 0\n", name);
	system(tmp);
	/* Create temp file so that test setup is reverted later in wlssk */
	system("touch /tmp/fips_test_ran");
}

/* Restore the settings that were before FIPS test was run */
int wlconf_fips_cleanup(char *name)
{
	char tmp[128];
	int ret = BCME_OK;

#ifdef BCM_ESCAND
	snprintf(tmp, sizeof(tmp), "es -i %s mode 1", name);
	system(tmp);
#endif /* BCM_ESCAND */
	snprintf(tmp, sizeof(tmp), "wl -i %s bss 1\n", name);
	system(tmp);

	/* Re-enable MLO, call once as mlo_up not interface specific */
	if (!strcmp(name, "wl0")) {
		system("wl mlo_up");
	}
	return ret;
}

#ifdef WL_EAP_FIPS_LOOPBACK
/* Get the FIPS Output and compare with the expected output */
int wlconf_fips_checkoutput(char *name, char *known, int maxlen)
{
	wlc_fips_loopback_t fips;
	int ret = BCME_OK;
	char tmp[192], *str;
	int cnt = 0;

	/* Get the FIPS output, retry once more if not ready */
	do {
		WL_IOVAR_GET(name, "fips_loopback_test", &fips.textbuf.outtext,
				sizeof(fips.textbuf.outtext));
		cnt++;
		if (ret == BCME_OK) {
			int i, nchar;
			char *p = tmp;
			bzero(tmp, sizeof(tmp));

			/* Skip the 32 byte header, format output & compare with known result */
			for (i = 32; i < maxlen; i++) {
				nchar = snprintf(p, 32, "%02x", fips.textbuf.outtext[i]);
				p += nchar;
			}
			if (strcmp(tmp, known)) {
				printf("FIPS: Output mismatch\n");
				printf("Output   = %s\n", tmp);
				printf("Expected = %s\n", known);
				ret = BCME_ERROR;
			} else {
				printf(" FIPS: Output Check passed for %s\n", name);
			}
		} else {
			sleep_ms(1000);
			ret = BCME_ERROR;
		}
	} while (ret != BCME_OK && cnt < 2);

	if (ret == BCME_ERROR) {
		printf("wlconf: FIPS Test Failure for %s Tried %d times\n", name, cnt);
		str = nvram_safe_get("fips_reboot_on_failure");
		if (!strcmp(str, "yes") || !strcmp(str, "Yes") || !strcmp(str, "YES")) {
			printf("wlconf: Rebooting system as per nvram setting...\n");
			system("reboot");
		}
	}
	return ret;
}
#endif /* WL_EAP_FIPS_LOOPBACK */

/* Run FIPS tests necessary for FIPS certification
 * Function Parameter: name - Contains the name of the interface being tested
 */
int wlconf_fips(char *name)
{
#ifdef WL_EAP_FIPS_LOOPBACK
	char tmp[512];
	char key[64];
	char iv[64];
	char aad[64];
	char in[128];
	char known[192];
#endif /* WL_EAP_FIPS_LOOPBACK */
	char *str;
	int ret = BCME_OK;

	str = nvram_safe_get("fips_cmvp");
	if (!strcmp(str, "yes") || !strcmp(str, "Yes") || !strcmp(str, "YES")) {
		int status = 0;

		wlconf_fips_setup(name);

		/* Run CMVP test with canned test vector in WEP block */
		WL_IOVAR_GET(name, "fips_cmvp_test", &status, sizeof(status));
		if (ret == BCME_OK) {
			printf(" wlconf: Passed FIPS CMVP TESTS for %s \n", name);
			ret = BCME_OK;
		} else {
			printf("wlconf: FIPS CMVP Failure for %s\n", name);
			str = nvram_safe_get("fips_reboot_on_failure");
			if (!strcmp(str, "yes") || !strcmp(str, "Yes") || !strcmp(str, "YES")) {
				printf("wlconf: Rebooting system as per nvram setting...\n");
				system("reboot");
			}
			return ret;
		}
	}

#ifdef WL_EAP_FIPS_LOOPBACK
	str = nvram_safe_get("fips_loopback_ccmp");
	/* Run Fips CCMP tests */
	if (!strcmp(str, "yes") || !strcmp(str, "Yes") || !strcmp(str, "YES")) {
		wlconf_fips_setup(name);

		/* Set the Encryption Key */
		snprintf(key, sizeof(key), "0xC0C1C2C3C4C5C6C7C8C9CACBCCCDCECF");
		/* Set the Initiation vector */
		snprintf(iv, sizeof(iv), "0x0100000004030201A0A1A2A3A4A50001");
		/* Set plain text input vector */
		snprintf(in, sizeof(in), "0x08090A0B0C0D0E0F101112131415161718191A1B1C1D1E1F");
		/* Set expected Encrypted output inclluding MIC */
		snprintf(known, sizeof(known),
				"72c91a36e135f8cf291ca894085c87e3cc15c439c9e43a3ba2609f34371c77ed");

		/* Prepare the CCMP Encrypt command */
		snprintf(tmp, sizeof(tmp), "wl -i %s fips_loopback_test %s %s %d %s %d\n", name,
				key, iv, 24, in, 0);
		printf("wlconf run: %s\n", tmp);
		system(tmp);
		/* Wait for the FIPS test to complete */
		sleep_ms(500);

		/* Check the FIPS output for max length of 64 */
		printf("FIPS: Check CCMP Encrypt Output for %s\n", name);
		ret =  wlconf_fips_checkoutput(name, known, 64);
		if (ret != BCME_OK) {
			return ret;
		}

		/* Prepare the CCMP Decrypt command */
		bzero(tmp, sizeof(tmp));
		/* Set Encrypted data including MIC as input */
		snprintf(in, sizeof(in),
			"0x72c91a36e135f8cf291ca894085c87e3cc15c439c9e43a3ba2609f34371c77ed");
		/* Set plain text including MIC as expected output */
		snprintf(known, sizeof(known),
				"08090a0b0c0d0e0f101112131415161718191a1b1c1d1e1fa2609f34371c77ed");
		snprintf(tmp, sizeof(tmp), "wl -i %s fips_loopback_test %s %s %d %s %d\n", name,
				key, iv, 32, in, 1);
		printf("wlconf run: %s\n", tmp);
		system(tmp);
		sleep_ms(500);

		/* Check the FIPS output for max length of 64 */
		printf("FIPS: Check CCMP Decrypt Output for %s\n", name);
		ret =  wlconf_fips_checkoutput(name, known, 64);
		if (ret != BCME_OK) {
			return ret;
		}
	}

	/* Run GCMP tests */
	str = nvram_safe_get("fips_loopback_gcmp");
	if (!strcmp(str, "yes") || !strcmp(str, "Yes") || !strcmp(str, "YES")) {
		wlconf_fips_setup(name);
		/* Run Fips Encrypt test */
		bzero(tmp, sizeof(tmp));
		/* Set the Encryption Key */
		snprintf(key, sizeof(key), "0xc97c1f67ce371185514a8a19f2bdd52f");
		/* Set the Initiation vector */
		snprintf(iv, sizeof(iv), "0x5030f184440800895f5f2b08");
		/* Set plain text input vector */
		snprintf(in, sizeof(in),
			"0x000102030405060708090a0b0c0d0e0f101112131415161718191a1b1c1d1e1f2"
			"021222324252627");
		/* Set aad */
		snprintf(aad, sizeof(aad), "0x08400fd2e128a57c5030f18444085030f18444080000");
		/* Set expected Encrypted output including MIC */
		snprintf(known, sizeof(known),
			"60e9700cc4d40ac6d288b201c38f5bf08b807442640a1596e5dbdad41d1f3623f4"
			"5d7a12db7afb235ab3c9055ca0a5da5878d88f3ebb2710");
		/* Prepare the FIPS command */
		snprintf(tmp, sizeof(tmp), "wl -i %s fips_loopback_test %s %s %d %s %d %d %s\n",
			name, key, iv, 40, in, 2, 22, aad);
		/* Run the FIPS command */
		system(tmp);
		/* Wait for the FIPS test to complete */
		sleep_ms(1000);

		/* Check the FIPS output for max length of 64 */
		printf("FIPS: Check GCMP Encrypt Output for %s\n", name);
		ret =  wlconf_fips_checkoutput(name, known, 88);
		if (ret != BCME_OK) {
			return ret;
		}

		/* Prepare the GCMP Decrypt command */
		bzero(tmp, sizeof(tmp));
		/* Set Encrypted text input vector */
		snprintf(in, sizeof(in),
			"0x60e9700cc4d40ac6d288b201c38f5bf08b807442640a1596e5dbdad41d1f3623f"
			"45d7a12db7afb235ab3c9055ca0a5da5878d88f3ebb2710");
		/* Set expected Decrypted output including MIC */
		snprintf(known, sizeof(known),
			"000102030405060708090a0b0c0d0e0f101112131415161718191a1b1c1d1e1f20"
			"212223242526275ab3c9055ca0a5da5878d88f3ebb2710");
		/* Prepare the FIPS command */
		snprintf(tmp, sizeof(tmp), "wl -i %s fips_loopback_test %s %s %d %s %d %d %s\n",
			name, key, iv, 56, in, 3, 22, aad);
		/* Run the FIPS command */
		system(tmp);
		/* Wait for the FIPS test to complete */
		sleep_ms(1000);

		/* Check the FIPS output for max length of 88 */
		printf("FIPS: Check GCMP Decrypt Output for %s\n", name);
		ret = wlconf_fips_checkoutput(name, known, 88);
	}
#endif /* WL_EAP_FIPS_LOOPBACK */
	return ret;
}

#ifdef WLHOSTFBT

extern void fbt_restore_defaults(char *in_prefix, bool uap_deinit_fbt);

/* WBD related NVRAMs which are required for FBT */
#define NVRAM_WBD_FBT		"wbd_fbt"

/* FBT related NVRAMs */
#define NVRAM_FBT_ENABLED	"fbt"
#define NVRAM_FBT_MDID		"fbt_mdid"
#define NVRAM_FBT_OVERDS	"fbtoverds"
#define NVRAM_FBT_REASSOC_TIME	"fbt_reassoc_time"
#define NVRAM_FBT_AP		"fbt_ap"
#define NVRAM_FBT_R0KH_ID	"r0kh_id"
#define NVRAM_FBT_R1KH_ID	"r1kh_id"

/* FBT Related IOVAR Names */
#define WLCONF_IOVAR_FBT		"fbt"
#define WLCONF_IOVAR_FBT_MDID		"fbt_mdid"
#define WLCONF_IOVAR_FBT_OVERDS		"fbtoverds"
#define WLCONF_IOVAR_FBT_R0KHID		"fbt_r0kh_id"
#define WLCONF_IOVAR_FBT_R1KHID		"fbt_r1kh_id"
#define WLCONF_IOVAR_FBT_REASSOC_TIME	"fbt_reassoc_time"
#define WLCONF_IOVAR_FBT_AP		"fbt_ap"

/* Configure the FBT based on NVRAMs */
static int
wlconf_set_fbt(struct bsscfg_list *bclist)
{
	int i, nvval, ret, map_mode = 0, wbd_fbt = 0, fbt = 0;
	struct bsscfg_info *bsscfg = NULL;
	char tmp[WLCONF_BUF_LEN_100];
	char *strnvval = NULL;
	struct ether_addr ea;
	bool uap_deinit_fbt = TRUE;

#ifdef MULTIAP
	/* Get multiap_mode, wbd_fbt and FBT NVRAM */
	map_mode = (int)strtol(nvram_safe_get(NVRAM_MAP_MODE), NULL, 0);
#endif	/* MULTIAP */

	for (i = 0; i < bclist->count; i++) {
		bsscfg = &bclist->bsscfgs[i];
		strnvval = nvram_safe_get(strcat_r_s(bsscfg->prefix, "akm", tmp,
			sizeof(tmp)));
		wbd_fbt = atoi(nvram_safe_get(strcat_r_s(bsscfg->prefix, NVRAM_WBD_FBT, tmp,
			sizeof(tmp))));
		fbt = atoi(nvram_safe_get(strcat_r_s(bsscfg->prefix, NVRAM_FBT_ENABLED, tmp,
			sizeof(tmp))));
		WLCONF_DBG("i[%d] name[%s] prefix[%s] map_mode[%d] wbd_fbt[%d] fbt[%d] "
			"akm[%s]\n", i, bsscfg->ifname, bsscfg->prefix, map_mode,
			wbd_fbt, fbt, strnvval);

		/* If fbt is not enabled or wbd_mode is not enabled, then FBT is disabled */
		if (fbt <= 0) {
			/* If WBD is disabled, then check whether FBT is enabled by WBD or not */
			if (map_mode <= 0) {
				/* Restore all the FBT NVRAMs */
				fbt_restore_defaults(bsscfg->prefix, uap_deinit_fbt);
				uap_deinit_fbt = FALSE;
				WLCONF_DBG("MAP Disabled. Unset FBT NVRAMs.\n");
			} else if (wbd_fbt == 0) {
				WLCONF_DBG("MAP Enabled. WBD_FBT Disabled. Keep FBT NVRAMs as.\n");
			} else {
				/* FBT is enabled from WBD */
				fbt = 1;
				WLCONF_DBG("MAP Enabled. WBD_FBT Enabled.\n");
			}
		}

		/* If akm don't contains psk2ft or saeft : Skip Setting FBT IOVARs */
		if ((find_in_list(strnvval, "psk2ft") == NULL) &&
			(find_in_list(strnvval, "saeft") == NULL)) {
			WLCONF_DBG("akm[%s] don't have psk2ft OR saeft. "
				"Skip Setting FBT IOVAR.\n", strnvval);
			continue;
		}

		/* Set FBT wl command */
		WL_IOVAR_SETINT(bsscfg->ifname, WLCONF_IOVAR_FBT, fbt);
		if (ret != 0) {
			WLCONF_DBG("FBT Set Failed. Skip Setting Other FBT IOVARs.\n");
			continue;
		}

		/* If FBT is disabled continue */
		if (fbt <= 0) {
			WLCONF_DBG("FBT OR MAP Disabled. Skip Setting Other FBT IOVARs.\n");
			continue;
		}

		/* Read fbtoverds NVRAM and set wl */
		nvval = atoi(nvram_safe_get(strcat_r_s(bsscfg->prefix, NVRAM_FBT_OVERDS, tmp,
			sizeof(tmp))));
		WL_IOVAR_SETINT(bsscfg->ifname, WLCONF_IOVAR_FBT_OVERDS, nvval);

		/* Read MDID NVRAM and set wl */
		nvval = atoi(nvram_safe_get(strcat_r_s(bsscfg->prefix, NVRAM_FBT_MDID, tmp,
			sizeof(tmp))));
		WL_IOVAR_SETINT(bsscfg->ifname, WLCONF_IOVAR_FBT_MDID, nvval);

		/* Read r0khid NVRAM and set wl */
		strnvval = nvram_safe_get(strcat_r_s(bsscfg->prefix, NVRAM_FBT_R0KH_ID, tmp,
			sizeof(tmp)));
		if (strlen(strnvval)) {
			WL_IOVAR_SET(bsscfg->ifname, WLCONF_IOVAR_FBT_R0KHID, strnvval,
				strlen(strnvval));
		}

		/* Set R1KHID as BSSID */
		strnvval = nvram_safe_get(strcat_r_s(bsscfg->prefix, NVRAM_FBT_R1KH_ID, tmp,
			sizeof(tmp)));
		if (strlen(strnvval)) {
			ether_atoe(strnvval, &ea.octet[0]);
			WL_IOVAR_SET(bsscfg->ifname, WLCONF_IOVAR_FBT_R1KHID, &ea, sizeof(ea));
		}

		/* Read fbt reassoc time NVRAM and set wl */
		nvval = atoi(nvram_safe_get(strcat_r_s(bsscfg->prefix, NVRAM_FBT_REASSOC_TIME, tmp,
			sizeof(tmp))));
		WL_IOVAR_SETINT(bsscfg->ifname, WLCONF_IOVAR_FBT_REASSOC_TIME, nvval);

		/* Read fbt ap NVRAM and set wl */
		nvval = atoi(nvram_safe_get(strcat_r_s(bsscfg->prefix, NVRAM_FBT_AP, tmp,
			sizeof(tmp))));
		WL_IOVAR_SETINT(bsscfg->ifname, WLCONF_IOVAR_FBT_AP, nvval);
	}
	if (uap_deinit_fbt == FALSE) {
		/* indicates FBT NVRAMs were restored to defaults */
		nvram_commit();
	}
	return 1;
}
#endif /* WLHOSTFBT */

/* The following defines are copied from wlc_txbf.h */
#define TXBF_SU_BFR_CAP		0x01
#define TXBF_MU_BFR_CAP		0x02
#define TXBF_HE_SU_BFR_CAP	0x04
#define TXBF_HE_MU_BFR_CAP	0x08
#define TXBF_HE_CQI_BFR_CAP	0x10
#define TXBF_EHT_SU_BFR_CAP	0x20
#define TXBF_EHT_MU_BFR_CAP	0x40
#define TXBF_EHT_CQI_BFR_CAP	0x80

#define TXBF_SU_MU_BFR_CAP	(TXBF_SU_BFR_CAP | TXBF_MU_BFR_CAP) /* 0x03 */
#define TXBF_HE_SU_MU_BFR_CAP	(TXBF_HE_SU_BFR_CAP | TXBF_HE_MU_BFR_CAP) /* 0x0c */
#define TXBF_EHT_SU_MU_BFR_CAP	(TXBF_EHT_SU_BFR_CAP | TXBF_EHT_MU_BFR_CAP)

#define TXBF_SU_BFE_CAP		0x01
#define TXBF_MU_BFE_CAP		0x02
#define TXBF_HE_SU_BFE_CAP	0x04
#define TXBF_HE_MU_BFE_CAP	0x08
#define TXBF_HE_CQI_BFE_CAP	0x10
#define TXBF_EHT_SU_BFE_CAP	0x20
#define TXBF_EHT_MU_BFE_CAP	0x40
#define TXBF_EHT_CQI_BFE_CAP	0x80

#define TXBF_SU_MU_BFE_CAP	(TXBF_SU_BFE_CAP | TXBF_MU_BFE_CAP) /* 0x03 */
#define TXBF_HE_SU_MU_BFE_CAP	(TXBF_HE_SU_BFE_CAP | TXBF_HE_MU_BFE_CAP) /* 0x0c */
#define TXBF_EHT_SU_MU_BFE_CAP	(TXBF_EHT_SU_BFE_CAP | TXBF_EHT_MU_BFE_CAP)

/* The following define is copied from wlc_pub.h */
#define MU_FEATURES_OFF		0
#define MU_FEATURES_MUTX	(1 << 0)
#define SYS_REBOOT		system("reboot\n")
static int wlconf_overwrite_txbf_cap_nvram(char *name, char *prefix);
static int
wlconf_configure_defaults(char *name, char *prefix, int unit)
{
	int bandtype;
	char tmp[WLCONF_BUF_LEN_100];
	int ret;
	bool cap_11ax;
	bool cap_11be = 0, cap_mlo = 0;
	int max_no_vifs = 0;
	int sta;
	char *str, *next;
	struct bsscfg_list *bclist;
	char cap[WLC_IOCTL_SMLEN];
	char caps[WLC_IOCTL_MEDLEN];

	BCM_REFERENCE(ret);

	//inititalize the required control variables
	if (wl_iovar_get(name, "cap", (void *)caps, sizeof(caps)))
		return -1;

	foreach(cap, caps, next) {
		if (!strncmp(cap, "11ax", sizeof(cap)))
			cap_11ax = 1;
		else if (!strncmp(cap, "11be", sizeof(cap)))
			cap_11be = 1;
		else if (!strncmp(cap, "mbss16", sizeof(cap)))
			max_no_vifs = 16;
		else if (!strncmp(cap, "mbss8", sizeof(cap)))
			max_no_vifs = 8;
		else if (!strncmp(cap, "mbss4", sizeof(cap)))
			max_no_vifs = 4;
		else if (!strncmp(cap, "mlo", sizeof(cap)))
			cap_mlo = 1;
	}
	/* Get the list of BSS Configs */
	bclist = wlconf_get_bsscfgs(name, prefix);
	if (bclist == NULL) {
		return 0;
	}
	str = nvram_safe_get(strcat_r_s(prefix, "mode", tmp, sizeof(tmp)));
	sta = (!strncmp(str, "sta", sizeof("sta")) && bclist->count == 1);

	/* all necessary nvram adjustment beyond on defaults will be here */
	if (cap_11ax || cap_11be) {
		wlconf_overwrite_txbf_cap_nvram(name, prefix);
	}

	if (cap_11be) {
		(void) strcat_r_s(prefix, "eht_features", tmp, sizeof(tmp));
		nvram_set(tmp, "-1");
	}

	wlconf_set_current_txparam_into_nvram(name, prefix);
	wlconf_set_current_phytype_nband_into_nvram(name, prefix);

	if (cap_11be && cap_mlo) {
		wlconf_configure_securities(name, prefix, unit, max_no_vifs);
	} else {
		wlconf_configure_6g_securities(name, prefix, unit, max_no_vifs);
	}
	/* Clear country_code and country_rev. Default values will be
	 * obtained from driver and set later in this function
	 */
	(void) strcat_r_s(prefix, "country_code", tmp, sizeof(tmp));
	nvram_set(tmp, "");
	(void) strcat_r_s(prefix, "country_rev", tmp, sizeof(tmp));
	nvram_set(tmp, "");

	/* For debug_monitor application */
	if (nvram_get("watchdog") == NULL)
		nvram_set("watchdog", "4000");

	/* For rxchain_pwrsave. Default value of rxchain_pwrsave_stas_assoc_check is 1
	 * This wouldnt allow driver to enter rxchain_pwrsave when STAs are associated.
	 */

	/* TBD: Add any restore default nvram settings for mlo here
	 * Read any controlling nvram value if required
	 */
	/* Configure upr/fd if this is not a pure STA */
	if (!sta) {
		WL_GETINT(name, WLC_GET_BAND, &bandtype);
		wlconf_configure_upr_and_fd(name, prefix, bandtype, bclist);
	}
	// set airiq related nvram default
	wlconf_configure_airiq(name, prefix, unit);
	/* To prevent that power-cycled causes the corresponding nvrams lost */
	nvram_commit();
	if (bclist) {
		free(bclist);
		bclist = NULL;
	}
	return 0;
}

static int
wlconf_overwrite_txbf_cap_nvram(char *name, char *prefix)
{
	char tmp[WLCONF_BUF_LEN_100];
	char val[80];
	int ret;
	wlc_rev_info_t revinfo;

	WL_IOCTL(name, WLC_GET_REVINFO, &revinfo, sizeof(revinfo));

	if (ret)
		return ret;

	/* Enable MUTX by default iso AUTO (=switch SU/MU) for 11ax devices
	 * Disable MUTX by default for 43692 and 6705 (the same chipid as 43692)
	 */
	if (revinfo.chipnum == BCM43692_CHIP_ID) {
		snprintf(val, sizeof(val), "%d", MU_FEATURES_OFF);
	} else {
		snprintf(val, sizeof(val), "%d", MU_FEATURES_MUTX);
	}
	nvram_set(strcat_r_s(prefix, "mu_features", tmp, sizeof(tmp)), val);

	return ret;
}

/* This function is used to configure bw_switch_160
 * It returns TRUE only if either configured fixed chanspec is 160Mhz
 * Or configured BWcap is 160Mhz. Returns FALSE otherwise.
 */
static bool
wlconf_is_160(chanspec_t chanspec, uint8 bw_cap)
{
	if (chanspec) { /* Fixed channel case */
		return CHSPEC_IS160(chanspec);
	} else { /* Auto channel case */
		return (bw_cap == WLC_BW_CAP_160MHZ);
	}
	return FALSE;
}

static void
wlconf_restore_fc_setting(int unit)
{
	char cmd[50], path[50];
	int del = 0, rc = 1,  i = 0;
	snprintf(path, sizeof(path), "/tmp/wet_toggle%d.txt", unit);
	if (!access(path, F_OK)) {
		snprintf(cmd, sizeof(cmd), "rm -rf /tmp/wet_toggle%d.txt", unit);
		system(cmd);
		del = 1;
	}
	for( i = 0; i < WL_MAX_RADIO; i++) { /* MAX WL IFS */
		snprintf(path, sizeof(path), "/tmp/wet_toggle%d.txt", i);
		rc &= access(path, F_OK);
	}

	if (rc && del) { /* No radio using WET mode */
		eval("fcctl", "disable");
		eval("fcctl", "flush");
		eval("fcctl", "config", "--accel-mode", "1"); /* 0:L3, 1:L2+L3 */
		eval("fcctl", "enable");
		eval("fcctl", "status");
	}
}

#if !defined(__CONFIG_STBAP__)
static void
wlconf_auto_configure_mlo_nvram(void)
{
	char iter[20];
	uint iter_count = 0;
	char *knext, *knvram = NULL;
	char tmp[WLCONF_BUF_LEN_100];
	char prefix[PREFIX_LEN], name[PREFIX_LEN];
#ifdef WL_NEW_NVRAM_MLD_CONFIG
	char nv_buf[NVRAM_MAX_VALUE_LEN] = {0};
#endif /* WL_NEW_NVRAM_MLD_CONFIG */

	knvram = nvram_kget("wl_mlo_config");
	if (!knvram) {
		WLCONF_DBG("wl_mlo_config doesnt exist : nothing to do!!\n");
		return;
	}

	WLCONF_DBG("Generating nvram default for MLO\n");

	foreach(iter, knvram, knext) {
		int kval = strtol(iter, NULL, 0);
		if (kval == -1) {
			iter_count++;
			continue;
		}
		snprintf(prefix, sizeof(prefix), "wl%d_", iter_count);
		snprintf(name, sizeof(name), "wl%d", iter_count);

		if (wl_probe(name))
			continue;

#ifdef WL_NEW_NVRAM_MLD_CONFIG
		add_to_list(name, nv_buf, sizeof(nv_buf));
#else
		nvram_set(strcat_r_s(prefix, "mld_unit", tmp, sizeof(tmp)), "0");
#endif /* WL_NEW_NVRAM_MLD_CONFIG */
		nvram_set(strcat_r_s(prefix, "ssid", tmp, sizeof(tmp)), "BrcmAP0");
		iter_count++;
	}

#ifdef WL_NEW_NVRAM_MLD_CONFIG
	nvram_set("mld0_ifnames", nv_buf);
#endif /* WL_NEW_NVRAM_MLD_CONFIG */

	//program the nvram
	nvram_commit();
}

static int
wlconf_auto_configure_mlo_knvram(void)
{
	const char *config = "wl_mlo_config";
	char *knvram = nvram_kget(config);
	int i, j, ret;
	char tmp[100], prefix[PREFIX_LEN], name[PREFIX_LEN], buf[100];
	struct link {
		uint8 idx;
		uint8 priority;
		int8 link_id;
	} links[WL_MAX_RADIO], tmp_link;
	struct link *smallest, *next;
	int available_interfaces = 0;

	BCM_REFERENCE(ret);

	if (knvram) {
		WLCONF_DBG("wl_mlo_config is already present:%s nothing to do!!\n", knvram);
		return FALSE;
	}
	WLCONF_DBG("Generating default knvram wl_mlo_config\n");

	for (i = 0; i < WL_MAX_RADIO; i++) {
		/*
		 * initialization of variables and set nvram values
		 */
		links[i].idx = i;
		links[i].priority = 255;
		links[i].link_id = 255;
	}
	for (i = 0; i < WL_MAX_MLO_LINKS; i++) {
		/*
		 * Find capable interfaces and set mld_unit and nband values
		 */
		char cap[WLC_IOCTL_SMLEN];
		char caps[WLC_IOCTL_MEDLEN];
		char *nextstr;
		bool cap_mlo = FALSE;
		int band;

		snprintf(prefix, sizeof(prefix), "wl%d_", i);
		snprintf(name, sizeof(name), "wl%d", i);
		if (wl_probe(name))
			continue;
		if (wl_iovar_get(name, "cap", (void *)caps, sizeof(caps)))
			continue;
		foreach(cap, caps, nextstr) {
			if (!strncmp(cap, "mlo", sizeof(cap))) {
				cap_mlo = TRUE;
				break;
			}
		}
		if (!cap_mlo)
			continue;

		wlconf_set_current_phytype_nband_into_nvram(name, prefix);
		WL_GETINT(name, WLC_GET_BAND, &band);
		if (band == WLC_BAND_6G) {
			links[i].priority = BAND_PRIORITY_6G;
		} else if (band == WLC_BAND_5G) {
			links[i].priority = BAND_PRIORITY_5G;
		} else if (band == WLC_BAND_2G) {
			links[i].priority = BAND_PRIORITY_2G;
		} else {
			links[i].priority = PRIORITY_INVALID;
		}
#ifdef __CONFIG_DHDAP__
		/* Check if interface uses NIC adapter
		 * dhd_probe() returns 0 for dhd adapter else 1
		 */
		if (dhd_probe(name) != 0)
#endif /* __CONFIG_DHDAP__ */
		{
			links[i].priority |= IS_NIC_PRIORITY_FLAG_BIT;
		}
	}
	/*
	 * Sort the interfaces according to priority.
	 * This removes disabled interfaces and finds mlo_capable interfaces
	 */
	for (i = 0; i < WL_MAX_RADIO; i++) {
		smallest = &links[i];
		for (j = (i+1); j < WL_MAX_RADIO; j++) {
			next = &links[j];
			if (smallest->priority > next->priority) {
				tmp_link = *smallest;
				*smallest = *next;
				*next = tmp_link;
			}
		}
	}
	/*
	 * link_id allocation in sequence for above logic
	 */
	for (i = 0; i < WL_MAX_RADIO; i++) {
		if (links[i].priority !=  PRIORITY_INVALID) {
			links[i].link_id = i;
			available_interfaces++;
		} else {
			links[i].link_id = -1;
		}
	}
	/*
	 * Generate the mlo_config string for knvram
	 */
	if (available_interfaces <= 1) {
		WLCONF_DBG("NO wl_mlo_config settings for num_intfs:%d\n", available_interfaces);
		return FALSE;
	}
	buf[0] = 0; //initialize the string
	for (i = 0; i < WL_MAX_RADIO; i++) {
		for (j = 0; j < WL_MAX_RADIO; j++) {
			if (i == links[j].idx) {
				snprintf(tmp, sizeof(tmp), "%d ", links[j].link_id);
				add_to_list(tmp, buf, sizeof(buf));
				break;
			}
		}
	}
	WLCONF_DBG("GENRERATED wl_mlo_config is %s\n", buf);

	nvram_kset(config, buf);
	nvram_kcommit();

	WLCONF_DBG("Request REBOOT from wlconf to update wl_mlo_config %s\n", buf);
	return TRUE;
}

#endif /* !__CONFIG_STBAP__ */

#ifdef WL_EAP_AP
static void
wlconf_auto_configure_pcap_nvram(int unit)
{
	char tmp[100];
	char prefix[PREFIX_LEN], name[PREFIX_LEN];

	WLCONF_DBG("Generating pcap default nvram settings for radio wl%d\n", unit);
	bzero(prefix, sizeof(prefix));
	bzero(name, sizeof(name));

	snprintf(prefix, sizeof(prefix), "wl%d_", unit);
	snprintf(name, sizeof(name), "wl%d", unit);
	if (wl_probe(name))
		return;

	bzero(name,  sizeof(name));
	snprintf(name, sizeof(name), "0x%x", WLC_PCAP_CONFIG_DEFAULT);
	nvram_set(strcat_r(prefix, "pcap_config", tmp), name);

	bzero(name, sizeof(name));
	snprintf(name, sizeof(name), "%d", WLC_PCAP_MAXLEN_DEFAULT);
	nvram_set(strcat_r(prefix, "pcap_maxlen", tmp), name);

	//program the nvram
	nvram_commit();
}

#endif /* WL_EAP_AP */

#if defined(RDKB) || defined(BCA_CPEROUTER_RDK)
static int
wlconf_is_multi_link_allowed(void)
{
	int has_be, is_map;
	int radio_iter;
	char tmp[100], prefix[PREFIX_LEN], name[PREFIX_LEN], *oper_stands;
	int ret, num_mlo_links = 0;

	for (radio_iter = 0; radio_iter < WL_MAX_RADIO; radio_iter++) {
		int link_id;
		snprintf(prefix, sizeof(prefix), "wl%d_", radio_iter);
		snprintf(name, sizeof(name), "wl%d", radio_iter);

		if ((ret = wl_probe(name)))
			continue;

		/* set has_be when 11be is included in oper_stands */
		has_be = 0;
	        is_map = 0;
		oper_stands = nvram_safe_get(strcat_r(prefix, "oper_stands", tmp));
	        if (strstr(oper_stands, "be"))
			has_be = 1;

		WL_IOVAR_GETINT(name, "mlo_unit", &link_id);
		if (!ret && (link_id == 0)) {
			is_map = 1;
		}

		/* 11be must be enabled for MAP, if not, it can not handle MLO */
		if (!has_be && is_map) {
			return 0;
		}

		if (!ret && (link_id != -1))
			num_mlo_links++;
	}

	/* return 1 only when MLO is enabled */
	return (num_mlo_links > 0);
}
#endif /* RDKB || BCA_CPEROUTER_RDK */

static int
wlconf_configure_mlo(void)
{
	struct bsscfg_info *bsscfg = NULL;
	char tmp[WLCONF_BUF_LEN_100], prefix[PREFIX_LEN], name[PREFIX_LEN], *val;
	int value = 0;
	int mld_unit = 0, ret = 0;
	int radio_iter, bss_iter, link_iter, mld_iter;
	char mld_nlink[WL_MAXBSSCFG] = {0};
	struct bsscfg_list *bclist = NULL;
	char mld_addr[ETHER_ADDR_LEN * WL_MAXMLDUNIT] = { 0 };
	bool set_mld_addr = FALSE;
	char iobuff[WLC_IOCTL_MEDLEN];
	uint8 mybuf[64];
	wl_mlo_t2l_map_iov_t *tid_map;
	wl_mlo_t2l_map_t link_tid_map[MAX_MLO_LINKS];
	uint32 tid_map_size = 0;
	uint8 *rem = mybuf;
	uint16 rem_len = sizeof(mybuf);
	char *iovar = "mlo";
	int bss_mlo_mode = 0;
	uint16 offset = 0;
	wl_mlo_tid_map_cfg_t tidmapcfg;
#if defined(RDKB) || defined(BCA_CPEROUTER_RDK)
	char *oper_stands;
	int has_be, disable_multi_link;

	disable_multi_link = wlconf_is_multi_link_allowed() ? 0 : 1;
#endif /* defined(RDKB) || defined(BCA_CPEROUTER_RDK) */

	/* Set mld unit for each bsscfg and calculate number of radios
	 * for each mlds
	 */
	for (radio_iter = 0; radio_iter < WL_MAX_RADIO; radio_iter++) {
		int link_id;
		snprintf(prefix, sizeof(prefix), "wl%d_", radio_iter);
		snprintf(name, sizeof(name), "wl%d", radio_iter);

		if (wl_probe(name))
			continue;

		if (wlconf_is_cap_set(name, "mlo") == FALSE)
			continue;

#if defined(RDKB) || defined(BCA_CPEROUTER_RDK)
	        /* set has_be when 11be is included in oper_stands */
		has_be = 0;
		oper_stands = nvram_safe_get(strcat_r(prefix, "oper_stands", tmp));
		if (strstr(oper_stands, "be"))
			has_be = 1;
#endif /* RDKB || BCA_CPEROUTER_RDK */

		if (!(bclist = wlconf_get_bsscfgs(name, prefix)))
			return -1;
		for (bss_iter = 0; bss_iter < bclist->count; bss_iter++) {
			bsscfg = &bclist->bsscfgs[bss_iter];
#if defined(RDKB) || defined(BCA_CPEROUTER_RDK)
			bss_mlo_mode = -1;
#else
			bss_mlo_mode = 1;
#endif /* RDKB || BCA_CPEROUTER_RDK */
			strcat_r_s(bsscfg->prefix, "bss_mlo_mode", tmp, sizeof(tmp));
			val = nvram_safe_get(tmp);
			if (strcmp(val, "")) {
				bss_mlo_mode = atoi(val);
			}
#if defined(RDKB) || defined(BCA_CPEROUTER_RDK)
			if (bss_mlo_mode == -1)
				bss_mlo_mode = (has_be && !disable_multi_link) ? 1 : 0;
			else
				bss_mlo_mode = (!has_be || disable_multi_link)? 0 : bss_mlo_mode;
#endif /* RDKB || BCA_CPEROUTER_RDK */
			if ((bss_mlo_mode == 0) || (bss_mlo_mode == 1)) {
				WL_BSSIOVAR_SETINT(bsscfg->ifname, "bss_mlo_mode",
					bsscfg->idx, bss_mlo_mode);
			}
		}
		WL_IOVAR_GETINT(name, "mlo_unit", &link_id);
		if (ret || (link_id == -1)) {
			/* Both mld_unit and link_id are needed to participate
			 * in MLD
			 */
			if (bclist) {
				free(bclist);
				bclist = NULL;
			}
			continue;
		}

		for (bss_iter = 0; bss_iter < bclist->count; bss_iter++) {
			bsscfg = &bclist->bsscfgs[bss_iter];
			strcat_r_s(bsscfg->prefix, "mld_unit", tmp, sizeof(tmp));
			val = nvram_safe_get(tmp);

			if (strcmp(val, "")) {
				mld_unit = atoi(val);

				val = nvram_safe_get(strcat_r(bsscfg->prefix, "eht_bssehtmode",
						tmp));
				if (val[0] != '\0' && atoi(val) == 0) {
					mld_unit = -1;
				}
#if defined(RDKB) || defined(BCA_CPEROUTER_RDK)
				/* Set mld_unit to -1 when 11be is not supported oper_stands */
				if (!has_be || disable_multi_link)
					mld_unit = -1;
#endif /* RDKB || BCA_CPEROUTER_RDK */
				/* max 3 (0, 1, 2) mld allowed in one platform */
				/* -1 is also accepted */
				if ((mld_unit >= WL_MAXMLDUNIT) || (mld_unit < -1)) {
					continue;
				}
				printf("wlconfig(%s): mlo unit %d for bsscfg%d (%s)\n",
					name, mld_unit, bsscfg->idx, bsscfg->ifname);
				WL_BSSIOVAR_SETINT(bsscfg->ifname, "mld_unit",
					bsscfg->idx, mld_unit);
				if (mld_unit >= 0) {
					mld_nlink[mld_unit]++;
				}
			} else {
				WL_BSSIOVAR_SETINT(bsscfg->ifname, "mld_unit",
					bsscfg->idx, -1);
			}

			strcat_r_s(bsscfg->prefix, "forced_inactive", tmp, sizeof(tmp));
			val = nvram_safe_get(tmp);
			value = atoi(val);
			WL_BSSIOVAR_SETINT(bsscfg->ifname, "forced_inactive", bsscfg->idx, value);
		}
		free(bclist);
	}

	/* Read mld mac */
	for (mld_iter = 0; mld_iter < WL_MAXMLDUNIT; mld_iter++) {
		sprintf(tmp, "mld%d_macaddr", mld_iter);
		val = nvram_safe_get(tmp);

		if (strcmp(val, "")) {
			ether_atoe((char *)val,
				(unsigned char *)&mld_addr[mld_iter * ETHER_ADDR_LEN]);
			set_mld_addr = TRUE;
		}
	}

	/* Set number of radios for each mlds */
	for (radio_iter = 0; radio_iter < WL_MAX_RADIO; radio_iter++) {
		int link_id;
		snprintf(prefix, sizeof(prefix), "wl%d_", radio_iter);
		snprintf(name, sizeof(name), "wl%d", radio_iter);

		if (wl_probe(name))
			continue;

		if (wlconf_is_cap_set(name, "mlo") == FALSE)
			continue;

		if (!(bclist = wlconf_get_bsscfgs(name, prefix)))
			return -1;

		WL_IOVAR_GETINT(name, "mlo_unit", &link_id);
		if (ret) {
			/* Driver doens't support mlo.
			 * Can we really be there ?
			 */
			if (bclist) {
				free(bclist);
				bclist = NULL;
			}
			continue;
		}

		for (bss_iter = 0; bss_iter < bclist->count; bss_iter++) {
			bsscfg = &bclist->bsscfgs[bss_iter];
			strcat_r_s(bsscfg->prefix, "mld_unit", tmp, sizeof(tmp));
			val = nvram_safe_get(tmp);

			if (strcmp(val, "")) {
				uint mld_nlinks = 0;
				mld_unit = atoi(val);

				/* max 3 (0, 1, 2) mld allowed in one platform */
				/* -1 is also accepted */
				if ((mld_unit >= WL_MAXMLDUNIT) || (mld_unit < -1)) {
					continue;
				}
				if (mld_unit >= 0) {
					mld_nlinks = mld_nlink[mld_unit];
				}

				WL_BSSIOVAR_SETINT(bsscfg->ifname, "mld_nlinks",
						bsscfg->idx, mld_nlinks);
			}
		}
		free(bclist);
		if (set_mld_addr) {
			WL_IOVAR_SET(name, "mld_macaddr", mld_addr, sizeof(mld_addr));
		}
	}

	for (radio_iter = 0; radio_iter < WL_MAX_RADIO; radio_iter++) {
		int link_id;

		snprintf(prefix, sizeof(prefix), "wl%d_", radio_iter);
		snprintf(name, sizeof(name), "wl%d", radio_iter);
		if (wl_probe(name))
			continue;

		if (wlconf_is_cap_set(name, "mlo") == FALSE)
			continue;

		WL_IOVAR_GETINT(name, "mlo_unit", &link_id);
		if (ret || (link_id == -1)) {
			/* Both mld_unit and link_id are needed to participate
			 * in MLD
			 */
			continue;
		}

		val = nvram_safe_get(strcat_r_s(prefix, "mlo_critical_flag_enab", tmp,
			sizeof(tmp)));
		if (strcmp(val, "")) {
			WL_MLOIOVAR_SETINT(name, "mlo", "critical_flag_enab", atoi(val));
		}

		val = nvram_safe_get(strcat_r_s(prefix, "mlo_emlsr", tmp,
			sizeof(tmp)));
		if (strcmp(val, "")) {
			WL_MLOIOVAR_SETINT(name, "mlo", "emlsr", atoi(val));
		}

		val = nvram_safe_get(strcat_r_s(prefix, "mlo_emlmr", tmp,
			sizeof(tmp)));
		if (strcmp(val, "")) {
			WL_MLOIOVAR_SETINT(name, "mlo", "emlmr", atoi(val));
		}
		val = nvram_safe_get(strcat_r_s(prefix, "mlo_mlsr", tmp,
			sizeof(tmp)));
		if (strcmp(val, "")) {
			WL_MLOIOVAR_SETINT(name, "mlo", "mlsr", atoi(val));
		}

		val = nvram_safe_get(strcat_r_s(prefix, "mlo_one_link_emlsr", tmp,
			sizeof(tmp)));
		if (strcmp(val, "")) {
			WL_MLOIOVAR_SETINT(name, "mlo", "one_link_emlsr", atoi(val));
		}

		val = nvram_safe_get(strcat_r_s(prefix, "mlo_recm_max_sim_links", tmp,
			sizeof(tmp)));
		if (strcmp(val, "")) {
			WL_MLOIOVAR_SETINT(name, "mlo", "recm_max_sim_links", atoi(val));
		}

		val = nvram_safe_get(strcat_r_s(prefix, "mlo_emlsr_linkmem_set", tmp,
			sizeof(tmp)));
		if (strcmp(val, "")) {
			WL_IOVAR_SETINT(name, "mlo_emlsr_linkmem_set", atoi(val));
		}

		val = nvram_safe_get(strcat_r_s(prefix, "mlo_tid_map_on_active_link", tmp,
			sizeof(tmp)));
		if (strcmp(val, "")) {
			WL_MLOIOVAR_SETINT(name, "mlo", "tid_map_on_active_link", atoi(val));
		}

		tid_map_size = sizeof(*tid_map) +
			(MAX_MLO_LINKS * sizeof(wl_mlo_t2l_map_t));
		if ((tid_map = malloc(tid_map_size)) == NULL) {
			fprintf(stderr, "ERROR: Failed to alloc tid_to_link_map info\n");
			return -1;
		}
		bzero(tid_map, sizeof(*tid_map));

		value = atoi(nvram_safe_get(strcat_r_s(prefix, "mlo_tidmap_direction", tmp,
			sizeof(tmp))));
		if (value) {
			WL_MLO_TID_MAP_DIR_SET(tid_map, value);
		}

		value = (uint32)strtoul(nvram_safe_get(strcat_r_s(prefix, "mlo_tidmap", tmp,
			sizeof(tmp))), NULL, 16);
		if (value) {
			ret = 0;
			uint8 tid_bitmap;
			uint8 dir = WL_MLO_TID_MAP_DIR_GET(tid_map);

			for (link_iter = 0; link_iter < MAX_MLO_LINKS; link_iter++) {
				tid_bitmap = LINK_TO_TID_MAP(value, link_iter);
				if (EHT_TID_MAP_DIR_BOTH == dir) {
					link_tid_map[link_iter].tid_map[EHT_TID_MAP_DIR_UPLINK] =
						(uint8) tid_bitmap;
					link_tid_map[link_iter].tid_map[EHT_TID_MAP_DIR_DNLINK] =
						(uint8) tid_bitmap;
				} else {
					link_tid_map[link_iter].tid_map[dir] = (uint8) tid_bitmap;
				}
				link_tid_map[link_iter].link_id = link_iter;
			}
			tid_map->version = WL_MLO_TID_MAP_VER;
			WL_MLO_TID_MAP_NUM_LINKS_SET(tid_map, MAX_MLO_LINKS);

			tid_map_size = sizeof(wl_mlo_t2l_map_iov_t) +
				(sizeof(wl_mlo_t2l_map_t) * WL_MLO_TID_MAP_NUM_LINKS_GET(tid_map)) +
				(sizeof(wl_mlo_tid_map_cfg_t) * WL_MLO_TID_MAP_CFG_GET(tid_map)) +
				(sizeof(wl_mlo_tid_map_adv_t) * WL_MLO_TID_MAP_ADV_GET(tid_map));
			tid_map->length = tid_map_size;
			tid_map->version = WL_MLO_TID_MAP_VER;
			offset = OFFSETOF(wl_mlo_t2l_map_iov_t, params);

			if (WL_MLO_TID_MAP_NUM_LINKS_GET(tid_map)) {
				memcpy((uint8*)tid_map + offset,
					(uint8*)&link_tid_map,
					sizeof(wl_mlo_t2l_map_t) *
					WL_MLO_TID_MAP_NUM_LINKS_GET(tid_map));
			}

			ret = bcm_pack_xtlv_entry(&rem, &rem_len, WL_MLO_CMD_TID_MAP,
					tid_map_size, (uint8 *)tid_map, BCM_XTLV_OPTION_ALIGN32);
			if (ret != BCME_OK) {
				printf("%s: bcm_pack_xltv_entry() for tid_map failed, "
						"status=%d\n", __FUNCTION__, ret);
				free(tid_map);
				return -1;
			}

			/* copy mlo subcommand structure */
			wl_iovar_setbuf(name, iovar, mybuf, sizeof(mybuf) - rem_len,
					iobuff, sizeof(iobuff));
		}
		if (!(bclist = wlconf_get_bsscfgs(name, prefix))) {
			free(tid_map);
			return -1;
		}

		for (bss_iter = 0; bss_iter < bclist->count; bss_iter++) {
			bsscfg = &bclist->bsscfgs[bss_iter];
			/* TID to link mapping */
			val = nvram_safe_get(strcat_r_s(bsscfg->prefix, "mlo_tidmap_enab",
				tmp, sizeof(tmp)));
			if (strcmp(val, "")) {
				WL_MLOIOVAR_SETINT(bsscfg->ifname, "mlo", "tidmap_enab", atoi(val));
			}

			val = nvram_safe_get(strcat_r_s(bsscfg->prefix, "mlo_ttlm_neg_mode",
				tmp, sizeof(tmp)));
			if (strcmp(val, "")) {
				bzero(tid_map, tid_map_size);
				bzero(&tidmapcfg, sizeof(wl_mlo_tid_map_cfg_t));
				rem_len = sizeof(mybuf);
				WL_MLO_TID_MAP_CFG_SET(tid_map, 1u);
				WL_MLO_TID_MAP_CFG_NEG_SUPPORT_SET(&tidmapcfg, atoi(val));
				offset = OFFSETOF(wl_mlo_t2l_map_iov_t, params);
				memcpy((uint8*)tid_map + offset, (uint8*)&tidmapcfg,
					sizeof(wl_mlo_tid_map_cfg_t));

				ret = bcm_pack_xtlv_entry(&rem, &rem_len, WL_MLO_CMD_TID_MAP,
					tid_map_size, (uint8 *)tid_map, BCM_XTLV_OPTION_ALIGN32);
				if (ret != BCME_OK) {
					printf("%s: bcm_pack_xltv_entry() for tid_map failed, "
							"status=%d\n", __FUNCTION__, ret);
					free(bclist);
					free(tid_map);
					return -1;
				}

				/* copy mlo subcommand structure */
				wl_iovar_setbuf(bsscfg->ifname, iovar, mybuf,
					sizeof(mybuf) - rem_len, iobuff, sizeof(iobuff));
			}
		}
		free(bclist);
		free(tid_map);

	}
	return ret;
}

/* helps check if the string returned by 'wl cap' contains the token cap_needle */
static bool
wlconf_is_cap_set(char *ifname, char *cap_needle)
{
	char caps[WLC_IOCTL_MEDLEN], cap[80], *next;

	if (wl_iovar_get(ifname, "cap", (void *)caps, sizeof(caps))) {
		return FALSE;
	}

	foreach(cap, caps, next) {
		if (!strcmp(cap, cap_needle)) {
			return TRUE;
		}
	}

	return FALSE;
}

#if defined(RDKB) || defined(BCA_CPEROUTER_RDK)
/* This function used to apply nvram "oper_stands" used by RDKB release */
static char *
wlconf_oper_stands(char *name, int bandtype)
{
	char *oper_stands, *next;
	int btype = bandtype;
	char caps[WLC_IOCTL_MEDLEN], cap[WLC_IOCTL_SMLEN];
	bool cap_11ax = 0, cap_11be = 0;

	if (wl_iovar_get(name, "cap", (void *)caps, sizeof(caps)))
		return "cap iovar failed";

	foreach(cap, caps, next) {
		if (!strcmp(cap, "11ax"))
			cap_11ax = 1;
		else if (!strcmp(cap, "11be"))
			cap_11be = 1;
	}

	/* for RDKB wl0 is always 2G; wl1 5G and wl2 6G ; use 2G if unexpected prefix */
	if (!((bandtype == WLC_BAND_2G) || (bandtype == WLC_BAND_5G) ||
			(bandtype == WLC_BAND_6G))) {
		btype = (strstr(name, "wl0")) ? WLC_BAND_2G :
			((strstr(name, "wl1")) ? WLC_BAND_5G :
			((strstr(name, "wl2")) ? WLC_BAND_6G : WLC_BAND_2G));
	}
	switch (btype) {
		case WLC_BAND_5G:
			oper_stands = (cap_11be ?
			       (cap_11ax ? "a,n,ac,ax,be" : "a,n,ac,be") :
			       (cap_11ax ? "a,n,ac,ax" : "a,n,ac"));
			break;
		case WLC_BAND_6G:
			oper_stands = (cap_11be ? "ax,be" : "ax");
			break;
		case WLC_BAND_2G:
		default:
			oper_stands = (cap_11be ? (cap_11ax ? "g,n,ax,be" : "g,n,be") :
					(cap_11ax ? "g,n,ax" :"g,n"));
			break;
	}

	return oper_stands;
}
#endif /* RDKB || BCA_CPEROUTER_RDK */

#ifdef WL_NEW_NVRAM_MLD_CONFIG
/* validate the mlo config */
static
int wlconf_validate_mlo_config(int8 *intf_link_id)
{
	/* logic to validate mlo_config
	 * 1) Input should be <= WL_MAX_RADIO params
	 * 2) Valid link_ids <= WL_MAX_MLO_LINKS
	 * 3) Same link_id cannot repeat for different radios
	 * 4) No holes in link_id definition
	 * 5) valid link_ids should be more than 1
	 */
	char iter[20];
	char *next, *mld_ptr = NULL;
	uint8 iter_count = 0;
	uint8 link_bitmap = 0;
	uint8 link_count = 0;
	int k;
	int kval;
#if defined(__CONFIG_STBAP__)
	return BCME_ERROR;
#endif /* __CONFIG_STBAP__ */
	for (k = 0; k < WL_MAX_RADIO; k++) {
		/* invalidate the interface link_id */
		intf_link_id[k] = -1;
	}
#if !defined(__CONFIG_STBAP__)
	mld_ptr = nvram_kget("wl_mlo_config");
#endif /* !__CONFIG_STBAP__ */
	if (!mld_ptr) {
		return BCME_ERROR;
	}
	foreach(iter, mld_ptr, next) {
		kval = strtol(iter, NULL, 0);
		if (kval == -1) {
			intf_link_id[iter_count] = -1;
			iter_count++;
			continue;
		}
		if (iter_count >= WL_MAX_RADIO) {
			WLCONF_DBG("wrong wl_mlo_config in nvram\n");
			return BCME_ERROR;
		}
		if (kval >= WL_MAX_MLO_LINKS) {
			WLCONF_DBG("link_id:%d should be less than max links supported: %d\n",
				kval, WL_MAX_MLO_LINKS);
			return BCME_ERROR;
		}
		if (link_bitmap & (1 << kval)) {
			WLCONF_DBG("multiple radios assigned same link_id:%d\n",
				kval);
			return BCME_ERROR;
		}
		link_bitmap |= 1 << kval;
		link_count++;
		intf_link_id[iter_count] = kval;
		iter_count++;
	}
	if (link_count <= 1) {
		WLCONF_DBG("link_count %d is for Pseudo mlo, no mlo_config done\n", link_count);
		return BCME_ERROR;
	}
	if (link_bitmap != ((1 << link_count) - 1)) {
		WLCONF_DBG("link_bitmap:%x is not valid\n", link_bitmap);
		return BCME_ERROR;
	}
	WLCONF_DBG("Supported link_bitmap in wl_mlo_config is %x, link_count %d\n",
		link_bitmap, link_count);
	return BCME_OK;
}

enum ap_mode
{
	INIT,
	AP,
	NON_AP
};

static
int wlconf_validate_mld_configs(int8 *intf_link_id)
{
	/* target of this function is to validate the new_nvram mldX_ifnames
	 * across different available configurations in nvram.
	 * 1) Any mldX_ifname  will ignore a bsscfg from non participating radio.
	 * 2) Each mld can have only one bsscfg from a radio.
	 * 3) A bsscfg cannot be part of more than one mldX_ifnames.
	 */
	int k, l, m;
	char prefix[100] = {0}, tmp[WLCONF_BUF_LEN_100 * 2] = {0};
	int8 used_mld_link[WL_MAXMLDUNIT][WL_MAX_MLO_LINKS];	//place holder for bsscfg
	int8 used_cfg_radio[WL_MAXBSSCFG][WL_MAX_RADIO];	//place holder for mld_unit
	int new_nvram = FALSE;

	/* Intialization */
	for (k = 0; k < WL_MAXMLDUNIT; k++) {
		for (l = 0; l < WL_MAX_MLO_LINKS; l++) {
			used_mld_link[k][l] = -1;
		}
	}
	for (k = 0; k < WL_MAXBSSCFG; k++) {
		for (l = 0; l < WL_MAX_RADIO; l++) {
			used_cfg_radio[k][l] = -1;
		}
	}

	/* Validation */
	for (k = 0; k < WL_MAXMLDUNIT; k++) {
		char *mld_ptr = NULL;
		char ifname[10], *next;
		int unit, subunit;
		int is_ap = 1;
		char *str = NULL;
#ifdef MULTIAP
		int map_mode = 0, map = 0;
#endif /* MULTIAP */
		enum ap_mode first_intf_mode = INIT;

		snprintf(prefix, sizeof(prefix), "mld%d_", k);
		memset(tmp, 0, sizeof(tmp));
		mld_ptr = nvram_safe_get(strcat_r_s(prefix, "ifnames", tmp,
			sizeof(tmp)));

		if (strncmp(mld_ptr, "", sizeof(""))) {
			WLCONF_DBG("config:%s ival:%s\n", tmp, mld_ptr);
			/* remove stale mld_units */
			for (m = 0; m < WL_MAXBSSCFG; m++) {
				for (l = 0; l < WL_MAX_RADIO; l++) {
					char *stale_mld;
					bzero(prefix, sizeof(prefix));
					if (m)
						snprintf(prefix, sizeof(prefix),
							"wl%d.%d_mld_unit", l, m);
					else
						snprintf(prefix, sizeof(prefix),
							"wl%d_mld_unit", l);
					stale_mld = nvram_safe_get(prefix);
					if (stale_mld[0] != '\0') {
						int mld_val = (int)strtoul(stale_mld, NULL, 0);
						if (mld_val == k)
							nvram_unset(prefix);
					}
				}
			}
		}

		foreach(ifname, mld_ptr, next) {
			new_nvram = TRUE;
			if (get_ifname_unit(ifname, &unit, &subunit) == 0) {
				if (subunit == -1) {
					//primary subunit
					subunit = 0;
				}
			}
			if (unit == -1) {
				WLCONF_DBG("proper interface not found\n");
				return BCME_ERROR;
			}

			/* validate with previous settings */
			WLCONF_DBG("unit:%d sub_unit:%d link_id:%d\n",
				unit, subunit, intf_link_id[unit]);
			if (intf_link_id[unit] == -1) {
				WLCONF_DBG("wl%d.%d not part of wl_mlo_config\n",
					unit, subunit);
				// changes to ignore interfaces which are not part of ml0_config
				used_mld_link[k][intf_link_id[unit]] = -1;
				continue;
			}
			if (used_mld_link[k][intf_link_id[unit]] != -1) {
				WLCONF_DBG("mld%d, link_id:%d already taken by wl%d.%d\n",
					k, intf_link_id[unit], unit,
					used_mld_link[k][intf_link_id[unit]]);
				return BCME_ERROR;
			}
			if (used_cfg_radio[subunit][unit] != -1) {
				WLCONF_DBG("wl%d.%d is already a part of mld:%d\n",
					unit, subunit,
					used_cfg_radio[subunit][unit]);
				return BCME_ERROR;
			}
			/* check for STA restrictions
			 * 1) only primary interfaces can be a sta
			 * 2) only mld0 can be having sta links
			 * 3) all links in mld need to be of the same type
			 */
			str = nvram_safe_get(strcat_r_s(ifname, "_mode", tmp, sizeof(tmp)));
			is_ap = (!strncmp(str, "", strlen(str)) ||
				!strncmp(str, "ap", strlen(str)));
#ifdef MULTIAP
			/* For Smartmesh wlx_map=4 means the interface is bSTA */
			if (is_ap) {
				map_mode = strtol(nvram_safe_get(NVRAM_MAP_MODE), NULL, 0);
				map = strtol(nvram_safe_get(strcat_r_s(
					ifname, "_map", tmp, sizeof(tmp))), NULL, 0);
				if (!MAP_IS_DISABLED(map_mode) && (MAP_IS_BACKHAUL_STA(map))) {
					is_ap = 0;
				}
			}
#endif /* MULTIAP */
			if (!is_ap) {
				// non_ap processing
				if (k) {
					WLCONF_DBG("mld%d:Only mld0 can be non_ap\n", k);
					return BCME_ERROR;
				}
				if (subunit) {
					WLCONF_DBG("%s: Primary can be non_ap\n", ifname);
					return BCME_ERROR;
				}
				if (first_intf_mode == INIT) {
					// initialize the value of first inteface
					first_intf_mode = NON_AP;
				} else if (first_intf_mode != NON_AP) {
					WLCONF_DBG("mld%d: missmatch AP/NON_AP mode\n", k);
					return BCME_ERROR;
				}
			} else {
				// ap processing
				if (first_intf_mode == INIT) {
					// initialize the value of first inteface
					first_intf_mode = AP;
				} else if (first_intf_mode != AP) {
					WLCONF_DBG("mld%d: missmatch AP/NON_AP mode\n", k);
					return BCME_ERROR;
				}
			}
			used_mld_link[k][intf_link_id[unit]] = subunit;
			used_cfg_radio[subunit][unit] = k;
		}
	}
	if (!new_nvram) {
		return BCME_ERROR;
	}
	/* remove stale mldX_numlinks */
	for (k = 0; k < WL_MAXMLDUNIT; k++) {
		memset(prefix, 0, sizeof(prefix));
		snprintf(prefix, sizeof(prefix), "mld%d_numlinks", k);
		nvram_unset(prefix);
	}

	/* program the nvram values */
	/*  After validation program the nvram values to have correct wlX.Y_mld_unit,
	 *  mldX_numlinks, wlX.Y_bss_enabled, wlX_vifs values.
	 */
	for (k = 0; k < WL_MAXMLDUNIT; k++) {
		int numlinks = 0;
		for (l = 0; l < WL_MAX_MLO_LINKS; l++) {
			if (used_mld_link[k][l] != -1) {
				numlinks++;
			}
		}
		if (numlinks) {
			memset(prefix, 0, sizeof(prefix));
			memset(tmp, 0, sizeof(tmp));
			snprintf(prefix, sizeof(prefix), "mld%d_numlinks", k);
			snprintf(tmp, sizeof(tmp), "%d", numlinks);
			nvram_set(prefix, tmp);
			WLCONF_DBG("mld%d_numlinks set to %d", k, numlinks);
		}
	}
	for (k = 0; k < WL_MAXBSSCFG; k++) {
		for (l = 0; l < WL_MAX_RADIO; l++) {
			if ((used_cfg_radio[k][l] == -1) || (intf_link_id[l] == -1)) {
				continue;
			}
			memset(tmp, 0, sizeof(tmp));
			memset(prefix, 0, sizeof(prefix));
			if (k)
				snprintf(prefix, sizeof(prefix), "wl%d.%d_mld_unit", l, k);
			else
				snprintf(prefix, sizeof(prefix), "wl%d_mld_unit", l);
			snprintf(tmp, sizeof(tmp), "%d", used_cfg_radio[k][l]);
			nvram_set(prefix, tmp);
			WLCONF_DBG("%s set to %s", prefix, tmp);

			memset(tmp, 0, sizeof(tmp));
			if (k)
				snprintf(tmp, sizeof(tmp), "wl%d.%d_bss_enabled", l, k);
			else
				snprintf(tmp, sizeof(tmp), "wl%d_bss_enabled", l);
			nvram_set(tmp, "1");
			WLCONF_DBG("%s set to 1", tmp);

			if (k) {
				char *vifs_str = NULL;
				char data_str[WLCONF_BUF_LEN_100 * 3] = {0};
				memset(tmp, 0, sizeof(tmp));
				memset(prefix, 0, sizeof(prefix));
				snprintf(prefix, sizeof(prefix), "wl%d_vifs", l);
				vifs_str = nvram_safe_get(prefix);
				snprintf(tmp, sizeof(tmp), "wl%d.%d", l, k);
				if (strstr(vifs_str, tmp) == NULL) {
					/* add bsscfg to vifs */
					snprintf(data_str, sizeof(data_str),
						"%s %s", vifs_str, tmp);
					nvram_set(prefix, data_str);
					WLCONF_DBG("%s set to %s", prefix, data_str);
				}
			}
		}
	}
	nvram_commit();
	return BCME_OK;
}
#endif /* NEW_NVRAM */

/* configure the specified wireless interface */
static int
wlconf(char *name)
{
	int restore_defaults, val, unit, phytype, bandtype, gmode = 0, ret = 0;
	int bcmerr;
	int error_bg, error_a, error_6g;
	struct bsscfg_list *bclist = NULL;
	struct bsscfg_info *bsscfg = NULL;
	char tmp[WLCONF_BUF_LEN_100], tmp1[WLCONF_BUF_LEN_100], tmp2[WLCONF_BUF_LEN_100];
	char prefix[PREFIX_LEN], var[80], *next, *str, *str1, *addr = NULL;
	char interface_list[NVRAM_MAX_VALUE_LEN];
        int interface_list_size = sizeof(interface_list);
	/* Pay attention to buffer length requirements when using this */
#ifdef RDKB
	/* for maclist, to support more than 64 */
	char buf[WLC_IOCTL_SMLEN * 2] __attribute__ ((aligned(4)));
#else
	char buf[WLC_IOCTL_SMLEN] __attribute__ ((aligned(4)));
#endif

	char *country;
	char *country_rev;
	wlc_rev_info_t rev;
	channel_info_t ci;
	struct maclist *maclist;
	struct ether_addr *ea;
	wlc_ssid_t ssid;
	wl_rateset_t rs;
	int i;
	char eaddr[32];
	int ap, apsta, wds, sta = 0, wet = 0, mac_spoof = 0, wmf = 0, monitor = 0;
	int rxchain_pwrsave = 0, map_mode = 0, map_profile = 0;
#ifdef MULTIAP
	int map_onboarded = 0, map = 0;
#endif /* MULTIAP */
	wl_country_t country_spec = {{0}, 0, {0}};
	char *ba;
	char *preauth;
	int set_preauth;
	int wlunit = -1;
	int wlsubunit = -1;
	int wl_ap_build = 0; /* wl compiled with AP capabilities */
	char cap[WLC_IOCTL_SMLEN];
	char caps[WLC_IOCTL_MEDLEN];
	int btc_mode;
	uint32 leddc;
	uint nbw = WL_CHANSPEC_BW_20;
	int nmode = OFF; /* 802.11n support */
	char vif_addr[WLC_IOCTL_SMLEN];
	int max_no_vifs = 0;
	int wme_global;
	int apsd;
	int max_assoc = -1;
	bool ure_enab = FALSE;
	bool radar_enab = FALSE;
	bool obss_coex = FALSE, psta, psr, dpsta;
	uint8 nvr_bw_cap = WLC_BW_CAP_20MHZ;
	chanspec_t chanspec = 0, nvr_chanspec = 0;
	int wet_tunnel_cap = 0, wet_tunnel_enable = 0;
	bool cap_160 = FALSE, cap_dyn160 = FALSE, cap_320 = FALSE;
	bool is_6g_high = FALSE;
	brcm_prop_ie_t brcm_syscap_ie;
	int prev_max_no_vifs;
#ifdef __CONFIG_DHDAP__
	int is_dhd;
	int cfg_max_assoc = -1;
#endif
	bool ure_mbss = FALSE, mbss = FALSE, mbss_ign_mac_valid = FALSE;
	bool cap_11ac = FALSE;
	bool cap_11ax = FALSE;
#ifdef MULTIAP
	int map_reonboard = atoi(nvram_safe_get("map_reonboard"));
	int map_cert = atoi(nvram_safe_get("map_cert"));
#endif
	bool set_psp, bss_is_ap;
	int mbssid = -1, mbssid_band;
	wl_mbssid_t mbssid_cfg;
	bool cap_11be = 0, cap_mlo = 0;
	bool cap_pcap = 0;
#ifdef WL_NEW_NVRAM_MLD_CONFIG
	int8 intf_link_id[WL_MAX_RADIO];
#endif
#ifdef __CONFIG_GMAC3__
	int dwds = 0;
#endif /* __CONFIG_GMAC3__ */
#if defined(RDKB) || defined(BCA_CPEROUTER_RDK)
	char *oper_stands;
#endif /* defined(RDKB) || defined(BCA_CPEROUTER_RDK) */

	/* wlconf doesn't work for virtual i/f, so if we are given a
	 * virtual i/f return 0 if that interface is in it's parent's "vifs"
	 * list otherwise return -1
	 */
	if (get_ifname_unit(name, &wlunit, &wlsubunit) == 0) {
		if (wlsubunit >= 0) {
			/* we have been given a virtual i/f,
			 * is it in it's parent i/f's virtual i/f list?
			 */
			sprintf(tmp, "wl%d_vifs", wlunit);

			if (strstr(nvram_safe_get(tmp), name) == NULL)
				return -1; /* config error */
			else
				return 0; /* okay */
		}
	} else {
		return -1;
	}

	/* clean up tmp */
	memset(tmp, 0, sizeof(tmp));

	/* Check interface (fail silently for non-wl interfaces) */
	if ((ret = wl_probe(name)))
		return ret;

#ifdef __CONFIG_DHDAP__
	/* Check if interface uses dhd adapter */
	is_dhd = !dhd_probe(name);
#endif /* __CONFIG_DHDAP__ */

	/* Bring up the interface temporarily before issuing iovars. */
	/* This will ensure all the cores are fully initialized */
	WL_IOCTL(name, WLC_UP, NULL, 0);

	/* because of ifdefs in wl driver,  when we don't have AP capabilities we
	 * can't use the same iovars to configure the wl.
	 * so we use "wl_ap_build" to help us know how to configure the driver
	 */
	if (wl_iovar_get(name, "cap", (void *)caps, sizeof(caps)))
		return -1;

#ifdef BCM_ESCAND
	snprintf(tmp, sizeof(tmp), "es disable");
	system(tmp);
#endif /* BCM_ESCAND */

	foreach(cap, caps, next) {
		if (!strcmp(cap, "ap")) {
			wl_ap_build = 1;
		} else if (!strcmp(cap, "mbss16"))
			max_no_vifs = 16;
		else if (!strcmp(cap, "mbss8"))
			max_no_vifs = 8;
		else if (!strcmp(cap, "mbss4"))
			max_no_vifs = 4;
		else if (!strcmp(cap, "wmf"))
			wmf = 1;
		else if (!strcmp(cap, "rxchain_pwrsave"))
			rxchain_pwrsave = 1;
		else if (!strcmp(cap, "wet_tunnel"))
			wet_tunnel_cap = 1;
		else if (!strcmp(cap, "160"))
			cap_160 = TRUE;
		else if (!strcmp(cap, "dyn160"))
			cap_dyn160 = TRUE;
		else if (!strcmp(cap, "vht-prop-rates"))
			cap_11ac = 1;
		else if (!strcmp(cap, "11ax"))
			cap_11ax = 1;
		else if (!strcmp(cap, "11be"))
			cap_11be = 1;
		else if (!strcmp(cap, "mlo"))
			cap_mlo = 1;
		else if (!strcmp(cap, "320"))
			cap_320 = TRUE;
		else if (!strcmp(cap, "pcap"))
			cap_pcap = TRUE;
	}

#if defined(BCA_CPEROUTER)
	if (max_no_vifs > WL_MAX_NUM_SSID)
		max_no_vifs =  WL_MAX_NUM_SSID;
#endif

	/* Get MAC address */
	(void) wl_hwaddr(name, (uchar *)buf);
	memcpy(vif_addr, buf, ETHER_ADDR_LEN);

	/* Get instance */
	WL_IOCTL(name, WLC_GET_INSTANCE, &unit, sizeof(unit));
	snprintf(prefix, sizeof(prefix), "wl%d_", unit);

#define QOSMAP_IE_OLD_DEFAULT_OVERWRITE	1

#if QOSMAP_IE_OLD_DEFAULT_OVERWRITE
/* Following string QOS_MAP_IE_ID1 defines qosmap IE default in pre 22.1 release. This default is
 * tied with a particular passpoint related WFA test cases. This value should not have been
 * written to nvram as router default. Boards which are upgraded to SW release 22.1+ will use
 * wrong qosmap IE default if nvram restore default is not executed. It is possible to have this
 * scenario in the boards which are deployed in field. This issue may result into DSCP 0 packets
 * being mapped to TID 1. New router default is defined in defaults.c file in shared folder.
 * If we see any signature of old default value we should overwrite that with new default value
 * unconditionally.
 * We should remove this code in future when confirmed that all BRCM APs are upgraded to 22.1+.
 */
#define QOS_MAP_IE_ID1 "35021606+8,15;0,7;255,255;16,31;32,39;255,255;40,47;255,255"

#ifndef WL_MAX_NUM_SSID
#define WL_MAX_NUM_SSID	16
#endif

{
	char nvram_name_prefix[PREFIX_LEN];
	char *qosmap_ie_default;
	bool qosmap_ie_new_default = FALSE;

	snprintf(nvram_name_prefix, sizeof(nvram_name_prefix), "wl%d_", unit);
	str = nvram_safe_get(strcat_r_s(nvram_name_prefix, "qosmapie", tmp, sizeof(tmp)));
	if (!strcmp(str, QOS_MAP_IE_ID1)) {
		qosmap_ie_new_default = TRUE;
		qosmap_ie_default = nvram_default_get("wl_qosmapie");
		WLCONF_DBG("%d:(%s): reset qosmap IE default\n",  __LINE__, name);
		nvram_set(tmp, qosmap_ie_default);
	}

	for (i = 0; i < WL_MAX_NUM_SSID; i++) {
		snprintf(nvram_name_prefix, sizeof(nvram_name_prefix), "wl%d.%d_", unit, i);
		str = nvram_safe_get(strcat_r_s(nvram_name_prefix, "qosmapie", tmp,
			sizeof(tmp)));
		if (!strcmp(str, QOS_MAP_IE_ID1)) {
			if (!qosmap_ie_new_default)
			{
				qosmap_ie_new_default = TRUE;
				qosmap_ie_default = nvram_default_get("wl_qosmapie");
			}
			WLCONF_DBG("%d:(%s): reset qosmap IE default\n",  __LINE__, name);
			nvram_set(tmp, qosmap_ie_default);
		}
	}
	if (qosmap_ie_new_default)
	{
		/* To prevent that power-cycled causes the corresponding nvrams lost */
		nvram_commit();
	}
}
#endif /* QOSMAP_IE_OLD_DEFAULT_OVERWRITE */

#ifdef MULTIAP
	if (map_reonboard) {
		nvram_unset("map_onboarded");
		nvram_unset("map_secured");
		nvram_unset("wbd_ifnames");
		nvram_unset("bsd_ifnames");
		nvram_set(strcat_r_s(prefix, "map", tmp, sizeof(tmp)), "4");

		/* Reset back SSID and security credentials to default to ensure
		 * this STA interface does not get associated to the root AP.
		 */
		nvram_set(strcat_r_s(prefix, "ssid", tmp, sizeof(tmp)), "Broadcom");
		nvram_unset(strcat_r_s(prefix, "akm", tmp, sizeof(tmp)));
		nvram_unset(strcat_r_s(prefix, "wpa_psk", tmp, sizeof(tmp)));
		nvram_unset(strcat_r_s(prefix, "crypto", tmp, sizeof(tmp)));
		nvram_unset(strcat_r_s(prefix, "wbd_fbt", tmp, sizeof(tmp)));
		nvram_unset(strcat_r_s(prefix, "bssid", tmp, sizeof(tmp)));
		str = nvram_safe_get(strcat_r_s(prefix, "vifs", tmp1, sizeof(tmp)));
		strlcpy(interface_list, str, interface_list_size);
		str1 = nvram_safe_get("non_map_ifnames");
		foreach(var, str, next) {
			if (!find_in_list(str1, var)) {
				remove_from_list(var, interface_list, interface_list_size );
				nvram_set(strcat_r_s(var, "_bss_enabled", tmp, sizeof(tmp)),"0");
				nvram_unset(strcat_r_s(var, "_mld_unit", tmp, sizeof(tmp)));
				nvram_unset(strcat_r_s(var, "_radio", tmp, sizeof(tmp)));
				nvram_unset(strcat_r_s(var, "_ifname", tmp, sizeof(tmp)));
			}
		}
		nvram_set(tmp1, interface_list);
		for (i = 1; i < WL_MAXMLDUNIT; i++) {
			snprintf(tmp, sizeof(tmp), "mld%d_ifnames", i);
			nvram_unset(tmp);
		}
	}
#endif /* MULTIAP */

	/* Restore defaults if per-interface parameters do not exist */
	restore_defaults = !nvram_get(strcat_r_s(prefix, "ifname", tmp, sizeof(tmp)));
	nvram_validate_all(prefix, restore_defaults);
	nvram_set(strcat_r_s(prefix, "ifname", tmp, sizeof(tmp)), name);
	nvram_set(strcat_r_s(prefix, "hwaddr", tmp, sizeof(tmp)),
		ether_etoa((uchar *)buf, eaddr));
	if ((str = nvram_get(strcat_r_s(prefix, "vifs_base", tmp, sizeof(tmp)))) != NULL) {
		/* Overwrite vifs base address. The least n bits come from hwaddr */
		/* Please see IEEE Guidelines for Use of EUI, OUI, and CID to select vifs_base. */
		ether_atoe(str, (unsigned char *)vif_addr);
		vif_addr[5] = (vif_addr[5] & ~(max_no_vifs - 1)) | (buf[5] & (max_no_vifs - 1));
	}
	snprintf(buf, sizeof(buf), "%d", unit);
	nvram_set(strcat_r_s(prefix, "unit", tmp, sizeof(tmp)), buf);

	/* "_default_restored_" nvram is used by NON-HNDROUTER platforms. When The first system
	 * boot up from default setting, this nvram is not exist and the return value
	 * would be NULL pointer. Then the necessary nvram adjust would applied here.
	 * The special nvram is set and given value by other configuration system.
	 */
#ifdef BCA_CPEROUTER
	if (restore_defaults || !nvram_get("_default_restored_"))
#else
	if (restore_defaults)
#endif
	{
		int mlo_config_reboot = 0;
		char *nv_val = NULL;
		nvram_commit();

		if (cap_11be && cap_mlo) {
			/* mlo should be auto configured for
			 * 11be capable and mlo capable routers only
			 */
			int result = (int) strtoul(nvram_safe_get("mlo_auto_config"), NULL, 0);
			if (result == 1) {
				/* auto config enabled by defaults.c */
				WLCONF_DBG("auto_config_mlo enabled\n");

#if !defined(__CONFIG_STBAP__)
				mlo_config_reboot = wlconf_auto_configure_mlo_knvram();
				wlconf_auto_configure_mlo_nvram();
#endif /* !__CONFIG_STBAP__ */

			}
		}

		if (cap_pcap) {
#ifdef WL_EAP_AP
			/*
			 * packet capture to be enabled on EAP
			 */
			WLCONF_DBG("enabling packet capture\n");
			wlconf_auto_configure_pcap_nvram(unit);
#endif /* WL_EAP_AP */

		}

		wlconf_configure_defaults(name, prefix, unit);
		if (mlo_config_reboot) {
			/*
			 * don't trigger rebooting to complete tgz files.
			 * When debug_monitor receives a trap signal,
			 * debug_monitor sets debug_monitor_proc_status.
			 * So we can skip rebooting if it is set.
			 */
			nv_val = nvram_get("debug_monitor_proc_status");
			if (nv_val && nv_val[0] != '\0') {
				WLCONF_DBG("Don't trigger REBOOT because debug_monitor"
					" is working on tgz creation\n");
				return BCME_NOTREADY;
			}

			system("touch /tmp/system_reboot_requested");

#if defined(RDKB)
			/* RDKB postpone the SYS_REBOOT
			 * until all defaults nvram restore completed
			*/
#else
			WLCONF_DBG("REBOOT due to wl_mlo_config update %d\n",
				mlo_config_reboot);
			SYS_REBOOT;
			return BCME_NOTREADY;
#endif
		}
	}

#ifdef WL_NEW_NVRAM_MLD_CONFIG
	WLCONF_DBG("Started new nvram settings\n");
	if (cap_11be && cap_mlo && (wlconf_validate_mlo_config(intf_link_id) == BCME_OK)) {
		/* process mld nvram ifnames */
		if (wlconf_validate_mld_configs(intf_link_id) == BCME_OK) {
			WLCONF_DBG("new nvram settings PASSED\n");
		} else {
			WLCONF_DBG("new nvram settings FAILED\n");
		}
	} else {
		WLCONF_DBG("new nvram settings FAILED\n");
	}
#endif
#if defined(BCA_CPEROUTER) && defined(BRCM_ENGR_ONLY)
	printf("WARNING: Dangerous BRCM_ENGR_ONLY enabled for post wlconfig.\n");
	/* NOTE: the post config will overwrite restored defaults here. */
	wlconf_post_defaults(unit);
#endif /* BCA_CPEROUTER && BRCM_ENGR_ONLY */

	/* Apply message level */
	if (nvram_invmatch(strcat_r_s(prefix, "msglevel", tmp, sizeof(tmp)), "")) {
		struct wl_msglevel2 msglevel64 = {0};

		msglevel64.low = (int) strtoul(nvram_safe_get(
			strcat_r_s(prefix, "msglevel", tmp, sizeof(tmp))), NULL, 0);
		msglevel64.high = (int) strtoul(nvram_safe_get(
			strcat_r_s(prefix, "msglevel2", tmp, sizeof(tmp))), NULL, 0);

		WL_IOVAR_SET(name, "msglevel", &msglevel64, sizeof(struct wl_msglevel2));
	} else if (nvram_invmatch("wl_msglevel", "")) {
		struct wl_msglevel2 msglevel64 = {0};

		msglevel64.low = (int) strtoul(nvram_safe_get("wl_msglevel"), NULL, 0);
		msglevel64.high = (int) strtoul(nvram_safe_get("wl_msglevel2"), NULL, 0);

		WL_IOVAR_SET(name, "msglevel", &msglevel64, sizeof(struct wl_msglevel2));
	}

	/* Apply assert_type, if set; first take 'global' setting */
	str = nvram_get("assert_type");
	if ((str != NULL) && (str[0] != '\0')) {
		WL_IOVAR_SETINT(name, "assert_type", (int)strtoul(str, NULL, 0));
	}
	/* Then check per-radio setting, so that it overrules if both are set */
	str = nvram_get(strcat_r_s(prefix, "assert_type", tmp, sizeof(tmp)));
	if ((str != NULL) && (str[0] != '\0')) {
		WL_IOVAR_SETINT(name, "assert_type", (int)strtoul(str, NULL, 0));
	}

	str = nvram_get(strcat_r_s(prefix, "skip_iw_ant_chk", tmp, sizeof(tmp)));
	if ((str != NULL) && (str[0] != '\0')) {
		wl_iovar_setint(name, "skip_iw_ant_chk", (int)strtoul(str, NULL, 0));
	}

	dpsta = nvram_invmatch("dpsta_ifnames", "");

	str = nvram_safe_get(strcat_r_s(prefix, "mode", tmp, sizeof(tmp)));
	str1 = nvram_safe_get(strcat_r_s(prefix, "prev_mode", tmp, sizeof(tmp)));
	if (!strcmp(str1, "")) {
		nvram_set(strcat_r_s(prefix, "prev_mode", tmp, sizeof(tmp)), str);
	}

	/* If mode set to PSTA/PSR
	 * unset all the MBSS interfaces
	 * to create virtual interfaces in sequence
	 */
	if (!strcmp(str, "psta") || !strcmp(str, "psr")) {
		wlconf_mbss_unset(name, prefix);
	}

#ifdef WL_AUX_DRIVER_SUPPORT
	/* Aux driver should goes down first. */
	wlconf_aux_driver_down(name);
#endif /* WL_AUX_DRIVER_SUPPORT */

	/* Bring the interface down */
	WL_IOCTL(name, WLC_DOWN, NULL, 0);

#ifdef __CONFIG_RSDB__
	/* Do rsdb specific setups for relevant chips */
	wlconf_setup_rsdb(name);
#endif /* __CONFIG_RSDB__ */

	/* Disable all BSS Configs */
	for (i = 0; i < WL_MAXBSSCFG; i++) {
		struct {int bsscfg_idx; int enable;} setbuf;
		setbuf.bsscfg_idx = i;
		setbuf.enable = 0;

		ret = wl_iovar_set(name, "bss", &setbuf, sizeof(setbuf));
		if (ret) {
			(void) wl_iovar_getint(name, "bcmerror", &bcmerr);
			/* fail quietly on a range error since the driver may
			 * support fewer bsscfgs than we are prepared to configure
			 */
			if (bcmerr == BCME_RANGE)
				break;
		}
		if (ret) {
			WLCONF_DBG("%d:(%s): setting bsscfg #%d iovar \"bss\" to 0"
			     " (down) failed, ret = %d, bcmerr = %d\n",
			     __LINE__, name, i, ret, bcmerr);
		}
	}

	/* Get the list of BSS Configs */
	bclist = wlconf_get_bsscfgs(name, prefix);
	if (bclist == NULL) {
		ret = -1;
		goto exit;
	}

	/* create a wlX.Y_ifname nvram setting */
	for (i = 1; i < bclist->count; i++) {

		bsscfg = &bclist->bsscfgs[i];

#if defined(linux) || defined(__NetBSD__)
		strlcpy(var, bsscfg->ifname, sizeof(var));
#endif
		nvram_set(strcat_r_s(bsscfg->prefix, "ifname", tmp, sizeof(tmp)), var);

	}

	str = nvram_safe_get(strcat_r_s(prefix, "mode", tmp, sizeof(tmp)));

	/* If ure_disable is not present or is 1, ure is not enabled;
	 * that is, if it is present and 0, ure is enabled.
	 */
	if (!strcmp(nvram_safe_get("ure_disable"), "0")) { /* URE is enabled */
		ure_enab = TRUE;
		if (!strcmp(nvram_safe_get(strcat_r_s(prefix, "ure_mbss", tmp,
			sizeof(tmp))), "1")) {
			/* Multiple URE BSS is enabled */
			ure_mbss = TRUE;
		}
	}

	/* must config this value before we enable MBSS */
	if (dpsta || !strcmp(nvram_safe_get(strcat_r_s(prefix, "mbss_ign_mac_valid",
		tmp, sizeof(tmp))), "1")) {
		WL_IOVAR_SETINT(name, "mbss_ign_mac_valid", 1);
		mbss_ign_mac_valid = TRUE;
	}

	/* If MBSS8 to MBSS16 (DHD to NIC)
	 * unset all the MBSS interfaces
	 * to create virtual interfaces in sequence
	 */
	prev_max_no_vifs = atoi(nvram_safe_get(strcat_r_s(prefix, "prev_mbss", tmp,
		sizeof(tmp))));
	str1 = nvram_safe_get(strcat_r_s(prefix, "prev_mbss", tmp, sizeof(tmp)));

	if (prev_max_no_vifs || !(strcmp(str1, ""))) {
		snprintf(var, sizeof(var), "%d", max_no_vifs);
		nvram_set(tmp, var);
	}
	if (prev_max_no_vifs < max_no_vifs) {
		for (i = 1; i < max_no_vifs; i++) {
			snprintf(tmp, sizeof(tmp), "wl%d.%d_hwaddr", unit, i);
				nvram_unset(tmp);
		}
	} else if (prev_max_no_vifs > max_no_vifs) {
		for (i = max_no_vifs; i < prev_max_no_vifs; i++) {
			snprintf(tmp, sizeof(tmp), "wl%d.%d_hwaddr", unit, i);
				nvram_unset(tmp);
		}
	}
	if (wl_ap_build) {
		/* Enable MBSS mode if appropriate. */
		if ((ure_enab && !ure_mbss) || !strcmp(str, "psr")) {
			mbss = FALSE;
			WL_IOVAR_SETINT(name, "mbss", 0);
		} else {
			mbss = TRUE;
#ifndef __CONFIG_USBAP__
			WL_IOVAR_SETINT(name, "mbss", (bclist->count >= 1));
#else
			WL_IOVAR_SETINT(name, "mbss", (bclist->count >= 2));
#endif /* __CONFIG_USBAP__ */
		}
	}

	/* set mbssid */
	str = nvram_get(strcat_r_s(prefix, "mbssid", tmp, sizeof(tmp)));
	if (str && str[0]) {
		val = atoi(str);
		memset(&mbssid_cfg, 0, sizeof(mbssid_cfg));
		mbssid_cfg.version = WL_MBSSID_VER;
		mbssid_cfg.length = sizeof(wl_mbssid_t);
		mbssid_cfg.config = val;
		mbssid = val;
		WL_IOVAR_SET(name, "mbssid", &mbssid_cfg, sizeof(mbssid_cfg));
	}

	/* set mbssid_num_frames */
	str = nvram_get(strcat_r_s(prefix, "mbssid_num_frames", tmp, sizeof(tmp)));
	if (str && str[0]) {
		val = atoi(str);
		if (val == 1 || val == 2 || val == 4) {
			WL_IOVAR_SETINT(name, "mbssid_num_frames", val);
		} else {
			printf("Invalid mbssid_num_frames setting %d for wl%d\n", val, unit);
		}
	} else {
		/* Default is 1 frame */
		int num_frames = 1;
		if (mbssid) {
			if (bclist->count <= 4) {
				num_frames = 1;
			} else if (bclist->count <= 8 && max_no_vifs == 8) {
				num_frames = 2;
			} else {
				num_frames = 4;
			}
		}
		WL_IOVAR_SETINT(name, "mbssid_num_frames", num_frames);
		printf("wl%d: set mbssid_num_frames to %d\n", unit, num_frames);
	}

	/* Configure packet capture */
	str = nvram_get(strcat_r_s(prefix, "pcap_config", tmp, sizeof(tmp)));

	if (str && str[0]) {
		/* interpret in decimal, hex or octal */
		uint32 pcap_config = strtoul(str, NULL, 0);

		WL_SETINT(name, WLC_SET_BCMPCAP, (pcap_config != 0));
		WL_IOVAR_SETINT(name, "pcap_config", pcap_config);
	}
	str = nvram_get(strcat_r_s(prefix, "pcap_maxlen", tmp, sizeof(tmp)));
	if (str && str[0]) {
		/* interpret in decimal, hex or octal */
		uint32 pcap_maxlen = strtoul(str, NULL, 0);

		WL_SETINT(name, WLC_SET_PCAP_MAXLEN, pcap_maxlen);
	}

	str = nvram_get(strcat_r_s(prefix, "pcap_filter", tmp, sizeof(tmp)));
	if (str && str[0]) {
		/* interpret in decimal, hex or octal */
		uint64 pcap_filter = strtoull(str, NULL, 0);

		pcap_filter = hton64(pcap_filter);
		WL_IOVAR_SET(name, "pcap_filter", &pcap_filter, sizeof(pcap_filter));
	}

	/* Set band */
	str = nvram_get(strcat_r_s(prefix, "phytype", tmp, sizeof(tmp)));
	val = str ? WLCONF_STR2PHYTYPE(str[0]) : PHY_TYPE_G;
	/* For NPHY use band value from NVRAM */
	if (WLCONF_PHYTYPE_11N(val)) {
		str = nvram_get(strcat_r_s(prefix, "nband", tmp, sizeof(tmp)));
		if (str)
			mbssid_band = atoi(str);
		else {
			WL_GETINT(name, WLC_GET_BAND, &mbssid_band);
		}
	} else {
		mbssid_band = WLCONF_PHYTYPE2BAND(val);
	}

	/* Create addresses for VIFs */
	if (mbss) {
		if (!MBSSID_ENAB(mbssid, mbssid_band)) {
#ifdef BCA_CPEROUTER
			vif_addr[0] = 96 + (vif_addr[5]%(max_no_vifs-1) * 8);
#endif
			/* set local bit for our MBSS vif base */
			ETHER_SET_LOCALADDR(vif_addr);
		}

		/* construct and set other wlX.Y_hwaddr */
		for (i = 1; i < max_no_vifs; i++) {
			/* if dpsta w/ mbss, wlX and wlX.1 must use the same hwaddr
			 * otherwise dpsta will fail to recevie EAPOL from upstream AP.
			 */
			if (i == DPSTA_PRIMARY_AP_IDX && dpsta) {
				snprintf(tmp, sizeof(tmp), "wl%d.%d_hwaddr", unit,
					DPSTA_PRIMARY_AP_IDX);
				addr = nvram_safe_get(strcat_r_s(prefix, "hwaddr", tmp2,
					sizeof(tmp2)));
				printf("%s: overwrite dpsta wl%d.%d_hwaddr to %s\n",
					__FUNCTION__, unit, DPSTA_PRIMARY_AP_IDX, addr);
				nvram_set(tmp, addr);
				continue;
			}

			snprintf(tmp, sizeof(tmp), "wl%d.%d_hwaddr", unit, i);
			addr = nvram_safe_get(tmp);
			if ((ure_mbss && !mbss_ign_mac_valid) || !strcmp(addr, "") ||
				(MBSSID_ENAB(mbssid, mbssid_band) || mbssid == 0)) {
				vif_addr[5] = (vif_addr[5] & ~(max_no_vifs-1))
				        | ((max_no_vifs-1) & (vif_addr[5]+1));

				nvram_set(tmp, ether_etoa((uchar *)vif_addr, eaddr));
			}
		}

		for (i = 0; i < bclist->count; i++) {
			bsscfg = &bclist->bsscfgs[i];
			/* Ignore primary */
			if (bsscfg->idx == 0)
				continue;

			snprintf(tmp, sizeof(tmp), "wl%d.%d_hwaddr", unit, bsscfg->idx);
			ether_atoe(nvram_safe_get(tmp), (unsigned char *)eaddr);
#ifndef CONFIG_HOSTAPD
			WL_BSSIOVAR_SET(name, "cur_etheraddr", bsscfg->idx, eaddr, ETHER_ADDR_LEN);
#endif /* CONFIG_HOSTAPD */
		}
	} else { /* One of URE or Proxy STA Repeater is enabled */
		/* URE/PSR is on, so set wlX.1 hwaddr is same as that of primary interface */
		snprintf(tmp, sizeof(tmp), "wl%d.1_hwaddr", unit);
		nvram_set(tmp, ether_etoa((uchar *)vif_addr, eaddr));
#ifndef CONFIG_HOSTAPD
		WL_BSSIOVAR_SET(name, "cur_etheraddr", 1, vif_addr,
		                ETHER_ADDR_LEN);
#endif /* CONFIG_HOSTAPD */
	}

	if (wl_ap_build) {
		/*
		 * Set SSID for each BSS Config
		 */
		for (i = 0; i < bclist->count; i++) {
			bsscfg = &bclist->bsscfgs[i];
#ifdef CONFIG_HOSTAPD
			/* Use iw cmd only for virtual interface.
			 * Non zero value of i confirms the bss being vifs.
			 */
			if (!nvram_match("hapd_enable", "0") && i) {
				strcat_r_s(bsscfg->prefix, "hwaddr", tmp1, sizeof(tmp1));
				WLCONF_DBG("Create interface %s using iw\n", bsscfg->ifname);
				str = nvram_get(strcat_r_s(bsscfg->prefix, "mode", var,
					sizeof(var)));
				snprintf(tmp, sizeof(tmp), "iw dev %s interface"
					" add %s type __%s addr %s", name, bsscfg->ifname,
					str ? str : "ap", /* Default mode:ap */
					nvram_safe_get(tmp1));
				WLCONF_DBG("iw command: %s\n", tmp);
				system(tmp);
			}
#endif /* CONFIG_HOSTAPD */
			if (cap_11ax) {
				str = nvram_get(strcat_r_s(bsscfg->prefix, "he_bssaxmode", tmp,
					sizeof(tmp)));
				if (str) {
					val = atoi(str);
					if (val == 0 || val == 1) {
						WL_HEIOVAR_SETINT(bsscfg->ifname,
							"he", "bssaxmode", val);
					}
				}

				str = nvram_get(strcat_r_s(bsscfg->prefix, "block_he", tmp,
					sizeof(tmp)));
				if (str) {
					val = atoi(str);
					if (val >= 0 && val <= 2) {
						WL_IOVAR_SETINT(bsscfg->ifname, "block_he", val);
					}
				}
			}

			if (cap_11ac) {
				str = nvram_get(strcat_r_s(bsscfg->prefix, "bssacmode", tmp,
					sizeof(tmp)));
				if (str) {
					val = atoi(str);
					WL_IOVAR_SETINT(bsscfg->ifname, "bssacmode", val);
				}
			}

			/* enable guest BSS sta configs */
			if (ure_mbss) {
				if (IS_URE_GUEST_STA(bsscfg->idx, bsscfg->ifname))  {
					struct {int bsscfg_idx; int enable;} setbuf;
					setbuf.bsscfg_idx = bsscfg->idx;
					setbuf.enable = WLC_AP_IOV_OP_MANUAL_STA_BSSCFG_CREATE;

					/* Allocate guest sta BSS first */
					printf("%s try to create wet guest sta bsscfg \n",
						bsscfg->ifname);
					WL_IOVAR_SET(name, "bss", &setbuf, sizeof(setbuf));
				}
			}

			/* Do not set SSID if hostapd is enabled */
#ifdef CONFIG_HOSTAPD
			if (nvram_match("hapd_enable", "0"))
#endif	/* CONFIG_HOSTAPD */
			{
				strcat_r_s(bsscfg->prefix, "ssid", tmp, sizeof(tmp));
				ssid.SSID_len = strlen(nvram_safe_get(tmp));
				if (ssid.SSID_len > sizeof(ssid.SSID))
					ssid.SSID_len = sizeof(ssid.SSID);
				strncpy((char *)ssid.SSID, nvram_safe_get(tmp), ssid.SSID_len);
				ssid.SSID[ssid.SSID_len] = '\0';
				WLCONF_DBG("wlconfig(%s): configuring bsscfg #%d (%s) "
					"with SSID \"%s\"\n", name, bsscfg->idx,
					bsscfg->ifname, nvram_safe_get(tmp));
				WL_BSSIOVAR_SET(name, "ssid", bsscfg->idx, &ssid, sizeof(ssid));
			}
		}
	}

	/* wlX_mode settings: AP, STA, WET, BSS/IBSS, APSTA */
	str = nvram_safe_get(strcat_r_s(prefix, "mode", tmp, sizeof(tmp)));
	ap = (!strcmp(str, "") || !strcmp(str, "ap"));
	apsta = (!strcmp(str, "apsta") ||
	         ((!strcmp(str, "sta") || !strcmp(str, "psr") || !strcmp(str, "wet")) &&
	          bclist->count > 1));
	sta = (!strcmp(str, "sta") && bclist->count == 1);
	wds = !strcmp(str, "wds");
	wet = !strcmp(str, "wet");
	mac_spoof = !strcmp(str, "mac_spoof");
	psta = !strcmp(str, "psta");
	psr = !strcmp(str, "psr");
	monitor = !strcmp(str, "monitor");
#ifdef __CONFIG_GMAC3__
	dwds = atoi(nvram_safe_get(strcat_r_s(prefix, "dwds", tmp, sizeof(tmp))));
#endif /* __CONFIG_GMAC3__ */
#ifdef MULTIAP
	map = strtol(nvram_safe_get(strcat_r_s(prefix, "map", tmp, sizeof(tmp))), NULL, 0);
#endif /* MULTIAP */
	/* If not defined, set to profile-1(Release 4). Accepting profile-0 to
	 * support R1 for MultiAP R1 testbed
	 */
	if ((str = nvram_get("map_profile")) != NULL) {
		map_profile = (int)strtoul(str, NULL, 0);
	} else {
		map_profile = 1;
	}
#ifdef MULTIAP
	map_mode = strtol(nvram_safe_get(NVRAM_MAP_MODE), NULL, 0);
	map_onboarded = strtol(nvram_safe_get("map_onboarded"), NULL, 0);

	/* Primary is wet or backhaul sta and multiap is enabled set mode to apsta */
	if (!MAP_IS_DISABLED(map_mode) && (wet || MAP_IS_BACKHAUL_STA(map))) {
		apsta = 1;
	}

	/* MAP backhaul sta bssid is set to 0 for all the primary interfaces
	 * to ensure more than one network block created in the wpa_supplicant config.
	 * This enables multi link configuration to connect with any available network
	 * for multi link connection
	 */
	if (MAP_IS_BACKHAUL_STA(map)) {
		if (!wpa_supp_is_join_bssid_available(name)) {
			strcat_r_s(prefix, "bssid", tmp, sizeof(tmp));
			nvram_set(tmp, MAP_DEF_BHSTA_BSSID);
		}
	}

	if (MAP_IS_BACKHAUL_STA(map) && !map_onboarded) {
		ap = 0;
		nvram_set(strcat_r_s(prefix, "mode", tmp, sizeof(tmp)), "sta");
		nvram_set("wps_on_sta", "1");
	} else if (MAP_IS_BACKHAUL_STA(map)) {
		if (nvram_match(strcat_r_s(prefix, "crypto", tmp, sizeof(tmp)),
			"gcmp256")) {
			nvram_set(strcat_r_s(prefix, "grp_crypto", tmp, sizeof(tmp)),
				"gcmp256");
		} else if (nvram_match(strcat_r_s(prefix, "crypto", tmp, sizeof(tmp)),
				"aes+gcmp256")) {
			nvram_set(strcat_r_s(prefix, "grp_crypto", tmp, sizeof(tmp)),
				"aes+gcmp256");
		}
	}

	/* If the map_uap (Upstream AP NVRAM) is not set, set it to 1 by default for controller */
	if (nvram_get(NVRAM_MAP_UAP) == NULL) {
		if (map_mode & MAP_MODE_FLAG_CONTROLLER) {
			nvram_set(NVRAM_MAP_UAP, "1");
		}
	}

	/* Do not set dpp related settings for Multi AP Profile-0 (MultiAP-R1) and
	 * Multi AP Profile-2 (MultiAP-R2)
	 */
	if ((map_profile != 0) && (map_profile != 2)) {
		if (MAP_IS_AGENT(map_mode)) {
			nvram_set("dpp_name", "SmartMesh_Agent");
			if (MAP_IS_BACKHAUL_STA(map)) {
				nvram_set(strcat_r_s(prefix, "dpp_role", tmp, sizeof(tmp)),
					"enrollee");
			}
		}
		if (map_onboarded) {
			int map_val;

			/* set the relay mode only on first fronthaul */
			for (i = 0; i < bclist->count; i++) {
				bsscfg = &bclist->bsscfgs[i];
				map_val = strtol(nvram_safe_get(
					strcat_r_s(bsscfg->prefix, "map", tmp, sizeof(tmp))),
						NULL, 0);
				if (!(map_val & 0x01)) {
					continue;
				}
				nvram_set(strcat_r_s(bsscfg->prefix, "dpp_role", tmp,
					sizeof(tmp)), "dpp_relay");
				nvram_set(strcat_r_s(bsscfg->prefix, "ctrl_ipaddr", tmp,
					sizeof(tmp)), "127.0.0.1");
				break;
			}
			/* Currently we are setting ctrl_pkhash to some statis value because,
			 * Hostapd is not using this value for the current flow. Actually we can
			 * add multiple controllers and Hostapd creates a list of it with pkhash.
			 * Now, whenever presence announcement is received from enrollee it sends
			 * it to the first controller which we added. And for all the further
			 * communications it will use the same controller. So this pkhash checking
			 * is not there in Hostapd
			 */
		}
	}
#endif	/* MULTIAP */

	if (monitor) {
		WL_SETINT(name, WLC_SET_MONITOR, 3);
	} else {
		WL_SETINT(name, WLC_SET_MONITOR, 0);
	}
	/* set apsta var first, because APSTA mode takes precedence */
	WL_IOVAR_SETINT(name, "apsta", apsta);

	/* Set AP mode */
	val = (ap || apsta || wds) ? 1 : 0;
	WL_IOCTL(name, WLC_SET_AP, &val, sizeof(val));

	/* Following block parses and applies nvram variables for PCIE drive strength configuration.
	 * Example format of nvram variable:
	 * wl0_pcieserdesreg_cmdX=0xf40 0x00 0x0e20
	 * X is integer from 1 to MAX_PCIE_SERDES_COMMAND.
	 */
#define MAX_PCIE_SERDES_COMMAND	9
	for (i = 1; i <= MAX_PCIE_SERDES_COMMAND; i++) {
		snprintf(tmp, sizeof(tmp), "%s%s%d", prefix, "pcieserdesreg_cmd", i);
		str = nvram_safe_get(tmp);
		if (strcmp(str, "")) {
			int var_count = 0;
			int len = 0;
			bzero(var, sizeof(var));
			while (*str != '\0') {
				while (*str == ' ')
					str++;
				if (*str == '\0')
					break;
				val = strtoul(str, &str1, 16);
				if (str == str1)
					break;
				str = str1;
				var_count++;
				memcpy(&var[len], &val, sizeof(val));
				len += sizeof(val);
				if (len == sizeof(var))
					break;
			}
			if (var_count != 3) {
				printf("%s: parsing of pcie serdes register write "
					"arguments failed\n", __FUNCTION__);
				break;
			}
#ifdef __CONFIG_DHDAP__
			if (is_dhd) {
				dhd_iovar_set(name, "pcieserdesreg", var, sizeof(var));
			} else
#endif /* __CONFIG_DHDAP__ */
			{
				wl_iovar_set(name, "pcieserdesreg", var, sizeof(var));
			}
		}
	}

#ifdef __CONFIG_DHDAP__
	if (is_dhd) {
		dhd_iovar_setint(name, "wet", wet);
	} else
#endif
	/* Turn WET mode ON or OFF based on selected mode */
	WL_IOCTL(name, WLC_SET_WET, &wet, sizeof(wet));

	if (mac_spoof) {
		sta = 1;
		WL_IOVAR_SETINT(name, "mac_spoof", 1);
	}
	WL_IOVAR_SETINT(name, "wet_enab", wet);

	/* For STA configurations, configure association retry time.
	 * Use specified time (capped), or mode-specific defaults.
	 */
	if (sta || wet || apsta || psta || psr) {
		char *sta_retry_time_name = "sta_retry_time";
		char *assoc_retry_max_name = "assoc_retry_max";
		struct {
			int val;
			int band;
		} roam;
		if (!nvram_match("hapd_enable", "1")) {
			str = nvram_safe_get(strcat_r_s(prefix, sta_retry_time_name, tmp,
				sizeof(tmp)));
			WL_IOVAR_SETINT(name, sta_retry_time_name, atoi(str));
		}
		/* Set the wlX_assoc_retry_max, but only if one was specified. */
		if ((str = nvram_get(strcat_r_s(prefix, assoc_retry_max_name, tmp,
				sizeof(tmp))))) {
			WL_IOVAR_SETINT(name, assoc_retry_max_name, atoi(str));
		}

		roam.val = WLC_ROAM_NEVER_ROAM_TRIGGER;
		roam.band = WLC_BAND_ALL;
		WL_IOCTL(name, WLC_SET_ROAM_TRIGGER, &roam, sizeof(roam));
	}

	/* Retain remaining WET effects only if not APSTA */
	wet &= !apsta;

	/* Set infra: BSS/IBSS (IBSS only for WET or STA modes) */
	val = 1;
	if (wet || sta || psta || psr)
		val = atoi(nvram_safe_get(strcat_r_s(prefix, "infra", tmp,
			sizeof(tmp))));
	WL_IOCTL(name, WLC_SET_INFRA, &val, sizeof(val));

	/* Set DWDS only for AP or STA modes */
	for (i = 0; i < bclist->count; i++) {
		int map_val = 0;
		val = 0;
		bsscfg = &bclist->bsscfgs[i];

		if (ap || sta || psta || psr || (apsta && !wet) || wet) {
			strcat_r_s(bsscfg->prefix, "dwds", tmp, sizeof(tmp));
			val = atoi(nvram_safe_get(tmp));
			strcat_r_s(bsscfg->prefix, "map", tmp, sizeof(tmp));
			map_val = strtol(nvram_safe_get(tmp), NULL, 0);
		}

		WL_BSSIOVAR_SETINT(name, "dwds", bsscfg->idx, val);

		if (map_mode <= 0) {
			map_val = map_profile = 0;
		}

		if (strtol(nvram_safe_get("map_r1_cert_compatible"), NULL, 0) == 1) {
			/* For profile 1 certification, profile 2 agents should not send profile 2
			 * IEs in assoc packets. This is required till it is fixed in testbed
			 */
			WL_BSSIOVAR_SETINT(name, "map_profile", bsscfg->idx, 0);
		} else {
			WL_BSSIOVAR_SETINT(name, "map_profile", bsscfg->idx, map_profile);
		}

		WL_BSSIOVAR_SETINT(name, "map", bsscfg->idx, map_val);
#ifdef MULTIAP
		/* If multiap is enabled, and for STA interface enable dwds_lb_filter */
		if ((map_val == 4) && (map_mode > 0)) {
			WL_BSSIOVAR_SETINT(name, "dwds_lb_filter", bsscfg->idx, 1);
		}
#endif

		/* If the BSS is backhaul and it has any VLAN to SSID mapping is configured,
		 * then set the primary VLAN ID
		 */
		if ((map_mode > 0) && (map_profile >= 1) && (map_val & 0x02) &&
			(strlen(nvram_safe_get("map_ts_vlans")) > 0)) {
			int prim_vlan_id;

			prim_vlan_id = strtol(nvram_safe_get("map_ts_prim_vlan_id"), NULL, 0);
			WL_BSSIOVAR_SETINT(name, "map_8021q_settings", bsscfg->idx, prim_vlan_id);
		} else {
			WL_BSSIOVAR_SETINT(name, "map_8021q_settings", bsscfg->idx, 0);
		}

		/* For backhaul bss set ucast_disassoc_on_bss_down */
		if (map_val == 2) {
			WL_BSSIOVAR_SETINT(name, "ucast_disassoc_on_bss_down", bsscfg->idx, 1);
		}

		/* Enable SAE H2E for 6G BSSes/STA, if security has SAE */
		str = nvram_safe_get(strcat_r_s(bsscfg->prefix, "akm", tmp,
			sizeof(tmp)));
		if ((mbssid_band == WLC_BAND_6G) && (find_in_list(str, "sae"))) {
			nvram_set(strcat_r_s(bsscfg->prefix, "sae_pwe", tmp, sizeof(tmp)),
				"1");
		}
	}

	for (i = 0; i < bclist->count; i++) {
		bsscfg = &bclist->bsscfgs[i];

		if (sta || psta || psr || apsta || wet) {
			strcat_r_s(bsscfg->prefix, "split_assoc_resp", tmp, sizeof(tmp));
			val = atoi(nvram_safe_get(tmp));
			WL_BSSIOVAR_SETINT(name, "split_assoc_resp", bsscfg->idx, val);

			/* set the scan parameters of station */
			strcat_r_s(bsscfg->prefix, "scan_unassoc_time", tmp, sizeof(tmp));
			val = atoi(nvram_safe_get(tmp));
			if (val > 0)
				WL_BSSIOVAR_SETINT(name, "scan_unassoc_time", bsscfg->idx, val);
			strcat_r_s(bsscfg->prefix, "scan_nprobes", tmp, sizeof(tmp));
			val = atoi(nvram_safe_get(tmp));
			if (val > 0)
				WL_BSSIOVAR_SETINT(name, "scan_nprobes", bsscfg->idx, val);
		}

		if (ap || apsta) {
			strcat_r_s(bsscfg->prefix, "split_assoc_req", tmp, sizeof(tmp));
			val = atoi(nvram_safe_get(tmp));
#ifdef BCM_WBD
			/* for wifi blanket repeaters, set split_assoc_req if it does not support
			 * multi hop network
			 */
			if (wlconf_get_wbd_slave_mode(bsscfg->ifname) &&
				strtol(nvram_safe_get("map_no_multihop"), NULL, 0)) {
				val = 1;
			}
#endif
			WL_BSSIOVAR_SETINT(name, "split_assoc_req", bsscfg->idx, val);
		}
	}

	/* Set MAXSCB */
	if (ap || apsta) {
		val = atoi(nvram_safe_get(strcat_r_s(prefix, "maxscb", tmp, sizeof(tmp))));
		if (val > 0) {
			WL_IOVAR_SETINT(name, "maxscb", val);
		}
	}

	/* Set The AP MAX Associations Limit */
	if (ap || apsta) {
#ifdef __CONFIG_DHDAP__
		/* check if we have driver maxassoc tuneable value */
		cfg_max_assoc = atoi(nvram_safe_get(strcat_r_s(prefix, "cfg_maxassoc", tmp,
			sizeof(tmp))));
		if (cfg_max_assoc <= 0) {
			WL_IOVAR_GETINT(name, "maxassoc", &cfg_max_assoc);
			/* save to nvram */
			snprintf(var, sizeof(var), "%d", cfg_max_assoc);
			nvram_set(tmp, var);
		}
#endif

		max_assoc = val = atoi(nvram_safe_get(strcat_r_s(prefix, "maxassoc", tmp,
			sizeof(tmp))));
		if (val > 0) {
#ifdef __CONFIG_DHDAP__
			/* fix for max_assoc value greater than 32 for DHD */
			if ((val > cfg_max_assoc) && is_dhd) {
			    val = cfg_max_assoc;
			    snprintf(var, sizeof(var), "%d", val);
			    nvram_set(tmp, var);
			}
#endif
			WL_IOVAR_SETINT(name, "maxassoc", val);
		} else { /* Get value from driver if not in nvram */
			WL_IOVAR_GETINT(name, "maxassoc", &max_assoc);
		}
	}

	if (!wet && !sta) { /* AP Mode(s) */
		WL_IOVAR_SETINT(name, "mpc", OFF);
	} else { /* STA Mode(s) */
		val = strtol(nvram_safe_get(strcat_r_s(prefix, "sta_mpc_disable", tmp,
			sizeof(tmp))), NULL, 0);
		WL_IOVAR_SETINT(name, "mpc", (val ? OFF : ON));
	}

	/* Set the Proxy STA or Repeater mode */
	if (psta) {
		WL_IOVAR_SETINT(name, "psta", PSTA_MODE_PROXY);
#ifdef __CONFIG_DHDAP__
		if (is_dhd)
			dhd_iovar_setint(name, "psta", PSTA_MODE_PROXY);
#endif /* __CONFIG_DHDAP__ */
		/* Set inactivity timer */
		str = nvram_get(strcat_r_s(prefix, "psta_inact", tmp, sizeof(tmp)));
		if (str) {
			val = atoi(str);
			WL_IOVAR_SETINT(name, "psta_inact", val);
		}
	} else if (psr) {
		WL_IOVAR_SETINT(name, "psta", PSTA_MODE_REPEATER);
#ifdef __CONFIG_DHDAP__
		if (is_dhd)
			dhd_iovar_setint(name, "psta", PSTA_MODE_REPEATER);
#endif /* __CONFIG_DHDAP__ */
		val = atoi(nvram_safe_get(strcat_r_s(prefix, "psr_mrpt", tmp, sizeof(tmp))));
		WL_IOVAR_SETINT(name, "psta_mrpt", val);
	} else {
#ifndef __CONFIG_STBAP__
		WL_IOVAR_SETINT(name, "psta", PSTA_MODE_DISABLED);
#endif /* __CONFIG_STBAP__ */

#ifdef __CONFIG_DHDAP__
		if (is_dhd)
			dhd_iovar_setint(name, "psta", PSTA_MODE_DISABLED);
#endif /* __CONFIG_DHDAP__ */
	}

#ifdef __CONFIG_GMAC3__
	if (psta || psr || wet || ((dwds || map) && (sta || apsta)))
		DHD_BSSIOVAR_SETINT(name, "dev_def", 0, 1);
#endif

#if defined(__CONFIG_VISUALIZATION__) && defined(CONFIG_VISUALIZATION_ENABLED)
	str = nvram_safe_get(strcat_r_s(prefix, "rrm", tmp, sizeof(tmp)));
	if (str) {
		val = strtol(str, NULL, 0);
		WL_IOVAR_SETINT(name, "rrm", val);
	}
#endif /* __CONFIG_VISUALIZATION__ && CONFIG_VISUALIZATION_ENABLED */
	/* Turn WET tunnel mode ON or OFF */
	if ((ap || apsta) && (wet_tunnel_cap)) {
		if (atoi(nvram_safe_get(strcat_r_s(prefix, "wet_tunnel", tmp,
			sizeof(tmp)))) == 1) {
			WL_IOVAR_SETINT(name, "wet_tunnel", 1);
			wet_tunnel_enable = 1;
		} else {
			WL_IOVAR_SETINT(name, "wet_tunnel", 0);
		}
	}

	if (rxchain_pwrsave) {
		str = nvram_get(strcat_r_s(prefix, "rxchain_pwrsave_enable", tmp, sizeof(tmp)));
		if (str) {
			val = strtol(str, NULL, 0);
			WL_IOVAR_SETINT(name, "rxchain_pwrsave_enable", val);
		}

		str = nvram_get(strcat_r_s(prefix, "rxchain_pwrsave_quiet_time", tmp, sizeof(tmp)));
		if (str) {
			val = strtol(str, NULL, 0);
			WL_IOVAR_SETINT(name, "rxchain_pwrsave_quiet_time", val);
		}

		str = nvram_get(strcat_r_s(prefix, "rxchain_pwrsave_pps", tmp, sizeof(tmp)));
		if (str) {
			val = strtol(str, NULL, 0);
			WL_IOVAR_SETINT(name, "rxchain_pwrsave_pps", val);
		}

		str = nvram_get(strcat_r_s(prefix, "rxchain_pwrsave_pps_exit", tmp, sizeof(tmp)));
		if (str) {
			val = strtol(str, NULL, 0);
			WL_IOVAR_SETINT(name, "rxchain_pwrsave_pps_exit", val);
		}

		str = nvram_get(strcat_r_s(prefix, "rxchain_pwrsave_stas_assoc_check",
			tmp, sizeof(tmp)));
		if (str) {
			val = strtol(str, NULL, 0);
			WL_IOVAR_SETINT(name, "rxchain_pwrsave_stas_assoc_check", val);
		}
	}

	for (i = 0; i < bclist->count; i++) {
		int wmf_bss_disab = 0;
		bsscfg = &bclist->bsscfgs[i];

		/* XXXMSSID: The note about setting preauth now does not seem right.
		 * NAS brings the BSS up if it runs, so setting the preauth value
		 * will make it in the bcn/prb. If that is right, we can move this
		 * chunk out of wlconf.
		 */
		/*
		 * Set The WPA2 Pre auth cap. only reason we are doing it here is the driver is down
		 * if we do it in the NAS we need to bring down the interface and up to make
		 * it affect in the  beacons
		 */
		if (ap || (apsta && bsscfg->idx != 0)) {
			set_preauth = 1;
			preauth = nvram_safe_get(strcat_r_s(bsscfg->prefix, "preauth", tmp,
				sizeof(tmp)));
			if (strlen (preauth) != 0) {
				set_preauth = atoi(preauth);
			}
			wlconf_set_preauth(name, bsscfg->idx, set_preauth);
		}

		/* Clear BRCM System level Capability IE */
		memset(&brcm_syscap_ie, 0, sizeof(brcm_prop_ie_t));
		brcm_syscap_ie.type = BRCM_SYSCAP_IE_TYPE;

		/* Add WET TUNNEL to IE */
		if (wet_tunnel_enable)
			brcm_syscap_ie.cap |= BRCM_SYSCAP_WET_TUNNEL;

		if (ap || (apsta && bsscfg->idx != 0)) {
			val = atoi(nvram_safe_get(strcat_r_s(bsscfg->prefix, "bss_maxassoc", tmp,
				sizeof(tmp))));
			if (val > 0) {
#ifdef __CONFIG_DHDAP__
				/* fix for val greater than 32 for DHD */
				if (is_dhd && (val > cfg_max_assoc)) {
					val = cfg_max_assoc;
					/* rewrite the nvram contents */
					snprintf(var, sizeof(var), "%d", val);
					nvram_set(tmp, var);
				}
#endif
				WL_BSSIOVAR_SETINT(name, "bss_maxassoc", bsscfg->idx, val);
			} else if (max_assoc > 0) { /* Set maxassoc same as global if not set */
				snprintf(var, sizeof(var), "%d", max_assoc);
				nvram_set(tmp, var);
			}

			val = atoi(nvram_safe_get(strcat_r_s(bsscfg->prefix,
				"wnm_no_btq_resp", tmp, sizeof(tmp))));
			WL_BSSIOVAR_SETINT(name, "wnm_no_btq_resp", bsscfg->idx, val? 1 : 0);
		}

		/* Set network type */
		val = atoi(nvram_safe_get(strcat_r_s(bsscfg->prefix, "closed", tmp,
			sizeof(tmp))));
		WL_BSSIOVAR_SETINT(name, "closednet", bsscfg->idx, val);

		/* Set the ap isolate mode */
		val = atoi(nvram_safe_get(strcat_r_s(bsscfg->prefix, "ap_isolate", tmp,
			sizeof(tmp))));
#ifdef __CONFIG_DHDAP__
		/* For DHD-AP ap-isolate has to be 1 for intra-bss to work */
		if (is_dhd) {
			DHD_BSSIOVAR_SETINT(name, "ap_isolate", bsscfg->idx, val);
		} else
#endif /* __CONFIG_DHDAP__ */
		WL_BSSIOVAR_SETINT(name, "ap_isolate", bsscfg->idx, val);

		/* Set the MAC filter based probe response mode */
		val = atoi(nvram_safe_get(strcat_r_s(bsscfg->prefix, "probresp_mf", tmp,
			sizeof(tmp))));
		WL_BSSIOVAR_SETINT(name, "probresp_mac_filter", bsscfg->idx, val);

		/* WMF is supported only in AP mode */
		str = nvram_safe_get(strcat_r_s(bsscfg->prefix, "mode", tmp,
			sizeof(tmp)));
		wmf_bss_disab = strcmp(str, "ap");

		/* Set the WMF enable mode */
		if (wmf ||
#ifdef __CONFIG_DHDAP__
			is_dhd ||
#endif
			0) {
#ifdef __CONFIG_DHDAP__
			if (is_dhd) {
				if (wmf_bss_disab) {
					val = 0;
				} else {
					val = atoi(nvram_safe_get(strcat_r_s(bsscfg->prefix,
						"wmf_bss_enable", tmp, sizeof(tmp))));
				}
				DHD_BSSIOVAR_SETINT(name, "wmf_bss_enable", bsscfg->idx, val);

				val = atoi(nvram_safe_get(strcat_r_s(bsscfg->prefix,
					"wmf_psta_disable", tmp, sizeof(tmp))));
				DHD_BSSIOVAR_SETINT(name, "wmf_psta_disable", bsscfg->idx, val);

			} else {
#endif /* __CONFIG_DHDAP__ */
			if (wmf_bss_disab) {
				val = 0;
			} else {
				val = atoi(nvram_safe_get(strcat_r_s(bsscfg->prefix,
					"wmf_bss_enable", tmp, sizeof(tmp))));
			}
			WL_BSSIOVAR_SETINT(name, "wmf_bss_enable", bsscfg->idx, val);

			val = atoi(nvram_safe_get(strcat_r_s(bsscfg->prefix,
				"wmf_psta_disable", tmp, sizeof(tmp))));
			WL_BSSIOVAR_SETINT(name, "wmf_psta_disable", bsscfg->idx, val);
#ifdef __CONFIG_DHDAP__
			}
#endif /* __CONFIG_DHDAP__ */
		}

		/* Set the Multicast Reverse Translation enable mode */
		if (wet || psta || psr) {
			val = atoi(nvram_safe_get(strcat_r_s(bsscfg->prefix,
				"mcast_regen_bss_enable", tmp, sizeof(tmp))));
#ifdef __CONFIG_DHDAP__
			if (is_dhd) {
				DHD_BSSIOVAR_SETINT(name, "mcast_regen_bss_enable",
					bsscfg->idx, val);
			} else {
#endif /* __CONFIG_DHDAP__ */
				WL_BSSIOVAR_SETINT(name, "mcast_regen_bss_enable",
					bsscfg->idx, val);
#ifdef __CONFIG_DHDAP__
			}
#endif /* __CONFIG_DHDAP__ */
		}

		val = atoi(nvram_safe_get(strcat_r_s(bsscfg->prefix,
			"aspm", tmp, sizeof(tmp))));
#ifdef __CONFIG_DHDAP__
		if (is_dhd) {
			dhd_iovar_setint(name, "aspm", val);
		} else
#endif /* __CONFIG_DHDAP__ */
		WL_BSSIOVAR_SETINT(name, "aspm", bsscfg->idx, val);

		/* Configure SYSCAP IE to driver */
		if (brcm_syscap_ie.cap)  {
			wlconf_set_brcm_syscap_ie(name, bsscfg->idx,
				BRCM_PROP_OUI, (uchar *)&(brcm_syscap_ie.type),
				sizeof(brcm_syscap_ie.type) +
				sizeof(brcm_syscap_ie.cap));
		}

		str = nvram_safe_get(strcat_r_s(bsscfg->prefix,
			"rrm", tmp, sizeof(tmp)));
		val = 0;
		if (str) {
			val = strtol(str, NULL, 0);
		}
#if (defined(__CONFIG_VISUALIZATION__) && defined(CONFIG_VISUALIZATION_ENABLED)) || \
	defined(BCM_WBD)
		if (map_mode > 0) {
			val |= (1 << DOT11_RRM_CAP_BCN_PASSIVE) | (1 << DOT11_RRM_CAP_BCN_ACTIVE) |
				(1 << DOT11_RRM_CAP_NEIGHBOR_REPORT);
		}
#endif /* (__CONFIG_VISUALIZATION__ && CONFIG_VISUALIZATION_ENABLED) || BCM_WBD */
		WL_BSSIOVAR_SETINT(name, "rrm", bsscfg->idx, val);

	}

	/* Change LED Duty Cycle */
	leddc = (uint32)strtoul(nvram_safe_get(strcat_r_s(prefix, "leddc", tmp,
		sizeof(tmp))), NULL, 16);
	if (leddc)
		WL_IOVAR_SETINT(name, "leddc", leddc);

	/* Enable or disable the radio */
	val = nvram_match(strcat_r_s(prefix, "radio", tmp, sizeof(tmp)), "0");
	val += WL_RADIO_SW_DISABLE << 16;
	WL_IOCTL(name, WLC_SET_RADIO, &val, sizeof(val));

	/* Get supported phy types */
	WL_IOCTL(name, WLC_GET_PHYLIST, var, sizeof(var));
	nvram_set(strcat_r_s(prefix, "phytypes", tmp, sizeof(tmp)), var);

	/* Get radio IDs */
	*(next = buf) = '\0';
	for (i = 0; i < (int)strlen(var); i++) {
		/* Switch to band */
		val = WLCONF_STR2PHYTYPE(var[i]);
		if (WLCONF_PHYTYPE_11N(val)) {
			WL_GETINT(name, WLC_GET_BAND, &val);
		} else
			val = WLCONF_PHYTYPE2BAND(val);
		WL_IOCTL(name, WLC_SET_BAND, &val, sizeof(val));
		/* Get radio ID on this band */
		WL_IOCTL(name, WLC_GET_REVINFO, &rev, sizeof(rev));
		next += sprintf(next, "%sBCM%X", i ? " " : "",
		                (rev.radiorev & IDCODE_ID_MASK) >> IDCODE_ID_SHIFT);
	}
	nvram_set(strcat_r_s(prefix, "radioids", tmp, sizeof(tmp)), buf);

	wlconf_set_current_phytype_nband_into_nvram(name, prefix);
	WL_GETINT(name, WLC_GET_BAND, &bandtype);

	/* Set up the country code */
	(void) strcat_r_s(prefix, "country_code", tmp, sizeof(tmp));
	country = nvram_get(tmp);
	(void) strcat_r_s(prefix, "country_rev", tmp2, sizeof(tmp2));
	country_rev = nvram_get(tmp2);
	if ((country && country[0] != '\0') && (country_rev && country_rev[0] != '\0')) {
		/* Initialize the wl country parameter */
#if !defined(RDKB) && !defined(BCA_CPEROUTER_RDK)
		strncpy(country_spec.country_abbrev, country, WLC_CNTRY_BUF_SZ-1);
		country_spec.country_abbrev[WLC_CNTRY_BUF_SZ-1] = '\0';
		strncpy(country_spec.ccode, country, WLC_CNTRY_BUF_SZ-1);
		country_spec.ccode[WLC_CNTRY_BUF_SZ-1] = '\0';
		country_spec.rev = atoi(country_rev);

		WL_IOVAR_SET(name, "country", &country_spec, sizeof(country_spec));
#else /* !RDKB && !BCA_CPEROUTER_RDK */
		/* Update country code iovar if nvram is not equal to iovar
		 * country code. Note that settting country code iovar resets channel to a default
		 * value, i.e, 1 or 36. This check for RDKB prevents wlconf wlX up
		 * overwriting the channel selected by acsd2 autochannel command.
		 */
		wl_iovar_get(name, "country", &country_spec, sizeof(country_spec));
		if ((strcmp(country, country_spec.ccode) ||
			atoi(country_rev) != country_spec.rev)) {
			strncpy(country_spec.country_abbrev, country, WLC_CNTRY_BUF_SZ-1);
			country_spec.country_abbrev[WLC_CNTRY_BUF_SZ-1] = '\0';
			strncpy(country_spec.ccode, country, WLC_CNTRY_BUF_SZ-1);
			country_spec.ccode[WLC_CNTRY_BUF_SZ-1] = '\0';
			country_spec.rev = atoi(country_rev);

			WL_IOVAR_SET(name, "country", &country_spec, sizeof(country_spec));
		}
#endif /* !RDKB && !BCA_CPEROUTER_RDK */

		/* Add also country abbreviation override support */
		(void) strcat_r_s(prefix, "country_abbrev_override", tmp, sizeof(tmp));
		country = nvram_get(tmp);
		if (country && country[0] != '\0') {
			WL_IOVAR_SET(name, "country_abbrev_override",
				country, strnlen(country, WLC_CNTRY_BUF_SZ-1) + 1);
		} else {
			WL_IOVAR_SET(name, "country_abbrev_override", "", 1);
		}
	} else {
		/* Get the default country code if undefined */
		wl_iovar_get(name, "country", &country_spec, sizeof(country_spec));

		/* Add the new NVRAM variable */
		nvram_set("wl_country_code", country_spec.ccode);
		(void) strcat_r_s(prefix, "country_code", tmp, sizeof(tmp));
		nvram_set(tmp, country_spec.ccode);
		snprintf(buf, sizeof(buf),  "%d", country_spec.rev);
		nvram_set("wl_country_rev", buf);
		(void) strcat_r_s(prefix, "country_rev", tmp, sizeof(tmp));
		nvram_set(tmp, buf);

		/* Do nvram_commit to prevent losing nvrams after power-cycle */
		nvram_commit();
	}

	/* Get current core revision */
	WL_IOCTL(name, WLC_GET_REVINFO, &rev, sizeof(rev));
	snprintf(buf, sizeof(buf), "%d", rev.corerev);
	nvram_set(strcat_r_s(prefix, "corerev", tmp, sizeof(tmp)), buf);

	if ((rev.chipnum == BCM47162_CHIP_ID) || (rev.chipnum == BCM43236_CHIP_ID)) {
		int pam_mode = WLC_N_PREAMBLE_GF_BRCM; /* default GF-BRCM */

		strcat_r_s(prefix, "mimo_preamble", tmp, sizeof(tmp));
		if (nvram_match(tmp, "mm"))
			pam_mode = WLC_N_PREAMBLE_MIXEDMODE;
		else if (nvram_match(tmp, "gf"))
			pam_mode = WLC_N_PREAMBLE_GF;
		else if (nvram_match(tmp, "auto"))
			pam_mode = -1;
		WL_IOVAR_SETINT(name, "mimo_preamble", pam_mode);
	}

	/* Making default ampdu_density to 8usec in order to improve throughput
	 * of very small packet sizes (64, 88, 128,..).
	 */
	if (rev.chipnum == BCM43217_CHIP_ID)
		WL_IOVAR_SETINT(name, "ampdu_rx_density", AMPDU_DENSITY_8USEC);

	/* Get current phy type */
	WL_IOCTL(name, WLC_GET_PHYTYPE, &phytype, sizeof(phytype));
	snprintf(buf, sizeof(buf), "%s", WLCONF_PHYTYPE2STR(phytype));
	nvram_set(strcat_r_s(prefix, "phytype", tmp, sizeof(tmp)), buf);

	/* Setup regulatory mode */
	strcat_r_s(prefix, "reg_mode", tmp, sizeof(tmp));
	if (nvram_match(tmp, "off")) {
		val = 0;
		WL_IOCTL(name, WLC_SET_REGULATORY, &val, sizeof(val));
		WL_IOCTL(name, WLC_SET_RADAR, &val, sizeof(val));
		WL_IOCTL(name, WLC_SET_SPECT_MANAGMENT, &val, sizeof(val));
	} else if (nvram_match(tmp, "h") || nvram_match(tmp, "strict_h")) {
		val = 0;
		WL_IOCTL(name, WLC_SET_REGULATORY, &val, sizeof(val));
		val = 1;
		WL_IOCTL(name, WLC_SET_RADAR, &val, sizeof(val));
		radar_enab = TRUE;

		if (nvram_match(tmp, "h"))
			val = 1;
		else
			val = 2;

		WL_IOCTL(name, WLC_SET_SPECT_MANAGMENT, &val, sizeof(val));

		/* Set the CAC parameters, if they exist in nvram. */
		if ((str = nvram_get(strcat_r_s(prefix, "dfs_preism", tmp,
			sizeof(tmp))))) {
			val = atoi(str);
			WL_IOVAR_SETINT(name, "dfs_preism", val);
		}

		if ((str = nvram_get(strcat_r_s(prefix, "dfs_postism", tmp,
			sizeof(tmp))))) {
			val = atoi(str);
			WL_IOVAR_SETINT(name, "dfs_postism", val);
		}

		val = atoi(nvram_safe_get(strcat_r_s(prefix, "tpc_db", tmp,
			sizeof(tmp))));
		WL_IOCTL(name, WLC_SEND_PWR_CONSTRAINT, &val, sizeof(val));

		wlconf_dfs_pref_chan_options(name);
	} else if (nvram_match(tmp, "d")) {
		val = 0;
		WL_IOCTL(name, WLC_SET_RADAR, &val, sizeof(val));
		WL_IOCTL(name, WLC_SET_SPECT_MANAGMENT, &val, sizeof(val));
		val = 1;
		WL_IOCTL(name, WLC_SET_REGULATORY, &val, sizeof(val));
	}

	str = nvram_safe_get(strcat_r_s(prefix, "reg_info", tmp, sizeof(tmp)));
	if (strcmp(str, "")) {
		val = atoi(str);
		WL_IOVAR_SETINT(name, "reg_info", val);
	}

	str = nvram_safe_get(strcat_r_s(prefix, "cbp_fcc_conf", tmp, sizeof(tmp)));
	if (strcmp(str, "")) {
		val = atoi(str);
		WL_IOVAR_SETINT(name, "cbp_fcc_conf", val);
	}

	/* Set up number of Tx and Rx streams */
	if (WLCONF_PHYTYPE_11N(phytype)) {
		int count;
		int streams;

		/* Get the number of tx chains supported by the hardware */
		WL_IOVAR_GETINT(name, "hw_txchain", &count);
		/* update NVRAM with capabilities */
		snprintf(var, sizeof(var), "%d", count);
		nvram_set(strcat_r_s(prefix, "hw_txchain", tmp, sizeof(tmp)), var);

		/* Verify that there is an NVRAM param for txstreams, if not create it and
		 * set it to hw_txchain
		 */
		streams = atoi(nvram_safe_get(strcat_r_s(prefix, "txchain", tmp,
			sizeof(tmp))));
		if (streams == 0 || streams > count) {
			/* invalid - NVRAM needs to be fixed/initialized */
			nvram_set(strcat_r_s(prefix, "txchain", tmp, sizeof(tmp)), var);
			streams = count;
		}
		/* Apply user configured txstreams, use 1 if user disabled nmode */
		WL_IOVAR_SETINT(name, "txchain", streams);

		WL_IOVAR_GETINT(name, "hw_rxchain", &count);
		/* update NVRAM with capabilities */
		snprintf(var, sizeof(var), "%d", count);
		nvram_set(strcat_r_s(prefix, "hw_rxchain", tmp, sizeof(tmp)), var);

		/* Verify that there is an NVRAM param for rxstreams, if not create it and
		 * set it to hw_txchain
		 */
		streams = atoi(nvram_safe_get(strcat_r_s(prefix, "rxchain", tmp,
			sizeof(tmp))));
		if (streams == 0 || streams > count) {
			/* invalid - NVRAM needs to be fixed/initialized */
			nvram_set(strcat_r_s(prefix, "rxchain", tmp, sizeof(tmp)), var);
			streams = count;
		}

		/* Apply user configured rxstreams, use 1 if user disabled nmode */
		WL_IOVAR_SETINT(name, "rxchain", streams);
	}

	/* set bandwidth capability for nphy and calculate nbw */
	if (WLCONF_PHYTYPE_11N(phytype)) {
		struct {
			int bandtype;
			uint8 bw_cap;
		} param;

		/* Get the user nmode setting now */
		nmode = AUTO;	/* enable by default for NPHY */
		/* Set n mode */
		strcat_r_s(prefix, "nmode", tmp, sizeof(tmp));
		if (nvram_match(tmp, "0"))
			nmode = OFF;

		WL_IOVAR_SETINT(name, "nmode", (uint32)nmode);

		if (nmode == OFF)
			val = WLC_BW_CAP_20MHZ;
		else
			val = wlconf_bw_cap(prefix, bandtype);

		val &= WLC_BW_CAP_UNRESTRICTED;

		/* record the bw here */
		if (val == WLC_BW_CAP_UNRESTRICTED) {
			if (phytype == PHY_TYPE_AC) {
				if (cap_320)
					nbw = WL_CHANSPEC_BW_320;
				else if (cap_160)
					nbw = WL_CHANSPEC_BW_160;
				else
					nbw = WL_CHANSPEC_BW_80;
			} else {
				nbw = WL_CHANSPEC_BW_40;
			}
		} else if (val == WLC_BW_CAP_320MHZ)
			nbw = WL_CHANSPEC_BW_320;
		else if (val == WLC_BW_CAP_160MHZ)
			nbw = WL_CHANSPEC_BW_160;
		else if (val == WLC_BW_CAP_80MHZ)
			nbw = WL_CHANSPEC_BW_80;
		else if (val == WLC_BW_CAP_40MHZ)
			nbw = WL_CHANSPEC_BW_40;

		param.bandtype = bandtype;
		param.bw_cap = (uint8) val;
		nvr_bw_cap = (uint8) (val & WLC_BW_CAP_320MHZ); /* backup for later comparisons */

		WL_IOVAR_SET(name, "bw_cap", &param, sizeof(param));
	} else {
		/* Save n mode to OFF */
		nvram_set(strcat_r_s(prefix, "nmode", tmp, sizeof(tmp)), "0");
	}

	/* on 160MHz effect dyn160 setting when capable */
	str = nvram_safe_get(strcat_r_s(prefix, "dyn160", tmp, sizeof(tmp)));
	/* validate before setting */
	if (cap_dyn160 && str != NULL && str[0] != '\0' && str[0] >= '0' && str[0] <= '1') {
		val = atoi(str);
		WL_IOVAR_SETINT(name, "dyn160", (uint32)val);
	}

	/* Set dis_ch_grp_user */
	if ((str = nvram_get(strcat_r_s(prefix, "dis_ch_grp_user", tmp,
		sizeof(tmp)))) != NULL) {
		uint32 dis_ch_grp_user = (uint32)strtoul(str, NULL, 0);
		WL_IOVAR_SETINT(name, "dis_ch_grp_user", dis_ch_grp_user);
	}

	/* Dual 6G Low and High band locked - only applicable for 6G band */
	if (bandtype == WLC_BAND_6G &&
		(str = nvram_get(strcat_r_s(prefix, "6g_band_lock", tmp, sizeof(tmp)))) != NULL &&
		str[0] >= '0' && str[0] <= '2') {
		uint8 _6g_band_lock = (uint8)strtoul(str, NULL, 0);

		WL_IOVAR_SETINT(name, "6g_band_lock", _6g_band_lock);
		is_6g_high = (_6g_band_lock == WL_6G_BAND_LOCK_TYPE_HIGH);
		if ((str = nvram_get(strcat_r_s(prefix, "6g_band_lock_chan", tmp, sizeof(tmp))))
				!= NULL) {
			uint8 _6g_band_lock_ch = (uint8)strtoul(str, NULL, 0);
			/* Driver will validate channel range */
			WL_IOVAR_SETINT(name, "6g_band_lock_chan", _6g_band_lock_ch);
		}
	}

#ifdef WL_ANTGAIN6G
	/* Load antgaint 6G data */
	if (wlconf_load_antgain_6g_data(name)) {
		printf("wlconf(%s): failed to load ant 6g data\n", __FUNCTION__);
	}
#endif /* WL_ANTGAIN6G */

	/* Use chanspec to set the channel */
	if ((str = nvram_get(strcat_r_s(prefix, "chanspec", tmp,
		sizeof(tmp)))) != NULL) {
		uint32 dis_ch_grp;

		chanspec = wf_chspec_aton(str);
		nvr_chanspec = chanspec;
#if defined(RDKB) || defined(BCA_CPEROUTER_RDK)
		char cmd[16] = "\0";
		char pid_str[32] = "\0";
		FILE *fp;

		snprintf(cmd, sizeof(cmd), "pidof acsd2");

		if ((fp = popen(cmd, "r")) == NULL) {
			printf("%s: popen %s error\n", __FUNCTION__, cmd);
		} else {
			if (fgets(pid_str, sizeof(pid_str), fp) == NULL && !feof(fp)) {
				printf("%s: fgets failed\n", __FUNCTION__);
			}
		}

		pclose(fp);
#endif /* RDKB || BCA_CPEROUTER_RDK */

		/* Get the dis_ch_grp to set the initial channel */
		WL_IOVAR_GETINT(name, "dis_ch_grp", (int *)&dis_ch_grp);

		/* For Auto-Channel selection, set an initial chanspec based on band.
		 * ACSD will later select the best channel based on maximum available BW.
		 */
#if defined(RDKB) || defined(BCA_CPEROUTER_RDK)
		if ((!strcmp(str, "0") && !strcmp(pid_str, "\0")) ||
				(access("/tmp/dpd_in_progress", F_OK) == 0)) {
#else
		if (!strcmp(str, "0")) {
#endif /* RDKB || BCA_CPEROUTER_RDK */
			uint8 chan, center_ch = 0;
			uint32 chspec_bw;
			chanspec_t bw_cap_chspec = 0;

			switch (bandtype) {
			case WLC_BAND_2G:
				chanspec = WL_CHSPEC_DEF_2G;
				break;
			case WLC_BAND_5G:
				nvr_chanspec = 0;
				if (dis_ch_grp == WL_RADIO_CHAN_5GL) {
					chanspec = WL_CHSPEC_DEF_5G_L;
				} else if (dis_ch_grp == WL_RADIO_CHAN_5GH) {
					chanspec = WL_CHSPEC_DEF_5G_H;
				} else {
					/* Read back chanspec from the driver */
					WL_IOVAR_GET(name, "chanspec", (void *)&chanspec,
						sizeof(chanspec));
				}
				break;
			case WLC_BAND_6G:
				chanspec = WL_CHSPEC_DEF_6G;
				if (is_6g_high) {
					chanspec = WL_CHSPEC_DEF_6G_H;
				}
				break;
			}

			/* Create chanspec with bw_cap bandwidth */
			chan = wf_chspec_primary20_chan(chanspec);
			if (WL_BW_CAP_320MHZ(nvr_bw_cap)) {
				chspec_bw = WL_CHANSPEC_BW_320;
			} else if (WL_BW_CAP_160MHZ(nvr_bw_cap)) {
				chspec_bw = WL_CHANSPEC_BW_160;
			} else if (WL_BW_CAP_80MHZ(nvr_bw_cap)) {
				chspec_bw = WL_CHANSPEC_BW_80;
			} else if (WL_BW_CAP_40MHZ(nvr_bw_cap)) {
				chspec_bw = WL_CHANSPEC_BW_40;
			} else {
				chspec_bw = WL_CHANSPEC_BW_20;
			}

			if (chspec_bw == WL_CHANSPEC_BW_320 && is_6g_high) {
				center_ch = wf_6G_primary20_ch_to_center_ch(chan,
						WF_SCHEME_320_1, chspec_bw);
				bw_cap_chspec = wf_create_chspec(chan, center_ch, chspec_bw,
						BANDTYPE_CHSPEC(bandtype));
			} else {
				bw_cap_chspec = wf_channel2chspec(chan, chspec_bw,
						BANDTYPE_CHSPEC(bandtype));
			}
			if (wf_chspec_valid(bw_cap_chspec)) {
				chanspec = bw_cap_chspec;
			}
		}

		if (chanspec) {
			WL_IOVAR_SETINT(name, "chanspec", (uint32)chanspec);
		}
	}

	/* set bw_switch_160 only for 43684b1 */
	if ((rev.corerev == 129) && (rev.coreminorrev < 2)) {
		/* read from nvram only for 160 capable interfaces */
		if (bandtype != WLC_BAND_2G && wlconf_is_160(nvr_chanspec, nvr_bw_cap)) {
			str = nvram_safe_get(strcat_r_s(prefix, "bw_switch_160", tmp,
				sizeof(tmp)));
			/* if nvram is properly set, apply value from nvram to firmware */
			if (str && str[0] && str[0] >= '0' && str[0] <= '2') {
				val = atoi(str);
				WL_IOVAR_SETINT(name, "bw_switch_160", (uint32)val);
				WLCONF_DBG("interface %s set bw_switch_160 to %d\n", name, val);
			}
			/* if nvram is not (properly) set, leave 160 capability to firmware
			 *  defaults; do not override
			 */
		} else {
			/* override to 1(FW default) to for all other cases(non-160/2G) */
			val = 1; /* default value to set */
			WL_IOVAR_SETINT(name, "bw_switch_160", (uint32)val);
			WLCONF_DBG("interface %s set bw_switch_160 to %d\n", name, val);
		}
	}
	/* Legacy method of setting channels (for compatibility) */
	/* Set channel before setting gmode or rateset */
	/* Manual Channel Selection - when channel # is not 0 */
	val = atoi(nvram_safe_get(strcat_r_s(prefix, "channel", tmp, sizeof(tmp))));
	if ((chanspec == 0) && val && !WLCONF_PHYTYPE_11N(phytype)) {
		WL_SETINT(name, WLC_SET_CHANNEL, val);
		if (ret) {
			/* Use current channel (card may have changed) */
			WL_IOCTL(name, WLC_GET_CHANNEL, &ci, sizeof(ci));
			snprintf(buf, sizeof(buf), "%d", ci.target_channel);
			nvram_set(strcat_r_s(prefix, "channel", tmp, sizeof(tmp)), buf);
		}
	} else if ((chanspec == 0) && val && WLCONF_PHYTYPE_11N(phytype)) {
		uint channel;
		uint nctrlsb = 0;
		uint cspecband = BANDTYPE_CHSPEC(bandtype);

		channel = val;

		if (nbw == WL_CHANSPEC_BW_160) {
			/* Get Ctrl SB for 160MHz channel */
			str = nvram_safe_get(strcat_r_s(prefix, "nctrlsb", tmp,
				sizeof(tmp)));

			/* Adjust the channel to be center channel */
			channel = channel + CH_80MHZ_APART - CH_10MHZ_APART;

			if (!strcmp(str, "lll")) {
				nctrlsb = WL_CHANSPEC_CTL_SB_LLL;
			} else if (!strcmp(str, "llu")) {
				nctrlsb = WL_CHANSPEC_CTL_SB_LLU;
				channel -= CH_20MHZ_APART;
			} else if (!strcmp(str, "lul")) {
				nctrlsb = WL_CHANSPEC_CTL_SB_LUL;
				channel -= 2 * CH_20MHZ_APART;
			} else if (!strcmp(str, "luu")) {
				nctrlsb = WL_CHANSPEC_CTL_SB_LUU;
				channel -= 3 * CH_20MHZ_APART;
			} else if (!strcmp(str, "ull")) {
				nctrlsb = WL_CHANSPEC_CTL_SB_ULL;
				channel -= 4 * CH_20MHZ_APART;
			} else if (!strcmp(str, "ulu")) {
				nctrlsb = WL_CHANSPEC_CTL_SB_ULU;
				channel -= 5 * CH_20MHZ_APART;
			} else if (!strcmp(str, "uul")) {
				nctrlsb = WL_CHANSPEC_CTL_SB_UUL;
				channel -= 6 * CH_20MHZ_APART;
			} else if (!strcmp(str, "uuu")) {
				nctrlsb = WL_CHANSPEC_CTL_SB_UUU;
				channel -= 7 * CH_20MHZ_APART;
			}

		} else if (nbw == WL_CHANSPEC_BW_80) {
			/* Get Ctrl SB for 80MHz channel */
			str = nvram_safe_get(strcat_r_s(prefix, "nctrlsb", tmp,
				sizeof(tmp)));

			/* Adjust the channel to be center channel */
			channel = channel + CH_40MHZ_APART - CH_10MHZ_APART;

			if (!strcmp(str, "ll")) {
				nctrlsb = WL_CHANSPEC_CTL_SB_LL;
			} else if (!strcmp(str, "lu")) {
				nctrlsb = WL_CHANSPEC_CTL_SB_LU;
				channel -= CH_20MHZ_APART;
			} else if (!strcmp(str, "ul")) {
				nctrlsb = WL_CHANSPEC_CTL_SB_UL;
				channel -= 2 * CH_20MHZ_APART;
			} else if (!strcmp(str, "uu")) {
				nctrlsb = WL_CHANSPEC_CTL_SB_UU;
				channel -= 3 * CH_20MHZ_APART;
			}

		} else if (nbw == WL_CHANSPEC_BW_40) {
			/* Get Ctrl SB for 40MHz channel */
			str = nvram_safe_get(strcat_r_s(prefix, "nctrlsb", tmp,
				sizeof(tmp)));

			/* Adjust the channel to be center channel */
			if (!strcmp(str, "lower")) {
				nctrlsb = WL_CHANSPEC_CTL_SB_LOWER;
				channel = channel + 2;
			} else if (!strcmp(str, "upper")) {
				nctrlsb = WL_CHANSPEC_CTL_SB_UPPER;
				channel = channel - 2;
			}
		}

		/* band | BW | CTRL SB | Channel */
		chanspec |= (cspecband | nbw | nctrlsb | channel);
		WL_IOVAR_SETINT(name, "chanspec", (uint32)chanspec);
	}

	/* Set gmode */
	if (bandtype == WLC_BAND_2G) {
		int override = WLC_PROTECTION_OFF;
		int control = WLC_PROTECTION_CTL_OFF;

		/* Set gmode */
		gmode = atoi(nvram_safe_get(strcat_r_s(prefix, "gmode", tmp, sizeof(tmp))));
		WL_IOCTL(name, WLC_SET_GMODE, &gmode, sizeof(gmode));

		/* Set gmode protection override and control algorithm */
		strcat_r_s(prefix, "gmode_protection", tmp, sizeof(tmp));
		if (nvram_match(tmp, "auto")) {
			override = WLC_PROTECTION_AUTO;
			control = WLC_PROTECTION_CTL_OVERLAP;
		}
		WL_IOCTL(name, WLC_SET_GMODE_PROTECTION_OVERRIDE, &override, sizeof(override));
		WL_IOCTL(name, WLC_SET_PROTECTION_CONTROL, &control, sizeof(control));
	}

	/* Set nmode_protection */
	if (WLCONF_PHYTYPE_11N(phytype)) {
		int override = WLC_PROTECTION_OFF;
		int control = WLC_PROTECTION_CTL_OFF;

		/* Set n protection override and control algorithm */
		str = nvram_get(strcat_r_s(prefix, "nmode_protection", tmp, sizeof(tmp)));
		if (!str || !strcmp(str, "auto")) {
			override = WLC_PROTECTION_AUTO;
			control = WLC_PROTECTION_CTL_OVERLAP;
		}

		WL_IOVAR_SETINT(name, "nmode_protection_override",
		                (uint32)override);
		WL_IOCTL(name, WLC_SET_PROTECTION_CONTROL, &control, sizeof(control));
	}

	/* Reset to hardware rateset (band may have changed) */
	WL_IOCTL(name, WLC_GET_RATESET, &rs, sizeof(wl_rateset_t));
	WL_IOCTL(name, WLC_SET_RATESET, &rs, sizeof(wl_rateset_t));

	/* Set vlan_prio_mode */
	{
		uint32 mode = OFF; /* default */

		strcat_r_s(prefix, "vlan_prio_mode", tmp, sizeof(tmp));

		if (nvram_match(tmp, "on"))
			mode = ON;

		WL_IOVAR_SETINT(name, "vlan_mode", mode);
	}

	/* Get bluetooth coexistance(BTC) mode */
	btc_mode = atoi(nvram_safe_get(strcat_r_s(prefix, "btc_mode", tmp, sizeof(tmp))));

	/* Set the AMPDU and AMSDU options based on the N-mode */
	wme_global = wlconf_ampdu_amsdu_set(name, prefix, nmode, btc_mode);

	/* for amsdu_max_msdu_num - goes to Bits 63,64 in Extended Cap */
	if (ap || apsta) {
		str = nvram_safe_get(strcat_r_s(prefix, "amsdu_max_msdu_num", tmp,
			sizeof(tmp)));
		if (strcmp(str, "")) {
			WL_IOVAR_SETINT(name, "amsdu_max_msdu_num", atoi(str));
		}
	}

	/* Now that wme_global is known, check per-BSS disable settings */
	for (i = 0; i < bclist->count; i++) {
		char *subprefix;
		bsscfg = &bclist->bsscfgs[i];

		subprefix = apsta ? prefix : bsscfg->prefix;

		/* For each BSS, check WME; make sure wme is set properly for this interface */
		strcat_r_s(subprefix, "wme", tmp, sizeof(tmp));
		nvram_set(tmp, wme_global ? "on" : "off");

		str = nvram_safe_get(strcat_r_s(bsscfg->prefix, "wme_bss_disable", tmp,
			sizeof(tmp)));
		val = (str[0] == '1') ? 1 : 0;
		WL_BSSIOVAR_SETINT(name, "wme_bss_disable", bsscfg->idx, val);
		/* set APSD */
		str = nvram_safe_get(strcat_r_s(bsscfg->prefix, "wme_apsd", tmp,
			sizeof(tmp)));
		apsd = strcmp(str, "on") ? 0 : 1;
		WL_BSSIOVAR_SETINT(name, "wme_apsd", bsscfg->idx, apsd);
	}

	/*
	* Set operational capabilities required for stations
	* to associate to the BSS. Per-BSS setting.
	*/
	for (i = 0; i < bclist->count; i++) {
		bsscfg = &bclist->bsscfgs[i];
		str = nvram_safe_get(strcat_r_s(bsscfg->prefix, "bss_opmode_cap_reqd", tmp,
			sizeof(tmp)));
		val = atoi(str);
		WL_BSSIOVAR_SETINT(name, "mode_reqd", bsscfg->idx, val);
	}

	/* Get current rateset (gmode may have changed) */
	WL_IOCTL(name, WLC_GET_CURR_RATESET, &rs, sizeof(wl_rateset_t));

	strcat_r_s(prefix, "rateset", tmp, sizeof(tmp));
	if (nvram_match(tmp, "all")) {
		/* Make all rates basic */
		for (i = 0; i < (int)rs.count; i++)
			rs.rates[i] |= 0x80;
	} else if (nvram_match(tmp, "12")) {
		/* Make 1 and 2 basic */
		for (i = 0; i < (int)rs.count; i++) {
			if ((rs.rates[i] & 0x7f) == 2 || (rs.rates[i] & 0x7f) == 4)
				rs.rates[i] |= 0x80;
			else
				rs.rates[i] &= ~0x80;
		}
	} else if (nvram_match(tmp, "ofdmonly")) {
		/* ofdm basic rate are 6, 12 and 24Mpbs */
		wl_rateset_t ofdm_rates = {
			8,
			{ /*    6b,   9,    12b,  18,   24b,  36,   48,   54 Mbps */
				0x8c, 0x12, 0x98, 0x24, 0xb0, 0x48, 0x60, 0x6c
			}
		};
		memcpy((char*)&rs, (char*)&ofdm_rates, sizeof(ofdm_rates));
	}
#ifndef __CONFIG_STBAP__
	if (phytype != PHY_TYPE_SSN && phytype != PHY_TYPE_LCN) {
		/* Set BTC mode */
		if (!wl_iovar_setint(name, "btc_mode", btc_mode)) {
			if (btc_mode == WL_BTC_PREMPT) {
				wl_rateset_t rs_tmp = rs;
				/* remove 1Mbps and 2 Mbps from rateset */
				for (i = 0, rs.count = 0; i < (int)rs_tmp.count; i++) {
					if ((rs_tmp.rates[i] & 0x7f) == 2 ||
					    (rs_tmp.rates[i] & 0x7f) == 4)
						continue;
					rs.rates[rs.count++] = rs_tmp.rates[i];
				}
			}
		}
	}
#endif /* __CONFIG_STBAP__ */

	/* Set rateset */
	WL_IOCTL(name, WLC_SET_RATESET, &rs, sizeof(wl_rateset_t));

	/* Overwrite rateset per supported rate bitmap control if enabled */
	rateset_overwrite_by_supportedRatesBitmap(name, prefix);

	/* Set bss beacon rate (force_bcn_rspec) in 500Kbps unit */
	for (i = 0; i < bclist->count; i++) {
		bsscfg = &bclist->bsscfgs[i];
		str = nvram_safe_get(strcat_r_s(bsscfg->prefix, "force_bcn_rspec", tmp,
			sizeof(tmp)));
		val = atoi(str);
		if (val == 12 || val == 24 || val == 48 || val == 2 || val == 4 ||
				val == 11 || val == 22) {
			WL_BSSIOVAR_SETINT(name, "force_bcn_rspec", bsscfg->idx, val);
		}
	}

	/* Allow short preamble settings for the following:
	 * 11b - short/long
	 * 11g - short /long in GMODE_LEGACY_B and GMODE_AUTO gmodes
	 *	 GMODE_PERFORMANCE and GMODE_LRS will use short and long
	 *	 preambles respectively, by default
	 * 11n - short/long applicable in 2.4G band only
	 */
	if (phytype == PHY_TYPE_B ||
	    (WLCONF_PHYTYPE_11N(phytype) && (bandtype == WLC_BAND_2G)) ||
	    ((phytype == PHY_TYPE_G || phytype == PHY_TYPE_LP) &&
	     (gmode == GMODE_LEGACY_B || gmode == GMODE_AUTO))) {
		strcat_r_s(prefix, "plcphdr", tmp, sizeof(tmp));
		if (nvram_match(tmp, "long"))
			val = WLC_PLCP_AUTO;
		else
			val = WLC_PLCP_SHORT;

		WL_IOCTL(name, WLC_SET_PLCPHDR, &val, sizeof(val));
	}

	/* Set rate in 500 Kbps units */
	val = atoi(nvram_safe_get(strcat_r_s(prefix, "rate", tmp, sizeof(tmp)))) / 500000;

	/* Convert Auto mcsidx to Auto rate */
	if (WLCONF_PHYTYPE_11N(phytype) && (nmode != OFF)) {
		int mcsidx = atoi(nvram_safe_get(strcat_r_s(prefix, "nmcsidx", tmp,
			sizeof(tmp))));

		/* -1 mcsidx used to designate AUTO rate */
		if (mcsidx == -1)
			val = 0;
	}

	/* 1Mbps and 2 Mbps are not allowed in BTC pre-emptive mode */
	if (btc_mode == WL_BTC_PREMPT && (val == 2 || val == 4))
		/* Must b/g band.  Set to 5.5Mbps */
		val = 11;

	/* it is band-blind. try each band */
	error_bg = wl_iovar_setint(name, "2g_rate", val);
	error_a = wl_iovar_setint(name, "5g_rate", val);
	error_6g = wl_iovar_setint(name, "6g_rate", val);

	if (error_bg && error_a && error_6g) {
		/* none succeeded. Try default rate (card may have changed) */
		val = 0;

		error_bg = wl_iovar_setint(name, "2g_rate", val);
		error_a = wl_iovar_setint(name, "5g_rate", val);
		error_6g = wl_iovar_setint(name, "6g_rate", val);

		snprintf(buf, sizeof(buf), "%d", val);
		nvram_set(strcat_r_s(prefix, "rate", tmp, sizeof(tmp)), buf);
	}

	/* check if nrate needs to be applied */
	if (nmode != OFF) {
		uint32 nrate = 0;
		int mcsidx = atoi(nvram_safe_get(strcat_r_s(prefix, "nmcsidx", tmp,
			sizeof(tmp))));
		bool ismcs = (mcsidx >= 0);

		/* mcsidx of 32 is valid only for 40 Mhz */
		if (mcsidx == 32 && nbw == WL_CHANSPEC_BW_20) {
			mcsidx = -1;
			ismcs = FALSE;
			nvram_set(strcat_r_s(prefix, "nmcsidx", tmp, sizeof(tmp)), "-1");
		}

		/* Use nrate iovar only for MCS rate. */
		if (ismcs) {
			nrate |= WL_RSPEC_ENCODE_HT;
			nrate |= mcsidx & WL_RSPEC_RATE_MASK;

			WL_IOVAR_SETINT(name, "nrate", nrate);
		}
	}

	/* Set multicast rate in 500 Kbps units */
	val = atoi(nvram_safe_get(strcat_r_s(prefix, "mrate", tmp, sizeof(tmp)))) / 500000;
	/* 1Mbps and 2 Mbps are not allowed in BTC pre-emptive mode */
	if (btc_mode == WL_BTC_PREMPT && (val == 2 || val == 4))
		/* Must b/g band.  Set to 5.5Mbps */
		val = 11;

	/* it is band-blind. try each band */
	error_bg = wl_iovar_setint(name, "2g_mrate", val);
	error_a = wl_iovar_setint(name, "5g_mrate", val);
	error_6g = wl_iovar_setint(name, "6g_mrate", val);

	if (error_bg && error_a && error_6g) {
		/* Try default rate (card may have changed) */
		val = 0;

		WL_IOVAR_SETINT(name, "2g_mrate", val);
		WL_IOVAR_SETINT(name, "5g_mrate", val);
		WL_IOVAR_SETINT(name, "6g_mrate", val);

		snprintf(buf, sizeof(buf), "%d", val);
		nvram_set(strcat_r_s(prefix, "mrate", tmp, sizeof(tmp)), buf);
	}

	/* set vht mcs */
	if (WLCONF_PHYTYPE_11N(phytype)) {
		str = nvram_get(strcat_r_s(prefix, "vmcsidx", tmp, sizeof(tmp)));
		if (str != NULL) {
			int vmcsidx = atoi(str);
			/* -1 vmcsidx used to designate AUTO rate */
			if (vmcsidx >= 0 && vmcsidx <= 11) {
				int Nss = 0, streams;

				streams = atoi(nvram_safe_get(strcat_r_s(prefix, "txchain", tmp,
					sizeof(tmp))));
				if (streams == 0) {
					Nss = 1;
				} else {
					/* count the number of bits set */
					for (i = 0; i < 4; i++) {
						if (streams & (1 << i)) {
							Nss += streams & 1;
						}
					}
				}
				val = WL_RSPEC_ENCODE_VHT;	/* 11ac VHT */
				val |= (Nss << WL_RSPEC_VHT_NSS_SHIFT) | vmcsidx;
				WL_IOVAR_SETINT(name, "2g_rate", (int)val);
				WL_IOVAR_SETINT(name, "5g_rate", (int)val);
				WL_IOVAR_SETINT(name, "6g_rate", (int)val);
			}
		}
	}

	/* Set fragmentation threshold */
	val = atoi(nvram_safe_get(strcat_r_s(prefix, "frag", tmp, sizeof(tmp))));
	WL_IOVAR_SETINT(name, "fragthresh", val);

	/* Set RTS threshold */
	val = atoi(nvram_safe_get(strcat_r_s(prefix, "rts", tmp, sizeof(tmp))));
	WL_IOVAR_SETINT(name, "rtsthresh", val);

	/* Set DTIM period */
	val = atoi(nvram_safe_get(strcat_r_s(prefix, "dtim", tmp, sizeof(tmp))));
	WL_IOCTL(name, WLC_SET_DTIMPRD, &val, sizeof(val));

	/* Set beacon period */
	val = atoi(nvram_safe_get(strcat_r_s(prefix, "bcn", tmp, sizeof(tmp))));
	WL_IOCTL(name, WLC_SET_BCNPRD, &val, sizeof(val));

	/* Set beacon loss timeout */
	str = nvram_safe_get(strcat_r_s(prefix, "txbcn_timeout", tmp, sizeof(tmp)));
	if (strlen(str)) {
		WL_IOVAR_SETINT(name, "txbcn_timeout", atoi(str));
	}

	/* Set SW probe response */
	val = atoi(nvram_safe_get(strcat_r_s(prefix, "probresp_sw", tmp, sizeof(tmp))));
	WL_IOVAR_SETINT(name, "probresp_sw", val);

	/* Update vht_features only if explicitly updated by NVRAM */
	if (phytype == PHY_TYPE_AC) {
		val = atoi(nvram_safe_get(strcat_r_s(prefix, "vhtmode", tmp, sizeof(tmp))));
		if (val != -1) {
			WL_IOVAR_SETINT(name, "vhtmode", val);
		}

		val = atoi(nvram_safe_get(strcat_r_s(prefix, "vht_features", tmp,
			sizeof(tmp))));
		if (val != -1) {
			WL_IOVAR_SETINT(name, "vht_features", val);
		}
	}

	/* Set IAPP config */
	val = atoi(nvram_safe_get(strcat_r_s(prefix, "iapp", tmp, sizeof(tmp))));
	if (val != -1) {
		WL_IOVAR_SETINT(name, "iapp", val);
	}

#if defined(RDKB) || defined(BCA_CPEROUTER_RDK)
	/* Set default oper_stands when it is missing */
	oper_stands = nvram_get(strcat_r_s(prefix, "oper_stands", tmp, sizeof(tmp)));
	if (oper_stands == NULL) {
		/* Set default oper_stands when it is missing */
		oper_stands = wlconf_oper_stands(name, bandtype);
		nvram_set(strcat_r_s(prefix, "oper_stands", tmp, sizeof(tmp)), oper_stands);
	}
#endif /* RDKB || BCA_CPEROUTER_RDK */

	/* For 11ax device, update he features only if explicitly updated by NVRAM */
	if (cap_11ax) {
		int he_features = atoi(nvram_safe_get(strcat_r_s(prefix, "he_features", tmp,
			sizeof(tmp))));
		val = he_features;
#if (defined(RDKB) || defined(BCA_CPEROUTER_RDK)) && !defined(RDKB_ONE_WIFI)
		/* 80211ax for 2G band will be enabled only when rfc_allow_11ax is defined
		 * and set to one on RDKB platforms
		 */

		val = (((strstr(oper_stands, "ax")) || (strstr(oper_stands, "be"))) ?
				he_features : 0);
		if (bandtype == WLC_BAND_2G) {
			str = nvram_get(strcat_r_s(prefix, "rfc_allow_11ax", tmp,
				sizeof(tmp)));
			if ((str == NULL) || (atoi(str) == 0)) val = 0;
		}
#endif /* (RDKB || BCA_CPEROUTER_RDK) && !RDKB_ONE_WIFI */
		WL_HEIOVAR_SETINT(name, "he", "features", he_features);
		WL_HEIOVAR_SETINT(name, "he", "enab", (val != 0));
	}

	/* For 11be device, update eht features only if explicitly updated by NVRAM */
	if (cap_11be) {
		str = nvram_safe_get(strcat_r_s(prefix, "eht_features", tmp,
			sizeof(tmp)));
		if (str[0] != '\0') {
			val = atoi(str);
			WL_EHTIOVAR_SETINT(name, "eht", "features", val);
			WL_EHTIOVAR_SETINT(name, "eht", "enab", (val != 0));
		}
		str = nvram_safe_get(strcat_r_s(prefix, "epcs_enab", tmp, sizeof(tmp)));
		if (str[0] != '\0') {
			val = atoi(str);
			WL_EHTIOVAR_SETINT(name, "eht", "epcs_enab", val);
		}
		str = nvram_safe_get(strcat_r_s(prefix, "eht_punct_features", tmp,
			sizeof(tmp)));
		if (str[0] != '\0') {
			val = (uint32)strtoul(str, NULL, 0);
			WL_EHTIOVAR_SETINT(name, "eht", "punct_features", val);
		}

		for (i = 0; i < bclist->count; i++) {
			bsscfg = &bclist->bsscfgs[i];
#if defined(RDKB) || defined(BCA_CPEROUTER_RDK)
			val = -1;
#else
			val = 1;
#endif
			str = nvram_get(strcat_r_s(bsscfg->prefix, "eht_bssehtmode", tmp,
				sizeof(tmp)));
			if (str && (str[0] == '0' || str[0] == '1') && !str[1]) {
				val = atoi(str);
			}
#if defined(RDKB) || defined(BCA_CPEROUTER_RDK)
			/* Disable Eht mode when 11be is not in oper_stands */
			if (val == -1)
				val =  (strstr(oper_stands, "be")) ? 1 : 0;
			else
				val = (!(strstr(oper_stands, "be"))) ? 0 : val;
#endif /* defined(RDKB) || defined(BCA_CPEROUTER_RDK) */
			if ((val == 0) || (val == 1))
				WL_EHTIOVAR_SETINT(bsscfg->ifname, "eht", "bssehtmode", val);
		}

		/* Configure number of AQM available to use */
		str = nvram_get(strcat_r_s(prefix, "aqm_avail", tmp, sizeof(tmp)));
		if (str && str[0]) {
			/* get the # of AQM avail */
			val = atoi(str);
			WL_IOVAR_SETINT(name, "aqm_avail", val);
		}
	}

	/* For 11ax/11be devices */
	if (cap_11ax || cap_11be) {
		str = nvram_safe_get(strcat_r_s(prefix, "umsched_ban_nonbrcm_160sta", tmp,
			sizeof(tmp)));
		if (str) {
			val = atoi(str);
			WL_MSCHED_IOVAR_SETINT(name, "umsched", "ban_nonbrcm_160sta", val);
		}

		str = nvram_safe_get(strcat_r_s(prefix, "umsched_brcm_only", tmp,
			sizeof(tmp)));
		if (str) {
			val = atoi(str);
			WL_MSCHED_IOVAR_SETINT(name, "umsched", "brcm_only", val);
		}

		str = nvram_safe_get(strcat_r_s(prefix, "twt", tmp,
			sizeof(tmp)));
		if (str && strlen(str)) {
			val = atoi(str);
			WL_TWTIOVAR_SETINT(name, "twt", "enab", val);
		}
	}

	/* allow MMU only for BRCM clients */
	val = 0;
	str = nvram_safe_get(strcat_r_s(prefix, "umsched_brcm_only_bmap", tmp,
		sizeof(tmp)));
	if (str && (str[0] != '\0')) {
		val = atoi(str);
		WL_MSCHED_IOVAR_SETINT(name, "umsched", "brcm_only_bmap", val);
	}

	/* minimum required RSSI for UL MUMIMO admission */
	val = 0;
	str = nvram_safe_get(strcat_r_s(prefix, "umsched_min_mumimo_rssi", tmp,
		sizeof(tmp)));
	if (str && (str[0] != '\0')) {
		val = atoi(str);
		WL_MSCHED_IOVAR_SETINT(name, "umsched", "min_mumimo_rssi", val);
	}

	/* Set maxn for UL OFDMA */
	str = nvram_safe_get(strcat_r_s(prefix, "umsched_maxn", tmp, sizeof(tmp)));
	if (str) {
		char *ptr;
		int bw;
		while (*str) {
			bw = atoi(str);
			ptr = strstr(str, ":");
			if (ptr) {
				str = ++ptr;
				val = atoi(str);
				WL_MSCHED_IOVAR_SETMAXN(name, "umsched", "maxn", bw, val);
				ptr = strstr(str, ",");
				if (ptr) {
					str = ++ptr;
				} else break;
			} else break;
		}
	}

	/* Set maxn for DL OFDMA */
	str = nvram_safe_get(strcat_r_s(prefix, "msched_maxn", tmp, sizeof(tmp)));
	if (str) {
		char *ptr;
		int bw;
		while (*str) {
			bw = atoi(str);
			ptr = strstr(str, ":");
			if (ptr) {
				str = ++ptr;
				val = atoi(str);
				WL_MSCHED_IOVAR_SETMAXN(name, "msched", "maxn", bw, val);
				ptr = strstr(str, ",");
				if (ptr) {
					str = ++ptr;
				} else break;
			} else break;
		}
	}

	{
		/* Set max_muclients e.g., wl -i wl0 max_muclients -dlmmu 2 */
		const int dlmmu = strtoul(nvram_safe_get(strcat_r_s(prefix,
			"max_muclients_dlmmu", tmp, sizeof(tmp))), NULL, 0);
		const int dlofdma = strtoul(nvram_safe_get(strcat_r_s(prefix,
			"max_muclients_dlofdma", tmp, sizeof(tmp))), NULL, 0);
		const int ulofdma = strtoul(nvram_safe_get(strcat_r_s(prefix,
			"max_muclients_ulofdma", tmp, sizeof(tmp))), NULL, 0);

		if (dlmmu > 0 || dlofdma > 0 || ulofdma > 0) {
			max_clients_t mmc = {0};
			char iobuff[WLC_IOCTL_MEDLEN];
			if (!wl_iovar_get(name, "max_muclients", (void *)&mmc, sizeof(mmc))) {
				if (dlmmu) {
					mmc.dlmmu = dlmmu;
				}
				if (dlofdma) {
					mmc.dlofdma = dlofdma;
				}
				if (ulofdma) {
					mmc.ulofdma = ulofdma;
				}
				(void) wl_iovar_setbuf(name, "max_muclients", &mmc, sizeof(mmc),
						iobuff, sizeof(iobuff));
			}
		}
	}

	/* Set obss dyn bw switch only for 5g */
	val = atoi(nvram_safe_get(strcat_r_s(prefix, "obss_dyn_bw", tmp, sizeof(tmp))));
	if ((bandtype == WLC_BAND_5G) && (val == 1 || val == 2)) {
		/*  val = 1 means dynamic bwsw is based on rxcrs stats
		* val = 2 means dynamic bwsw is based on txop stats
		*/
		WL_IOVAR_SETINT(name, "obss_dyn_bw", val);
	}
	else {
		WL_IOVAR_SETINT(name, "obss_dyn_bw", 0);
	}

	/* Set beacon rotation */
	str = nvram_get(strcat_r_s(prefix, "bcn_rotate", tmp, sizeof(tmp)));
	if (!str) {
		/* No nvram variable found, use the default */
		str = nvram_default_get(strcat_r_s(prefix, "bcn_rotate", tmp, sizeof(tmp)));
	}
	val = atoi(str);
	WL_IOVAR_SETINT(name, "bcn_rotate", val);

	/* Set framebursting mode */
	if (btc_mode == WL_BTC_PREMPT) {
		val = FALSE;
	} else {
		val = nvram_match(strcat_r_s(prefix, "frameburst", tmp,
			sizeof(tmp)), "on");
		WL_IOCTL(name, WLC_SET_FAKEFRAG, &val, sizeof(val));

		/* Dynamic framebusrting */
		val = nvram_match(strcat_r_s(prefix, "frameburst_override", tmp,
			sizeof(tmp)), "on");
		WL_IOVAR_SETINT(name, "frameburst_override", val);
	}

	/* Set STBC tx and rx mode */
	if (phytype == PHY_TYPE_N ||
		phytype == PHY_TYPE_HT ||
		phytype == PHY_TYPE_AC) {
		char *nvram_str = nvram_safe_get(strcat_r_s(prefix, "stbc_tx", tmp,
			sizeof(tmp)));

		if (!strcmp(nvram_str, "auto")) {
			WL_IOVAR_SETINT(name, "stbc_tx", AUTO);
		} else if (!strcmp(nvram_str, "on")) {
			WL_IOVAR_SETINT(name, "stbc_tx", ON);
		} else if (!strcmp(nvram_str, "off")) {
			WL_IOVAR_SETINT(name, "stbc_tx", OFF);
		}
		val = atoi(nvram_safe_get(strcat_r_s(prefix, "stbc_rx", tmp,
			sizeof(tmp))));
		WL_IOVAR_SETINT(name, "stbc_rx", val);
	}

	/* Set RIFS mode based on framebursting */
	if (WLCONF_PHYTYPE_11N(phytype)) {
		char *nvram_str = nvram_safe_get(strcat_r_s(prefix, "rifs", tmp,
			sizeof(tmp)));
		if (!strcmp(nvram_str, "on")) {
			WL_IOVAR_SETINT(name, "rifs", ON);
		} else if (!strcmp(nvram_str, "off")) {
			WL_IOVAR_SETINT(name, "rifs", OFF);
		}
		/* RIFS mode advertisement */
		nvram_str = nvram_safe_get(strcat_r_s(prefix, "rifs_advert", tmp,
			sizeof(tmp)));
		if (!strcmp(nvram_str, "auto")) {
			WL_IOVAR_SETINT(name, "rifs_advert", AUTO);
		} else if (!strcmp(nvram_str, "off")) {
			WL_IOVAR_SETINT(name, "rifs_advert", OFF);
		}
	}

	/* Set Guard Intervals */
	str = nvram_safe_get(strcat_r_s(prefix, "sgi_tx", tmp, sizeof(tmp)));
	if (!strcmp(str, "auto") || !strcmp(str, "")) {
		WL_IOVAR_SETINT(name, "sgi_tx", AUTO);
	} else if (!strcmp(str, "on")) {
		WL_IOVAR_SETINT(name, "sgi_tx", ON);
	} else if (!strcmp(str, "off")) {
		WL_IOVAR_SETINT(name, "sgi_tx", OFF);
	} else if (strcmp(str, "")) {
		WL_IOVAR_SETINT(name, "sgi_tx", atoi(str));
	}

	/* Override BA mode only if set to on/off */
	ba = nvram_safe_get(strcat_r_s(prefix, "ba", tmp, sizeof(tmp)));
	if (!strcmp(ba, "on")) {
		WL_IOVAR_SETINT(name, "ba", ON);
	} else if (!strcmp(ba, "off")) {
		WL_IOVAR_SETINT(name, "ba", OFF);
	}

	/*
	 * If no nvram variable exists to force non-aggregated mpdu regulation ON,
	 * for both 2G and 5G interfaces.
	 */
	str = nvram_get(strcat_r_s(prefix, "nar", tmp, sizeof(tmp)));
	if (str) {
		val = atoi(str);
	} else {
		val = 1;
	}

	WLCONF_DBG("%sabling non-aggregated regulation on band %d\n", (val) ?
		"En":"Dis", bandtype);

	WL_IOVAR_SETINT(name, "nar", val);
	if (val) {
		/* nar is enabled on this interface, add tuneable parameters */
		str = nvram_get(strcat_r_s(prefix, "nar_handle_ampdu", tmp,
			sizeof(tmp)));
		if (str) {
			WL_IOVAR_SETINT(name, "nar_handle_ampdu", atoi(str));
		}
		str = nvram_get(strcat_r_s(prefix, "nar_transit_limit", tmp,
			sizeof(tmp)));
		if (str) {
			WL_IOVAR_SETINT(name, "nar_transit_limit", atoi(str));
		}
	}

	/* Set up TxBF */
	wlconf_set_txbf(name, prefix, bandtype, bclist);

	str = nvram_safe_get(strcat_r_s(prefix, "edcrs_hi_event_mode", tmp,
		sizeof(tmp)));
	if (str[0] && ((str[0] == '-' && (str[1] > '0' && str[1] <= '9')) ||
			(str[0] >= '0' && str[0] <= '9'))) {
		WL_IOVAR_SETINT(name, "edcrs_hi_event_mode", atoi(str));
	}

	str = nvram_safe_get(strcat_r_s(prefix, "edcrs_txbcn_inact_thresh", tmp,
		sizeof(tmp)));
	if (str[0] && str[0] >= '1' && str[0] <= '9') {
		WL_IOVAR_SETINT(name, "edcrs_txbcn_inact_thresh", atoi(str));
	}

	/* set airtime fairness */
	val = 0;
	str = nvram_get(strcat_r_s(prefix, "atf", tmp, sizeof(tmp)));
	if (str) {
		val = atoi(str);
	}
	WL_IOVAR_SETINT(name, "atf", val);
	str = nvram_get(strcat_r_s(prefix, "ampdu_atf_us", tmp, sizeof(tmp)));
	if (str) {
		val = atoi(str);
		if (val) {
			WL_IOVAR_SETINT(name, "ampdu_atf_us", val);
			WL_IOVAR_SETINT(name, "nar_atf_us", val);
		}
	}

	/* set TAF */
	val = 0;
	str = nvram_get(strcat_r_s(prefix, "taf_enable", tmp, sizeof(tmp)));
	if (str) {
		val = atoi(str);
	}
	wlconf_set_taf(name, val);

	/* set TAF UL */
	val = 0;
	str = nvram_get(strcat_r_s(prefix, "taf_ul", tmp, sizeof(tmp)));
	if (str) {
		val = atoi(str);
		wlconf_set_taf_ul(name, val);
	}

	/* Configure AMPDU BA window size for all BSS interfaces */
	wlconf_configure_ampdu_ba_wsize_all(bclist);

	/* configure MBO, MFP  */
	for (i = 0; i < bclist->count; i++) {
		bsscfg = &bclist->bsscfgs[i];
		wlconf_configure_mbo_oce(name, bsscfg->ifname, bsscfg->prefix, bsscfg->idx);
	}

	if (cap_11be && cap_mlo) {
		/* WAR: only for PF to set 9x1 till wl down for mlo is handled */
		wlconf_configure_vht_rate_be_plugfest(name);
		wlconf_configure_he_rate_be_plugfest(name);
		wlconf_configure_eht_rate_be_plugfest(name);
		wlconf_configure_eht_testbed(name);
	}
	/* Configure upr/fd if this is not a pure STA */
	if (!sta) {
		wlconf_configure_upr_and_fd(name, prefix, bandtype, bclist);
	}

	if (cap_11be && cap_mlo) {
		wlconf_configure_mlo();

		/* mlo_msglevel to WARN | INFO | DYNLINK_DBG value */
		str = nvram_safe_get(strcat_r_s(prefix, "mlo_msglevel", tmp, sizeof(tmp)));
		if (strcmp(str, "") && (atoi(str) > 0)) {
			WL_IOVAR_SETINT(name, "mlo_msglevel", atoi(str));
		}
	}

#ifdef WL_PROXDETECT
	/* proxd ftm configuration */
	if (ap || apsta) {
		uint32 flags = 0;
		char lci_str[WLC_IOCTL_SMLEN * 2];
		char civic_str[WLC_IOCTL_SMLEN * 2];
		char ftm_flags[WLC_IOCTL_SMLEN];
		char ftm_mode[WLC_IOCTL_SMLEN];

		char *ftm_flagsp = NULL;
		char *ftm_modep = NULL;
		char *lcip = NULL;
		char *civicp = NULL;

		for (i = 0; i < bclist->count; i++) {
			bsscfg = &bclist->bsscfgs[i];

			val = 0;
			flags = 0;

			memset(lci_str, 0, sizeof(lci_str));
			memset(civic_str, 0, sizeof(civic_str));
			memset(ftm_flags, 0, sizeof(ftm_flags));
			memset(ftm_mode, 0, sizeof(ftm_mode));

			ftm_flagsp = nvram_safe_get(strcat_r_s(bsscfg->prefix, "ftm_flags",
				ftm_flags, sizeof(ftm_flags)));
			ftm_modep = nvram_safe_get(strcat_r_s(bsscfg->prefix, "ftm_mode",
				ftm_mode, sizeof(ftm_mode)));
			lcip = nvram_safe_get(strcat_r_s(bsscfg->prefix, "ftm_lci",
				lci_str, sizeof(lci_str)));
			civicp = nvram_safe_get(strcat_r_s(bsscfg->prefix, "ftm_civic",
				civic_str, sizeof(civic_str)));

			/* set ftm enable/disable */
			if (ftm_modep && (strlen(ftm_modep) > 0)) {
				val = atoi(ftm_modep);
			}

			/* set ftm config flags */
			if (ftm_flagsp && (strlen(ftm_flagsp) > 0)) {
				flags = (uint32)strtoul(ftm_flagsp, NULL, 16);
			}

			if (wl_wlif_get_chip_cap(name, "11az")) {
				is_11az = TRUE;
			}

			if ((wlconf_ftm_enable(name, bsscfg, val) == BCME_OK) &&
			    (val != 0) && (flags != 0)) {
				/* flags=0 is invalid; flags can't set unless ftm is enabled */

				wlconf_ftm_flags(name, bsscfg, flags);

				if (is_11az == TRUE)
				{
					wlconf_ftm_set_tb_ntb_session_flags(name, bsscfg, "ntb");
					wlconf_ftm_set_tb_ntb_config_flags(name, bsscfg, "ntb");
					wlconf_ftm_set_tb_ntb_session_flags(name, bsscfg, "tb");
					wlconf_ftm_set_tb_ntb_config_flags(name, bsscfg, "tb");
				}
			}

			if ((lcip != NULL) && (strlen(lcip) > 0)) {
				wlconf_rrm_self_lci_civic(name, bsscfg,
					WL_RRM_CONFIG_SET_LCI, lcip);
			}
			if ((civicp != NULL) && (strlen(civicp) > 0)) {
				wlconf_rrm_self_lci_civic(name, bsscfg,
					WL_RRM_CONFIG_SET_CIVIC, civicp);
			}
		}
	}
#endif /* WL_PROXDETECT */

	val = atoi(nvram_safe_get(strcat_r_s(prefix, "nratelog", tmp, sizeof(tmp))));
	if (val) {
		wl_iovar_set(name, "nratelog", &val, sizeof(val));
	}

	str = nvram_safe_get(strcat_r_s(prefix, "taf_tab", tmp, sizeof(tmp)));
	if (strlen(str)) {
		WL_TAFIOVAR_SETINT(name, "tab", str);
	}

	str = nvram_safe_get(strcat_r_s(prefix, "taf_trace_buf", tmp, sizeof(tmp)));
	if (strlen(str)) {
		WL_TAFIOVAR_SETINT(name, "trace_buf", str);
	}

	/* Bring the interface back up */
	WL_IOCTL(name, WLC_UP, NULL, 0);

#ifdef WL_AUX_DRIVER_SUPPORT
	/* Bring the aux driver back up along with the main driver */
	wlconf_aux_driver_up(name);
#endif /* WL_AUX_DRIVER_SUPPORT */

	/* set phy_percal_delay */
	val = atoi(nvram_safe_get(strcat_r_s(prefix, "percal_delay", tmp, sizeof(tmp))));
	if (val) {
		wl_iovar_set(name, "phy_percal_delay", &val, sizeof(val));
	}

	/* Set phy periodic cal if nvram present. Otherwise, use driver defaults. */
	str = nvram_get(strcat_r_s(prefix, "cal_period", tmp, sizeof(tmp)));
	if (str) {
		/*
		 *  If cal_period is "-1 / Auto"
		 *     - For corerev >= 40, set cal_period to 0
		 *     - For corerev < 40, use driver defaults.
		 *  Else
		 *     - Use the value specified in the nvram.
		 */
		val = atoi(str);
		if (val == -1) {
			if (rev.corerev >= 40) {
				val = 0;
				WL_IOVAR_SET(name, "cal_period", &val, sizeof(val));
			}
		} else {
			WL_IOVAR_SET(name, "cal_period", &val, sizeof(val));
		}
	}
	if (!((phytype == PHY_TYPE_LCN) || (phytype == PHY_TYPE_AC))) {
		/* Set antenna */
		val = atoi(nvram_safe_get(strcat_r_s(prefix, "antdiv", tmp,
			sizeof(tmp))));
		WL_IOCTL(name, WLC_SET_ANTDIV, &val, sizeof(val));
	}

	/* Set radar parameters if it is enabled */
	if (radar_enab) {
		wlconf_set_radarthrs(name, prefix);
		wlconf_set_radarthrs2(name, prefix);
	}

	str = nvram_safe_get(strcat_r(prefix, "dtim_en", tmp));
	if (strlen(str)) {
		WL_IOVAR_SETINT(name, "dtim_en", atoi(str));
	}

	/* set pspretend for each bss */
	for (i = 0; i < bclist->count; i++) {
		set_psp = FALSE;
		val = 0;
		bsscfg = &bclist->bsscfgs[i];
		str = nvram_safe_get(strcat_r_s(bsscfg->prefix, "mode", tmp,
			sizeof(tmp)));
		bss_is_ap = (!strcmp(str, "") || !strcmp(str, "ap"));
		if (bss_is_ap) {
			str = nvram_safe_get(strcat_r_s(bsscfg->prefix,
				"pspretend_retry_limit", tmp, sizeof(tmp)));

			if (str && (*str != '\0')) {
				val = atoi(str);
				set_psp = TRUE;
			} else {
				val = PSPRETEND_DEFAULT_THRESHOLD;
				set_psp = TRUE;
			}

			if (set_psp) {
				WL_BSSIOVAR_SETINT(name, "pspretend_retry_limit", bsscfg->idx, val);
			}
		} else {
			WL_BSSIOVAR_SETINT(name, "pspretend_retry_limit", bsscfg->idx, val);
		}
	}

	/* Set channel interference threshold value if it is enabled */

	str = nvram_get(strcat_r_s(prefix, "glitchthres", tmp, sizeof(tmp)));

	if (str) {
		int glitch_thres = atoi(str);
		if (glitch_thres > 0)
			WL_IOVAR_SETINT(name, "chanim_glitchthres", glitch_thres);
	}

	str = nvram_get(strcat_r_s(prefix, "ccathres", tmp, sizeof(tmp)));

	if (str) {
		int cca_thres = atoi(str);
		if (cca_thres > 0)
			WL_IOVAR_SETINT(name, "chanim_ccathres", cca_thres);
	}

	str = nvram_get(strcat_r_s(prefix, "chanimmode", tmp, sizeof(tmp)));

	if (str) {
		int chanim_mode = atoi(str);
		if (chanim_mode >= 0)
			WL_IOVAR_SETINT(name, "chanim_mode", chanim_mode);
	}

	/* Overlapping BSS Coexistence aka 20/40 Coex. aka OBSS Coex.
	 * For an AP - Only use if 2G band AND user wants a 40Mhz chanspec.
	 * For a STA - Only in 2G.
	 */
	if (WLCONF_PHYTYPE_11N(phytype)) {
		if ((sta && (bandtype == WLC_BAND_2G)) ||
		    ((ap || apsta) && (nbw >= WL_CHANSPEC_BW_40) && (bandtype == WLC_BAND_2G))) {
			str = nvram_safe_get(strcat_r_s(prefix, "obss_coex", tmp,
				sizeof(tmp)));
			if (!str) {
				/* No nvram variable found, use the default */
				str = nvram_default_get(strcat_r_s(prefix, "obss_coex", tmp,
					sizeof(tmp)));
			}
			obss_coex = atoi(str);
		} else {
			/* Need to disable obss coex in case of 20MHz and/or
			 * in case of 5G.
			 */
			obss_coex = 0;
		}
#ifdef WLTEST
		/* force coex off for msgtest build */
		obss_coex = 0;
#endif
		WL_IOVAR_SETINT(name, "obss_coex", obss_coex);
	}

	/* Set nvram defaults for txfail thresholds */
	wlconf_set_traffic_thresh(name, prefix, bandtype);
	/* Set up TxBF timer */
	wlconf_set_txbf_timer(name, prefix);

	/* Set dynamic ED */
	strcat_r_s(prefix, "dy_ed_thresh", tmp, sizeof(tmp));
	if (nvram_match(tmp, "1")) {
		if (phytype == PHY_TYPE_AC) {
			WL_IOVAR_SETINT(name, "dy_ed_thresh", 1);
			WL_IOVAR_SETINT(name, "dy_ed_thresh_acphy", 1);
		} else {
			printf("wl%d: phytype %d not support dy-ed", unit, phytype);
		}
	}

	/* Auto Channel Selection:
	 * 1. When channel # is 0 in AP mode, this determines our channel and 20Mhz vs. 40Mhz
	 * 2. If we're running OBSS Coex and the user specified a channel, Autochannel runs to
	 *    do an initial scan to help us make decisions about whether we can create a 40Mhz AP
	 */
	/* The following condition(s) must be met in order for Auto Channel Selection to work.
	 *  - the I/F must be up for the channel scan
	 *  - the AP must not be supporting a BSS (all BSS Configs must be disabled)
	 */
	if (ap || apsta) {
		int channel = chanspec ? wf_chspec_ctlchan(chanspec) : 0;
#if defined(BCM_ESCAND) || defined(EXT_ACS)
		char tmpv[100];
		char *ptr;
#endif /* BCM_ESCAND || EXT_ACS */
#ifdef EXT_ACS
		char * str_val;
#endif /* EXT_ACS */
#ifdef BCM_ESCAND
		snprintf(tmpv, sizeof(tmpv), "escand_ifnames");
		ptr = nvram_get(tmpv);
		/* only when escand_ifnames is not set OR
		 * it does not include current name to
		 * set escand_ifnames
		 */
		if (!ptr || (!strstr(ptr, name) && !strstr(ptr, "none"))) {
			if (ptr)
				snprintf(buf, sizeof(buf), "%s %s", ptr, name);
			else
				snprintf(buf, sizeof(buf), "%s", name);
			nvram_set(tmpv, buf);
		}
		/* Check if current wlif is a 43730 and add the aux0 interface */
		WL_IOCTL(name, WLC_GET_REVINFO, &rev, sizeof(rev));
		if (rev.chipnum == BCM43730_CHIP_ID) {
			/* Sanity check ptr, no "aux" already, and user hasn't requested "none" */
			if (ptr && (!strstr(ptr, "aux") && !strstr(ptr, "none"))) {
				snprintf(buf, sizeof(buf), "%s %s %s", ptr, name, "aux0");
				nvram_set(tmpv, buf);
			}
		}
#endif /* BCM_ESCAND */
#ifdef EXT_ACS
		str_val = nvram_safe_get("acs_mode");
		if (!strcmp(str_val, "legacy"))
			goto legacy_mode;

		snprintf(tmpv, sizeof(tmpv), "acs_ifnames");
		ptr = nvram_get(tmpv);
		/* only when acs_ifnames is not set OR
		 * it does not include current name to
		 * set acs_ifnames
		 */
		if (!ptr || !strstr(ptr, name)) {
			if (ptr)
				snprintf(buf, sizeof(buf), "%s %s", ptr, name);
			else
				snprintf(buf, sizeof(buf), "%s", name);
			nvram_set(tmpv, buf);
		}
		WL_IOVAR_SETINT(name, "chanim_mode", CHANIM_EXT);
		goto legacy_end;

legacy_mode:
#endif /* EXT_ACS */
		if (obss_coex || channel == 0) {
			if (WLCONF_PHYTYPE_11N(phytype)) {
				int pref_chspec;

				if (channel != 0) {
					/* assumes that initial chanspec has been set earlier */
					/* Maybe we expand scope of chanspec from above so
					 * that we don't have to do the iovar_get here?
					 */

					/* We're not doing auto-channel, give the driver
					 * the preferred chanspec.
					 */
					WL_IOVAR_GETINT(name, "chanspec", &pref_chspec);
					WL_IOVAR_SETINT(name, "pref_chanspec", pref_chspec);
				} else {
					WL_IOVAR_SETINT(name, "pref_chanspec", 0);
				}

				chanspec = wlconf_auto_chanspec(name);
				if (chanspec != 0)
					WL_IOVAR_SETINT(name, "chanspec", chanspec);
			} else {
				/* select a channel */
				val = wlconf_auto_channel(name);
				/* switch to the selected channel */
				if (val != 0)
					WL_IOCTL(name, WLC_SET_CHANNEL, &val, sizeof(val));
			}
			/* set the auto channel scan timer in the driver when in auto mode */
			if (channel == 0) {
				val = 15;	/* 15 minutes for now */
			} else {
				val = 0;
			}
		} else {
			/* reset the channel scan timer in the driver when not in auto mode */
			val = 0;
		}

		WL_IOCTL(name, WLC_SET_CS_SCAN_TIMER, &val, sizeof(val));
		WL_IOVAR_SETINT(name, "chanim_mode", CHANIM_ACT);
#ifdef EXT_ACS
legacy_end:
		;
#endif /* EXT_ACS */
		/* Apply sta_config configuration settings for this interface */
		foreach(var, nvram_safe_get("sta_config"), next) {
			wlconf_process_sta_config_entry(name, var);
		}

	} /* AP or APSTA */

	if (apsta) {
		char tmpr[WLCONF_BUF_LEN_100];
		char *nvram_keep_ap_up = NULL;
		int keep_ap_up;
#ifdef MULTIAP
		/* SmartMesh will take over the management for keep_ap_up
		 * according to the current active backhaul type
		 */
		if (MAP_IS_AGENT(map_mode) && (map == 4)) {
			WL_IOVAR_SETINT(name, "keep_ap_up", 0);
		} else if (MAP_IS_CONTROLLER(map_mode)) {
			WL_IOVAR_SETINT(name, "keep_ap_up", 1);
		} else
#endif	/* MULTIAP */
		{
			nvram_keep_ap_up = nvram_safe_get(strcat_r_s(prefix, "keep_ap_up", tmpr,
				sizeof(tmpr)));
			if (nvram_keep_ap_up && (nvram_keep_ap_up[0] != '\0')) {
				keep_ap_up = atoi(nvram_keep_ap_up);
				WL_IOVAR_SETINT(name, "keep_ap_up", keep_ap_up);
			}
		}
	}
	/* Security settings for each BSS Configuration */
	for (i = 0; i < bclist->count; i++) {
		bsscfg = &bclist->bsscfgs[i];
		wlconf_security_options(name, bsscfg->prefix, unit, bsscfg->idx,
		                        mac_spoof, wet || sta || apsta || psta || psr, FALSE);
	}

	/* configure MTU */

	/*
	 * Finally enable BSS Configs or Join BSS
	 *
	 * AP: Enable BSS Config to bring AP up only when nas will not run
	 * STA: Join the BSS regardless.
	 */
	for (i = 0; i < bclist->count; i++) {
		struct {int bsscfg_idx; int enable;} setbuf;
		char vifname[VIFNAME_LEN];
		char *name_ptr = name;

		setbuf.bsscfg_idx = bclist->bsscfgs[i].idx;
		setbuf.enable = 0;

		bsscfg = &bclist->bsscfgs[i];
		if (nvram_match(strcat_r_s(bsscfg->prefix, "bss_enabled", tmp, sizeof(tmp)),
			"1")) {
			setbuf.enable = 1;
		}

		/* Set the MAC list */
		maclist = (struct maclist *)buf;
		maclist->count = 0;
#if !defined(RDKB) && !defined(BCA_CPEROUTER_RDK)
		if (!nvram_match(strcat_r_s(bsscfg->prefix, "macmode", tmp,
			sizeof(tmp)), "disabled")) {
#endif /* !RDKB && !BCA_CPEROUTER_RDK */
			ea = maclist->ea;
			foreach(var, nvram_safe_get(strcat_r(bsscfg->prefix, "maclist", tmp)),
				next) {
				if (((char *)((&ea[1])->octet)) > ((char *)(&buf[sizeof(buf)])))
					break;
				if (ether_atoe(var, ea->octet)) {
					maclist->count++;
					ea++;
				}
			}
#if !defined(RDKB) && !defined(BCA_CPEROUTER_RDK)
		}
#endif /* !RDKB && !BCA_CPEROUTER_RDK */

		if (setbuf.bsscfg_idx == 0) {
			name_ptr = name;
		} else { /* Non-primary BSS; changes name syntax */
			char tmpv[VIFNAME_LEN];
			int len;

			/* Remove trailing _ if present */
			memset(tmpv, 0, sizeof(tmpv));
			strncpy(tmpv, bsscfg->prefix, VIFNAME_LEN - 1);
			tmpv[VIFNAME_LEN - 1] = '\0';
			if (((len = strlen(tmpv)) > 0) && (tmpv[len - 1] == '_')) {
				tmpv[len - 1] = 0;
			}
			nvifname_to_osifname(tmpv, vifname, VIFNAME_LEN);
			name_ptr = vifname;
		}

		WL_IOCTL(name_ptr, WLC_SET_MACLIST, buf, sizeof(buf));

		/* Set macmode for each VIF */
		(void) strcat_r_s(bsscfg->prefix, "macmode", tmp, sizeof(tmp));

		if (nvram_match(tmp, "deny"))
			val = WLC_MACMODE_DENY;
		else if (nvram_match(tmp, "allow"))
			val = WLC_MACMODE_ALLOW;
		else
			val = WLC_MACMODE_DISABLED;

		WL_IOCTL(name_ptr, WLC_SET_MACMODE, &val, sizeof(val));
#ifdef MULTIAP
		strcat_r_s(bsscfg->prefix, "map", tmp, sizeof(tmp));
		val = strtol(nvram_safe_get(tmp), NULL, 0);
		if (MAP_IS_AGENT(map_mode) && (val == 2) && !map_cert) {
			/* Disable the backhaul AP interface by default. WBD will enable it once
			 * it discovers the MAP controller
			 */
			disable_map_bh_bss(name, bsscfg->ifname, bsscfg->idx);
		}
#endif /* MULTIAP */
	}

	ret = 0;
exit:
	if (bclist != NULL)
		free(bclist);

	return ret;
}

static int
wlconf_down(char *name)
{
	int val, ret = 0;
	int i, unit;
	int wlsubunit;
	int bcmerr;
	struct {int bsscfg_idx; int enable;} setbuf;
	int wl_ap_build = 0; /* 1 = wl compiled with AP capabilities */
	char cap[WLC_IOCTL_SMLEN];
	char caps[WLC_IOCTL_MEDLEN];
	char tmp[WLCONF_BUF_LEN_100], prefix[PREFIX_LEN], *str, *str1;
	int max_no_vifs = 0;
	char *next;
	wlc_ssid_t ssid;

	/* wlconf doesn't work for virtual i/f */
	if (get_ifname_unit(name, NULL, &wlsubunit) == 0 && wlsubunit >= 0) {
		WLCONF_DBG("wlconf: skipping virtual interface \"%s\"\n", name);
		return 0;
	}

	/* Check interface (fail silently for non-wl interfaces) */
	if ((ret = wl_probe(name)))
		return ret;

	/* because of ifdefs in wl driver,  when we don't have AP capabilities we
	 * can't use the same iovars to configure the wl.
	 * so we use "wl_ap_build" to help us know how to configure the driver
	 */
	if (wl_iovar_get(name, "cap", (void *)caps, sizeof(caps)))
		return -1;

#ifdef BCM_ESCAND
	WL_IOCTL(name, WLC_GET_INSTANCE, &unit, sizeof(unit));
	snprintf(tmp, sizeof(tmp), "es -i wl%d mode 0", unit);
	system(tmp);
#endif /* BCM_ESCAND */

	foreach(cap, caps, next) {
		if (!strcmp(cap, "ap")) {
			wl_ap_build = 1;
		} else if (!strcmp(cap, "mbss16")) {
			max_no_vifs = 16;
		} else if (!strcmp(cap, "mbss8")) {
			max_no_vifs = 8;
		} else if (!strcmp(cap, "mbss4")) {
			max_no_vifs = 4;
		}
	}

#if defined(BCA_CPEROUTER)
	if (max_no_vifs > WL_MAX_NUM_SSID)
		max_no_vifs =  WL_MAX_NUM_SSID;
#endif

	WL_IOCTL(name, WLC_GET_INSTANCE, &unit, sizeof(unit));
	snprintf(prefix, sizeof(prefix), "wl%d_", unit);
	str = nvram_safe_get(strcat_r_s(prefix, "mode", tmp, sizeof(tmp)));
	str1 = nvram_safe_get(strcat_r_s(prefix, "prev_mode", tmp, sizeof(tmp)));
	if (strcmp(str, str1)) {
		/* Clear all the mbss interfaces */
		for (i = 1; i < max_no_vifs; i++) {
			snprintf(tmp, sizeof(tmp), "wl%d.%d_hwaddr", unit, i);
			nvram_set(tmp, "");
		}
		nvram_set(strcat_r_s(prefix, "prev_mode", tmp, sizeof(tmp)), str);
	}
	/* Nuke the WDS list */
	wlconf_wds_clear(name);

	if (wl_ap_build) {
#ifdef CONFIG_HOSTAPD
		if (!nvram_match("hapd_enable", "0")) {
			/* For STA interface set NULL SSID */
			if (strcmp(str, "sta") == 0) {
				/* Nuke SSID */
				ssid.SSID_len = 0;
				ssid.SSID[0] = '\0';
				WL_IOVAR_SET(name, "ssid", &ssid, sizeof(ssid));
			}
		}
#endif	/* CONFIG_HOSTAPD */

#ifdef WL_AUX_DRIVER_SUPPORT
		/* Aux driver should goes down first. */
		wlconf_aux_driver_down(name);
#endif /* WL_AUX_DRIVER_SUPPORT */

		/* Bring down the interface */
		WL_IOCTL(name, WLC_DOWN, NULL, 0);

		/* Disable all BSS Configs */
		for (i = 0; i < WL_MAXBSSCFG; i++) {
			setbuf.bsscfg_idx = i;
			setbuf.enable = 0;

			ret = wl_iovar_set(name, "bss", &setbuf, sizeof(setbuf));
			if (ret) {
				(void) wl_iovar_getint(name, "bcmerror", &bcmerr);
				/* fail quietly on a range error since the driver may
				 * support fewer bsscfgs than we are prepared to configure
				 */
				if (bcmerr == BCME_RANGE)
					break;
			}
		}
	} else {
		WL_IOCTL(name, WLC_GET_UP, &val, sizeof(val));
		if (val) {
			/* Nuke SSID */
			ssid.SSID_len = 0;
			ssid.SSID[0] = '\0';
			WL_IOCTL(name, WLC_SET_SSID, &ssid, sizeof(ssid));

#ifdef WL_AUX_DRIVER_SUPPORT
			/* Aux driver should goes down first. */
			wlconf_aux_driver_down(name);
#endif /* WL_AUX_DRIVER_SUPPORT */

			/* Bring down the interface */
			WL_IOCTL(name, WLC_DOWN, NULL, 0);

		}
	}

	return 0;
}

static int
wlconf_start(char *name)
{
	int i, ii, unit, val, ret = 0;
	int wlunit = -1;
	int wlsubunit = -1;
	int ap, apsta, wds, sta = 0, wet = 0;
	int wl_ap_build = 0; /* wl compiled with AP capabilities */
	char buf[WLC_IOCTL_SMLEN];
	struct maclist *maclist;
	struct ether_addr *ea;
	struct bsscfg_list *bclist = NULL;
	struct bsscfg_info *bsscfg = NULL;
	wlc_ssid_t ssid;
	char cap[WLC_IOCTL_SMLEN], caps[WLC_IOCTL_MEDLEN];
	char var[80], tmp[WLCONF_BUF_LEN_100], prefix[PREFIX_LEN], *str, *next;
	int trf_mgmt_cap = 0, trf_mgmt_dwm_cap = 0;
	bool dwm_supported = FALSE;
#ifdef __CONFIG_DHDAP__
	int is_dhd = 0;
#endif
	int wmf_bss_disab = 0;
	bool ure_mbss_enab = FALSE;
#ifdef BCM_WBD
	int map_mode = 0, map = 0, is_bssid_join = 0;
	struct ether_addr bssid;
#endif /* BCM_WBD */

	/* Check interface (fail silently for non-wl interfaces) */
	if ((ret = wl_probe(name)))
		return ret;

	/* wlconf doesn't work for virtual i/f, so if we are given a
	 * virtual i/f return 0 if that interface is in it's parent's "vifs"
	 * list otherwise return -1
	 */
	memset(tmp, 0, sizeof(tmp));
	if (get_ifname_unit(name, &wlunit, &wlsubunit) == 0) {
		if (wlsubunit >= 0) {
			/* we have been given a virtual i/f,
			 * is it in it's parent i/f's virtual i/f list?
			 */
			sprintf(tmp, "wl%d_vifs", wlunit);

			if (strstr(nvram_safe_get(tmp), name) == NULL)
				return -1; /* config error */
			else
				return 0; /* okay */
		}
	}
	else {
		return -1;
	}

	/* because of ifdefs in wl driver,  when we don't have AP capabilities we
	 * can't use the same iovars to configure the wl.
	 * so we use "wl_ap_build" to help us know how to configure the driver
	 */
	if (wl_iovar_get(name, "cap", (void *)caps, sizeof(caps)))
		return -1;

	foreach(cap, caps, next) {
		if (!strcmp(cap, "ap"))
			wl_ap_build = 1;

		if (!strcmp(cap, "traffic-mgmt"))
			trf_mgmt_cap = 1;

		if (!strcmp(cap, "traffic-mgmt-dwm"))
			trf_mgmt_dwm_cap = 1;
	}

	/* Get instance */
	WL_IOCTL(name, WLC_GET_INSTANCE, &unit, sizeof(unit));
	snprintf(prefix, sizeof(prefix), "wl%d_", unit);

	/* Get the list of BSS Configs */
	if (!(bclist = wlconf_get_bsscfgs(name, prefix)))
		return -1;

#ifdef BCM_ESCAND
	snprintf(tmp, sizeof(tmp), "es disable");
	system(tmp);
#endif /* BCM_ESCAND */

	/* wlX_mode settings: AP, STA, WET, BSS/IBSS, APSTA */
	str = nvram_safe_get(strcat_r_s(prefix, "mode", tmp, sizeof(tmp)));
	ap = (!strcmp(str, "") || !strcmp(str, "ap"));
	apsta = (!strcmp(str, "apsta") ||
	         ((!strcmp(str, "sta") || !strcmp(str, "psr") || !strcmp(str, "wet")) &&
	          bclist->count > 1));
	sta = (!strcmp(str, "sta") && bclist->count == 1);
	wds = !strcmp(str, "wds");
	wet = !strcmp(str, "wet");
	if (!strcmp(str, "mac_spoof") || !strcmp(str, "psta") || !strcmp(str, "psr"))
		sta = 1;
#ifdef BCM_WBD
	map_mode = strtol(nvram_safe_get(NVRAM_MAP_MODE), NULL, 0);
	map = strtol(nvram_safe_get(strcat_r_s(prefix, "map", tmp, sizeof(tmp))), NULL, 0);
#endif	/* BCM_WBD */

	if (!wet && !sta) { /* AP Mode(s) */
		WL_IOVAR_SETINT(name, "mpc", OFF);
	} else { /* STA Mode(s) */
		val = strtol(nvram_safe_get(strcat_r_s(prefix, "sta_mpc_disable", tmp,
			sizeof(tmp))), NULL, 0);
		WL_IOVAR_SETINT(name, "mpc", (val ? OFF : ON));
	}

#ifdef BCA_HNDROUTER
	/* If WET is enabled, we need to set flow-cache in L3 acceleration mode.
	 * L2+L3 acceleration mode is not compatible with WET.
	 */
	if (wet) {
		eval("fcctl", "disable");
		eval("fcctl", "flush");
		eval("fcctl", "config", "--accel-mode", "0"); /* 0:L3, 1:L2+L3 */
		eval("fcctl", "enable");
		eval("fcctl", "status");
		snprintf(tmp, sizeof(tmp), "echo wet > /tmp/wet_toggle%d.txt", unit);
		system(tmp);
	}
	else {
		wlconf_restore_fc_setting(unit);
	}
#endif /* BCA_HNDROUTER */

	/* Retain remaining WET effects only if not APSTA */
	wet &= !apsta;

	/* AP only config, code copied as-is from wlconf function */
	if (ap || apsta || wds) {
		/* Set lazy WDS mode */
		val = atoi(nvram_safe_get(strcat_r_s(prefix, "lazywds", tmp,
			sizeof(tmp))));
		WL_IOCTL(name, WLC_SET_LAZYWDS, &val, sizeof(val));

		/* Set the WDS list */
		maclist = (struct maclist *) buf;
		maclist->count = 0;
		ea = maclist->ea;
		foreach(var, nvram_safe_get(strcat_r_s(prefix, "wds", tmp,
			sizeof(tmp))), next) {
			if (((char *)(ea->octet)) > ((char *)(&buf[sizeof(buf)])))
				break;
			ether_atoe(var, ea->octet);
			maclist->count++;
			ea++;
		}
		WL_IOCTL(name, WLC_SET_WDSLIST, buf, sizeof(buf));

		/* Set WDS link detection timeout */
		val = atoi(nvram_safe_get(strcat_r_s(prefix, "wds_timeout", tmp,
			sizeof(tmp))));
		WL_IOVAR_SETINT(name, "wdstimeout", val);
	}

	if (!strcmp(nvram_safe_get("ure_disable"), "0") &&
		!strcmp(nvram_safe_get(strcat_r_s(prefix, "ure_mbss", tmp,
		sizeof(tmp))), "1")) {
		/* Multiple URE BSS is enabled */
		ure_mbss_enab = TRUE;
	}

	/*
	 * Finally enable BSS Configs or Join BSS
	 * code copied as-is from wlconf function
	 */
	for (i = 0; i < bclist->count; i++) {
		struct {int bsscfg_idx; int enable;} setbuf;
		int bcn_timeout;
		BCM_REFERENCE(bcn_timeout);

		setbuf.bsscfg_idx = bclist->bsscfgs[i].idx;
		setbuf.enable = 0;

		bsscfg = &bclist->bsscfgs[i];
		if (nvram_match(strcat_r_s(bsscfg->prefix, "bss_enabled", tmp,
			sizeof(tmp)), "1")) {
			setbuf.enable = 1;
		}

		bcn_timeout = atoi(nvram_safe_get(strcat_r_s(prefix, "bcn_timeout", tmp,
			sizeof(tmp))));

#ifdef BCM_WBD
		/* If multiap is enabled and if the interface is STA, try to join to the
		 * provided BSSID. STA interface will be primary, so check the bsscfg index
		 */
		if ((bsscfg->idx == 0) && (!MAP_IS_DISABLED(map_mode)) && (map & 0x04)) {
			is_bssid_join = wlconf_wbd_is_bssid_join_possible(name,
				bsscfg->prefix, &bssid);
			if (bcn_timeout == 0) {
				bcn_timeout = DEFAULT_MAP_BCN_TIMEOUT;
			}
		} else {
			is_bssid_join = 0;
		}

		if (bcn_timeout) {
			WL_IOVAR_SETINT(name, "bcn_timeout", bcn_timeout);
		}
#endif /* BCM_WBD */

		/*  bring up BSS  */
		if (ap || apsta || sta || wet) {
			for (ii = 0; ii < MAX_BSS_UP_RETRIES; ii++) {
				int perc;
				if (wl_ap_build) {
#ifdef CONFIG_HOSTAPD
					if (!nvram_match("hapd_enable", "0")) {

						/* No need to enable interface here, hostapd
						 * should take care of enabling the intreface.
						 * Disable roaming in firmware.
						 */
						int val1 = 1;
						WL_IOVAR_SET(name, "roam_off", &val1, sizeof(val1));
					} else
#endif	/* CONFIG_HOSTAPD */
					{
#ifdef BCM_WBD
						/* is_bssid_join is true, then join the STA */
						if (is_bssid_join) {
							wlconf_wbd_join_sta(name, prefix, &bssid);
						} else
#endif /* BCM_WBD */
						{
							WL_IOVAR_SET(name, "bss", &setbuf,
								sizeof(setbuf));
							if (ure_mbss_enab &&
								(i == IS_FIRST_WET_BSSIDX)) {
								/* Make sure primary sta can join
								 * successful
								 */
								sleep_ms(2000);
							}
						}
					}
					perc = atoi(nvram_safe_get(strcat_r_s(bsscfg->prefix,
						"atm_bssperc", tmp, sizeof(tmp))));
					if (perc) {
						WL_BSSIOVAR_SETINT(name, "atm_bssperc",
							bsscfg->idx, perc);
					}
				}
				else {
					strcat_r_s(prefix, "ssid", tmp, sizeof(tmp));
					ssid.SSID_len = strlen(nvram_safe_get(tmp));
					if (ssid.SSID_len > sizeof(ssid.SSID))
						ssid.SSID_len = sizeof(ssid.SSID);
					strlcpy((char *)ssid.SSID, nvram_safe_get(tmp),
						sizeof(ssid.SSID));
					WL_IOCTL(name, WLC_SET_SSID, &ssid, sizeof(ssid));
				}
				if (apsta && (ret != 0))
					sleep_ms(1000);
				else
					break;
			}
		}

	}

	if ((ap || apsta || sta) && (trf_mgmt_cap)) {
		if (trf_mgmt_dwm_cap && ap)
			dwm_supported = TRUE;
		trf_mgmt_settings(prefix, dwm_supported);
	}

	if (ap) {
		for (i = 0; i < bclist->count; i++) {
			bsscfg = &bclist->bsscfgs[i];
			if (nvram_match(strcat_r_s(bsscfg->prefix, "bss_enabled", tmp,
				sizeof(tmp)), "1")) {
				str = nvram_safe_get(strcat_r_s(bsscfg->prefix,
					"bcnprs_txpwr_offset", tmp, sizeof(tmp)));
				if (str[0] != '\0') {
					val = atoi(str);
					WL_IOVAR_SETINT(bsscfg->ifname, "bcnprs_txpwr_offset", val);
				}
			}
		}
	}

#ifdef TRAFFIC_MGMT_RSSI_POLICY
	if ((ap || apsta) && (trf_mgmt_cap)) {
		trf_mgmt_rssi_policy(prefix);
	}
#endif /* TRAFFIC_MGMT_RSSI_POLICY */

#ifdef BCM_QOSMGMT
	wlconf_set_qosmgmt(bclist);
#endif /* BCM_QOSMGMT */

#ifdef __CONFIG_EMF__
#ifdef __CONFIG_DHDAP__
	/* WMF will be managed in DHD for FDAP */
	/* Check if interface uses dhd adapter */
	is_dhd = !dhd_probe(name);

	if (is_dhd) {
		/* WMF is supported only in AP mode */
		str = nvram_safe_get(strcat_r_s(prefix, "mode", tmp, sizeof(tmp)));
		wmf_bss_disab = strcmp(str, "ap");

		if (!wmf_bss_disab &&
			(nvram_match(strcat_r_s(prefix, "wmf_bss_enable", tmp,
			sizeof(tmp)), "1"))) {

			val = atoi(nvram_safe_get(strcat_r_s(prefix, "wmf_ucigmp_query", tmp,
				sizeof(tmp))));
			(void)dhd_iovar_setint(name, "wmf_ucast_igmp_query", val);
			val = atoi(nvram_safe_get(strcat_r_s(prefix, "wmf_ucast_upnp", tmp,
				sizeof(tmp))));
			(void)dhd_iovar_setint(name, "wmf_ucast_upnp", val);
		}

		if ((str = nvram_get(strcat_r(prefix, "dconpoll", tmp))) != NULL &&
				str[0] >= '0' && str[0] <= '9') {
			val = atoi(str);
			snprintf(tmp, sizeof(tmp), "dhd -i %s dconpoll %d", name, val);
			system(tmp);
		}

	}
#endif /* __CONFIG_DHDAP__ */

	for (i = 0; i < bclist->count; i++) {
		bsscfg = &bclist->bsscfgs[i];
		/* WMF is supported only in AP mode */
		str = nvram_safe_get(strcat_r_s(bsscfg->prefix, "mode", tmp, sizeof(tmp)));
		wmf_bss_disab = strcmp(str, "ap");

		if (!wmf_bss_disab &&
			nvram_match(strcat_r_s(bsscfg->prefix, "wmf_bss_enable", tmp,
				sizeof(tmp)), "1")) {
#ifdef __CONFIG_DHDAP__
			if (is_dhd) {
				val = atoi(nvram_safe_get(strcat_r_s(prefix,
					"wmf_mdata_sendup", tmp, sizeof(tmp))));
				DHD_BSSIOVAR_SETINT(name, "wmf_mcast_data_sendup",
					bsscfg->idx, val);
			} else
#endif /* __CONFIG_DHDAP__ */
			{
				val = atoi(nvram_safe_get(strcat_r_s(bsscfg->prefix,
					"wmf_ucigmp_query", tmp, sizeof(tmp))));
				WL_BSSIOVAR_SETINT(name, "wmf_ucast_igmp_query", bsscfg->idx, val);
				val = atoi(nvram_safe_get(strcat_r_s(bsscfg->prefix,
					"wmf_mdata_sendup", tmp, sizeof(tmp))));
				WL_BSSIOVAR_SETINT(name, "wmf_mcast_data_sendup", bsscfg->idx, val);
				val = atoi(nvram_safe_get(strcat_r_s(bsscfg->prefix,
					"wmf_ucast_upnp", tmp, sizeof(tmp))));
				WL_BSSIOVAR_SETINT(name, "wmf_ucast_upnp", bsscfg->idx, val);
			}
		}
	}
#endif /* __CONFIG_EMF__ */

#ifdef WLHOSTFBT
	/* Set FBT */
	wlconf_set_fbt(bclist);
#endif /* WLHOSTFBT */

#ifdef __CONFIG_DHDAP__
#ifdef __CONFIG_LBR_AGGR__
	/* Check if interface uses dhd adapter */
	is_dhd = !dhd_probe(name);

	if (is_dhd) {
		val = atoi(nvram_safe_get(strcat_r_s(prefix, "lbr_aggr_en_mask",
			tmp, sizeof(tmp))));
		(void)dhd_iovar_setint(name, "lbr_aggr_en_mask", val);
		val = atoi(nvram_safe_get(strcat_r_s(prefix, "lbr_aggr_release_timeout", tmp,
			sizeof(tmp))));
		if (val) {
			(void)dhd_iovar_setint(name, "lbr_aggr_release_timeout", val);
		}
		val = atoi(nvram_safe_get(strcat_r_s(prefix, "lbr_aggr_len", tmp,
			sizeof(tmp))));
		if (val) {
			(void)dhd_iovar_setint(name, "lbr_aggr_len", val);
		}
	}
#endif /* __CONFIG_LBR_AGGR__ */
#endif /* __CONFIG_DHDAP__ */

	if (bclist != NULL)
		free(bclist);

	return ret;
}

static bool
wlconf_mlo_participated(char *name)
{
	char cap[WLC_IOCTL_SMLEN];
	char caps[WLC_IOCTL_MEDLEN];
	char *next;
	bool cap_11be = FALSE, cap_mlo = FALSE;
	int ret = BCME_OK;
	int mlo_unit = -1;

	WL_IOVAR_GET(name, "cap", (void *)caps, sizeof(caps));
	if (ret)
		return FALSE;

	foreach(cap, caps, next) {
		if (!strncmp(cap, "11be", sizeof(cap)))
			cap_11be = TRUE;
		else if (!strncmp(cap, "mlo", sizeof(cap)))
			cap_mlo = TRUE;
	}

	if (!cap_11be || !cap_mlo)
		return FALSE;

	WL_IOVAR_GET(name, "mlo_unit", &mlo_unit, sizeof(mlo_unit));
	if ((mlo_unit == -1) || ret)
		return FALSE;

	return TRUE;
}

static int
wlconf_forceup(char *name)
{
	int ret = BCME_OK;

	if (wlconf_mlo_participated(name)) {
		WL_IOCTL(name, WLC_UP, NULL, 0);
		return ret;
	}

	return BCME_ERROR;
}

static int
wlconf_auxup(char *ifname)
{
#ifdef WL_AUX_DRIVER_SUPPORT
	printf("wlconf: call %s\n", __FUNCTION__);
	wlconf_aux_driver_up(ifname);
#endif /* WL_AUX_DRIVER_SUPPORT */

	return BCME_OK;
}

static int
wlconf_auxdown(char *ifname)
{
#ifdef WL_AUX_DRIVER_SUPPORT
	printf("wlconf: call %s\n", __FUNCTION__);
	wlconf_aux_driver_down(ifname);
#endif /* WL_AUX_DRIVER_SUPPORT */

	return BCME_OK;
}

#ifdef WL_AUX_DRIVER_SUPPORT
static
void wlconf_aux_driver_up(char *ifname)
{
	wlc_rev_info_t revinfo;
	int ret, val;

	WL_IOCTL(ifname, WLC_GET_REVINFO, &revinfo, sizeof(revinfo));
	if (ret) {
		printf("wlconf(%s): WLC_GETREVINFO failed %d\n",
			__FUNCTION__, ret);
		return;
	}

	if (revinfo.chipnum == BCM43730_CHIP_ID) {
		WL_IOCTL("aux0", WLC_GET_UP, &val, sizeof(val));
		if (ret) {
			printf("wlconf(%s): WLC_GET_UP for aux0 failed %d\n",
				__FUNCTION__, ret);
			return;
		}

		if (!val) {
			WL_IOCTL("aux0", WLC_UP, NULL, 0);
			if (ret) {
				printf("wlconf(%s): aux0 up failed %d\n",
					__FUNCTION__,ret);
				return;
			}
		}
		printf("wlconf(%s): aux0 is up\n", __FUNCTION__);
	}
}

static
void wlconf_aux_driver_down(char *ifname)
{
	wlc_rev_info_t revinfo;
	int ret, val;

	WL_IOCTL(ifname, WLC_GET_REVINFO, &revinfo, sizeof(revinfo));
	if (ret) {
		printf("wlconf(%s): WLC_GETREVINFO failed %d\n",
			__FUNCTION__, ret);
		return;
	}

	if (revinfo.chipnum == BCM43730_CHIP_ID) {
		WL_IOCTL("aux0", WLC_GET_UP, &val, sizeof(val));
		if (ret) {
			printf("wlconf(%s): WLC_GET_UP for failed %d\n",
				__FUNCTION__, ret);
			return;
		}

		if (val) {
			WL_IOCTL("aux0", WLC_DOWN, NULL, 0);
			if (ret) {
				printf("wlconf(%s): aux0 down failed %d\n",
					__FUNCTION__, ret);

				return;
			}
		}
	}
	printf("wlconf(%s) : aux0 is down\n", __FUNCTION__);
}
#endif /* WL_AUX_DRIVER_SUPPORT */

#ifdef WL_ANTGAIN6G
static int
wlconf_load_antgain_6g_data(char *ifname)
{
	int band_type, ret = BCME_OK;
	int _6g_band_lock_type = WL_6G_BAND_LOCK_TYPE_NONE;
	char datapath[WLCONF_BUF_LEN_64] = {0, };
	char def_datapath[WLCONF_BUF_LEN_64] = {0, };
	char cmd[WLCONF_BUF_LEN_100] = {0, };
	char caps[WLC_IOCTL_MEDLEN] = {0, };
	char *gain_path = NULL;

	/* check if the band is 6g or not */
	WL_GETINT(ifname, WLC_GET_BAND, &band_type);
	if (ret) {
		goto exit;
	}

	/* no need to load gaind data if the band isn't 6G */
	if (band_type != WLC_BAND_6G) {
		goto exit;
	}

	/* check if antgain6g is enabled */
	WL_IOVAR_GET(ifname, "cap", (void *)caps, sizeof(caps));
	if (ret) {
		goto exit;
	}

	/* antgain6g depends on platcfg */
	if (!strstr(caps, "platcfg") || !strstr(caps, "antgain6g")) {
		WLCONF_DBG("wlconf(%s): platcfg or antgain6g unsupported\n", __FUNCTION__);
		ret = BCME_UNSUPPORTED;
		goto exit;
	}

	/* check if the inteface is 6GH or 6GL */
	WL_IOVAR_GETINT(ifname, "6g_band_lock", &_6g_band_lock_type);
	if (ret) {
		goto exit;
	}

	/* set default data */
	snprintf(def_datapath, sizeof(def_datapath), "/etc/wlan/antgdata/antgain.pcf_blob");

	switch (_6g_band_lock_type) {
		/* load default gain data */
		case WL_6G_BAND_LOCK_TYPE_NONE:
			gain_path = nvram_get("antgain6g_def_path");
			if (gain_path && gain_path[0] != '\0') {
				strlcpy(datapath, gain_path, sizeof(datapath));
			}
		break;
		/* load low gain data */
		case WL_6G_BAND_LOCK_TYPE_LOW:
			gain_path = nvram_get("antgain6g_low_path");
			if (gain_path && gain_path[0] != '\0') {
				strlcpy(datapath, gain_path, sizeof(datapath));
			} else {
				snprintf(datapath, sizeof(datapath),
					"/etc/wlan/antgdata/antgain_low.pcf_blob");
			}
		break;
		/* load high gain data */
		case WL_6G_BAND_LOCK_TYPE_HIGH:
			gain_path = nvram_get("antgain6g_high_path");
			if (gain_path && gain_path[0] != '\0') {
				strlcpy(datapath, gain_path, sizeof(datapath));
			} else {
				snprintf(datapath, sizeof(datapath),
					"/etc/wlan/antgdata/antgain_high.pcf_blob");
			}
		break;
		default:
			printf("wlconf(%s): Invalid 6g band lock type = %d\n",
				__FUNCTION__, _6g_band_lock_type);
			ret = BCME_UNSUPPORTED;
			break;
	}

	if (!access(datapath, F_OK)) {
		snprintf(cmd, sizeof(cmd), "wl -i %s platcfg dload %s", ifname, datapath);
	} else {
		snprintf(cmd, sizeof(cmd), "wl -i %s platcfg dload %s", ifname, def_datapath);
	}
	system(cmd);

exit:
	if (ret) {
		printf("wlconf(%s): failed to load antgain data, ret = %d\n",
			__FUNCTION__, ret);
	}

	return ret;
}
#endif /* WL_ANTGAIN6G */

#if defined(linux)
static int
wlconf_security(char *name)
{
	int unit, bsscfg_idx;
	char prefix[PREFIX_LEN];
	char tmp[WLCONF_BUF_LEN_100], *str;

	/* Get the interface subunit */
	if (get_ifname_unit(name, &unit, &bsscfg_idx) != 0) {
		WLCONF_DBG("wlconfig(%s): unable to parse unit.subunit in interface "
		           "name \"%s\"\n", name, name);
		return -1;
	}

	if (bsscfg_idx == -1)
		bsscfg_idx = 0;

#ifdef BCM_ESCAND
	snprintf(tmp, sizeof(tmp), "es disable");
	system(tmp);
#endif /* BCM_ESCAND */

	/* Configure security parameters for the newly created interface */
	snprintf(prefix, sizeof(prefix), "wl%d_", unit);
	str = nvram_safe_get(strcat_r_s(prefix, "mode", tmp, sizeof(tmp)));
	wlconf_security_options(name, prefix, unit, bsscfg_idx, FALSE,
		!strcmp(str, "psta") || !strcmp(str, "psr"), TRUE);

	return 0;
}

#if defined(CONFIG_WLCONF_DSPS_CONTROL)
bool
wlconf_dev_in_dsps_power_state(const char *ifname)
{
	bool in_deep_sleep = FALSE;
#if defined(linux)
	int fd1, fd2;
	char filename[256];

	/* indicate: device transition in of power state */
	snprintf(filename, sizeof(filename), "/tmp/wifi_dsps_%s.powerdown", ifname);
	fd1 = open(filename, O_RDONLY);
	/* indicate: device transition out of power state */
	snprintf(filename, sizeof(filename), "/tmp/wifi_dsps_%s.powerup", ifname);
	filename[sizeof(filename)-1] = '\0';
	fd2 = open(filename, O_RDONLY);

	/* presence of both files indicate deep sleep */
	if (fd1 == -1 || fd2 == -1) {
		in_deep_sleep = FALSE;
	}
	else {
		in_deep_sleep = TRUE;
	}
	if (fd1 != -1) {
		close(fd1);
	}
	if (fd2 != -1) {
		close(fd2);
	}
#endif /* linux */

	return in_deep_sleep;
}

static int
wlconf_move_dev_to_dsps_power_state(const char *ifname,
	int op_cnt, char *op[], const char *power_down_str)
{
#if defined(linux)
	char cmd[256];
	int op_idx;
	int len = 0;
	int size = sizeof(cmd) - 1;

	if (!strcmp(ifname, "--all")) {
		char disable_reconfig_str[16];
		uint32 reconfig_disabled = 1;
		int radio_iter;
		FILE *fp;
		char name[16];

		/* skip MLO reconfig while power down all wifi interfaces */
		len = snprintf(cmd, size, "/proc/mlo_ipc/disable_reconfig");
		cmd[len] = '\0';
		if (!access(cmd, F_OK))	{
			len = snprintf(cmd, size, "cat /proc/mlo_ipc/disable_reconfig");
			cmd[len] = '\0';
			if ((fp = popen(cmd, "r")) == NULL) {
				printf("%s: popen %s error\n", __FUNCTION__, cmd);
			} else {
				if (fgets(disable_reconfig_str,
					sizeof(disable_reconfig_str), fp) == NULL && !feof(fp)) {
					printf("%s: fgets failed\n", __FUNCTION__);
				}
				pclose(fp);
				reconfig_disabled = strtoul(disable_reconfig_str, NULL, 0);
			}
		}

		if (reconfig_disabled == 0) {
			/* disable MLO reconfig before power down all wifi interfaces */
			len = snprintf(cmd, size, "echo 1 > /proc/mlo_ipc/disable_reconfig");
			cmd[len] = '\0';
			system(cmd);
		}

		for (radio_iter = WL_MAX_RADIO - 1; radio_iter >= 0; radio_iter--) {
			snprintf(name, sizeof(name), "wl%d", radio_iter);
			if (wl_probe(name))
				continue;

			len = snprintf(cmd, size, "wifi_dsps.sh %s %s", name, power_down_str);
			for (op_idx = 0; op && (op_idx < op_cnt) && (len < size); op_idx++) {
				len += snprintf(cmd + len, size - len, " %s", op[op_idx]);
			}
			cmd[len] = '\0';
			system(cmd);
		}

		if (reconfig_disabled == 0) {
			/* re-enable MLO reconfig after power down all wifi interfaces */
			len = snprintf(cmd, size, "echo 0 > /proc/mlo_ipc/disable_reconfig");
			cmd[len] = '\0';
			system(cmd);
		}
	} else {
		len = snprintf(cmd, size, "wifi_dsps.sh %s %s", ifname, power_down_str);
		for (op_idx = 0; op && (op_idx < op_cnt) && (len < size); op_idx++) {
			len += snprintf(cmd + len, size - len, " %s", op[op_idx]);
		}
		cmd[size] = '\0';
		system(cmd);
	}
#endif /* linux */
	return 0;
}

static int
wlconf_move_dev_out_of_dsps_power_state(const char *ifname,
	int op_cnt, char *op[], const char *power_on_str)
{
#if defined(linux)
	char cmd[256];
	int op_idx;
	int len = 0;
	int size = sizeof(cmd) - 1;

	if (!strcmp(ifname, "--all")) {
		char tmp[16];
		char *next, *mld_ptr = NULL;
		int dflt_map_if = -1;
		int iter_count, mlo_unit, radio_iter;

		/* find default MAP interface unit */
		if ((mld_ptr = nvram_kget("wl_mlo_config"))) {
			iter_count = 0;
			foreach(tmp, mld_ptr, next) {
				mlo_unit = strtol(tmp, NULL, 0);
				if (mlo_unit == 0) {
					dflt_map_if = iter_count;
					break;
				}
				if (++iter_count >= WL_MAX_RADIO) {
					break;
				}
			}
		}

		if (dflt_map_if != -1) {
			snprintf(tmp, sizeof(tmp), "wl%d", dflt_map_if);
			/* power up the default MAP first for MLO reconfig */
			if (wlconf_dev_in_dsps_power_state(tmp)) {
				len = snprintf(cmd, size, "wifi_dsps.sh %s %s",
					tmp, power_on_str);
				for (op_idx = 0; op && (op_idx < op_cnt) && (len < size);
					op_idx++) {
					len += snprintf(cmd + len, size - len, " %s", op[op_idx]);
				}
				cmd[len] = '\0';
				system(cmd);
			}
		}

		for (radio_iter = 0; radio_iter < WL_MAX_RADIO; radio_iter++) {
			snprintf(tmp, sizeof(tmp), "wl%d", radio_iter);
			if (!wlconf_dev_in_dsps_power_state(tmp))
				continue;

			len = snprintf(cmd, size, "wifi_dsps.sh %s %s",
				tmp, power_on_str);
			for (op_idx = 0; op && (op_idx < op_cnt) && (len < size); op_idx++) {
				len += snprintf(cmd + len, size - len, " %s", op[op_idx]);
			}
			cmd[len] = '\0';
			system(cmd);
		}
	} else {
		len = snprintf(cmd, size, "wifi_dsps.sh %s %s",
			ifname, power_on_str);
		for (op_idx = 0; op && (op_idx < op_cnt) && (len < size); op_idx++) {
			len += snprintf(cmd + len, size - len, " %s", op[op_idx]);
		}
		cmd[size] = '\0';
		system(cmd);
	}
#endif /* linux */
	return 0;
}

#endif /* CONFIG_WLCONF_DSPS_CONTROL */

int
main(int argc, char *argv[])
{
#if defined(CONFIG_WLCONF_DSPS_CONTROL)
	/* deep sleep:radio power down/up command */
	if (argc >= 3 && !strcmp(argv[2], "power_down"))
		return wlconf_move_dev_to_dsps_power_state(argv[1],
		(argc - 3), &argv[3], argv[2]);
	else if (argc >= 3 && !strcmp(argv[2], "power_up"))
		return wlconf_move_dev_out_of_dsps_power_state(argv[1],
			(argc - 3), &argv[3], argv[2]);
	else if (argc >= 3 && !strcmp(argv[2], "mlo_radio_off"))
		return wlconf_move_dev_to_dsps_power_state(argv[1],
		(argc - 3), &argv[3], argv[2]);
	else if (argc >= 3 && !strcmp(argv[2], "mlo_radio_on"))
		return wlconf_move_dev_out_of_dsps_power_state(argv[1],
			(argc - 3), &argv[3], argv[2]);
	/*
	* wlconf operation will fail if device is powered down
	* Possible as wlconf can be called from multipe applications.
	* Synchonization between apps is out of scope of
	* power_down/power_up APIs.
	* Attempt is made to power up device before wlconf commands
	*/
	if (wlconf_dev_in_dsps_power_state (argv[1])) {
		(void) wlconf_move_dev_out_of_dsps_power_state(argv[1], 0,
			NULL, "power_up");
	}
#endif /* CONFIG_WLCONF_DSPS_CONTROL */

	/* Check parameters and branch based on action */
	if (argc == 3 && !strcmp(argv[2], "up"))
		return wlconf(argv[1]);
	else if (argc == 3 && !strcmp(argv[2], "down"))
		return wlconf_down(argv[1]);
	else if (argc == 3 && !strcmp(argv[2], "start"))
	  return wlconf_start(argv[1]);
	else if (argc == 3 && !strcmp(argv[2], "security"))
	  return wlconf_security(argv[1]);
	else if (argc == 3 && !strcmp(argv[2], "forceup"))
	  return wlconf_forceup(argv[1]);
	else if (argc == 3 && !strcmp(argv[2], "fips"))
	  return wlconf_fips(argv[1]);
	else if (argc == 3 && !strcmp(argv[2], "fips_cleanup"))
	  return wlconf_fips_cleanup(argv[1]);
	else if (argc == 3 && !strcmp(argv[2], "configure_mlo")) {
		if (wlconf_mlo_participated(argv[1])) {
			wlconf_configure_mlo();
			return BCME_OK;
		} else {
			return BCME_ERROR;
		}
	} else if (argc == 3 && !strcmp(argv[2], "auxup")) {
		return wlconf_auxup(argv[1]);
	} else if (argc == 3 && !strcmp(argv[2], "auxdown")) {
		return wlconf_auxdown(argv[1]);
	} else {
		fprintf(stderr,
			"Usage: wlconf <ifname> [up|down|start|security|forceup|fips|"
			"fips_cleanup|configure_mlo]\n");
#if defined(CONFIG_WLCONF_DSPS_CONTROL)
		fprintf(stderr, "       wlconf <ifname|--all> [power_down|power_up|"
			"mlo_radio_off|mlo_radio_on]\n");
#endif /* CONFIG_WLCONF_DSPS_CONTROL */
		return -1;
	}
}
#endif /*  defined(linux) */

/* Configure AMPDU BA window size for all BSS interfaces */
static void
wlconf_configure_ampdu_ba_wsize_all(struct bsscfg_list *bclist)
{
	struct bsscfg_info *bsscfg = NULL;
	char tmp[WLCONF_BUF_LEN_100];
	char *str;
	int i, val;

	for (i = 0; i < bclist->count; i++) {
		bsscfg = &bclist->bsscfgs[i];

		str = nvram_get(strcat_r_s(bsscfg->prefix, "ampdu_tx_ba_wsize", tmp,
				sizeof(tmp)));
		if (str) {
			val = atoi(str);
			wlconf_set_ampdu_ba_wsize(bsscfg->ifname, 1, val);
		} else {
			wlconf_set_ampdu_ba_wsize(bsscfg->ifname, 1, AUTO);
		}

		str = nvram_get(strcat_r_s(bsscfg->prefix, "ampdu_rx_ba_wsize", tmp,
				sizeof(tmp)));
		if (str) {
			val = atoi(str);
			wlconf_set_ampdu_ba_wsize(bsscfg->ifname, 0, val);
		} else {
			wlconf_set_ampdu_ba_wsize(bsscfg->ifname, 0, AUTO);
		}
	}
}
