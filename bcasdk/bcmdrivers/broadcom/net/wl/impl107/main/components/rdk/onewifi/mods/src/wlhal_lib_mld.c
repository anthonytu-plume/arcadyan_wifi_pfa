/*
 * The WIFI HAL lib for MLO/MLD.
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
 * <<Broadcom-WL-IPTag/Open:>>
 *
 * $Id: $
 */

#ifdef MODULE
#include <linux/netdevice.h>
#include <net/cfg80211.h>
#endif /* MODULE */

#include <wlioctl.h>
#include <bcmutils.h>
#ifdef MODULE
#include <wldev_common.h>
#include <wl_cfg80211.h>
#include <wl_cfgvendor_common.h>
#include "rdk_nl80211_hal.h"
#endif /* MODULE */

#include "wlhal_lib_mld.h"

#ifndef ether_etoa
#define ether_etoa(n, a)	bcm_ether_ntoa((struct ether_addr *)n, a)
#endif /* ether_etoa */

#ifndef WIFI_ERR
#define WIFI_ERR(...)		WL_ERR((__VA_ARGS__))
#endif /* WIFI_ERR */
#ifndef WIFI_DBG
#define WIFI_DBG(...)		WL_DBG((__VA_ARGS__))
#endif /* WIFI_DBG */

/***********************
*  802.11be MLO support.
***********************/
#define MAX_MLO_RADIOS				(4)

static int mlo_MAP = -1;			/* Main AP index */
static int mlo_config[MAX_MLO_RADIOS] =
{ -1, -1, -1, -1 };					/* wl_mlo_config values */
static int mlo_config_cnt = 0;		/* Number of MLO radios */
static int mlo_config_map = 0;		/* Bitmap, set if a radio is MLO enabled */
#ifndef MODULE
static int mlo_init_map = -1;		/* Bitmap, set if apply is called to init the radio */
#else
static struct net_device *mld_ndev[MAX_MLO_RADIOS][WL_MAX_NUM_SSID] = { };
#endif /* MODULE */

/*
 * The wifi_createVAP/RDK_VENDOR_NL80211_SUBCMD_SET_MLD can be called in any order.
 * We need store MLD configs to check MLDs are configured properly.
 */
/* Current MLD mac and config */
static unsigned char	_mld_mac[WL_MAXMLDUNIT][ETHER_ADDR_LEN] = { };
static mld_config_t	_mld_cfg[MAX_MLO_RADIOS][WL_MAX_NUM_SSID] = { };

/* Temporary buffered values for CMD_SET */
static int		tmp_set_mac = 0;	/* (1 << mld_unit) bitmap */
static unsigned char	tmp_mld_mac[WL_MAXMLDUNIT][ETHER_ADDR_LEN] = { {0} };
static mld_config_t	tmp_mld_cfg[MAX_MLO_RADIOS][WL_MAX_NUM_SSID] = { 0 };

#define MLD_MAC_SIZE	(sizeof(unsigned char) * WL_MAXMLDUNIT * ETHER_ADDR_LEN)
#define MLD_CFG_SIZE	(sizeof(mld_config_t) * MAX_MLO_RADIOS * WL_MAX_NUM_SSID)

/* Get from the buffered tmp_mld_mac[] */
unsigned char *
tmp_mld_mac_get(int mld_unit)
{
	return &tmp_mld_mac[mld_unit][0];
}

/* Get from the buffered tmp_mld_cfg[][] */
mld_config_t *
tmp_mld_cfg_get(int wl_unit, int wl_subunit)
{
	return &tmp_mld_cfg[wl_unit][wl_subunit];
}

/* Check if the mld_unit is unique for its radio in the buffered tmp_mld_cfg[][] */
int
tmp_mld_unit_is_unique(int wl_unit, int wl_subunit, int mld_unit)
{
	int j, k;

	for (j = 0, k = 0; j < WL_MAX_NUM_SSID; j++) {
		if (tmp_mld_cfg[wl_unit][j].mld_unit < 0)
			continue;

		if (tmp_mld_cfg[wl_unit][j].mld_unit == mld_unit && j != wl_subunit)
			k++;
	}
	return (k == 0) ? TRUE : FALSE;
}

void wlhal_mlo_dump(void)
{
	return;
}

static void
mld_cfg_reset(mld_config_t cfg[MAX_MLO_RADIOS][WL_MAX_NUM_SSID], int enab)
{
	int i, j;

	for (i = 0; i < MAX_MLO_RADIOS; i++) {
		for (j = 0; j < WL_MAX_NUM_SSID; j++) {
			cfg[i][j].flags = 0;
			cfg[i][j].enable = enab;
			cfg[i][j].mld_unit = -1;
		}
	}
}

