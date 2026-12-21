/*
 * bas_wlhal_ioctl2fdt module internal interface.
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
 */

#include <linux/spinlock.h>
#include <linux/netlink.h>
#include <linux/skbuff.h>
#include <net/sock.h>
#include <linux/libfdt_env.h>
#include <linux/libfdt.h>
#include <typedefs.h>
#include <osl.h>
#include <bcmevent.h>
#include <bas_wlhal_ioctl2fdt.h>
#include <bas_wlhal.h>
#include <bas_wlhal_fdt.h>
#include <bas_wlhal_dbg.h>
#include <bas_wlhal_ioctl.h>
#include <bas_wlhal_common.h>

int
bas_wlhal_ioctl2fdt_chanim_stats(void *hal, void *hal_request,
		struct sk_buff *hal_response_skb)
{
	char ioctl_string[] = "chanim_stats";
	uint8_t *ioctl_buf = NULL;
	wl_chanim_stats_t *pwl_chan_stats = NULL;
	int offset_request;
	char *wlan_iface;
	int param_len;
	uint32_t num = 0;
	int rc = 0;
	char *function = NULL;
	uint32_t request_id, group_id;
	bas_wlhal_t *bas_wlhal = (bas_wlhal_t *)hal;
	if (hal_response_skb == NULL) {
		BAS_WLHAL_ERROR(("\n %s:Invalid input parameters \n", __FUNCTION__));
		goto error;
	}

	ioctl_buf = (uint8_t *)kzalloc(WLC_IOCTL_MAXLEN, in_atomic()
				? GFP_ATOMIC : GFP_KERNEL);
	if (!ioctl_buf) {
		BAS_WLHAL_ERROR(("\n ioctl buffer allocation failed"));
		goto error;
	}

	strlcpy((char *)ioctl_buf, ioctl_string, strlen(ioctl_string) + 1);
	pwl_chan_stats = (wl_chanim_stats_t *)(ioctl_buf + strlen(ioctl_string) + 1);
	pwl_chan_stats->version = 0x0;
	pwl_chan_stats->buflen = (uint32_t)WLC_IOCTL_MAXLEN;

	offset_request = fdt_subnode_offset(hal_request, 0, bas_wlhal_tag_request);

	num = bas_wlhal_fdt_getprop32(hal_request, offset_request, "num_channels");

	function = (char *)fdt_getprop(hal_request, offset_request,
				bas_wlhal_tag_function, &param_len);
	if (function == NULL) {
		goto error;
	}

	group_id = bas_wlhal_fdt_getprop32(hal_request, offset_request,
				bas_wlhal_tag_group_id);
	request_id = bas_wlhal_fdt_getprop32(hal_request, offset_request,
				bas_wlhal_tag_request_id);

	wlan_iface = (char *)fdt_getprop(hal_request, offset_request,
				bas_wlhal_tag_wlan_iface, &param_len);
	if (wlan_iface == NULL) {
		goto error;
	}

	if (num == 1) {
		pwl_chan_stats->count = (uint32_t)WL_CHANIM_COUNT_ONE;
	} else {
		pwl_chan_stats->count = (uint32_t)WL_CHANIM_COUNT_ALL;
	}

