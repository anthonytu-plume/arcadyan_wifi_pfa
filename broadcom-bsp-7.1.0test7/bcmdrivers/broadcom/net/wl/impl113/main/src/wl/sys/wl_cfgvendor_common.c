/*
 * Linux cfg80211 Vendor Extension Code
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
 * $Id: wl_cfgvendor_common.c 878498 2026-09-03 15:04:52Z $
 */

/*
 * New vendor interface additon to nl80211/cfg80211 to allow vendors
 * to implement proprietary features over the cfg80211 stack.
*/

#include <typedefs.h>
#include <linuxver.h>
#include <osl.h>
#include <linux/kernel.h>
#include <linux/vmalloc.h>

#include <bcmutils.h>
#include <bcmwifi_channels.h>
#include <bcmendian.h>
#include <ethernet.h>
#include <802.11.h>
#include <linux/if_arp.h>
#include <asm/uaccess.h>

#if defined(BCMDONGLEHOST)
#include <dngl_stats.h>
#include <dhd.h>
#include <dhdioctl.h>
#include <wlioctl.h>
#include <wlioctl_utils.h>
#include <dhd_cfg80211.h>
#endif /* defined(BCMDONGLEHOST) */

#include <ethernet.h>
#include <linux/kernel.h>
#include <linux/kthread.h>
#include <linux/netdevice.h>
#include <linux/sched.h>
#include <linux/etherdevice.h>
#include <linux/wireless.h>
#include <linux/ieee80211.h>
#include <linux/wait.h>
#include <net/cfg80211.h>
#include <net/rtnetlink.h>

#include <wlioctl.h>
#include <wldev_common.h>
#include <wl_cfg80211.h>
#include <wl_cfgp2p.h>
#include <wl_cfgvendor_common.h>
#include <brcm_nl80211.h>
#include <bcmstdlib_s.h>