#ifdef MODULE
int
wlhal_is_brcm_dev(struct net_device *dev)
{
	struct wiphy *wiphy = dev->ieee80211_ptr->wiphy;
	struct bcm_cfg80211 *cfg = wiphy_priv(wiphy);

	if ((cfg->magic >> 16) != 0x14e4)
		return FALSE;

	WIFI_DBG("[%s]: cfg=%px wiphy=%px magic=%x\n", dev->name, cfg, wiphy, cfg->magic);
	return TRUE;
}

/*
 * Save the ndev to mld_ndev[wl_unit][wl_subunit].
 * This is to support ndevs created dynamically after insmoding.
 */
int
wlhal_mld_ndev_reg(struct net_device *ndev, int wl_unit, int wl_subunit)
{
	/* Primary IFs are stored during wlhal_mlo_init() */
	if (wl_subunit <= 0)
		return 0;

	/* Store the virtual ndev */
	if (mld_ndev[wl_unit][wl_subunit] == NULL) {
		mld_ndev[wl_unit][wl_subunit] = ndev;
		WIFI_DBG("### %s: store ndev=%px for %s at [%d][%d]###\n", __FUNCTION__,
			ndev, ndev->name, wl_unit, wl_subunit);
		return 0;
	}
	if (mld_ndev[wl_unit][wl_subunit] != ndev) {
		WIFI_ERR("### %s: ndev=%px/%s found at %d.%d/%s but different ###\n", __FUNCTION__,
			ndev, ndev->name, wl_unit, wl_subunit, mld_ndev[wl_unit][wl_subunit]->name);
	}
	return -1;
}

/* Return the MAP (Main AP) ndev */
struct net_device *
wlhal_mld_get_map_ndev(char *ifname)
{
	int unit, subunit;

	if (mlo_MAP < 0)
		return NULL;

	if (bcm_get_ifname_unit(ifname, &unit, &subunit) < 0)
		return NULL;

	if (subunit == -1)
		subunit = 0;

	return mld_ndev[mlo_MAP][subunit];
}
#endif /* MODULE */

#ifndef MODULE
/* For CcspWifiSsp/wifi_hal/libwldm.so */
int
wlhal_mlo_init(void)
{
	int i;
	char *mld_str, *osifname, *wl_mlo_config = nvram_kget("wl_mlo_config");
	char  *buf = NULL;

	if (wl_mlo_config == NULL) {
		WIFI_DBG("%s: wl_mlo_config is not set.\n", __FUNCTION__);
		return 0;
	}
	if (sscanf(wl_mlo_config, "%d %d %d %d", &mlo_config[0], &mlo_config[1],
	    &mlo_config[2], &mlo_config[3]) != 4) {
		WIFI_ERR("%s: invalid wl_mlo_config %s.\n", __FUNCTION__, wl_mlo_config);
		mlo_config[0] = mlo_config[1] = mlo_config[2] = mlo_config[3] = -1;
		return -2;
	}
	mlo_config_cnt = 0;
	/* Init and then populate _mld_cfg per nvram */
	mld_cfg_reset(_mld_cfg, 0);
	buf = kmalloc(WLC_IOCTL_MEDLEN, GFP_KERNEL);
	if (buf == NULL) {
		WIFI_ERR("%s: Failed to alloc buffer\n", __FUNCTION__);
		return -ENOMEM;
	}
	for (i = 0; i < MAX_MLO_RADIOS; i++) {
		osifname =  wldm_get_radio_osifname(i);

		if (osifname == NULL)
			continue;

		if (mlo_config[i] > 3 || mlo_config[i] < -1) {
			WIFI_ERR("%s: invalid wl_mlo_config %d for %s.\n", __FUNCTION__,
				mlo_config[i], osifname);
			mlo_config[i] = -1;
		}

		/* Get cap to make sure this radio supports mlo */
		if (wl_iovar_get(osifname, "cap", buf, WLC_IOCTL_MEDLEN) ||
		    strstr(buf, " mlo ") == NULL) {
			mlo_config[i] = -1;
		}

		if (mlo_config[i] == -1) {
			/* Non-MLO radio */
			continue;
		}

		mlo_config_cnt++;
		wl_mld_cfg_load_from_nvram(i, _mld_cfg);
		mlo_config_map |= 1 << i;	/* Radio configured */
	}
	if (mlo_config_cnt <= 1) {
		WIFI_ERR("%s: Invalid mlo_config_cnt %d!\n", __FUNCTION__, mlo_config_cnt);
		kfree(buf);
		return -3;
	}

	mlo_init_map = 0;	/* Clear bitmap to defer apply during init */
	for (i = 0; i < WL_MAXMLDUNIT; i++) {
		snprintf(buf, WLC_IOCTL_MEDLEN, "mld%d_macaddr", i);
		mld_str = nvram_get(buf);
		if (mld_str)
			ether_atoe(mld_str, (unsigned char *)&_mld_mac[i]);
	}

	mld_cfg_reset(tmp_mld_cfg, 0);	/* Reset tmp_mld_cfg[][] */
	memset(tmp_mld_mac, 0, MLD_MAC_SIZE);

	/* MAP = radio with mlo_unit 0 (main link) */
	for (i = 0; i < MAX_MLO_RADIOS; i++) {
		if (mlo_config[i] == 0) {
			mlo_MAP = i;
			break;
		}
	}

	tmp_set_mac = 0;
	kfree(buf);

	return 0;
}