	if (bas_wlhal_ioctl(bas_wlhal->pub, wlan_iface, WLC_GET_VAR,
			ioctl_buf, WLC_IOCTL_MAXLEN) < 0) {
		BAS_WLHAL_ERROR(("WLC_GET_VAR:%s failed\n", ioctl_string));
	} else {
		uint32_t i = 0;
		char channel_ind[4];
		void *hal_response = NULL;
		int offset_response = 0;
		struct nlmsghdr *nlh_response = NULL;
		pwl_chan_stats = (wl_chanim_stats_t *)ioctl_buf;

		NETLINK_CB(hal_response_skb).dst_group = 0;  /* not in mcast group */
		nlh_response = nlmsg_put(hal_response_skb, 0, 0, NLMSG_DONE,
					BAS_WLHAL_SOCKET_BUF_SIZE - NLMSG_HDRLEN, 0);
		hal_response = nlmsg_data(nlh_response);

		rc = fdt_create_empty_tree(hal_response,
				BAS_WLHAL_SOCKET_BUF_SIZE - NLMSG_HDRLEN);

		offset_response = fdt_add_subnode(hal_response, 0, bas_wlhal_tag_response);
		if (offset_response < 0) {
			goto error;
		}

		rc |= fdt_setprop_u32(hal_response, offset_response,
				bas_wlhal_tag_group_id, group_id);
		rc |= fdt_setprop_u32(hal_response, offset_response,
				bas_wlhal_tag_request_id,request_id);
		rc |= fdt_setprop_string(hal_response, offset_response,
				bas_wlhal_tag_function,function);
		rc |= fdt_setprop_u32(hal_response, offset_response,
				"num_channels",pwl_chan_stats->count);
		rc |= fdt_setprop_u32(hal_response, offset_response,
				"version",pwl_chan_stats->version);

		for (i = 0; i < pwl_chan_stats->count; i++) {
			int offset_channel_ind;
			chanim_stats_t *pchanim_stats =
				(chanim_stats_t *)((uint8_t *)pwl_chan_stats->stats +
							i * sizeof(chanim_stats_t));
			snprintf(channel_ind, sizeof(channel_ind), "%d", i);
			offset_channel_ind = fdt_add_subnode(hal_response,
							offset_response, channel_ind);
			rc |= fdt_setprop_u32(hal_response, offset_channel_ind, "avail",
					pchanim_stats->ccastats[CCASTATS_INBSS] +
					pchanim_stats->ccastats[CCASTATS_GDTXDUR] +
					pchanim_stats->ccastats[CCASTATS_BDTXDUR] +
					pchanim_stats->ccastats[CCASTATS_TXOP]);
			rc |= fdt_setprop_u32(hal_response, offset_channel_ind, "badplcp",
					pchanim_stats->badplcp);
			rc |= fdt_setprop_u32(hal_response, offset_channel_ind, "bgnoise",
					pchanim_stats->bgnoise);
			rc |= fdt_setprop_u32(hal_response, offset_channel_ind, "bphy_badplcp",
					pchanim_stats->bphy_badplcp);
			rc |= fdt_setprop_u32(hal_response, offset_channel_ind, "bphy_glitchcnt",
					pchanim_stats->bphy_glitchcnt);
			rc |= fdt_setprop_u32(hal_response, offset_channel_ind, "busy",
					pchanim_stats->ccastats[CCASTATS_INBSS] +
					pchanim_stats->ccastats[CCASTATS_GDTXDUR] +
					pchanim_stats->ccastats[CCASTATS_GDTXDUR] +
					pchanim_stats->ccastats[CCASTATS_BDTXDUR] +
					pchanim_stats->ccastats[CCASTATS_NOCTG] +
					pchanim_stats->ccastats[CCASTATS_NOPKT]);
			rc |= fdt_setprop_u32(hal_response, offset_channel_ind, "chan_idle",
					pchanim_stats->chan_idle);
			rc |= fdt_setprop_u32(hal_response, offset_channel_ind, "chanspec",
					pchanim_stats->chanspec);
			rc |= fdt_setprop_u32(hal_response, offset_channel_ind, "channum",
					CHSPEC_CHANNEL(pchanim_stats->chanspec));
			rc |= fdt_setprop_u32(hal_response, offset_channel_ind, "glitchcnt",
					pchanim_stats->glitchcnt);
			rc |= fdt_setprop_u32(hal_response, offset_channel_ind, "ibss",
					pchanim_stats->ccastats[CCASTATS_INBSS]);
			rc |= fdt_setprop_u32(hal_response, offset_channel_ind, "nonwifi",
					pchanim_stats->ccastats[CCASTATS_NOPKT]);
			rc |= fdt_setprop_u32(hal_response, offset_channel_ind, "obss",
					pchanim_stats->ccastats[CCASTATS_OBSS]);
			rc |= fdt_setprop_u32(hal_response, offset_channel_ind, "tx",
					pchanim_stats->ccastats[CCASTATS_TXDUR]);
			rc |= fdt_setprop_u32(hal_response, offset_channel_ind, "timestamp",
					pchanim_stats->timestamp);
		}
		fdt_pack(hal_response);
		//wlhal_fdt_dump(hal_response);
	}
error:
	if (ioctl_buf) {
		kfree(ioctl_buf);
	}
	return rc;
}

int
bas_wlhal_ioctl2fdt_bss_info(void *hal, void *hal_request,
		struct sk_buff *hal_response_skb)
{
	uint8_t *ioctl_buf = NULL;
	int offset_request;
	char *wlan_iface;
	int param_len;
	int rc = 0;
	char *function = NULL;
	uint32_t request_id, group_id;
	bas_wlhal_t *bas_wlhal = (bas_wlhal_t *)hal;

	if (hal_response_skb == NULL) {
		BAS_WLHAL_ERROR(("\n %s:Invalid input parameters \n", __FUNCTION__));
		goto error;
	}

	ioctl_buf =
	    (uint8_t *)kzalloc(WLC_IOCTL_MAXLEN,
	    in_atomic() ? GFP_ATOMIC : GFP_KERNEL);
	if (!ioctl_buf) {
		BAS_WLHAL_ERROR(("\n ioctl buffer allocation failed"));
		goto error;
	}

	offset_request = fdt_subnode_offset(hal_request, 0, bas_wlhal_tag_request);

	function =
	    (char *)fdt_getprop(hal_request, offset_request, bas_wlhal_tag_function, &param_len);
	if (function == NULL) {
		goto error;
	}

	group_id = bas_wlhal_fdt_getprop32(hal_request, offset_request, bas_wlhal_tag_function);
	request_id = bas_wlhal_fdt_getprop32(hal_request, offset_request, bas_wlhal_tag_request_id);