enum brcm_wlan_vendor_attr_bss_state {
	BRCM_WLAN_VENDOR_ATTR_BSS_STATE_INVALID = 0,
	BRCM_WLAN_VENDOR_ATTR_BSS_STATE_BSS_VAL,
	BRCM_WLAN_VENDOR_ATTR_BSS_STATE_MLD_UNIT,
	/* keep last */
	BRCM_WLAN_VENDOR_ATTR_BSS_STATE_AFTER_LAST
};
/* vendor ext TLV type, iovar_name, ioctl */
const wl_vndr_iovars_t vendor_cmd_iovar[] = {
	{WLD_BRCM_VEND_TLV_APSTA, "apsta", 0},
	{WLD_BRCM_VEND_TLV_ROAMOFF, "roam_off", 0},
	{WLD_BRCM_VEND_TLV_MPC, "mpc", 0},
	{WLD_BRCM_VEND_TLV_MBSS, "mbss", 0},
	{WLD_BRCM_VEND_TLV_TXCHAIN, "txchain", 0},
	{WLD_BRCM_VEND_TLV_RXCHAIN, "rxchain", 0},
	{WLD_BRCM_VEND_TLV_MU_FEATURE, "mu_features", 0},
	{WLD_BRCM_VEND_TLV_ATF, "atf", 0},
	{WLD_BRCM_VEND_TLV_OBSS_COEX, "obss_coex", 0},
	{WLD_BRCM_VEND_TLV_SET_BAND, NULL, WLC_SET_BAND},
	{WLD_BRCM_VEND_TLV_GMODE, NULL, WLC_SET_GMODE},
	{WLD_BRCM_VEND_TLV_NMODE, "nmode", 0},
	{WLD_BRCM_VEND_TLV_VHTMODE, "vhtmode", 0},
	{WLD_BRCM_VEND_TLV_SPECTRA_MGMT, NULL, WLC_SET_SPECT_MANAGMENT},
	{WLD_BRCM_VEND_TLV_SET_RADAR, NULL, WLC_SET_RADAR},
	{WLD_BRCM_VEND_TLV_SET_REG, NULL, WLC_SET_REGULATORY},
	{WLD_BRCM_VEND_TLV_TXBF, "txbf", 0},
	{WLD_BRCM_VEND_TLV_TXBF_BFE_CAPA, "txbf_bfe_cap", 0},
	{WLD_BRCM_VEND_TLV_TXBF_BFR_CAPA, "txbf_bfr_cap", 0},
	{WLD_BRCM_VEND_TLV_TXBF_IMP, "txbf_imp", 0},
	{WLD_BRCM_VEND_TLV_SET_LRL, NULL, WLC_SET_LRL},
	{WLD_BRCM_VEND_TLV_SET_SRL, NULL, WLC_SET_SRL},
	{WLD_BRCM_VEND_TLV_SGI_TX, "sgi_tx", 0},
	{WLD_BRCM_VEND_TLV_RXCHAIN_PS, "rxchain_pwrsave_enable", 0},
	{WLD_BRCM_VEND_TLV_WME_APSD, "wme_apsd", 0},
	{WLD_BRCM_VEND_TLV_DWDS, "dwds", 0},
	{WLD_BRCM_VEND_TLV_MAP, "map", 0},
	{WLD_BRCM_VEND_TLV_MFP, "mfp", 0},
	{WLD_BRCM_VEND_TLV_RRM, "rrm", 0},
	{WLD_BRCM_VEND_TLV_WMF_BSS_ENABLE, "wmf_bss_enable", 0},
	{WLD_BRCM_VEND_TLV_MBO,	"mbo",	0},
	{WLD_BRCM_VEND_TLV_HE, "he", 0},
	{WLD_BRCM_VEND_TLV_EHT, "eht", 0},
	{WLD_BRCM_VEND_TLV_COUNTRY, "country", 0},
	{WLD_BRCM_VEND_TLV_FRAMEBURST_OVERRIDE, "frameburst_override", 0},
	{WLD_BRCM_VEND_TLV_AMPDU, "ampdu", 0},
	{WLD_BRCM_VEND_TLV_AMSDU, "amsdu", 0},
	{WLD_BRCM_VEND_TLV_FRAGTHRESH, "fragthresh", 0},
	{WLD_BRCM_VEND_TLV_RTSTHRESH, "rtsthresh", 0},
	{WLD_BRCM_VEND_TLV_BWCAP, "bw_cap", 0},
	{WLD_BRCM_VEND_TLV_CHANSPEC, "chanspec", 0},
	{WLD_BRCM_VEND_TLV_SR_CONFIG, "sr_config", 0},
	{WLD_BRCM_VEND_TLV_PHY_TEMPSENSE, "phy_tempsense", 0},
	{WLD_BRCM_VEND_TLV_STA_MONITOR, "sta_monitor", 0},
	{WLD_BRCM_VEND_TLV_CSIMON, "csimon", 0},
	{WLD_BRCM_VEND_TLV_VNDR_IE, "vndr_ie", 0},
	{WLD_BRCM_VEND_TLV_MLO, "mlo", 0},
	{WLD_BRCM_VEND_TLV_MLD_UNIT, "mld_unit", 0},
	{WLD_BRCM_VEND_TLV_MLD_NLINKS, "mld_nlinks", 0},
	{WLD_BRCM_VEND_TLV_XTLV, NULL,	0}
};

#ifdef WL_VENDOR_EXT_SUPPORT
#ifndef BCMDONGLEHOST
static
int wlc_cfgvendor_priv_string_handler(struct bcm_cfg80211 *cfg,
	struct wireless_dev *wdev, const struct bcm_nlmsg_hdr *nlioc,
	void *buf, int len)
{
	struct net_device *ndev = NULL;
	int ret = 0;

	WL_TRACE(("entry: cmd = %d\n", nlioc->cmd));

	ndev = wdev_to_wlc_ndev(wdev, cfg);
	if (ndev == NULL)
		return BCME_ERROR;

	if (nlioc->set) {
		ret = wldev_ioctl_set(ndev, nlioc->cmd, buf, len);
	} else
		ret = wldev_ioctl_get(ndev, nlioc->cmd, buf, len);

	if (ret) {
		WL_ERR(("%s ioctl get/set error return err %d\n", __FUNCTION__, ret));
		ret = OSL_ERROR(ret);
	}

	return ret;
}
#endif /* BCMDONGLEHOST */

/* Whether wl_vendor_events[] has a non-empty entry for event_id */
static bool wl_cfgvendor_event_registered(int event_id);

/*
 * This API is to be used for asynchronous vendor events. This
 * shouldn't be used in response to a vendor command from its
 * do_it handler context (instead wl_cfgvendor_send_cmd_reply should
 * be used).
 */
int wl_cfgvendor_send_async_event(struct wiphy *wiphy,
	struct net_device *dev, int event_id, const void  *data, int len)
{
	u16 kflags;
	struct sk_buff *skb;

