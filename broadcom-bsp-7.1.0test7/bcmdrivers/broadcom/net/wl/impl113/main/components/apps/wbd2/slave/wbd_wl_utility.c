/*
 * WBD WL utility for both Master and Slave (Linux)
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
 * $Id: wbd_wl_utility.c 875728 2026-07-06 06:59:49Z $
 */

#include <errno.h>
#include <ctype.h>
#include <sys/ioctl.h>
#include <linux/ethtool.h>
#include <linux/sockios.h>

#include <typedefs.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <shutils.h>
#include <wlutils.h>
#include <wlioctl.h>
#include <bcmendian.h>
#include <common_utils.h>
#include <wlif_utils.h>

#include "blanket.h"

#include "wbd.h"
#include "wbd_shared.h"
#include "wbd_ds.h"
#include "wbd_wl_utility.h"

/* -------------------------------------- Utility Macros -------------------------------------- */
#define WBD_DOT11_ACTION_CAT_INVALID	DOT11_ACTION_CAT_WBD_INVALID

#define WBD_IOVAR_ASSERT(iovar) \
	if (ret < 0) { \
		WBD_WARNING("%s : Failed to %s, WL error : %d\n", ifname, (iovar), ret); \
		ret = WBDE_WL_ERROR; \
		goto end; \
	}
/* -------------------------------------- Utility Macros -------------------------------------- */

/* Fetch Interface Info for AP */
int
wbd_wl_fill_interface_info(wbd_wl_interface_t *ifr_info)
{
	int ret = WBDE_OK;
	chanspec_t chanspec; /* Slave's chanspec */
	uint8 rclass; /* Slave's Regulatory Class */
	wl_bss_info_t *bss_info;
	WBD_ENTER();

	/* Validate arg */
	WBD_ASSERT_ARG(ifr_info->ifr.ifr_name, WBDE_INV_ARG);

	/* Check interface (for valid BRCM wl interface) */
	(void)blanket_probe(ifr_info->ifr.ifr_name);

	/* Get Bridge from interface name */
	ret = wbd_get_ifname_bridge(ifr_info->ifr.ifr_name, &ifr_info->bridge_type);
	WBD_ASSERT_MSG("Failed to get bridge type for the interface ifname [%s]. ret[%d]\n",
		ifr_info->ifr.ifr_name, ret);

	/* Get prefix of the interface from Driver */
	blanket_get_interface_prefix(ifr_info->ifr.ifr_name,
		ifr_info->prefix, sizeof(ifr_info->prefix));

	/* Get MAC */
	ret = blanket_get_bss_mac(ifr_info->ifr.ifr_name, &ifr_info->mac);
	WBD_ASSERT_MSG("Failed to get bss mac for the interface ifname [%s]. ret[%d]\n",
		ifr_info->ifr.ifr_name, ret);

	/* Get BSSID */
	ret = blanket_get_bssid(ifr_info->ifr.ifr_name, &ifr_info->bssid);
	if (ETHER_ISNULLADDR(&ifr_info->bssid)) {
		WBD_DEBUG("Failed to get bssid for the interface ifname [%s] \n",
			ifr_info->ifr.ifr_name);
		ret = WBDE_INV_BSSID;
	}
	WBD_ASSERT_MSG("Failed to get bssid for the interface ifname [%s]. ret[%d]\n",
		ifr_info->ifr.ifr_name, ret);

	/* Get BSS Info */
	ret = blanket_get_bss_info(ifr_info->ifr.ifr_name, &bss_info);
	WBD_ASSERT_MSG("Failed to get bss info for the interface ifname [%s]. ret[%d]\n",
		ifr_info->ifr.ifr_name, ret);
	if (ETHER_ISNULLADDR(&bss_info->BSSID)) {
		WBD_DEBUG("Failed to get bssid from BSS_INFO for the interface ifname [%s] \n",
			ifr_info->ifr.ifr_name);
		ret = WBDE_INV_BSSID;
	}
	WBD_ASSERT_MSG("Failed to get bssid from BSS_INFO for the interface ifname [%s]. ret[%d]\n",
		ifr_info->ifr.ifr_name, ret);

	/* Fill bssid_info fields for bss transition */
	ret = blanket_get_bssid_info_field(ifr_info->ifr.ifr_name, bss_info, &ifr_info->bssid_info);

	/* Get phytype */
	ret = blanket_get_phy_type(ifr_info->ifr.ifr_name, bss_info, &ifr_info->phytype);
	WBD_ASSERT_MSG("Failed to get phy type for the interface ifname [%s]. ret[%d]\n",
		ifr_info->ifr.ifr_name, ret);

	/* Parse BSS Info ---------------------------------- START */
	/* Get Chanspec */
	chanspec = bss_info->chanspec;

	/* Get BSSID */
	eacopy(&bss_info->BSSID, &ifr_info->bssid);

	/* Get SSID */
	if (memcpy_s(ifr_info->blanket_ssid.SSID, sizeof(ifr_info->blanket_ssid.SSID),
		bss_info->SSID, bss_info->SSID_len) != 0) {
		WBD_ERROR("ifname[%s] SSID_len[%d] exceeds buffer[%zu]\n",
			ifr_info->ifr.ifr_name, bss_info->SSID_len,
			sizeof(ifr_info->blanket_ssid.SSID));
		ret = WBDE_INV_ARG;
		WBD_ASSERT();
	}
	ifr_info->blanket_ssid.SSID_len = bss_info->SSID_len;

	/* Get RSSI */
	ifr_info->RSSI = (int16)(dtoh16(bss_info->RSSI));
	/* Parse BSS Info ---------------------------------- END */

	/* Get rClass */
	ret = blanket_get_global_rclass(chanspec, (uint8 *)&rclass);
	WBD_ASSERT_MSG("Failed to get global rclass for the interface ifname [%s]. ret[%d]\n",
		ifr_info->ifr.ifr_name, ret);

	/* get the primary prefix info */
	ret = blanket_get_radio_prefix(ifr_info->ifr.ifr_name,
		ifr_info->primary_prefix, sizeof(ifr_info->primary_prefix));
	WBD_ASSERT_MSG("Failed to get primary prefix for the interface ifname [%s]. ret[%d]\n",
		ifr_info->ifr.ifr_name, ret);

	/* Get the primary radio interface MAC address */
	blanket_get_radio_mac(ifr_info->primary_prefix, &ifr_info->radio_mac);

	/* Get max_nss */
	blanket_get_max_nss(ifr_info->ifr.ifr_name, bss_info, &ifr_info->max_nss);

	/* Get bridge address */
	wbd_get_bridge_mac(&ifr_info->br_addr);

	/* Reset retry counter when this slaves is successfully enabled */
	ifr_info->enabled_retries = 0;

	/* Slave's status changed to Enabled, as for this band ifname is present in wbd_ifnames */
	ifr_info->enabled = 1;
	WBD_INFO("ifname[%s] Bridge[%d] Prefix[%s] PrimaryPrifix[%s] Chanspec[0x%x] MAC["MACF"] "
		"BSSID["MACF"] SSID[%s] RSSI[%d] RClass[0x%x] Enabled[%d] "
		"Max Nss[%d] BridgeMAC["MACF"] BSSIDInfo[0x%x] RadioMAC["MACF"]\n",
		ifr_info->ifr.ifr_name, ifr_info->bridge_type,
		ifr_info->prefix, ifr_info->primary_prefix,
		chanspec, ETHER_TO_MACF(ifr_info->mac), ETHER_TO_MACF(ifr_info->bssid),
		ifr_info->blanket_ssid.SSID, ifr_info->RSSI, rclass,
		ifr_info->enabled, ifr_info->max_nss, ETHER_TO_MACF(ifr_info->br_addr),
		ifr_info->bssid_info, ETHER_TO_MACF(ifr_info->radio_mac));

end:
	/* If any Error reading interface info, Change Slave's status to Disabled */
	if (ret != WBDE_OK) {
		ifr_info->enabled = 0;
		WBD_DEBUG("ifname[%s] Failed to read interface info. Enabled[%d]\n",
			ifr_info->ifr.ifr_name, ifr_info->enabled);
	}
	WBD_EXIT();
	return ret;
}