/* When !MODULE there is no ndev; equivalent is to get MAP interface name for ioctl by name. */
int
wlhal_mld_get_map_ifname(char *ifname, char *buf, size_t buf_len)
{
	char *osifname;
	int unit, subunit;

	if (mlo_MAP < 0 || !buf || !ifname || buf_len == 0)
		return -1;
	if (bcm_get_ifname_unit(ifname, &unit, &subunit) < 0)
		return -1;
	osifname = wldm_get_radio_osifname(mlo_MAP);
	if (!osifname)
		return -1;
	if (subunit <= 0)
		return (snprintf(buf, buf_len, "%s", osifname) < (int)buf_len) ? 0 : -1;
	return (snprintf(buf, buf_len, "%s.%d", osifname, subunit) < (int)buf_len) ? 0 : -1;
}
#else
/* For OneWifi/rdk_wifi_hal/rdk_nlhal.ko */
int
wlhal_mlo_init(void)
{
	int wl_unit, wl_subunit, mlo_unit, ret = 0;
	struct net_device *dev;
	struct wireless_dev *wdev;
	struct wiphy *wiphy;
	char *caps = NULL;

	caps = kmalloc(WLC_IOCTL_MEDLEN, GFP_KERNEL);
	if (caps == NULL) {
		WIFI_ERR("%s: Failed to alloc buffer\n", __FUNCTION__);
		return -ENOMEM;
	}
	mlo_config[0] = mlo_config[1] = mlo_config[2] = mlo_config[3] = mlo_MAP = -1;
	mlo_config_cnt = mlo_config_map = 0;
	mld_cfg_reset(_mld_cfg, -1);	/* Init enable to -1 */
	mld_cfg_reset(tmp_mld_cfg, 0);	/* Reset tmp_mld_cfg[][] */
	memset(tmp_mld_mac, 0, MLD_MAC_SIZE);
	tmp_set_mac = 0;

#if LINUX_VERSION_CODE >= KERNEL_VERSION(6, 9, 0)
        rcu_read_lock();
#else
        read_lock(&dev_base_lock);
#endif

	/* Find the wiphy devices */
	for (dev = first_net_device(&init_net); dev; dev = next_net_device(dev)) {
		if ((wdev = dev->ieee80211_ptr) == NULL || (wiphy = wdev->wiphy) == NULL)
			continue;

		if (wlhal_is_brcm_dev(dev) == FALSE)
			continue;

		if (bcm_get_ifname_unit(dev->name, &wl_unit, &wl_subunit) < 0)
			continue;

		/* Hold device reference to prevent it from being freed while we use it */
		dev_hold(dev);

		/* Release RCU/device lock before making blocking iovar calls */
#if LINUX_VERSION_CODE >= KERNEL_VERSION(6, 9, 0)
		rcu_read_unlock();
#else
		read_unlock(&dev_base_lock);
#endif

		ret = wldev_iovar_getint(dev, "mlo_unit", &mlo_unit);
		if (ret != 0) {
			/* Check cap to see if the dev is mlo capable */
			ret = wldev_iovar_getbuf(dev, "cap", NULL, 0,
				caps, WLC_IOCTL_MEDLEN, NULL);
			if (ret != 0 || strstr(caps, "mlo") == NULL) {
				/* Non-MLO radio, re-acquire lock then release device ref */
#if LINUX_VERSION_CODE >= KERNEL_VERSION(6, 9, 0)
				rcu_read_lock();
#else
				read_lock(&dev_base_lock);
#endif
				dev_put(dev);
				continue;
			}
			/* mlo capable but not participating in Multi-Link Operation */
			mlo_unit = -1;
		}

		/* Re-acquire RCU/device lock after iovar calls */
#if LINUX_VERSION_CODE >= KERNEL_VERSION(6, 9, 0)
		rcu_read_lock();
#else
		read_lock(&dev_base_lock);
#endif

		if (wl_subunit < 0) {
			/* Primary IF */
			wl_subunit = 0;
			mlo_config[wl_unit] = mlo_unit;
			if (mlo_unit >= 0) {
				mlo_config_cnt++;
				mlo_config_map |= 1 << wl_unit;	/* Radio configured */
			}
		}
		if (mlo_MAP < 0 && mlo_unit == 0)
			mlo_MAP = wl_unit;
		mld_ndev[wl_unit][wl_subunit] = dev;
		WIFI_DBG("### %s: %s at mlo_ndev[%d][%d] mlo_unit=%d ###\n", __FUNCTION__,
			dev->name, wl_unit, wl_subunit, mlo_unit);

		dev_put(dev);
	}
	kfree(caps);
#if LINUX_VERSION_CODE >= KERNEL_VERSION(6, 9, 0)
        rcu_read_unlock();
#else
        read_unlock(&dev_base_lock);
#endif

	WIFI_DBG("### %s: mlo_config=[%d %d %d %d] map=%0x count=%d ###\n", __FUNCTION__,
		mlo_config[0], mlo_config[1], mlo_config[2], mlo_config[3],
		mlo_config_map, mlo_config_cnt);
	if (mlo_config_map && mlo_config_cnt < 2) {
		WIFI_ERR("%s: MLO radios %d is less than 2!\n", __FUNCTION__, mlo_config_cnt);
	}
	return 0;
}
#endif /* MODULE */