	wlan_iface =
	    (char *)fdt_getprop(hal_request, offset_request, bas_wlhal_tag_wlan_iface,
	    &param_len);
	if (wlan_iface == NULL) {
		goto error;
	}

	*(uint32_t *)ioctl_buf = WLC_IOCTL_MAXLEN;
	if (bas_wlhal_ioctl(bas_wlhal->pub, wlan_iface, WLC_GET_BSS_INFO, ioctl_buf,
		WLC_IOCTL_MAXLEN) < 0) {
		BAS_WLHAL_TRACE(("WLC_GET_BSS_INFO failed\n"));
	} else {
		void *hal_response = NULL;
		int offset_response;
		struct nlmsghdr *nlh_response = NULL;
		wl_bss_info_t *bi = NULL;
		uint8_t bssid_str[6 * 3 + 2];

		bi = (wl_bss_info_t *)(ioctl_buf + 4);

		NETLINK_CB(hal_response_skb).dst_group = 0;  /* not in mcast group */
		nlh_response = nlmsg_put(hal_response_skb, 0, 0, NLMSG_DONE,
				BAS_WLHAL_SOCKET_BUF_SIZE - NLMSG_HDRLEN, 0);
		hal_response = nlmsg_data(nlh_response);
		rc = fdt_create_empty_tree(hal_response,
				BAS_WLHAL_SOCKET_BUF_SIZE - NLMSG_HDRLEN);

		offset_response = fdt_add_subnode(hal_response, 0, bas_wlhal_tag_response);
		if (offset_response < 0) {
			goto error;
		}
		rc |= fdt_setprop_u32(hal_response, offset_response,
				bas_wlhal_tag_group_id, group_id);
		rc |= fdt_setprop_u32(hal_response, offset_response,
				bas_wlhal_tag_request, request_id);
		rc |= fdt_setprop_string(hal_response, offset_response,
				bas_wlhal_tag_function, function);
		rc |= fdt_setprop_u32(hal_response, offset_response,
				"version", bi->version);
		rc |= fdt_setprop_u32(hal_response, offset_response,
				"length", bi->length);
		rc |= fdt_setprop_string(hal_response, offset_response,
				"BSSID", bcm_ether_ntoa(&bi->BSSID, bssid_str));
		rc |= fdt_setprop_u32(hal_response, offset_response,
				"beacon_period", bi->beacon_period);
		rc |= fdt_setprop_u32(hal_response, offset_response,
				"capability", bi->capability);
		rc |= fdt_setprop_u32(hal_response, offset_response,
				"SSID_len", bi->SSID_len);
		rc |= fdt_setprop_string(hal_response, offset_response,
				"SSID", bi->SSID);
		rc |= fdt_setprop_u32(hal_response, offset_response,
				"bcnflags", bi->bcnflags);
		rc |= fdt_setprop_u32(hal_response, offset_response,
				"chanspec", bi->chanspec);
		rc |= fdt_setprop_u32(hal_response, offset_response,
				"atim_window", bi->atim_window);
		rc |= fdt_setprop_u32(hal_response, offset_response,
				"dtim_period", bi->dtim_period);
		rc |= fdt_setprop_u32(hal_response, offset_response,
				"RSSI", bi->RSSI);
		rc |= fdt_setprop_u32(hal_response, offset_response,
				"phy_noise", bi->phy_noise);
		rc |= fdt_setprop_u32(hal_response, offset_response,
				"n_cap", bi->n_cap);
		rc |= fdt_setprop_u32(hal_response, offset_response,
				"nbss_cap", bi->nbss_cap);
		rc |= fdt_setprop_u32(hal_response, offset_response,
				"he_cap", bi->he_cap);
		/* rc |= fdt_setprop_u32(hal_response, offset_response,
				"load", bi->load); */

		rc |= fdt_setprop_u32(hal_response, offset_response,
		    "ctl_ch", bi->ctl_ch);
		rc |= fdt_setprop_u32(hal_response, offset_response,
		    "vht_cap", bi->vht_cap);
		rc |= fdt_setprop_u32(hal_response, offset_response,
				"SNR", bi->SNR);
		rc |= fdt_setprop_u32(hal_response, offset_response,
		    "eht_cap", bi->eht_cap);
		fdt_pack(hal_response);
	}
error:
	if (ioctl_buf) {
		kfree(ioctl_buf);
	}
	return rc;
}