/* Send assoc decision */
int
wbd_wl_send_assoc_decision(char *ifname, uint32 info_flags, uint8 *data, int len,
	struct ether_addr *sta_mac, uint32 evt_type)
{
	int total_len = 0, ret = WBDE_OK;
	assoc_decision_t *dc = NULL;
	uchar *buf = NULL;
	multiap_ie_t *map_ie = NULL;
	uint8 ie_type = MAP_IE_TYPE;
	WBD_ENTER();

	wl_endian_probe(ifname);

	WBD_DEBUG("%s : Recieved Event %s for "MACF"\n", ifname,
		((evt_type == WLC_E_PRE_ASSOC_IND)?"WLC_E_PRE_ASSOC_IND":"WLC_E_PRE_REASSOC_IND"),
		ETHERP_TO_MACF(sta_mac));
	if (evt_type == WLC_E_PRE_ASSOC_IND) {
		data += DOT11_ASSOC_REQ_FIXED_LEN;
		len -= DOT11_ASSOC_REQ_FIXED_LEN;
	} else if (evt_type == WLC_E_PRE_REASSOC_IND) {
		data +=  DOT11_REASSOC_REQ_FIXED_LEN;
		len -= DOT11_REASSOC_REQ_FIXED_LEN;
	}

	total_len = sizeof(assoc_decision_t) + WLC_DC_DWDS_DATA_LENGTH - 1;
	buf = (uchar*)wbd_malloc(total_len, &ret);
	WBD_ASSERT();

	dc = (assoc_decision_t *) buf;
	bcopy(sta_mac, &dc->da, ETHER_ADDR_LEN);