/*
 * Populate
 *    nlinks[WL_MAXMLDUNIT]
 *    newcfg[MAX_MLO_RADIOS][WL_MAX_NUM_SSID]
 * according to _mld_cfg[][] and tmp_mld_cfg[][].
 *
 * Return < 0, error
 *   >= 0, modified count
 */
static int
mld_config_validate(int nlinks[WL_MAXMLDUNIT],
	mld_config_t newcfg[MAX_MLO_RADIOS][WL_MAX_NUM_SSID])
{
	int i, j, k, modified = 0, num_radios = MAX_MLO_RADIOS;

	memset(nlinks, 0, sizeof(int) * WL_MAXMLDUNIT);
	memcpy(newcfg, _mld_cfg, MLD_CFG_SIZE);

	for (j = 0; j < WL_MAX_NUM_SSID; j++) {
		for (i = 0; i < num_radios; i++) {
			/* nlinks in current _mld_cfg[] */
			if (_mld_cfg[i][j].enable && _mld_cfg[i][j].mld_unit != -1) {
				k = _mld_cfg[i][j].mld_unit;
				nlinks[k]++;
			}

			/* Either no change or error, ignore it. */
			if (tmp_mld_cfg[i][j].flags != MLD_CFG_FLAG_SET)
				continue;

			/* Set with the same value as current one */
			if (tmp_mld_cfg[i][j].enable == _mld_cfg[i][j].enable &&
			    tmp_mld_cfg[i][j].mld_unit == _mld_cfg[i][j].mld_unit)
				continue;

			/* Adjust nlinks per tmp_mld_cfg[] */
			if (tmp_mld_cfg[i][j].enable) {
				newcfg[i][j].enable = TRUE;
				newcfg[i][j].mld_unit = k = tmp_mld_cfg[i][j].mld_unit;
				if (k >= 0) {
					/* Valid mld_unit */
					nlinks[k]++;
				}
				if (k != _mld_cfg[i][j].mld_unit) {
					/* mld_unit is changed, adjust nlinks */
					k = _mld_cfg[i][j].mld_unit;
					if (k >= 0)
						nlinks[k]--;
				}
			}
			else {
				if ((k = _mld_cfg[i][j].mld_unit) >= 0) {
					nlinks[k]--;
				}
				newcfg[i][j].enable = FALSE;
				newcfg[i][j].mld_unit = -1;
			}
			newcfg[i][j].flags |= MLD_CFG_FLAG_SET;
			modified++;
		}
	}

	/* Check nlinks, must >= 2 for any valid mld_unit */
	for (k = 0; k < WL_MAXMLDUNIT; k++) {
		if (nlinks[k] == 0)
			continue;
		if (nlinks[k] <= 1 || nlinks[k] > WL_MAX_MLO_LINKS) {
			WIFI_ERR("%s: invalid total links %d, mld_unit %d\n",
				__FUNCTION__, nlinks[k], k);
			return -2;
		}
	}
	WIFI_ERR("%s: ret %d, nlinks [%d %d %d %d %d %d %d %d]\n", __FUNCTION__, modified,
		nlinks[0], nlinks[1], nlinks[2], nlinks[3], nlinks[4], nlinks[5], nlinks[6], nlinks[7]);
	return modified;
}

