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
 * $Id: wl_cfgvendor_common.c 856073 2025-05-20 18:28:53Z $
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
	{WLD_BRCM_VEND_TLV_RIFS, "rifs", 0},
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
	{WLD_BRCM_VEND_TLV_XTLV, NULL,	0}
};

#if (LINUX_VERSION_CODE > KERNEL_VERSION(3, 13, 0)) || defined(WL_VENDOR_EXT_SUPPORT)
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

	kflags = in_atomic() ? (u16)GFP_ATOMIC : (u16)GFP_KERNEL;

	/* Alloc the SKB for vendor_event */
#if (defined(CONFIG_ARCH_MSM) && defined(SUPPORT_WDEV_CFG80211_VENDOR_EVENT_ALLOC)) || \
	LINUX_VERSION_CODE >= KERNEL_VERSION(4, 1, 0)
	skb = cfg80211_vendor_event_alloc(wiphy, ndev_to_wdev(dev), len, event_id, kflags);
#else
	skb = cfg80211_vendor_event_alloc(wiphy, len, event_id, kflags);
#endif /* (defined(CONFIG_ARCH_MSM) && defined(SUPPORT_WDEV_CFG80211_VENDOR_EVENT_ALLOC)) || */
		/* LINUX_VERSION_CODE >= KERNEL_VERSION(4, 1, 0) */
	if (!skb) {
		WL_ERR(("skb alloc failed"));
		return -ENOMEM;
	}

	/* Push the data to the skb */
	nla_put_nohdr(skb, len, data);

	cfg80211_vendor_event(skb, kflags);

	return 0;
}