	if (!wl_cfgvendor_event_registered(event_id)) {
		WL_ERR(("%s: event_id %d has no wl_vendor_events[] entry;"
			" not sending\n", __FUNCTION__, event_id));
		return -EINVAL;
	}

	kflags = in_atomic() ? (u16)GFP_ATOMIC : (u16)GFP_KERNEL;

	/* Alloc the SKB for vendor_event */
#if (LINUX_VERSION_CODE >= KERNEL_VERSION(4, 1, 0))
	skb = cfg80211_vendor_event_alloc(wiphy, ndev_to_wdev(dev), len, event_id, kflags);
#else
	skb = cfg80211_vendor_event_alloc(wiphy, len, event_id, kflags);
#endif /* LINUX_VERSION_CODE >= KERNEL_VERSION(4, 1, 0) */
	if (!skb) {
		WL_ERR(("skb alloc failed"));
		return -ENOMEM;
	}

	/* Push the data to the skb */
	nla_put_nohdr(skb, len, data);

	cfg80211_vendor_event(skb, kflags);

	return 0;
}

static int
wl_cfgvendor_priv_string_handler(struct wiphy *wiphy,
	struct wireless_dev *wdev, const void  *data, int len)
{
	struct bcm_cfg80211 *cfg = wiphy_priv(wiphy);
	int ret = 0;
	int ret_len = 0, payload = 0, msglen;
	const struct bcm_nlmsg_hdr *nlioc = data;
	void *buf = NULL, *cur;
	int maxmsglen = PAGE_SIZE - 0x100;
	struct sk_buff *reply;

	/* Bound check on len to prevent undeflow */
	if (!data || len < (int)sizeof(struct bcm_nlmsg_hdr)) {
		WL_ERR(("invalid input buffer len %d\n", len));
		return -EINVAL;
	}
	/* Ensure user supplied offset is same as the size of bcm_nlmsg_hdr
	 * to prevent OOB memcpy
	 */
	if (nlioc->offset != sizeof(struct bcm_nlmsg_hdr)) {
		WL_ERR(("invalid nlioc offset %u\n", (unsigned int)nlioc->offset));
		return -EINVAL;
	}
	WL_ERR(("entry: cmd = %d\n", nlioc->cmd));

	len -= sizeof(struct bcm_nlmsg_hdr);
	ret_len = nlioc->len;
	if (ret_len > 0 || len > 0) {
		if (len > WLC_IOCTL_MAXLEN) {
			WL_ERR(("oversize input buffer %d\n", len));
			return -EINVAL;
		}
		if (ret_len > WLC_IOCTL_MAXLEN) {
			WL_ERR(("oversize return buffer %d\n", ret_len));
			ret_len = WLC_IOCTL_MAXLEN;
		}
		payload = max(ret_len, len) + 1;
		buf = vzalloc(payload);
		if (!buf) {
			return -ENOMEM;
		}
#if defined(STRICT_GCC_WARNINGS) && defined(__GNUC__)
#pragma GCC diagnostic push
#pragma GCC diagnostic ignored "-Wcast-qual"
#endif
		if (memcpy_s(buf, payload,
			(void *)((char *)nlioc + nlioc->offset), len) != BCME_OK) {
			vfree(buf);
			return -EINVAL;
		}
#if defined(STRICT_GCC_WARNINGS) && defined(__GNUC__)
#pragma GCC diagnostic pop
#endif
		*((char *)buf + len) = '\0';

#if defined(BCMDONGLEHOST)
		ret = dhd_cfgvendor_priv_string_handler(cfg, wdev, nlioc, buf);
#else
		ret = wlc_cfgvendor_priv_string_handler(cfg, wdev, nlioc, buf, len);
#endif
		if (ret) {
			WL_ERR(("cfgvendor priv string handler returned error %d", ret));
			vfree(buf);
			return ret;
		}
		cur = buf;
		while (ret_len > 0) {
			/* Compare ret_len (remaining bytes) not nlioc->len
			 * (original unclamped length) to avoid OOB read on last iter
			 */
			msglen = ret_len > maxmsglen ? maxmsglen : ret_len;
			ret_len -= msglen;
			payload = msglen + sizeof(msglen);
			reply = cfg80211_vendor_cmd_alloc_reply_skb(wiphy, payload);
			if (!reply) {
				WL_ERR(("Failed to allocate reply msg\n"));
				ret = -ENOMEM;
				break;
			}

			if (nla_put(reply, BCM_NLATTR_DATA, msglen, cur) ||
				nla_put_u16(reply, BCM_NLATTR_LEN, msglen)) {
				kfree_skb(reply);
				ret = -ENOBUFS;
				break;
			}

			if (ret) {
				WL_ERR(("testmode reply failed:%d\n", ret));
				break;
			}
			cur = (void *)((char *)cur + msglen);
		}
	}
	vfree(buf);
	return ret;
}