/*
 * Check if the mld_mac[] is unique in the wifi subsystem, populate
 *	newmac[][] by combining _mld_mac and tmp_mld_mac.
 * per nlinks[] input when nlinks is valid.
 */
static int
mld_mac_validate(unsigned char newmac[WL_MAXMLDUNIT][ETHER_ADDR_LEN],
	int nlinks[WL_MAXMLDUNIT])
{
	int j, k, modified = 0;
	char macstr[ETHER_ADDR_STR_LEN];

	memset(newmac, 0, WL_MAXMLDUNIT * ETHER_ADDR_LEN);

	/* Populate newmac[][] */
	for (j = 0; j < WL_MAXMLDUNIT; j++) {
		if (nlinks[j] == 0)
			continue;

		if ((tmp_set_mac & (1 << j)) == 0)
			continue;
		if (memcmp(&tmp_mld_mac[j][0], &_mld_mac[j][0], ETHER_ADDR_LEN) == 0)
			continue;

		modified++;
		if (ETHER_ISNULLADDR(&tmp_mld_mac[j]))
			memcpy(&newmac[j][0], &_mld_mac[j][0], ETHER_ADDR_LEN);
		else
			memcpy(&newmac[j][0], &tmp_mld_mac[j][0], ETHER_ADDR_LEN);
	}
	if (modified == 0)
		return 0;

	/* Check duplicate MAC in newmac[][] */
	for (j = 0; j < WL_MAXMLDUNIT; j++) {
		if (nlinks[j] == 0)
			continue;

		for (k = 0; k < WL_MAXMLDUNIT; k++) {
			if (k == j || ETHER_ISNULLADDR(&newmac[j]))
				continue;

			if (memcmp(&newmac[j][0], &newmac[k][0], ETHER_ADDR_LEN) == 0) {
				WIFI_ERR("%s: duplicate MAC %s at %d and %d!\n",
					__FUNCTION__, ether_etoa(&newmac[j][0], macstr), j, k);
				return -1;
			}
		}
	}
	return modified;
}

int
wlhal_mld_mac_set(int mld_unit, char *mld_mac)
{
	char *pmac;

	if (mld_unit < 0 || mld_unit >= WL_MAXMLDUNIT) {
		WIFI_DBG("%s: mld_unit %d out of range, ignored.\n", __FUNCTION__, mld_unit);
		return 0;
	}

	if (memcmp(&_mld_mac[mld_unit], mld_mac, ETHER_ADDR_LEN) != 0) {
		char oldbuf[ETHER_ADDR_STR_LEN];
		char newbuf[ETHER_ADDR_STR_LEN];

		/* Override existing configured mac */
		tmp_set_mac |= 1 << mld_unit;
		pmac = tmp_mld_mac_get(mld_unit);
		WIFI_DBG("### %s: tmp_set_mac %x update tmp_mld_mac[%d] from %s to %s ###\n", __FUNCTION__,
			tmp_set_mac, mld_unit, ether_etoa((unsigned char *)pmac, oldbuf),
			ether_etoa((unsigned char *)mld_mac, newbuf));
		memcpy(pmac, mld_mac, ETHER_ADDR_LEN);
	}
	return 0;
}

/*
 *  wl_unit: cf radioIndex
 *  wl_subunit: cf bssIndex
 */
int
wlhal_mld_cfg_set(int wl_unit, int wl_subunit, int mld_enable, int mld_unit)
{
	mld_config_t *pmld_cfg;

	if ((wl_unit < 0 || wl_unit >= MAX_MLO_RADIOS) ||
	    (wl_subunit < 0 || wl_subunit >= WL_MAX_NUM_SSID))
		return -EINVAL;

	if (tmp_mld_unit_is_unique(wl_unit, wl_subunit, mld_unit) != TRUE) {
		WIFI_ERR("%s: mld_unit %d is not unique in radio %d!\n", __FUNCTION__, mld_unit, wl_unit);
		return -EINVAL;
	}

	pmld_cfg = tmp_mld_cfg_get(wl_unit, wl_subunit);
	pmld_cfg->enable = mld_enable ? 1 : 0;
	pmld_cfg->mld_unit = (mlo_config[wl_unit] == -1) ? -1 : mld_unit;
	if (memcmp(pmld_cfg, &_mld_cfg[wl_unit][wl_subunit], sizeof(*pmld_cfg)) != 0)
		pmld_cfg->flags |= MLD_CFG_FLAG_SET;
	WIFI_DBG("### %s: Setting temp_mld_cfg[%d][%d]: enab %d mld_unit %d flags %x ###\n", __FUNCTION__,
		wl_unit, wl_subunit, pmld_cfg->enable, pmld_cfg->mld_unit, pmld_cfg->flags);
	return 0;
}