int
bas_wlhal_priv_get_events(void *dhd_pub, char *wlan_iface, uint8_t *event_msg,
		int8_t msg_len, bool ext_msg)
{

	int error_code = 0;
	uint8_t *ioctl_buf = NULL;
	if (wlan_iface == NULL || event_msg == NULL) {
		BAS_WLHAL_TRACE(("%s:Invalid input parameters \n", __FUNCTION__));
		error_code = -1;
		goto error;
	}
	ioctl_buf =
	    (uint8_t *)kzalloc(WLC_IOCTL_SMLEN,
	    in_atomic() ? GFP_ATOMIC : GFP_KERNEL);
	if (!ioctl_buf) {
		BAS_WLHAL_TRACE(("ioctl buffer allocation failed\n"));
		error_code = -1;
		goto error;
	}
	if (!ext_msg) {
		char ioctl_string[256] = "event_msgs";
		strlcpy((char *)ioctl_buf, ioctl_string, strlen(ioctl_string)+1);
		if ((error_code =
			bas_wlhal_ioctl(dhd_pub, wlan_iface, WLC_GET_VAR, ioctl_buf,
			    WLC_IOCTL_SMLEN)) < 0) {
			BAS_WLHAL_TRACE(("%s:WLC_GET_VAR:%s failed\n", __FUNCTION__,
				ioctl_string));
		} else {
			memcpy_s(event_msg, msg_len, ioctl_buf, msg_len);
			BAS_WLHAL_TRACE(("%s: wl event %d get\n", __FUNCTION__,*event_msg));
		}
	} else {
		char ioctl_string[256] = "event_msgs_ext";
		eventmsgs_ext_t *eventmsgs_ext;
		strlcpy((char *)ioctl_buf, ioctl_string, strlen(ioctl_string) + 1);
		eventmsgs_ext =
		    (eventmsgs_ext_t *)(ioctl_buf + strlen(ioctl_string) + 1);
		eventmsgs_ext->ver = EVENTMSGS_VER;
		eventmsgs_ext->command = EVENTMSGS_NONE;
		eventmsgs_ext->len = WL_EVENTING_MASK_EXT_LEN;
		if ((error_code =
			bas_wlhal_ioctl(dhd_pub, wlan_iface, WLC_GET_VAR, ioctl_buf,
			    WLC_IOCTL_SMLEN)) < 0) {
			BAS_WLHAL_TRACE(("%s:WLC_GET_VAR:%s failed\n", __FUNCTION__,
				ioctl_string));
		} else {
			eventmsgs_ext = (eventmsgs_ext_t *)ioctl_buf;
			memcpy(event_msg, &eventmsgs_ext->mask[0], msg_len);
			BAS_WLHAL_TRACE(("%s: wl event %d get\n", __FUNCTION__,*event_msg));
		}
	}
	kfree(ioctl_buf);
error:
	return error_code;
}

int
bas_wlhal_priv_set_event(void *dhd_pub, char *wlan_iface, uint32_t event_type)
{

	int error_code = 0;
	uint8_t *ioctl_buf = NULL;
	if (wlan_iface == NULL) {
		BAS_WLHAL_TRACE(("%s:Invalid input parameters \n", __FUNCTION__));
		error_code = -1;
		goto error;
	}
	ioctl_buf =
	    (uint8_t *)kzalloc(WLC_IOCTL_SMLEN,
	    in_atomic() ? GFP_ATOMIC : GFP_KERNEL);
	if (!ioctl_buf) {
		BAS_WLHAL_TRACE(("ioctl buffer allocation failed\n"));
		error_code = -1;
		goto error;
	}
	if (event_type < WL_EVENTING_MASK_LEN * 8) {
		uint8_t event_inds_mask[WL_EVENTING_MASK_LEN];    /* 128-bit mask */
		char ioctl_string[256] = "event_msgs";
		bzero(event_inds_mask, sizeof(event_inds_mask));
		error_code = bas_wlhal_priv_get_events(dhd_pub, wlan_iface,
					event_inds_mask, WL_EVENTING_MASK_LEN, false);
		if (error_code < 0) {
			BAS_WLHAL_TRACE(("%s:%s wifi_hal_get_events failed\n", __FUNCTION__,
				ioctl_string));
		} else {
			event_inds_mask[event_type / 8] |= 1 << (event_type % 8);
			strlcpy((char *)ioctl_buf, ioctl_string, strlen(ioctl_string) + 1);
			memcpy_s((char *)(ioctl_buf + strlen(ioctl_string) + 1),
			    sizeof(event_inds_mask), (uint8_t *)event_inds_mask, sizeof(event_inds_mask));
			if ((error_code =
				bas_wlhal_ioctl(dhd_pub, wlan_iface, WLC_SET_VAR, ioctl_buf,
						WLC_IOCTL_SMLEN)) < 0) {
				BAS_WLHAL_TRACE(("%s:WLC_SET_VAR:%s failed\n", __FUNCTION__,
					ioctl_string));
			} else {
				BAS_WLHAL_TRACE(("%s: wl event %d set\n", __FUNCTION__, event_type));
			}
		}
	}

	if ((event_type >= WL_EVENTING_MASK_LEN * 8) ||
	    (error_code < 0 && event_type < WL_EVENTING_MASK_LEN * 8)) {
		char ioctl_string[256] = "event_msgs_ext";
		eventmsgs_ext_t *eventmsgs_ext;
		if (event_type > WL_EVENTING_MASK_EXT_LEN * 8) {
			BAS_WLHAL_TRACE(("invalid event msg %d", event_type));
			error_code = -1;
		} else {
			bzero(ioctl_buf,WLC_IOCTL_SMLEN);
			strlcpy((char *)ioctl_buf, ioctl_string, strlen(ioctl_string) + 1);
			eventmsgs_ext = (eventmsgs_ext_t *)(ioctl_buf +
								strlen(ioctl_string) + 1);
			eventmsgs_ext->ver = EVENTMSGS_VER;
			eventmsgs_ext->command = EVENTMSGS_SET_BIT;
			eventmsgs_ext->len = WL_EVENTING_MASK_EXT_LEN;
			error_code = bas_wlhal_priv_get_events(dhd_pub, wlan_iface,
						&eventmsgs_ext->mask[0],
						WL_EVENTING_MASK_EXT_LEN, true);
			if (error_code < 0) {
				BAS_WLHAL_TRACE(("%s: %s wifi_hal_get_events failed\n",
						__FUNCTION__,ioctl_string));
			} else {
				eventmsgs_ext->mask[event_type / 8] |= 1 << (event_type % 8);
				if ((error_code = bas_wlhal_ioctl(dhd_pub, wlan_iface, WLC_SET_VAR,
							ioctl_buf,WLC_IOCTL_SMLEN)) < 0) {
					BAS_WLHAL_TRACE(("%s:WLC_SET_VAR:%s failed\n", __FUNCTION__,
						ioctl_string));
				} else {
					BAS_WLHAL_TRACE(("%s: wl event %d set\n", __FUNCTION__,
						event_type));
				}
			}
		}
	}
	kfree(ioctl_buf);
error:
	return error_code;
}