/* Handle the Data val received from the vendor command
 */
static int wl_cfgvendor_handle_iov_data(struct net_device *ndev, const bcm_tlv_t *data_val,
	uint8_t *iovar_data, uint32_t *iovar_data_len)
{
	int ret = BCME_OK;
	uint8_t cmd = data_val->id;

	if (data_val->len == 0) {
		*iovar_data_len = 0;
		return ret;
	}

	switch (cmd) {
		case WLD_BRCM_VEND_TLV_HE:
			{
				const bcm_tlv_t *he_data = (const bcm_tlv_t *)data_val->data;
				if (!bcm_valid_tlv(he_data, data_val->len)) {
					WL_ERR(("HE TLV invalid: bounds check failed\n"));
					ret = BCME_BADARG;
					break;
				}
				if (memcpy_s(iovar_data, WLC_IOCTL_SMLEN,
					he_data->data, he_data->len) != BCME_OK) {
					ret = BCME_ERROR;
					break;
				}

				if ((ret = wl_setHEcmd(ndev, he_data->id, he_data->len,
					iovar_data)) < 0) {
					break;
				}
				/* Already "he" iovar handled */
				*iovar_data_len = 0;
				break;
			}
		case WLD_BRCM_VEND_TLV_EHT:
			{
				const bcm_tlv_t *eht_data = (const bcm_tlv_t *)data_val->data;
				int val, id;
				if (!bcm_valid_tlv(eht_data, data_val->len) ||
					eht_data->len < sizeof(uint32_t)) {
					WL_ERR(("EHT TLV invalid: bounds check failed\n"));
					ret = BCME_BADARG;
					break;
				}
				val = *(const uint32_t *)eht_data->data;
				id = eht_data->id;
				if ((ret = wl_setEHTcmd(ndev, id, sizeof(val), &val)) < 0) {
					break;
				}
				/* Already "eht" iovar handled */
				*iovar_data_len = 0;
				break;
			}
		case WLD_BRCM_VEND_TLV_MBO:
			{
				const bcm_tlv_t *mbo_data = (const bcm_tlv_t *)data_val->data;
				int val, id;
				if (!bcm_valid_tlv(mbo_data, data_val->len) ||
					mbo_data->len < sizeof(uint32_t)) {
					WL_ERR(("MBO TLV invalid: bounds check failed\n"));
					ret = BCME_BADARG;
					break;
				}
				val = *(const uint32_t *)mbo_data->data;
				id = mbo_data->id;
				if ((ret = wl_setMBOcmd(ndev, id, sizeof(val), &val)) < 0) {
					break;
				}
				/* Already "mbo" iovar handled */
				*iovar_data_len = 0;
				break;
			}
		case WLD_BRCM_VEND_TLV_MLO:
			{
				const bcm_tlv_t *mlo_data = (const bcm_tlv_t *)data_val->data;
				int val, id;
				if (!bcm_valid_tlv(mlo_data, data_val->len) ||
					mlo_data->len < sizeof(uint32_t)) {
					WL_ERR(("MLO TLV invalid: bounds check failed\n"));
					ret = BCME_BADARG;
					break;
				}
				val = *(const uint32_t *)mlo_data->data;
				id = mlo_data->id;
				if ((ret = wl_setMLOcmd(ndev, id, sizeof(val), &val)) < 0) {
					break;
				}
				/* Already "mlo" iovar handled */
				*iovar_data_len = 0;
				break;
			}
		case WLD_BRCM_VEND_TLV_WMF_BSS_ENABLE:
			{
				int val;
				if (data_val->len < sizeof(uint32_t)) {
					WL_ERR(("WMF TLV invalid: len %u too small\n",
						data_val->len));
					ret = BCME_BADARG;
					break;
				}
				val = *(const uint32_t *)data_val->data;
				if ((ret = wl_setWMFcmd(ndev, val)) < 0) {
					break;
				}
				/* Already "wmf_bss_enable" iovar handled */
				*iovar_data_len = 0;
				break;
			}
		default:
			*iovar_data_len = data_val->len;
			if (memcpy_s(iovar_data, WLC_IOCTL_SMLEN,
				data_val->data, *iovar_data_len) != BCME_OK) {
				ret = BCME_ERROR;
			}
			break;
	}
	return ret;
}