#ifndef MODULE
/* For CcspWifiSsp/wifi_hal/libwldm.so */
static int
mld_config_apply(int nlinks[WL_MAXMLDUNIT],
	mld_config_t newcfg[MAX_MLO_RADIOS][WL_MAX_NUM_SSID],
	unsigned char newmac[WL_MAXMLDUNIT][ETHER_ADDR_LEN])
{
	int i, j, value, bss_enable;
	char nvnamebuf[IFNAMSIZ], *nvifname = nvnamebuf;

	/* Apply nvrams */
	for (i = 0; i < MAX_MLO_RADIOS; i++) {
		if (mlo_config[i] == -1)	/* Non-MLO radio */
			continue;

		for (j = 0; j < WL_MAX_NUM_SSID; j++) {
			if (j == 0)
				snprintf(nvnamebuf, sizeof(nvnamebuf), "wl%d", i);
			else
				snprintf(nvnamebuf, sizeof(nvnamebuf), "wl%d.%d", i, j);

			NVRAM_INT_GET(nvifname, "bss_enabled", &bss_enable);
			if (bss_enable == FALSE)
				continue;

			/* Config bss_mlo_mode */
			value = (newcfg[i][j].enable) ? 1 : 0;
			NVRAM_INT_SET(nvifname, "bss_mlo_mode", value);

			/* Config mld_unit */
			value = newcfg[i][j].mld_unit;
			NVRAM_INT_SET(nvifname, "mld_unit", value);
		}
	}

	/* Config mldX_macaddr nvram */
	for (j = 0; j < WL_MAXMLDUNIT; j++) {
		char macstr[ETHER_ADDR_STR_LEN], varname[32];

		if (ETHER_ISNULLADDR(&newmac[j]))
			continue;

		ether_etoa((unsigned char *)&newmac[j], macstr);
		snprintf(varname, sizeof(varname), "mld%d_macaddr", j);
		NVRAM_SET(varname, macstr);
	}

	BCM_REFERENCE(nlinks);

	return 0;
}
#else
/*
 * When a radio participates in MLO, wl down will bring other participating radios down.
 * When a BSS is in an MLD, wl bss down will bring other BSSes of the same MLD down.
 * So the kernel modules cannot read & restore the current radio/BSS states.
 * Make sure user apps will bring the radios/BSSes up/down according to the configuration.
 */
#define DO_WL_BSS_UPDN
#define WL_BSS_UPDN_DELAY		1000	/* uS */

#ifdef DO_WL_BSS_UPDN
int
is_bss_up(struct net_device *ndev, int bsscfg_idx)
{
	int result, val;
	int isup = FALSE;
	char getbuf[64];

	/* Check if the BSS is up */
	*(int *)getbuf = -1;
	result = wldev_iovar_getbuf_bsscfg(ndev, "bss", &bsscfg_idx,
		sizeof(bsscfg_idx), getbuf, sizeof(getbuf), 0, NULL);
	if (result != 0) {
		/* This error is normal if the BSS has not been created yet */
		WIFI_DBG("### %s: %s bssidx %d does not exist: %d\n", __FUNCTION__,
			ndev->name, bsscfg_idx, result);
	} else {
		val = *(int*)getbuf;
		val = dtoh32(val);
		isup = (val ? TRUE : FALSE);
		WIFI_DBG("### %s: %s.%d is %s ###\n", __FUNCTION__,
			ndev->name, bsscfg_idx, isup ? "UP" : "DN");
	}
	return isup;
}

int
do_bss_updn(struct net_device *ndev, int bsscfg_idx, int bss_up)
{
	int ret = BCME_OK, val = bss_up ? 1 : 0;
	struct {
		int cfg, val;
	} bss_setbuf;
	char smbuf[WLC_IOCTL_SMLEN];

	bss_setbuf.cfg = htod32(bsscfg_idx);
	bss_setbuf.val = htod32(val);

	ret = wldev_iovar_setbuf(ndev, "bss", &bss_setbuf, sizeof(bss_setbuf),
		smbuf, sizeof(smbuf), NULL);
	WIFI_DBG("### %s: %s.%d do bss %s ret=%d ###\n", __FUNCTION__,
		ndev->name, bsscfg_idx, bss_up ? "UP" : "DN", ret);
	return ret;
}

/*
 * Loop through radios and bring the BSS up/down of the given mld_unit.
 *    mode: 0, all radios.
 *          1, MAP radio only.
 *          2, AAP radio(s) only.
 *    return -1 if mld_unit is invalid, or
 *          the radio bitmap with the BSS updn failure.
 */