int
bas_wlhal_priv_clear_event(void *dhd_pub, char *wlan_iface, uint32_t event_type)
{
	int error_code = 0;
	uint8_t *ioctl_buf = NULL;
	if (wlan_iface == NULL) {
		BAS_WLHAL_TRACE(("%s:Invalid input parameters \n", __FUNCTION__));
		error_code = -1;
		goto error;
	}

	ioctl_buf = (uint8_t *)kzalloc(WLC_IOCTL_SMLEN,
				in_atomic() ? GFP_ATOMIC : GFP_KERNEL);

	if (!ioctl_buf) {
		BAS_WLHAL_TRACE(("ioctl buffer allocation failed\n"));
		error_code = -1;
		goto error;
	}

	if (event_type < WL_EVENTING_MASK_LEN * 8) {
		char ioctl_string[256] = "event_msgs";
		uint8_t event_inds_mask[WL_EVENTING_MASK_LEN];    /* 128-bit mask */
		bzero(event_inds_mask, sizeof(event_inds_mask));
		error_code = bas_wlhal_priv_get_events(dhd_pub, wlan_iface,
					event_inds_mask, WL_EVENTING_MASK_LEN, false);
		if (error_code < 0) {
			BAS_WLHAL_TRACE(("%s:%s wifi_hal_get_events failed\n",
					__FUNCTION__, ioctl_string));
		} else {
			event_inds_mask[event_type / 8] &= ~(1 << (event_type % 8));
			strlcpy((char *)ioctl_buf, ioctl_string, strlen(ioctl_string) + 1);
			memcpy_s((char *)(ioctl_buf + strlen(ioctl_string) + 1), sizeof(event_inds_mask),
			    (uint8_t *)event_inds_mask, sizeof(event_inds_mask));
			if ((error_code = bas_wlhal_ioctl(dhd_pub, wlan_iface,
						WLC_SET_VAR, ioctl_buf,
						WLC_IOCTL_SMLEN)) < 0) {
				BAS_WLHAL_TRACE(("%s:WLC_SET_VAR:%s failed\n", __FUNCTION__,
					ioctl_string));
			} else {
				BAS_WLHAL_TRACE(("%s: wl event %d set\n", __FUNCTION__, event_type));
			}
		}
	}

	if ((event_type >= WL_EVENTING_MASK_LEN * 8) ||
	    (error_code < 0 && event_type < (WL_EVENTING_MASK_LEN * 8))) {
		char ioctl_string[256] = "event_msgs_ext";
		eventmsgs_ext_t *eventmsgs_ext;
		if (event_type > WL_EVENTING_MASK_EXT_LEN * 8) {
			BAS_WLHAL_TRACE(("invalid event msg %d", event_type));
			error_code = -1;
		} else {
			bzero(ioctl_buf, WLC_IOCTL_SMLEN);
			strlcpy((char *)ioctl_buf, ioctl_string, strlen(ioctl_string) + 1);
			eventmsgs_ext =
			    (eventmsgs_ext_t *)(ioctl_buf + strlen(ioctl_string) + 1);
			eventmsgs_ext->ver = EVENTMSGS_VER;
			eventmsgs_ext->command = EVENTMSGS_RESET_BIT;
			eventmsgs_ext->len = WL_EVENTING_MASK_EXT_LEN;
			error_code = bas_wlhal_priv_get_events(dhd_pub, wlan_iface,
						&eventmsgs_ext->mask[0],
						WL_EVENTING_MASK_EXT_LEN, true);
			if (error_code < 0) {
				BAS_WLHAL_TRACE(("%s: %s wifi_hal_get_events failed\n",
						__FUNCTION__, ioctl_string));
			} else {
				eventmsgs_ext->mask[event_type / 8] &= ~(1 << (event_type % 8));
				if ((error_code = bas_wlhal_ioctl(dhd_pub, wlan_iface,
							WLC_SET_VAR, ioctl_buf,
							WLC_IOCTL_SMLEN)) < 0) {
					BAS_WLHAL_TRACE(("%s:WLC_SET_VAR:%s failed\n",
							__FUNCTION__, ioctl_string));
				} else {
					BAS_WLHAL_TRACE(("%s: wl event %d set\n", __FUNCTION__,
							event_type));
				}
			}
		}
	}

	kfree(ioctl_buf);
error:
	return error_code;
}