/* Handle Iovars/ioctl getting from the prpl framework on a TLV buffer.
 */
static int
wl_cfgvendor_handle_iovars(struct wiphy *wiphy,
	struct wireless_dev *wdev, const void  *data, int len)
{
	struct bcm_cfg80211 *cfg = wiphy_priv(wiphy);
	const  bcm_tlv_t *ie;
	struct net_device *ndev = NULL;
	int ret = BCME_OK;

	uint8_t  tlv_val[WLC_IOCTL_SMLEN];
	uint8_t iovar_data[WLC_IOCTL_SMLEN];
	uint32 iovar_data_len = 0;

	ndev = wdev_to_wlc_ndev(wdev, cfg);

	ie = (const  bcm_tlv_t*)data;

	/* Walk through the IEs looking for a Sub_cmd match */
	do {
		/* make sure we are looking at a valid IE */
		if (ie == NULL || !bcm_valid_tlv(ie, len)) {
			return -1;
		}

		if (ie->id >= ARRAY_SIZE(vendor_cmd_iovar)) {
			WL_ERR(("%s: TLV id %u out of range (max %zu)\n", __FUNCTION__,
				ie->id, ARRAY_SIZE(vendor_cmd_iovar)));
			return -EINVAL;
		}

		if (memcpy_s(tlv_val, WLC_IOCTL_SMLEN, ie->data, ie->len) != BCME_OK) {
			return BCME_ERROR;
		}
		/* Send the Iovar command */
		if (vendor_cmd_iovar[ie->id].name != NULL) {
			ret = wl_cfgvendor_handle_iov_data(ndev, ie,
				(uint8_t *)iovar_data, &iovar_data_len);

			if (ret == BCME_ERROR || iovar_data_len == 0)
				continue;

			if ((ret = wldev_iovar_setbuf(ndev, vendor_cmd_iovar[ie->id].name,
				iovar_data, iovar_data_len, cfg->ioctl_buf,
				WLC_IOCTL_MAXLEN, &cfg->ioctl_buf_sync)) < 0) {
				WL_ERR(("%s: iovar %s failed\n", __FUNCTION__,
					vendor_cmd_iovar[ie->id].name));
			}

			/* Send the Ioctl command */
		} else if (vendor_cmd_iovar[ie->id].command != 0) {
			if ((ret = wldev_ioctl_set(ndev, vendor_cmd_iovar[ie->id].command,
				tlv_val, 4)) < 0) {
				WL_ERR(("%s: ioctl %d failed\n", __FUNCTION__,
					vendor_cmd_iovar[ie->id].command));
			}
		}
	} while ((ie = bcm_next_tlv(ie, &len)) != NULL);

	return ret;
}

/* Handle Radio specific Iovars/ioctl getting from
 * the prpl framework on a TLV buffer.
 */
static int
wl_cfgvendor_set_radio_on_handler(struct wiphy *wiphy,
	struct wireless_dev *wdev, const void  *data, int len)
{
	int ret = BCME_OK;

	ret = wl_cfgvendor_handle_iovars(wiphy, wdev, data, len);

	return ret;
}

/* Handle Radio specific Iovars/ioctl getting from
 * the prpl framework on a TLV buffer.
 */
static int
wl_cfgvendor_set_radio_down_handler(struct wiphy *wiphy,
	struct wireless_dev *wdev, const void  *data, int len)
{
	struct net_device *ndev = NULL;
	struct bcm_cfg80211 *cfg = wiphy_priv(wiphy);
	int val = 0, ret = BCME_OK;

	ndev = wdev_to_wlc_ndev(wdev, cfg);
	if (wldev_ioctl_set(ndev, WLC_DOWN, &val, sizeof(val)) < 0) {
		WL_ERR(("%s: WLC_DOWN failed: dev->name: %s code: %d\n",
			__func__, ndev->name, ret));
	}

	ret = wl_cfgvendor_handle_iovars(wiphy, wdev, data, len);

	if (wldev_ioctl_set(ndev, WLC_UP, &val, sizeof(val)) < 0) {
		WL_ERR(("%s: WLC_UP failed: dev->name: %s code: %d\n",
			__func__, ndev->name, ret));
	}

	return ret;
}

/**
 * wl_cfgvendor_bss_change_state_bcm_handler - Handles BSS state change vendor command.
 * This function is a handler for the vendor-specific command to change the BSS state.
 */