#ifdef NOT_YET
/* Currently this function not called from any active code */
static int
wl_cfgvendor_send_cmd_reply(struct wiphy *wiphy,
	const void  *data, int len)
{
	struct sk_buff *skb;

	/* Alloc the SKB for vendor_event */
	skb = cfg80211_vendor_cmd_alloc_reply_skb(wiphy, len);
	if (unlikely(!skb)) {
		WL_ERR(("skb alloc failed"));
		return -ENOMEM;
	}

	/* Push the data to the skb */
	nla_put_nohdr(skb, len, data);

	/* The below API is a GPL exportable symbol and should not be enabled */
	return 0;
}
#endif /* NOT_YET */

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

	WL_ERR(("entry: cmd = %d\n", nlioc->cmd));
	len -= sizeof(struct bcm_nlmsg_hdr);
	ret_len = nlioc->len;
	if (ret_len > 0 || len > 0) {
		if (len > WLC_IOCTL_MAXLEN) {
			WL_ERR(("oversize input buffer %d\n", len));
			len = WLC_IOCTL_MAXLEN;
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
		memcpy(buf, (void *)((char *)nlioc + nlioc->offset), len);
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
			msglen = nlioc->len > maxmsglen ? maxmsglen : ret_len;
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
				int val = *(const uint32_t *)eht_data->data;
				int id = eht_data->id;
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
				int val = *(const uint32_t *)mbo_data->data;
				int id = mbo_data->id;
				if ((ret = wl_setMBOcmd(ndev, id, sizeof(val), &val)) < 0) {
					break;
				}
				/* Already "mbo" iovar handled */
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
				WL_ERR(("%s: iovar %s failed \n", __FUNCTION__,
					vendor_cmd_iovar[ie->id].name));
			}

			/* Send the Ioctl command */
		} else if (vendor_cmd_iovar[ie->id].command != 0) {
			if ((ret = wldev_ioctl_set(ndev, vendor_cmd_iovar[ie->id].command,
				tlv_val, 4)) < 0) {
				WL_ERR(("%s: ioctl %d failed \n", __FUNCTION__,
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

struct net_device *
wl_cfgvendor_get_ndev(struct bcm_cfg80211 *cfg, struct wireless_dev *wdev,
	const void *data, unsigned long int *out_addr)
{
	char *pos, *pos1;
	char ifname[IFNAMSIZ + 1] = {0};
	struct net_info *iter, *next;
	struct net_device *ndev = NULL;
	*out_addr = (unsigned long int) data; /* point to command str by default */

	/* check whether ifname=<ifname> is provided in the command */
	pos = strstr(data, "ifname=");
	if (pos) {
		pos += strlen("ifname=");
		pos1 = strstr(pos, " ");
		if (!pos1) {
			WL_ERR(("command format error \n"));
			return NULL;
		}
		memcpy(ifname, pos, (pos1 - pos));
#if defined(STRICT_GCC_WARNINGS) && defined(__GNUC__)
#pragma GCC diagnostic push
#pragma GCC diagnostic ignored "-Wcast-qual"
#endif
		for_each_ndev(cfg, iter, next) {
			if (iter->ndev) {
				if (strncmp(iter->ndev->name, ifname,
					strlen(iter->ndev->name)) == 0) {
					/* matching ifname found */
					WL_DBG(("matching interface (%s) found ndev:%p \n",
						iter->ndev->name, iter->ndev));
					*out_addr = (unsigned long int)(pos1 + 1);
					/* Returns the command portion after ifname=<name> */
					return iter->ndev;
				}
			}
		}
#if defined(STRICT_GCC_WARNINGS) && defined(__GNUC__)
#pragma GCC diagnostic pop
#endif
		WL_ERR(("Couldn't find ifname:%s in the netinfo list \n",
			ifname));
		return NULL;
	}

	/* If ifname=<name> arg is not provided, use default ndev */
	ndev = wdev->netdev ? wdev->netdev : bcmcfg_to_prmry_ndev(cfg);
	WL_DBG(("Using default ndev (%s) \n", ndev->name));
	return ndev;
}

/* Max length for the reply buffer. For BRCM_ATTR_DRIVER_CMD, the reply
 * would be a formatted string and reply buf would be the size of the
 * string.
 */
#define WL_DRIVER_PRIV_CMD_LEN 512
static int
wl_cfgvendor_priv_bcm_handler(struct wiphy *wiphy,
	struct wireless_dev *wdev, const void  *data, int len)
{
	const struct nlattr *iter;
	int err = 0;
	int cmd_len = 0, tmp = 0, type = 0;
	struct net_device *ndev = wdev->netdev;
	char *reply_buf = NULL;
	char *cmd = NULL;
#ifdef OEM_ANDROID
	int data_len = 0;
	struct bcm_cfg80211 *cfg = wiphy_priv(wiphy);
	int bytes_written;
	struct net_device *net = NULL;
	unsigned long int cmd_out = 0;
	u32 reply_len = WL_DRIVER_PRIV_CMD_LEN;
#endif /* OEM_ANDROID */

	WL_DBG(("%s: Enter \n", __func__));

	/* hold wake lock */
#ifdef OEM_ANDROID
	net_os_wake_lock(ndev);
#else
	(void)ndev;
#endif

	nla_for_each_attr(iter, data, len, tmp) {
		type = nla_type(iter);
		cmd = nla_data(iter);
		cmd_len = nla_len(iter);

		WL_DBG(("%s: type: %d cmd_len:%d cmd_ptr:%p \n", __func__, type, cmd_len, cmd));
		if (!cmd || !cmd_len) {
			WL_ERR(("Invalid cmd data \n"));
			err = -EINVAL;
			goto exit;
		}

#ifdef OEM_ANDROID
		if (type == BRCM_ATTR_DRIVER_CMD) {
			if (cmd_len >= WL_DRIVER_PRIV_CMD_LEN) {
				WL_ERR(("Unexpected command length. Ignore the command\n"));
				err = -EINVAL;
				goto exit;
			}
			net = wl_cfgvendor_get_ndev(cfg, wdev, cmd, &cmd_out);
			if (!cmd_out || !net) {
				err = -ENODEV;
				goto exit;
			}
			cmd = (char *)cmd_out;
			reply_buf = kzalloc(reply_len, GFP_KERNEL);
			if (!reply_buf) {
				WL_ERR(("memory alloc failed for %u \n", cmd_len));
				err = -ENOMEM;
				goto exit;
			}
			memcpy(reply_buf, cmd, cmd_len);
			WL_DBG(("vendor_command: %s len: %u \n", cmd, cmd_len));
			bytes_written = wl_handle_private_cmd(net, reply_buf, reply_len);
			WL_DBG(("bytes_written: %d \n", bytes_written));
			if (bytes_written == 0) {
				sprintf(reply_buf, "%s", "OK");
				data_len = strlen("OK");
			} else if (bytes_written > 0) {
				data_len = bytes_written > reply_len ?
					reply_len : bytes_written;
			} else {
				/* -ve return value. Propagate the error back */
				err = bytes_written;
				goto exit;
			}
			if ((data_len > 0) && reply_buf) {
				err =  wl_cfgvendor_send_cmd_reply(wiphy,
						reply_buf, data_len+1);
				if (unlikely(err))
					WL_ERR(("Vendor Command reply failed ret:%d \n", err));
				else
					WL_DBG(("Vendor Command reply sent successfully!\n"));
			} else {
				/* No data to be sent back as reply */
				WL_ERR(("Vendor_cmd: No reply expected. data_len:%u"
					"reply_buf %p \n", data_len, reply_buf));
			}
			break;
		}
#endif /* OEM_ANDROID */
	}

exit:
	if (reply_buf)
		kfree(reply_buf);
#ifdef OEM_ANDROID
	net_os_wake_unlock(ndev);
#endif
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
#endif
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
#endif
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
#endif
		.flags = WIPHY_VENDOR_CMD_NEED_WDEV | WIPHY_VENDOR_CMD_NEED_NETDEV,
		.doit = wl_cfgvendor_set_radio_on_handler
	},
	{
		{
			.vendor_id = OUI_BRCM,
			.subcmd = BRCM_VENDOR_SCMD_BCM_STR
		},
#ifdef VENDOR_CMD_RAW_DATA
		.policy = VENDOR_CMD_RAW_DATA,
#endif
		.flags = WIPHY_VENDOR_CMD_NEED_WDEV | WIPHY_VENDOR_CMD_NEED_NETDEV,
		.doit = wl_cfgvendor_priv_bcm_handler
	},
#if (LINUX_VERSION_CODE > KERNEL_VERSION(3, 13, 0)) && \
	defined(WL_VENDOR_EXT_GOOGLE_SUPPORT)
#ifdef RTT_SUPPORT
	{
		{
			.vendor_id = OUI_GOOGLE,
			.subcmd = RTT_SUBCMD_SET_CONFIG
		},
#ifdef VENDOR_CMD_RAW_DATA
		.policy = VENDOR_CMD_RAW_DATA,
#endif
		.flags = WIPHY_VENDOR_CMD_NEED_WDEV | WIPHY_VENDOR_CMD_NEED_NETDEV,
		.doit = wl_cfgvendor_rtt_set_config
	},
	{
		{
			.vendor_id = OUI_GOOGLE,
			.subcmd = RTT_SUBCMD_CANCEL_CONFIG
		},
#ifdef VENDOR_CMD_RAW_DATA
		.policy = VENDOR_CMD_RAW_DATA,
#endif
		.flags = WIPHY_VENDOR_CMD_NEED_WDEV | WIPHY_VENDOR_CMD_NEED_NETDEV,
		.doit = wl_cfgvendor_rtt_cancel_config
	},
	{
		{
			.vendor_id = OUI_GOOGLE,
			.subcmd = RTT_SUBCMD_GETCAPABILITY
		},
#ifdef VENDOR_CMD_RAW_DATA
		.policy = VENDOR_CMD_RAW_DATA,
#endif
		.flags = WIPHY_VENDOR_CMD_NEED_WDEV | WIPHY_VENDOR_CMD_NEED_NETDEV,
		.doit = wl_cfgvendor_rtt_get_capability
	},
	{
		{
			.vendor_id = OUI_GOOGLE,
			.subcmd = RTT_SUBCMD_GETAVAILCHANNEL
		},
#ifdef VENDOR_CMD_RAW_DATA
		.policy = VENDOR_CMD_RAW_DATA,
#endif
		.flags = WIPHY_VENDOR_CMD_NEED_WDEV | WIPHY_VENDOR_CMD_NEED_NETDEV,
		.doit = wl_cfgvendor_rtt_get_responder_info
	},
	{
		{
			.vendor_id = OUI_GOOGLE,
			.subcmd = RTT_SUBCMD_SET_RESPONDER
		},
#ifdef VENDOR_CMD_RAW_DATA
		.policy = VENDOR_CMD_RAW_DATA,
#endif
		.flags = WIPHY_VENDOR_CMD_NEED_WDEV | WIPHY_VENDOR_CMD_NEED_NETDEV,
		.doit = wl_cfgvendor_rtt_set_responder
	},
	{
		{
			.vendor_id = OUI_GOOGLE,
			.subcmd = RTT_SUBCMD_CANCEL_RESPONDER
		},
#ifdef VENDOR_CMD_RAW_DATA
		.policy = VENDOR_CMD_RAW_DATA,
#endif
		.flags = WIPHY_VENDOR_CMD_NEED_WDEV | WIPHY_VENDOR_CMD_NEED_NETDEV,
		.doit = wl_cfgvendor_rtt_cancel_responder
	},
#endif /* RTT_SUPPORT */
	{
		{
			.vendor_id = OUI_GOOGLE,
			.subcmd = ANDR_WIFI_SUBCMD_GET_FEATURE_SET
		},
#ifdef VENDOR_CMD_RAW_DATA
		.policy = VENDOR_CMD_RAW_DATA,
#endif
		.flags = WIPHY_VENDOR_CMD_NEED_WDEV | WIPHY_VENDOR_CMD_NEED_NETDEV,
		.doit = wl_cfgvendor_get_feature_set
	},
	{
		{
			.vendor_id = OUI_GOOGLE,
			.subcmd = ANDR_WIFI_SUBCMD_GET_FEATURE_SET_MATRIX
		},
#ifdef VENDOR_CMD_RAW_DATA
		.policy = VENDOR_CMD_RAW_DATA,
#endif
		.flags = WIPHY_VENDOR_CMD_NEED_WDEV | WIPHY_VENDOR_CMD_NEED_NETDEV,
		.doit = wl_cfgvendor_get_feature_set_matrix
	},
	{
		{
			.vendor_id = OUI_GOOGLE,
			.subcmd = ANDR_WIFI_RANDOM_MAC_OUI
		},
#ifdef VENDOR_CMD_RAW_DATA
		.policy = VENDOR_CMD_RAW_DATA,
#endif
		.flags = WIPHY_VENDOR_CMD_NEED_WDEV | WIPHY_VENDOR_CMD_NEED_NETDEV,
		.doit = wl_cfgvendor_set_rand_mac_oui
	},
#ifdef CUSTOM_FORCE_NODFS_FLAG
	{
		{
			.vendor_id = OUI_GOOGLE,
			.subcmd = ANDR_WIFI_NODFS_CHANNELS
		},
#ifdef VENDOR_CMD_RAW_DATA
		.policy = VENDOR_CMD_RAW_DATA,
#endif
		.flags = WIPHY_VENDOR_CMD_NEED_WDEV | WIPHY_VENDOR_CMD_NEED_NETDEV,
		.doit = wl_cfgvendor_set_nodfs_flag
	},
#endif /* CUSTOM_FORCE_NODFS_FLAG */
	{
		{
			.vendor_id = OUI_GOOGLE,
			.subcmd = ANDR_WIFI_SET_COUNTRY
		},
#ifdef VENDOR_CMD_RAW_DATA
		.policy = VENDOR_CMD_RAW_DATA,
#endif
		.flags = WIPHY_VENDOR_CMD_NEED_WDEV | WIPHY_VENDOR_CMD_NEED_NETDEV,
		.doit = wl_cfgvendor_set_country
	},
#ifdef LINKSTAT_SUPPORT
	{
		{
			.vendor_id = OUI_GOOGLE,
			.subcmd = LSTATS_SUBCMD_GET_INFO
		},
#ifdef VENDOR_CMD_RAW_DATA
		.policy = VENDOR_CMD_RAW_DATA,
#endif
		.flags = WIPHY_VENDOR_CMD_NEED_WDEV | WIPHY_VENDOR_CMD_NEED_NETDEV,
		.doit = wl_cfgvendor_lstats_get_info
	},
#endif /* LINKSTAT_SUPPORT */

#ifdef DBG_PKT_MON
	{
		{
			.vendor_id = OUI_GOOGLE,
			.subcmd = DEBUG_START_PKT_FATE_MONITORING
		},
#ifdef VENDOR_CMD_RAW_DATA
		.policy = VENDOR_CMD_RAW_DATA,
#endif
		.flags = WIPHY_VENDOR_CMD_NEED_WDEV | WIPHY_VENDOR_CMD_NEED_NETDEV,
		.doit = wl_cfgvendor_dbg_start_pkt_fate_monitoring
	},
	{
		{
			.vendor_id = OUI_GOOGLE,
			.subcmd = DEBUG_GET_TX_PKT_FATES
		},
#ifdef VENDOR_CMD_RAW_DATA
		.policy = VENDOR_CMD_RAW_DATA,
#endif
		.flags = WIPHY_VENDOR_CMD_NEED_WDEV | WIPHY_VENDOR_CMD_NEED_NETDEV,
		.doit = wl_cfgvendor_dbg_get_tx_pkt_fates
	},
	{
		{
			.vendor_id = OUI_GOOGLE,
			.subcmd = DEBUG_GET_RX_PKT_FATES
		},
#ifdef VENDOR_CMD_RAW_DATA
		.policy = VENDOR_CMD_RAW_DATA,
#endif
		.flags = WIPHY_VENDOR_CMD_NEED_WDEV | WIPHY_VENDOR_CMD_NEED_NETDEV,
		.doit = wl_cfgvendor_dbg_get_rx_pkt_fates
	},
#endif /* DBG_PKT_MON */
#ifdef KEEP_ALIVE
	{
		{
			.vendor_id = OUI_GOOGLE,
			.subcmd = WIFI_OFFLOAD_SUBCMD_START_MKEEP_ALIVE
		},
#ifdef VENDOR_CMD_RAW_DATA
		.policy = VENDOR_CMD_RAW_DATA,
#endif
		.flags = WIPHY_VENDOR_CMD_NEED_WDEV | WIPHY_VENDOR_CMD_NEED_NETDEV,
		.doit = wl_cfgvendor_start_mkeep_alive
	},
	{
		{
			.vendor_id = OUI_GOOGLE,
			.subcmd = WIFI_OFFLOAD_SUBCMD_STOP_MKEEP_ALIVE
		},
#ifdef VENDOR_CMD_RAW_DATA
		.policy = VENDOR_CMD_RAW_DATA,
#endif
		.flags = WIPHY_VENDOR_CMD_NEED_WDEV | WIPHY_VENDOR_CMD_NEED_NETDEV,
		.doit = wl_cfgvendor_stop_mkeep_alive
	},
#endif /* KEEP_ALIVE */
#if defined(PKT_FILTER_SUPPORT) && defined(APF)
	{
		{
			.vendor_id = OUI_GOOGLE,
			.subcmd = APF_SUBCMD_GET_CAPABILITIES
		},
#ifdef VENDOR_CMD_RAW_DATA
		.policy = VENDOR_CMD_RAW_DATA,
#endif
		.flags = WIPHY_VENDOR_CMD_NEED_WDEV | WIPHY_VENDOR_CMD_NEED_NETDEV,
		.doit = wl_cfgvendor_apf_get_capabilities
	},

	{
		{
			.vendor_id = OUI_GOOGLE,
			.subcmd = APF_SUBCMD_SET_FILTER
		},
#ifdef VENDOR_CMD_RAW_DATA
		.policy = VENDOR_CMD_RAW_DATA,
#endif
		.flags = WIPHY_VENDOR_CMD_NEED_WDEV | WIPHY_VENDOR_CMD_NEED_NETDEV,
		.doit = wl_cfgvendor_apf_set_filter
	},
#endif /* PKT_FILTER_SUPPORT && APF */
#ifdef NDO_CONFIG_SUPPORT
	{
		{
			.vendor_id = OUI_GOOGLE,
			.subcmd = WIFI_SUBCMD_CONFIG_ND_OFFLOAD
		},
#ifdef VENDOR_CMD_RAW_DATA
		.policy = VENDOR_CMD_RAW_DATA,
#endif
		.flags = WIPHY_VENDOR_CMD_NEED_WDEV | WIPHY_VENDOR_CMD_NEED_NETDEV,
		.doit = wl_cfgvendor_configure_nd_offload
	},
#endif /* NDO_CONFIG_SUPPORT */
#ifdef RSSI_MONITOR_SUPPORT
	{
		{
			.vendor_id = OUI_GOOGLE,
			.subcmd = WIFI_SUBCMD_SET_RSSI_MONITOR
		},
#ifdef VENDOR_CMD_RAW_DATA
		.policy = VENDOR_CMD_RAW_DATA,
#endif
		.flags = WIPHY_VENDOR_CMD_NEED_WDEV | WIPHY_VENDOR_CMD_NEED_NETDEV,
		.doit = wl_cfgvendor_set_rssi_monitor
	},
#endif /* RSSI_MONITOR_SUPPORT */
#ifdef DHD_WAKE_STATUS
	{
		{
			.vendor_id = OUI_GOOGLE,
			.subcmd = DEBUG_GET_WAKE_REASON_STATS
		},
#ifdef VENDOR_CMD_RAW_DATA
		.policy = VENDOR_CMD_RAW_DATA,
#endif
		.flags = WIPHY_VENDOR_CMD_NEED_WDEV | WIPHY_VENDOR_CMD_NEED_NETDEV,
		.doit = wl_cfgvendor_get_wake_reason_stats
	}
#endif /* DHD_WAKE_STATUS */
#endif /* WL_VENDOR_EXT_GOOGLE_SUPPORT */
};

static const struct  nl80211_vendor_cmd_info wl_vendor_events [] = {
		{ OUI_BRCM, BRCM_VENDOR_EVENT_UNSPEC },
		{ OUI_BRCM, BRCM_VENDOR_EVENT_PRIV_STR },
#ifdef WL_VENDOR_EXT_GOOGLE_SUPPORT
#ifdef RTT_SUPPORT
		{ OUI_GOOGLE, GOOGLE_RTT_COMPLETE_EVENT },
#endif /* RTT_SUPPORT */
		{ OUI_GOOGLE, GOOGLE_DEBUG_RING_EVENT },
		{ OUI_GOOGLE, GOOGLE_FW_DUMP_EVENT },
		{ OUI_GOOGLE, GOOGLE_RSSI_MONITOR_EVENT },
		{ OUI_GOOGLE, GOOGLE_MKEEP_ALIVE_EVENT },
#endif /* WL_VENDOR_EXT_GOOGLE_SUPPORT */
#ifdef WL_PASN
		{OUI_BRCM, BRCM_VENDOR_EVENT_PASN}
#endif /* WL_PASN */
};

int wl_cfgvendor_attach(struct wiphy *wiphy)
{

	WL_INFORM(("Vendor: Register BRCM cfg80211 vendor cmd(0x%x) interface \n",
		NL80211_CMD_VENDOR));

	wiphy->vendor_commands	= wl_vendor_cmds;
	wiphy->n_vendor_commands = ARRAY_SIZE(wl_vendor_cmds);
	wiphy->vendor_events	= wl_vendor_events;
	wiphy->n_vendor_events	= ARRAY_SIZE(wl_vendor_events);

	return 0;
}

int wl_cfgvendor_detach(struct wiphy *wiphy)
{
	WL_INFORM(("Vendor: Unregister BRCM cfg80211 vendor interface \n"));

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

#endif /* (LINUX_VERSION_CODE > KERNEL_VERSION(3, 13, 0)) || defined(WL_VENDOR_EXT_SUPPORT) */