int
do_mld_updn(mld_config_t cfg[MAX_MLO_RADIOS][WL_MAX_NUM_SSID],
	int mld_unit, bool up, int mode)
{
	struct net_device *ndev;
	int i, j, ret = 0, is_up;

	if (mld_unit < 0 || mld_unit >= WL_MAXMLDUNIT)
		return -1;

	for (i = 0; i < MAX_MLO_RADIOS; i++) {
		if (mlo_config[i] == -1 || (ndev = mld_ndev[i][0]) == NULL)
			continue;
		if ((mode == 1 && i != mlo_MAP) || (mode == 2 && i == mlo_MAP))
			continue;

		for (j = 0; j < WL_MAX_NUM_SSID; j++) {
			if (cfg[i][j].mld_unit != mld_unit)
				continue;
			is_up = is_bss_up(ndev, j);
			if ((is_up && !up) || (!is_up && up)) {
				if (do_bss_updn(ndev, j, up) == 0)
					OSL_DELAY(WL_BSS_UPDN_DELAY);
				else
					ret |= 1 << i;
			}
			break;
		}
	}
	return ret;
}
#endif /* DO_WL_BSS_UPDN */

static int
mld_config_apply(int nlinks[WL_MAXMLDUNIT],
	mld_config_t newcfg[MAX_MLO_RADIOS][WL_MAX_NUM_SSID],
	unsigned char newmac[WL_MAXMLDUNIT][ETHER_ADDR_LEN])
{
	struct net_device *ndev;
	int i, j, ret, value, set_mld_mac = FALSE;
	char *ifname, smbuf[WLC_IOCTL_SMLEN];
	int req_down, is_up[MAX_MLO_RADIOS] = { };
#ifdef DO_WL_BSS_UPDN
	int k;
#endif /* DO_WL_BSS_UPDN */

	if (tmp_set_mac) {
		char macstr[ETHER_ADDR_STR_LEN], new_macstr[ETHER_ADDR_STR_LEN];

		WIFI_DBG("### %s: tmp_set_mac=%x ###\n", __FUNCTION__, tmp_set_mac);
		for (j = 0; j < WL_MAXMLDUNIT; j++) {
			if ((tmp_set_mac & (1 << j)) == 0)
				continue;
			WIFI_DBG("### %s: _mld_mac[%d] %s, new_mac %s ###\n", __FUNCTION__, j,
				ether_etoa((unsigned char *)&_mld_mac[j], macstr),
				ether_etoa((unsigned char *)&newmac[j], new_macstr));
		}
		set_mld_mac = TRUE;
	}

	/* WLC_MLO_DOWN shall not be issued since 25.1P1 */

#ifdef DO_WL_BSS_UPDN
	if (set_mld_mac == FALSE)
		goto skip_wl_down;
#endif /* DO_WL_BSS_UPDN */

	/* The mld_macaddr requires WLC_DOWN */
	/* Do "wl --all down" on MLO radios */
	for (i = 0; i < MAX_MLO_RADIOS; i++) {
		if ((ndev = mld_ndev[i][0]) == NULL)
			continue;

		for (req_down = j = 0; j < WL_MAX_NUM_SSID; j++) {
			if (newcfg[i][j].flags == MLD_CFG_FLAG_SET) {
				req_down = 1;
				break;
			}
		}
		if (req_down == 0)
			continue;

		ret = wldev_ioctl_get(ndev, WLC_GET_UP, &is_up[i], sizeof(is_up[i]));
		if (ret == 0 && mlo_config[i] == -1 && is_up[i] == 0)
			continue;

		WIFI_DBG("### %s: %s is %s%s ###\n", __FUNCTION__, ndev->name,
			is_up[i] ? "UP" : "DN",
			is_up[i] ? ", bring it down" : "");
		if (is_up[i]) {
			ret = wldev_ioctl_set(ndev, WLC_DOWN, NULL, 0);
			OSL_DELAY(1000);
		}
	}

#ifdef DO_WL_BSS_UPDN
skip_wl_down:
#endif /* DO_WL_BSS_UPDN */
	/* The bss_mlo_mode and mld_unit require bss down state */
	for (i = 0; i < MAX_MLO_RADIOS; i++) {
		if ((ndev = mld_ndev[i][0]) == NULL)
			continue;

		ifname = ndev->name;
		for (j = 0; j < WL_MAX_NUM_SSID; j++) {
			if (mld_ndev[i][j] == NULL)
				continue;

			if (newcfg[i][j].flags == MLD_CFG_FLAG_SET) {
				newcfg[i][j].flags = 0;

#ifdef DO_WL_BSS_UPDN
				do_bss_updn(ndev, j, FALSE);

				value = _mld_cfg[i][j].mld_unit;
				if (value >= 0) {
					/* This BSS is currently a part of an MLD */
					do_mld_updn(_mld_cfg, value, FALSE, 0);
				}

				if (value != newcfg[i][j].mld_unit) {
					/* It is reassigned to a new MLD */
					do_mld_updn(newcfg, newcfg[i][j].mld_unit, FALSE, 0);
				}
#endif /* DO_WL_BSS_UPDN */
				/* Enable/Disable ML-IE from this BSS */
				value = (newcfg[i][j].enable) ? 1 : 0;
				ret = wldev_iovar_setint_bsscfg(ndev, "bss_mlo_mode", value, j);
				WIFI_DBG("### %s: wl%d.%d set %s(%d) to %s ret %d!\n",
					__FUNCTION__, i, j, "bss_mlo_mode", value, ifname, ret);

				/* Config mld_unit */
				value = newcfg[i][j].mld_unit;
				ret = wldev_iovar_setint_bsscfg(ndev, "mld_unit", value, j);
				WIFI_DBG("### %s: wl%d.%d set %s(%d) to %s ret %d!\n",
					__FUNCTION__, i, j, "mld_unit", value, ifname, ret);
			}
			if (mlo_config[i] == -1)
				continue;

			/* Config mld_nlinks per its mld_unit value */
			value = newcfg[i][j].mld_unit;
			if (value < 0) {
				/* Single link */
				value = 0;
			}
			else
				value = nlinks[value];

			ret = wldev_iovar_setint_bsscfg(ndev, "mld_nlinks", value, j);
			WIFI_DBG("### %s: wl%d.%d set %s(%d) to %s ret %d!\n",
				__FUNCTION__, i, j, "mld_nlinks", value, ifname, ret);
		}

		/* Config mld_macaddr, which is per radio, not per bss */
		if (set_mld_mac && mlo_config[i] != -1) {
			ret = wldev_iovar_setbuf(ndev, "mld_macaddr", &newmac[0], MLD_MAC_SIZE,
				smbuf, sizeof(smbuf), NULL);
			WIFI_DBG("### %s: wl%d set mld_macaddr ret %d!\n", __FUNCTION__, i, ret);
		}
	}

	/* Do "wl --all up" on MLO radios */
	for (i = 0; i < MAX_MLO_RADIOS; i++) {
		if ((ndev = mld_ndev[i][0]) == NULL)
			continue;
		if (mlo_config[i] == -1 && is_up[i] == 0)
			continue;
		ifname = ndev->name;
		ret = wldev_ioctl_set(ndev, WLC_UP, NULL, 0);
		if (ret)
			WIFI_ERR("%s: %s WLC_UP failed!\n", __FUNCTION__, ifname);
		OSL_DELAY(250000);
	}
#ifdef DO_WL_BSS_UPDN
	/* Bring up all MLO BSSes in each radio */
	for (k = 0; k < WL_MAXMLDUNIT; k++) {
		do_mld_updn(newcfg, k, TRUE, 0);
	}
#endif /* DO_WL_BSS_UPDN */

	return 0;
}
#endif /* MODULE */