static int
wl_cfgvendor_bss_change_state_bcm_handler(struct wiphy *wiphy,
	struct wireless_dev *wdev, const void *data, int len)
{
	struct bcm_cfg80211 *cfg = wiphy_priv(wiphy);
	struct net_device *dev = wdev->netdev;
	s32 bssidx = 0;
	s32 err = BCME_OK;

	WL_DBG(("%s: Enter\n", __func__));

	if (!data || *(const uint8 *)data == 0) {
		return BCME_OK;
	}

	/* Get BSS index from wireless device */
	bssidx = wl_get_bssidx_by_wdev(cfg, wdev);
	if (bssidx < 0) {
		WL_ERR(("Find index from wdev(%p) failed\n", wdev));
		return BCME_ERROR;
	}

	/* If BSS is already up, do nothing */
	if (wl_cfg80211_bss_isup(dev, bssidx)) {
		return BCME_OK;
	}

	/* Bring the BSS up */
	err = wl_cfg80211_bss_up(cfg, dev, bssidx, 1);
	if (err < 0) {
		WL_ERR(("bss up error %d\n", err));
	}

	return BCME_OK;
}

static int
wl_cfgvendor_uhr_msg_handler(struct wiphy *wiphy,
	struct wireless_dev *wdev, const void *data, int len)
{
	struct net_device *ndev = wdev->netdev;
	const uhr_msg_t *umsg;
	int err;
	char iovbuf[WLC_IOCTL_SMLEN + 128]; /* WLC_IOCTL_SMLEN (256) + 128 */

	if (!data || len < (int)sizeof(uhr_msg_t)) {
		WL_ERR(("uhr_msg: data too short (%d)\n", len));
		return -EINVAL;
	}

	umsg = (const uhr_msg_t *)data;
	if (umsg->version != UHR_MSG_VERSION) {
		WL_ERR(("uhr_msg: version mismatch (%u)\n", umsg->version));
		return -EINVAL;
	}

	WL_INFORM(("uhr_msg: type=%u subtype=%u flags=0x%x payload_len=%u\n",
		umsg->msg_type, umsg->msg_subtype, umsg->flags, umsg->payload_len));

	err = wldev_iovar_setbuf(ndev, "uhr_msg", (const void *)data, len,
		iovbuf, sizeof(iovbuf), NULL);
	if (err) {
		WL_ERR(("uhr_msg: iovar set failed err=%d\n", err));
	}

	return err;
}

static const struct wiphy_vendor_command wl_vendor_cmds [] = {
	{
		{
			.vendor_id = OUI_BRCM,
			.subcmd = BRCM_VENDOR_SCMD_PRIV_STR
		},
#ifdef VENDOR_CMD_RAW_DATA
		.policy = VENDOR_CMD_RAW_DATA,
#endif /* VENDOR_CMD_RAW_DATA */
		.flags = WIPHY_VENDOR_CMD_NEED_WDEV | WIPHY_VENDOR_CMD_NEED_NETDEV,
		.doit = wl_cfgvendor_priv_string_handler
	},
	{
		{
			.vendor_id = OUI_BRCM,
			.subcmd = WLD_BRCM_VEND_SUB_CMD_RADIO_DOWN
		},
#ifdef VENDOR_CMD_RAW_DATA
		.policy = VENDOR_CMD_RAW_DATA,
#endif /* VENDOR_CMD_RAW_DATA */
		.flags = WIPHY_VENDOR_CMD_NEED_WDEV | WIPHY_VENDOR_CMD_NEED_NETDEV,
		.doit = wl_cfgvendor_set_radio_down_handler
	},
	{
		{
			.vendor_id = OUI_BRCM,
			.subcmd = WLD_BRCM_VEND_SUB_CMD_RADIO
		},
#ifdef VENDOR_CMD_RAW_DATA
		.policy = VENDOR_CMD_RAW_DATA,
#endif /* VENDOR_CMD_RAW_DATA */
		.flags = WIPHY_VENDOR_CMD_NEED_WDEV | WIPHY_VENDOR_CMD_NEED_NETDEV,
		.doit = wl_cfgvendor_set_radio_on_handler
	},
	{
		{
			.vendor_id = OUI_BRCM,
			.subcmd = BRCM_VEND_SUB_CMD_BSS_STATE
		},
#ifdef VENDOR_CMD_RAW_DATA
		.policy = VENDOR_CMD_RAW_DATA,
#endif /* VENDOR_CMD_RAW_DATA */
		.flags = WIPHY_VENDOR_CMD_NEED_WDEV | WIPHY_VENDOR_CMD_NEED_NETDEV,
		.doit = wl_cfgvendor_bss_change_state_bcm_handler
	},

	{
		{
			.vendor_id = OUI_BRCM,
			.subcmd = BRCM_VENDOR_SCMD_UHR_MSG
		},
#ifdef VENDOR_CMD_RAW_DATA
		.policy = VENDOR_CMD_RAW_DATA,
#endif /* VENDOR_CMD_RAW_DATA */

		.flags = WIPHY_VENDOR_CMD_NEED_WDEV | WIPHY_VENDOR_CMD_NEED_NETDEV,
		.doit = wl_cfgvendor_uhr_msg_handler
	},

};