	/* Find multiap IE with WFA_OUI */
	map_ie = (multiap_ie_t*)wbd_wl_find_ie(DOT11_MNG_VS_ID, data, len, WFA_OUI, &ie_type, 1);
	if ((map_ie) && (!WBD_UAP_ENAB(info_flags)) && (map_ie->len > MIN_MAP_IE_LEN) &&
		(map_ie->attr[MAP_ATTR_VAL_OFFESET] & IEEE1905_BACKHAUL_STA)) {
		/* Found multiap backhaul sta, Assoc reject */
		WBD_DEBUG("%s : BRCM PSR addr("MACF")\n", ifname, ETHERP_TO_MACF(sta_mac));
		dc->assoc_approved = FALSE;
		dc->reject_reason = DOT11_SC_ASSOC_FAIL;
	} else {
		dc->assoc_approved = TRUE;
		dc->reject_reason = 0;
	}
	WBD_DEBUG("%s: addr("MACF") association %s \n", ifname, ETHERP_TO_MACF(sta_mac),
		dc->assoc_approved ? "ACCEPT" : "REJECT");
	ret = wl_iovar_set(ifname, "assoc_decision", dc, total_len);
	WBD_IOVAR_ASSERT("assoc_decision");

end:
	if (buf)
		free(buf);

	WBD_EXIT();
	return ret;
}

/* Send Action frame to STA, measure rssi from response */
int
wbd_wl_actframe_to_sta(char* ifname, struct ether_addr* ea)
{
	int ret = WBDE_OK;
	wl_action_frame_t * action_frame;
	wl_af_params_t * af_params;
	char smbuf[WBD_MAX_BUF_8192];
	uint namelen;
	uint iolen;
	dot11_rmreq_t *rmreq;
	dot11_rmreq_stat_t *sreq;
	WBD_ENTER();

	wl_endian_probe(ifname);
	af_params = wbd_malloc(WL_WIFI_AF_PARAMS_SIZE, &ret);
	WBD_ASSERT();

	af_params->channel = 0;
	af_params->dwell_time = htod32(-1);
	action_frame = &af_params->action_frame;
	/* Add the packet Id */
	action_frame->packetId = htod32((uint32)(uintptr)action_frame);

	eacopy(ea, &action_frame->da);
	/* set default BSSID */
	eacopy(ea, &af_params->BSSID);

	action_frame->len = htod16(DOT11_RMREQ_LEN + DOT11_RMREQ_STAT_LEN);
	rmreq = (dot11_rmreq_t *)&action_frame->data[0];
	/* Use Invalid Category Value to get back the action frame's response
	 * this category is not defined in proto/802.11.h
	 */
	rmreq->category = WBD_DOT11_ACTION_CAT_INVALID;
	rmreq->action = DOT11_RM_ACTION_RM_REQ;
	rmreq->token = 0x01; /* is there any other way than hardcoded */
	rmreq->reps = 0x0000;

	sreq = (dot11_rmreq_stat_t *)&rmreq->data[0];
	sreq->id = DOT11_MNG_MEASURE_REQUEST_ID;
	sreq->len = DOT11_RMREQ_STAT_LEN - TLV_HDR_LEN;
	sreq->token = 0x01;
	sreq->mode = 0;
	sreq->type = DOT11_MEASURE_TYPE_STAT;
	sreq->interval = htod16(0x0080);
	sreq->duration = htod16(0x0000);
	sreq->group_id = 0x00;
	eacopy(ea, &sreq->peer);

	namelen = strlen("actframe") + 1;	 /* length of iovar name plus null */
	iolen = namelen + WL_WIFI_AF_PARAMS_SIZE;

	memcpy(smbuf, "actframe", namelen);	/* copy iovar name including null */
	memcpy((int8*)smbuf + namelen, af_params, WL_WIFI_AF_PARAMS_SIZE);

	ret = wl_ioctl(ifname, WLC_SET_VAR, smbuf, iolen);
	WBD_IOVAR_ASSERT("actframe");
end:
	if (af_params)
		free(af_params);
	WBD_EXIT();
	return ret;
}

int wbd_wl_get_link_availability(char *ifname, unsigned short *link_available)
{
	int ret = WBDE_OK, buflen = WBD_MAX_BUF_512;
	int available = 0;
	char *data_buf = NULL;
	wl_chanim_stats_t *list;
	WBD_ENTER();

	data_buf = (char*)wbd_malloc(buflen, &ret);
	WBD_ASSERT_MSG("Ifname[%s] Failed to allocate memory for chanim_stats\n", ifname);
	ret = blanket_get_chanim_stats(ifname, WL_CHANIM_COUNT_ONE, data_buf, buflen);
	if (ret != WBDE_OK) {
		WBD_WARNING("Ifname[%s] Failed to get the chanim_stats. Err[%d]\n",
			ifname, ret);
		goto end;
	}

	list = (wl_chanim_stats_t*)data_buf;
	if (list->count <= 0) {
		WBD_WARNING("Ifname[%s] No chanim stats\n", ifname);
		goto end;
	}
	/* Available link is sum of inbss, txop, goodtx and badtx */
	available = list->stats[0].ccastats[1] + list->stats[0].ccastats[6] +
		list->stats[0].ccastats[7] + list->stats[0].ccastats[8];
	*link_available = (unsigned short)available;
	WBD_INFO("Ifname[%s] link_available[%d]\n", ifname, *link_available);
end:
	if (data_buf) {
		free(data_buf);
	}
	WBD_EXIT();
	return ret;
}