int
bas_wlhal_ioctl2fdt_escan(void *hal, void *hal_request,
		struct sk_buff *hal_response_skb)
{
	char ioctl_string[256] = "escan";
	uint8_t *ioctl_buf = NULL;
	int offset_request;
	char *wlan_iface;
	int param_len;
	int rc = 0;
	char *function = NULL;
	uint32_t request_id, group_id;
	wl_escan_params_t *escan_params;
	bas_wlhal_t *bas_wlhal = (bas_wlhal_t *)hal;

	if (hal_response_skb == NULL) {
		BAS_WLHAL_ERROR(("\n %s:Invalid input parameters \n",
				__FUNCTION__));
		goto error;
	}

	ioctl_buf = (uint8_t *)kzalloc(WLC_IOCTL_MAXLEN,
				in_atomic() ? GFP_ATOMIC : GFP_KERNEL);
	if (!ioctl_buf) {
		BAS_WLHAL_ERROR(("\n ioctl buffer allocation failed"));
		goto error;
	}

	offset_request = fdt_subnode_offset(hal_request, 0,
				bas_wlhal_tag_request);

	function = (char *)fdt_getprop(hal_request, offset_request,
				bas_wlhal_tag_function, &param_len);
	if (function == NULL) {
		goto error;
	}

	group_id = bas_wlhal_fdt_getprop32(hal_request, offset_request,
				bas_wlhal_tag_group_id);
	request_id = bas_wlhal_fdt_getprop32(hal_request, offset_request, bas_wlhal_tag_request_id);

	wlan_iface = (char *)fdt_getprop(hal_request, offset_request,
				bas_wlhal_tag_wlan_iface, &param_len);
	if (wlan_iface == NULL) {
		goto error;
	}

	strlcpy((char *)ioctl_buf, ioctl_string, strlen(ioctl_string) + 1);
	escan_params = (wl_escan_params_t *)(ioctl_buf + strlen(ioctl_string) + 1);

#if defined(WL_SCAN_PARAMS_VERSION_V2)
	escan_params->params.version = WL_SCAN_PARAMS_VERSION_V2;
#endif /* WL_SCAN_PARAMS_VERSION_V2 */
	escan_params->params.bss_type = DOT11_BSSTYPE_ANY;
	escan_params->params.scan_type = 0;
	escan_params->params.nprobes = -1;
	escan_params->params.home_time = -1;
	escan_params->params.passive_time = -1;
	escan_params->params.active_time = -1;
	eacopy(&ether_bcast, &escan_params->params.bssid);
	escan_params->params.channel_num = 0;
	escan_params->version = ESCAN_REQ_VERSION;
	escan_params->action = WL_SCAN_ACTION_START;
	get_random_bytes(&escan_params->sync_id, sizeof(escan_params->sync_id));

	if (bas_wlhal_ioctl(bas_wlhal->pub, wlan_iface, WLC_SET_VAR, ioctl_buf,
		sizeof(wl_escan_params_t) + strlen(ioctl_string) + 1) < 0) {
		BAS_WLHAL_ERROR(("escan failed\n"));
	} else {
		int offset_response;
		struct nlmsghdr *nlh_response = NULL;
		void *hal_response = NULL;
		//wlhal_priv_set_event(wlhal->pub,wlan_iface, WLC_E_SCAN);
		//bas_wlhal_priv_set_event(bas_wlhal->pub, wlan_iface,
		//		WLC_E_ESCAN_RESULT);
		NETLINK_CB(hal_response_skb).dst_group = 0;  /* not in mcast group */
		nlh_response = nlmsg_put(hal_response_skb, 0, 0, NLMSG_DONE,
				BAS_WLHAL_SOCKET_BUF_SIZE - NLMSG_HDRLEN, 0);
		hal_response = nlmsg_data(nlh_response);
		rc = fdt_create_empty_tree(hal_response,
				BAS_WLHAL_SOCKET_BUF_SIZE - NLMSG_HDRLEN);

		offset_response = fdt_add_subnode(hal_response, 0,
					bas_wlhal_tag_response);
		if (offset_response < 0) {
			goto error;
		}
		rc |= fdt_setprop_u32(hal_response, offset_response,
				bas_wlhal_tag_group_id, group_id);
		rc |= fdt_setprop_u32(hal_response, offset_response,
				bas_wlhal_tag_request, request_id);
		rc |= fdt_setprop_string(hal_response, offset_response,
				bas_wlhal_tag_function, function);
		rc |= fdt_setprop_string(hal_response, offset_response,
				bas_wlhal_tag_return, "ok");
		fdt_pack(hal_response);
	}
error:
	if (ioctl_buf) {}
	kfree(ioctl_buf);
	return rc;
}