static const struct  nl80211_vendor_cmd_info wl_vendor_events [BRCM_VENDOR_EVENT_LAST] = {
		[BRCM_VENDOR_EVENT_UNSPEC] = { OUI_BRCM, BRCM_VENDOR_EVENT_UNSPEC },
		[BRCM_VENDOR_EVENT_PRIV_STR] = { OUI_BRCM, BRCM_VENDOR_EVENT_PRIV_STR },
#ifdef WL_PASN
		[BRCM_VENDOR_EVENT_PASN] = {OUI_BRCM, BRCM_VENDOR_EVENT_PASN},
#endif /* WL_PASN */
		[BRCM_VENDOR_EVENT_BSS_STATE] = {OUI_BRCM, BRCM_VENDOR_EVENT_BSS_STATE},
		[BRCM_VENDOR_EVENT_UHR] = {OUI_BRCM, BRCM_VENDOR_EVENT_UHR},
		[BRCM_VENDOR_EVENT_FRAME_DROP_UNENC] =
			{OUI_BRCM, BRCM_VENDOR_EVENT_FRAME_DROP_UNENC},
		[BRCM_VENDOR_EVENT_WCM_META] = {OUI_BRCM, BRCM_VENDOR_EVENT_WCM_META},
		[BRCM_VENDOR_EVENT_MSTA_BAND_UPDATE] =
			{OUI_BRCM, BRCM_VENDOR_EVENT_MSTA_BAND_UPDATE}
};

static bool
wl_cfgvendor_event_registered(int event_id)
{
	if (event_id < 0 || event_id >= (int)ARRAY_SIZE(wl_vendor_events)) {
		return FALSE;
	}
	return (wl_vendor_events[event_id].vendor_id != 0);
}

int wl_cfgvendor_attach(struct wiphy *wiphy)
{

	WL_INFORM(("Vendor: Register BRCM cfg80211 vendor cmd(0x%x) interface\n",
		NL80211_CMD_VENDOR));

	wiphy->vendor_commands	= wl_vendor_cmds;
	wiphy->n_vendor_commands = ARRAY_SIZE(wl_vendor_cmds);
	wiphy->vendor_events	= wl_vendor_events;
	wiphy->n_vendor_events	= ARRAY_SIZE(wl_vendor_events);

	return 0;
}

int wl_cfgvendor_detach(struct wiphy *wiphy)
{
	WL_INFORM(("Vendor: Unregister BRCM cfg80211 vendor interface\n"));

	wiphy->vendor_commands  = NULL;
	wiphy->vendor_events    = NULL;
	wiphy->n_vendor_commands = 0;
	wiphy->n_vendor_events  = 0;

	return 0;
}

#ifdef WL_PASN
enum brcm_wlan_vendor_attr_pasn_peer {
	BRCM_WLAN_VENDOR_ATTR_PASN_PEER_INVALID = 0,
	BRCM_WLAN_VENDOR_ATTR_PASN_PEER_SRC_ADDR = 1,
	BRCM_WLAN_VENDOR_ATTR_PASN_PEER_MAC_ADDR = 2,
	BRCM_WLAN_VENDOR_ATTR_PASN_PEER_LTF_KEYSEED_REQUIRED = 3,
	BRCM_WLAN_VENDOR_ATTR_PASN_PEER_STATUS_SUCCESS = 4,
	/* keep last */
	BRCM_WLAN_VENDOR_ATTR_PASN_PEER_AFTER_LAST,
	BRCM_WLAN_VENDOR_ATTR_PASN_PEER_MAX =
	BRCM_WLAN_VENDOR_ATTR_PASN_PEER_AFTER_LAST - 1
};