int
wlhal_mlo_apply(void)
{
	int ret, apply = 0, tot_nlinks[WL_MAXMLDUNIT];
	mld_config_t newcfg[MAX_MLO_RADIOS][WL_MAX_NUM_SSID];
	unsigned char newmac[WL_MAXMLDUNIT][ETHER_ADDR_LEN];

	if ((ret = mld_config_validate(tot_nlinks, newcfg)) < 0)
		return ret;
	if (ret > 0)
		apply |= TRUE;

	if ((ret = mld_mac_validate(newmac, tot_nlinks)) < 0)
		return -2;
	if (ret > 0)
		apply |= TRUE;

	if (apply) {
		ret = mld_config_apply(tot_nlinks, newcfg, newmac);
		memcpy(_mld_cfg, newcfg, MLD_CFG_SIZE);
		if (tmp_set_mac)
			memcpy(_mld_mac, tmp_mld_mac, MLD_MAC_SIZE);
	}
	mld_cfg_reset(tmp_mld_cfg, 0);		/* Reset tmp_mld_cfg[][] */
	memset(tmp_mld_mac, 0, MLD_MAC_SIZE);	/* Reset tmp_mld_mad[][] */
	tmp_set_mac = 0;

	if (apply == FALSE) {
		WIFI_DBG("### %s: No config changed ###\n", __FUNCTION__);
	}
	return ret;
}