int
bas_wlhal_ioctl2fdt_escan_results(void *hal, void *hal_request,
		struct sk_buff *hal_response_skb)
{
	int offset_request;
	char *wlan_iface;
	int param_len;
	int rc = 0;
	char *function = NULL;
	uint32_t request_id, group_id;
	bas_wlhal_t *wlhal = (bas_wlhal_t *)hal;

	if (hal_response_skb == NULL) {
		BAS_WLHAL_ERROR(("\n %s:Invalid input parameters \n",
				__FUNCTION__));
		goto error;
	}

	offset_request = fdt_subnode_offset(hal_request, 0,
				bas_wlhal_tag_request);

	function = (char *)fdt_getprop(hal_request, offset_request,
				bas_wlhal_tag_function, &param_len);
	if (function == NULL) {
		goto error;
	}

	group_id = bas_wlhal_fdt_getprop32(hal_request, offset_request,
				bas_wlhal_tag_group_id);
	request_id = bas_wlhal_fdt_getprop32(hal_request, offset_request,
				bas_wlhal_tag_request_id);
	wlan_iface = (char *)fdt_getprop(hal_request, offset_request,
				bas_wlhal_tag_wlan_iface, &param_len);
	if (wlan_iface == NULL) {
		goto error;
	}

	{
		void *hal_response = NULL;
		int offset_response;
		struct nlmsghdr *nlh_response = NULL;
		unsigned i;
		NETLINK_CB(hal_response_skb).dst_group = 0;    /* not in mcast group */
		nlh_response = nlmsg_put(hal_response_skb, 0, 0, NLMSG_DONE,
				BAS_WLHAL_SOCKET_BUF_SIZE - NLMSG_HDRLEN, 0);
		hal_response = nlmsg_data(nlh_response);
		rc = fdt_create_empty_tree(hal_response,
				BAS_WLHAL_SOCKET_BUF_SIZE - NLMSG_HDRLEN);

		offset_response = fdt_add_subnode(hal_response, 0,
					bas_wlhal_tag_response);
		if (offset_response < 0) {
			goto error;
		}
		rc |= fdt_setprop_u32(hal_response, offset_response,
				bas_wlhal_tag_group_id, group_id);
		rc |= fdt_setprop_u32(hal_response, offset_response,
				bas_wlhal_tag_request_id, request_id);
		rc |= fdt_setprop_string(hal_response, offset_response,
				bas_wlhal_tag_function, function);
		rc |= fdt_setprop_u32(hal_response, offset_response,
				"version", wlhal->escan_result_version);

		for (i = 0; i < wlhal->bss_count; i++) {
			unsigned long flags = 0;
			wl_bss_info_t *bi = NULL;
			uint8_t bssid_str[6 * 3 + 2];
			int offset_bss_ind;
			char bss_ind[4];
			snprintf(bss_ind, sizeof(bss_ind), "%d", i);

			spin_lock_irqsave(&wlhal->bss_info_lock, flags);
			bi = &wlhal->bss_info[i];
			offset_bss_ind = fdt_add_subnode(hal_response, offset_response,
					bss_ind);
			rc |= fdt_setprop_u32(hal_response, offset_bss_ind,
					"length", bi->length);
			rc |= fdt_setprop_string(hal_response, offset_bss_ind,
					"BSSID", bcm_ether_ntoa(&bi->BSSID, bssid_str));
			rc |= fdt_setprop_u32(hal_response, offset_bss_ind,
					"beacon_period", bi->beacon_period);
			rc |= fdt_setprop_u32(hal_response, offset_bss_ind,
					"capability", bi->capability);
			rc |=
			    fdt_setprop_u32(hal_response, offset_bss_ind,
					"SSID_len", bi->SSID_len);
			rc |= fdt_setprop_string(hal_response, offset_bss_ind,
					"SSID", bi->SSID);
			rc |= fdt_setprop_u32(hal_response, offset_bss_ind,
					"bcnflags", bi->bcnflags);
			rc |=
			    fdt_setprop_u32(hal_response, offset_bss_ind,
					"chanspec", bi->chanspec);
			rc |=
			    fdt_setprop_u32(hal_response, offset_bss_ind,
					"atim_window", bi->atim_window);
			rc |=
			    fdt_setprop_u32(hal_response, offset_bss_ind,
					"dtim_period", bi->dtim_period);
			rc |= fdt_setprop_u32(hal_response, offset_bss_ind,
					"RSSI", bi->RSSI);
			rc |= fdt_setprop_u32(hal_response, offset_bss_ind,
					"phy_noise", bi->phy_noise);
			rc |= fdt_setprop_u32(hal_response, offset_bss_ind,
					"n_cap", bi->n_cap);
			rc |= fdt_setprop_u32(hal_response, offset_bss_ind,
					"nbss_cap", bi->nbss_cap);
			rc |= fdt_setprop_u32(hal_response, offset_bss_ind,
			    "he_cap", bi->he_cap);
			rc |= fdt_setprop_u32(hal_response, offset_bss_ind,
					"ctl_ch", bi->ctl_ch);
			rc |= fdt_setprop_u32(hal_response, offset_bss_ind,
					"vht_cap", bi->vht_cap);
			rc |= fdt_setprop_u32(hal_response, offset_bss_ind,
					"SNR", bi->SNR);
			rc |= fdt_setprop_u32(hal_response, offset_bss_ind,
					"eht_cap", bi->eht_cap);
			spin_unlock_irqrestore(&wlhal->bss_info_lock, flags);
		}
		fdt_pack(hal_response);
		BAS_WLHAL_TRACE(("escan size count %d-%d:%d\n", i, wlhal->bss_count, fdt_totalsize(hal_response)));
	}
error:
	return rc;
}