enum brcm_wlan_vendor_attr_pasn {
	BRCM_WLAN_VENDOR_ATTR_PASN_INVALID = 0,
	BRCM_WLAN_VENDOR_ATTR_PASN_ACTION = 1,
	BRCM_WLAN_VENDOR_ATTR_PASN_PEERS = 2,
	/* keep last */
	BRCM_WLAN_VENDOR_ATTR_PASN_AFTER_LAST,
	BRCM_WLAN_VENDOR_ATTR_PASN_MAX =
	BRCM_WLAN_VENDOR_ATTR_PASN_AFTER_LAST - 1
};

enum brcm_wlan_vendor_pasn_action {
	BRCM_WLAN_VENDOR_PASN_ACTION_AUTH,
	BRCM_WLAN_VENDOR_PASN_ACTION_DELETE_SECURE_RANGING_CONTEXT
};

#define MAX_PEERS 1
int wl_cfgvendor_send_pasn_event(struct wiphy *wiphy,
	struct net_device *dev, int event_id, struct ether_addr bssid,
	struct ether_addr peer_mac, int ltf_key_seed_required)
{
	struct sk_buff *skb;
	struct nlattr *nl_cfg, *nl_peer;
	int i;
	u16 kflags;
	kflags = in_atomic() ? (u16)GFP_ATOMIC : (u16)GFP_KERNEL;
	skb = cfg80211_vendor_event_alloc(wiphy, ndev_to_wdev(dev), 100, event_id, kflags);

	if (skb) {
		/* Add vendor PASN ACTION */
		nla_put_u32(skb, BRCM_WLAN_VENDOR_ATTR_PASN_ACTION,
				BRCM_WLAN_VENDOR_PASN_ACTION_AUTH);
		nl_cfg = nla_nest_start(skb, BRCM_WLAN_VENDOR_ATTR_PASN_PEERS);

		for (i = 0; i < MAX_PEERS; i++) {
			nl_peer = nla_nest_start(skb, i);
			nla_put(skb, BRCM_WLAN_VENDOR_ATTR_PASN_PEER_SRC_ADDR,
				ETH_ALEN, bssid.octet);
			nla_put(skb, BRCM_WLAN_VENDOR_ATTR_PASN_PEER_MAC_ADDR,
				ETH_ALEN, peer_mac.octet);
			nla_put_u32(skb, BRCM_WLAN_VENDOR_ATTR_PASN_PEER_LTF_KEYSEED_REQUIRED,
					ltf_key_seed_required);
			nla_nest_end(skb, nl_peer);
		}
		nla_nest_end(skb, nl_cfg);
		/* Send the event */
		cfg80211_vendor_event(skb, GFP_KERNEL);
	}
	return 0;
}
#endif /* WL_PASN */

/**
 * wl_cfgvendor_update_bss_status - Sends a vendor event to update BSS status.
 *
 * This function allocates a vendor-specific event SKB, populates it with the BSS
 * status value and MLD unit, and then sends the event using cfg80211_vendor_event.
 * This is used to notify user space applications about changes in the BSS status.
 */
int wl_cfgvendor_update_bss_status(struct net_device *ndev, u32 bss_val, u32 mld_unit)
{
	struct sk_buff *skb;
	struct wiphy *wiphy = ndev_to_wiphy(ndev);
	gfp_t kflags = in_atomic() ? GFP_ATOMIC : GFP_KERNEL;
	int buflen = nla_total_size(sizeof(u32)) * 2 + 20;

	/* Allocate a vendor event SKB */
	skb = cfg80211_vendor_event_alloc(wiphy, ndev_to_wdev(ndev), buflen,
		BRCM_VENDOR_EVENT_BSS_STATE, kflags);

	if (!skb) {
		WL_ERR(("%s: skb alloc failed\n", __func__));
		return -ENOMEM;
	}

	/* Populate the SKB with BSS status and MLD unit */
	if (nla_put_u32(skb, BRCM_WLAN_VENDOR_ATTR_BSS_STATE_BSS_VAL, bss_val) ||
	    nla_put_u32(skb, BRCM_WLAN_VENDOR_ATTR_BSS_STATE_MLD_UNIT, mld_unit)) {
		WL_ERR(("%s: nla_put failed\n", __func__));
		kfree_skb(skb);
		return -ENOBUFS;
	}

	/* Send the vendor event */
	cfg80211_vendor_event(skb, kflags);

	return BCME_OK;
}
#endif /* WL_VENDOR_EXT_SUPPORT */