extern int bas_wlhal_get_sta_info(void *hal_response, int offset_response, void *buf);

int
bas_wlhal_ioctl2fdt_sta_info(void *hal, void *hal_request,
    struct sk_buff *hal_response_skb)
{

	char ioctl_string[] = "sta_info";
	uint8_t *ioctl_buf = NULL;
	int offset_request;
	char *wlan_iface;
	int param_len;
	int rc = 0;
	char *function = NULL;
	uint32_t request_id, group_id;
	void *hal_response = NULL;
	int offset_response;
	struct nlmsghdr *nlh_response = NULL;
	bas_wlhal_t *bas_wlhal = (bas_wlhal_t *)hal;

	if (hal_response_skb == NULL) {
		BAS_WLHAL_ERROR(("\n %s:Invalid input parameters \n",
			__FUNCTION__));
		goto error;
	}

	ioctl_buf = (uint8_t *)kzalloc(WLC_IOCTL_MAXLEN, in_atomic()
	    ? GFP_ATOMIC : GFP_KERNEL);
	if (!ioctl_buf) {
		BAS_WLHAL_ERROR(("\n ioctl buffer allocation failed"));
		goto error;
	}

	strlcpy((char *)ioctl_buf, ioctl_string, strlen(ioctl_string) + 1);
	eacopy(&ether_bcast, (ioctl_buf + strlen(ioctl_string) + 1));
	if (bas_wlhal_ioctl(bas_wlhal->pub, wlan_iface, WLC_GET_VAR,
	    ioctl_buf, WLC_IOCTL_MAXLEN) < 0) {
		BAS_WLHAL_ERROR(("WLC_GET_VAR:%s failed\n", ioctl_string));
		goto error;
	} else {

		BAS_WLHAL_TRACE(("WLC_GET_VAR:%s succeeded\n", ioctl_string));
	}

	offset_request = fdt_subnode_offset(hal_request, 0,
	    bas_wlhal_tag_request);

	function = (char *)fdt_getprop(hal_request, offset_request,
	    bas_wlhal_tag_function, &param_len);
	if (function == NULL) {
		goto error;
	}

	group_id = bas_wlhal_fdt_getprop32(hal_request, offset_request,
	    bas_wlhal_tag_group_id);
	request_id = bas_wlhal_fdt_getprop32(hal_request, offset_request,
	    bas_wlhal_tag_request_id);
	wlan_iface = (char *)fdt_getprop(hal_request, offset_request,
	    bas_wlhal_tag_wlan_iface, &param_len);
	if (wlan_iface == NULL) {
		goto error;
	}
	NETLINK_CB(hal_response_skb).dst_group = 0;    /* not in mcast group */
	nlh_response = nlmsg_put(hal_response_skb, 0, 0, NLMSG_DONE,
	    BAS_WLHAL_SOCKET_BUF_SIZE - NLMSG_HDRLEN, 0);
	hal_response = nlmsg_data(nlh_response);
	rc = fdt_create_empty_tree(hal_response,
	    BAS_WLHAL_SOCKET_BUF_SIZE - NLMSG_HDRLEN);

	offset_response = fdt_add_subnode(hal_response, 0,
	    bas_wlhal_tag_response);
	if (offset_response < 0) {
		goto error;
	}
	rc |= fdt_setprop_u32(hal_response, offset_response,
	    bas_wlhal_tag_group_id, group_id);
	rc |= fdt_setprop_u32(hal_response, offset_response,
	    bas_wlhal_tag_request_id, request_id);
	rc |= fdt_setprop_string(hal_response, offset_response,
	    bas_wlhal_tag_function, function);
	bas_wlhal_get_sta_info(hal_response, offset_response, ioctl_buf);
	fdt_pack(hal_response);
error:
	if (ioctl_buf) {
		kfree(ioctl_buf);
	}
	return rc;
}
