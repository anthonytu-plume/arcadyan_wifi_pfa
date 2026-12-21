/*
 * Home Hotspot Manager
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
 * <<Broadcom-WL-IPTag/Proprietary:>>
 *
 * $Id: homehotspot.c 875259 2026-06-26 08:04:55Z $
 */

/* This file includes Home Hotspot Manager */

#include "homehotspot.h"
#include "homehotspot_radius.h"
#include "cms.h"
#include "cms_log.h"
#include "cms_util.h"
#include "cms_core.h"
#include "cms_msg.h"
#include "cms_dal.h"
#include "cms_cli.h"
#include "rpc_user.h"
#include "rut2_wifi.h"
#include "rut2_erouter.h"
hhs_wksp_t *hwksp;
static void *msgHandle = NULL;
UBOOL8 keepLooping = TRUE;
int manual_inf_selection = FALSE;
#ifdef BCMDBG
int debug_hhs = 0;
#endif

#define MONITOR_INTERVAL_SEC            2
#define ACC_INTERIM_INTERVAL_SEC        900
#define ACC_INTERIM_INTERVAL_MIN_SEC    60

#define KEEP_ALIVE_FAIL_BIT             0x04

/* Home Hotspot Configuration Info */
typedef struct hhs_info {
	/* Radio ID */
	int radio;
	/*  Interface Name */
	char interface[IFNAMSIZ+1];
	/* SSID Name */
	char ssid[MAX_SSID_LEN+1];
	/* Authentication Mode */
	unsigned int akm;
	/* Home Hotspot Mode */
	hhs_mode_t mode;
	/* Radius Accounting Server Address */
	char *radius_addr;
	/* Radius Accounting Secret */
	char *secret;
	/* Radius Port */
	unsigned short radius_port;
	/* Radius NAS Id */
	char *nas_id;
	/* Radius Called STA Id */
	char *called_sta_id;
	/* Radius Accounting Interval */
	uint32 radius_acc_interval;
	/* STA Idle Timeout */
	uint32 sta_idle_to;
	/* STA Session Timeout */
	uint32 sta_session_to;
	/* STA Speed Monitoring Timeout */
	uint32 sta_speed_to;
	/* STA Speed Monitoring Min Rate */
	uint32 sta_speed_min;
	/* Packet Filter Mask */
	uint32 packet_filter_mask;
	/* DSP Snoop */
	uint32 dhcp_option_mask;
	/* Ignore CPE */
	uint8  ignore_max_cpe;
} hhs_info_t;

/* Home Hotspot Configuration Defaults */
hhs_info_t hhs_info_default = {
	.radio = 0,
	.interface = "default",
	.ssid = "default",
	.akm = 0,
	.mode = MODE_DISABLE,
	.radius_addr = "44.0.3.20",
	.secret = "broadcom",
	.radius_port = 1813,
	.radius_acc_interval = ACC_INTERIM_INTERVAL_SEC,
	.sta_idle_to = 60,
	.sta_session_to = 600,
	.sta_speed_to = 0,
	.sta_speed_min = 0,
	.packet_filter_mask = 0xFFFFFFFF,
	.dhcp_option_mask = 0x0,
	.ignore_max_cpe = 0,
};

CmsRet send_add_cpe_msg_to_cm(unsigned char *macaddr, unsigned char is_provisioned,
                              unsigned char count_against_max_cpe, unsigned char is_esafe)
{
    char buf[sizeof(CmsMsgHeader) + sizeof(ERouterToCMRPCMsgBody)];
    CmsMsgHeader *msgRes = (CmsMsgHeader *) buf;
    ERouterToCMRPCMsgBody *msg_data = (ERouterToCMRPCMsgBody*) (msgRes + 1);
    unsigned char *data_ptr = (unsigned char *) msg_data;

    CmsRet ret = CMSRET_SUCCESS;

    memset(msgRes, 0, sizeof(buf));
    msgRes->type = CMS_MSG_EROUTER_RPC_CM;
    msgRes->src = EID_WLHHS;
    msgRes->dst = EID_EROUTERCTLD;
    msgRes->flags_request = 1;
    msgRes->dataLength = sizeof(ERouterToCMRPCMsgBody);
    msg_data->RPCMsgId = RPC_TX_CM_ADD_BRIDGED_CPE;
    data_ptr = (unsigned char *)(&msg_data->RPCMsgId + 1);

    memcpy(data_ptr, macaddr, 6);
    data_ptr[6] = count_against_max_cpe;

    if ((ret = cmsMsg_send(msgHandle, msgRes)) != CMSRET_SUCCESS)
    {
        cmsLog_error("could not send mcast CAM update message, ret=%d", ret);
    }

    return ret;
}

CmsRet send_remove_cpe_msg_to_cm(unsigned char *macaddr)
{
    char buf[sizeof(CmsMsgHeader) + sizeof(ERouterToCMRPCMsgBody)];
    CmsMsgHeader *msgRes = (CmsMsgHeader *) buf;
    ERouterToCMRPCMsgBody *msg_data = (ERouterToCMRPCMsgBody*) (msgRes + 1);
    unsigned char *data_ptr = (unsigned char *) msg_data;

    CmsRet ret = CMSRET_SUCCESS;

    memset(msgRes, 0, sizeof(buf));
    msgRes->type = CMS_MSG_EROUTER_RPC_CM;
    msgRes->src = EID_WLHHS;
    msgRes->dst = EID_EROUTERCTLD;
    msgRes->flags_request = 1;
    msgRes->dataLength = sizeof(ERouterToCMRPCMsgBody);
    msg_data->RPCMsgId = RPC_TX_CM_REMOVE_BRIDGED_CPE;
    data_ptr = (unsigned char *)(&msg_data->RPCMsgId + 1);

    memcpy(data_ptr, macaddr, 6);

    if ((ret = cmsMsg_send(msgHandle, msgRes)) != CMSRET_SUCCESS)
    {
        cmsLog_error("could not send mcast CAM update message, ret=%d", ret);
    }

    return ret;
}

/* STA Terminate */
int
hhs_zap(hhs_ssid_t *ssid, struct ether_addr *ea, int reason)
{
	scb_val_t scb_val;
	scb_val.val = (uint32) reason;
	memcpy(&scb_val.ea, ea, ETHER_ADDR_LEN);
	return wl_ioctl(ssid->interface, WLC_SCB_DEAUTHENTICATE_FOR_REASON,
	                &scb_val, sizeof(scb_val));
}

/* 128bit random generation - Copied from NAS */
void
hhs_rand128(uint8 *rand128)
{
	static int dev_random_fd = -1;
	struct timeval tv;
	struct timezone tz;
	MD5_CTX md5;
	if (dev_random_fd == -1)
		/* Use /dev/urandom because /dev/random, when it works at all,
		 * won't return anything when its entropy pool runs short and
		 * we can't control that.  /dev/urandom look good enough.
		 */
		dev_random_fd = open("/dev/urandom", O_RDONLY|O_NONBLOCK);
	if (dev_random_fd != -1)
		read(dev_random_fd, rand128, 16);
	else {
		gettimeofday(&tv, &tz);
		tv.tv_sec ^= rand();
		MD5Init(&md5);
		MD5Update(&md5, (unsigned char *) &tv, sizeof(tv));
		MD5Update(&md5, (unsigned char *) &tz, sizeof(tz));
		MD5Final(rand128, &md5);
	}
}

/* Just clean up the STA */
static void
toss_sta(hhs_ssid_t *ssid, hhs_sta_t *sta, int reason, int zap)
{
	hhs_sta_t *sta_list;
	uint hash;
	char eabuf[ETHER_ADDR_STR_LEN];

	if (sta == NULL) {
		HHSDBG("called with NULL STA pointer\n");
		return;
	}

	if (zap) {
		HHSDBG("deauthenticating %s\n", ether_etoa((uchar *)&sta->ea, eabuf));
		hhs_zap(ssid, &sta->ea, reason);
	}

	HHSDBG("STA %s removed\n", ether_etoa((unsigned char *)&sta->ea, eabuf));

	hash = hhs_hash(&sta->ea);
	sta_list = ssid->sta_hashed[hash];

	if (sta_list == sta) {
		/* It was the head, so its next is the new head. */
		ssid->sta_hashed[hash] = sta->next;
		if (ssid->mode == MODE_L2OGRE)
			ssid->hwksp->nactive_sta_gre--;
		else if (ssid->mode == MODE_BRIDGE)
			ssid->hwksp->nactive_sta_bridge--;
	} else {
		/* Find the one that points to it and change the pointer. */
		while ((sta_list != NULL) && (sta_list->next != sta))
			sta_list = sta_list->next;
		if (sta_list == NULL) {
			HHSDBG("sta %s not in hash list\n",
			    ether_etoa((uchar *)&sta->ea, eabuf));
		} else {
			sta_list->next = sta->next;
			if (ssid->mode == MODE_L2OGRE)
				ssid->hwksp->nactive_sta_gre--;
			else if (ssid->mode == MODE_BRIDGE)
				ssid->hwksp->nactive_sta_bridge--;
		}
	}

	sta->used = FALSE;
	sta->flags = 0;
	if (sta->acct.request) {
		HHSDBG("Error response not rcvd for previous packet %d\n",
		       sta->acct.request->id);
		free(sta->acct.request);
		sta->acct.request = NULL;
	}
	return;
}

typedef enum { SEARCH_ONLY, SEARCH_ENTER } sta_lookup_mode_t;

/*
 * Search for or create a STA struct.
 * If `enter' is not set, do not create it when one is not found.
 */
hhs_sta_t *
lookup_sta(hhs_ssid_t *ssid, struct ether_addr *ea, sta_lookup_mode_t mode)
{
	unsigned int hash;
	hhs_sta_t *sta;
	time_t now, oldest;
	char eabuf[ETHER_ADDR_STR_LEN];

	hash = hhs_hash(ea);

	/* Search for entry in the hash table */
	for (sta = ssid->sta_hashed[hash];
	     sta && memcmp(&sta->ea, ea, ETHER_ADDR_LEN);
	     sta = sta->next);

	/* One second resolution is probably good enough. */
	(void) time(&now);

	/* Allocate a new entry */
	if (!sta) {
		int i, old_idx = -1;

		/* Don't make an unwanted entry. */
		if (mode == SEARCH_ONLY)
			return NULL;

		oldest = now;
		for (i = 0; i < MAX_SUPPLICANTS; i++) {
			if (!ssid->sta[i].used)
				break;
			else if (ssid->sta[i].last_use < oldest) {
				oldest = ssid->sta[i].last_use;
				old_idx = i;
			}
		}

		if (i < MAX_SUPPLICANTS) {
			sta = &ssid->sta[i];
		} else if (old_idx == -1) {
			/* Full up with all the same timestamp?!  Can
			 * this really happen?
			 */
			return NULL;
		} else {
			/* Didn't find one unused, so age out LRU entry. */
			sta = &ssid->sta[old_idx];
			toss_sta(ssid, sta, DOT11_RC_BUSY, 1);
			radius_forward(RADIUS_ACC_STOP, RADIUS_ACC_TERM_IDLE_TO, sta->ssid, sta);
			if (sta->ssid->mode == MODE_BRIDGE)
				send_remove_cpe_msg_to_cm(sta->ea.octet);
		}

		/* Initialize entry */
		memset(sta, 0, (sizeof(hhs_sta_t)));
		memcpy(&sta->ea, ea, ETHER_ADDR_LEN);
		sta->used = TRUE;
		sta->ssid = ssid;
		sta->flags = 0;

		sta->sess_timer.value = 0;
		sta->sess_timer.threshold = ssid->sta_session_to;
		sta->idle_timer.value = 0;
		sta->idle_timer.threshold = ssid->sta_idle_to;
		sta->cmon.timer.value = 0;
		sta->cmon.timer.threshold = ssid->sta_speed_to;
		sta->cmon.cur_rate = 0;
		sta->cmon.min_rate = ssid->sta_speed_min;
		hhs_rand128(sta->acct.id);
		sta->acct.radius = &ssid->radius;
		sta->acct.request = NULL;
		sta->acct.interim_timer.value = 0;
		sta->acct.interim_timer.threshold = ssid->radius.interim_to;
		memset(&sta->lease, 0, sizeof(dhcp_lease_t));

		/* Add entry to the cache */
		sta->next = ssid->sta_hashed[hash];
		ssid->sta_hashed[hash] = sta;

		HHSDBG("STA %s added\n", ether_etoa((unsigned char *)&sta->ea, eabuf));
		if (ssid->mode == MODE_L2OGRE)
			ssid->hwksp->nactive_sta_gre++;
		else if (ssid->mode == MODE_BRIDGE)
			ssid->hwksp->nactive_sta_bridge++;
		radius_forward(RADIUS_ACC_START, 0, ssid, sta);
		if (ssid->mode == MODE_BRIDGE)
			send_add_cpe_msg_to_cm((unsigned char *)&sta->ea, 0, !ssid->ignore_max_cpe, 0);

	}
	sta->last_use = now;
	return sta;
}

/* Dump HHS info struct to console */
void
dump_hhsinfo(hhs_info_t *info)
{
	printf("radio               %d\n", info->radio              );
	printf("interface           %s\n", info->interface          );
	printf("ssid                %s\n", info->ssid               );
	printf("mode                %d\n", info->mode               );
	printf("radius_addr         %s\n", info->radius_addr        );
	printf("secret              %s\n", "********"               );
	printf("radius_port         %d\n", info->radius_port        );
	printf("radius_acc_interval %d\n", info->radius_acc_interval);
	printf("sta_idle_to         %d\n", info->sta_idle_to        );
	printf("sta_session_to      %d\n", info->sta_session_to     );
	printf("sta_speed_to        %d\n", info->sta_speed_to       );
	printf("sta_speed_min       %d\n", info->sta_speed_min      );
	printf("packet_filter_mask  %x\n", info->packet_filter_mask );
	printf("dhcp_option_mask    %x\n", info->dhcp_option_mask   );
	printf("ignore_max_cpe      %d\n", info->ignore_max_cpe     );
	printf("authentication mode %d\n", info->akm                );
}

/* Dump SSID struct to console */
void
dump_ssid(hhs_ssid_t *ssid)
{
	char eabuf[ETHER_ADDR_STR_LEN];
	ether_etoa((unsigned char *)&ssid->ea, eabuf);

	char hostBufClient[INET6_ADDRSTRLEN] = {0};
	char hostBufServer[INET6_ADDRSTRLEN] = {0};
	struct sockaddr_in *sockaddrClient, *sockaddrServer;
	hhs_getAddr(&ssid->radius.client, hostBufClient, sizeof(hostBufClient));
	hhs_getAddr(&ssid->radius.server, hostBufServer, sizeof(hostBufServer));

	/* Casting only to look up the port info. The sockaddr_in and
	   sockaddr_in6 structs both hold the port info at the same offset. */
	sockaddrClient = (struct sockaddr_in *)&ssid->radius.client;
	sockaddrServer = (struct sockaddr_in *)&ssid->radius.server;

	printf("interface           : %s\n", ssid->interface                        );
	printf("ssid                : %s\n", ssid->ssid                             );
	printf("ehternet            : %s\n", eabuf                                  );
	printf("mode                : %d\n", ssid->mode                             );
	printf("status              : %d\n", ssid->status                           );
	printf("radius_client addr  : %s\n", hostBufClient                          );
	printf("       client port  : %d\n", ntohs(sockaddrClient->sin_port)        );
	printf("       server addr  : %s\n", hostBufServer                          );
	printf("       server port  : %d\n", ntohs(sockaddrServer->sin_port)        );
	printf("       secret       : %s\n", "********"                             );
	printf("       socket       : %d\n", ssid->radius.wan                       );
	printf("       acc_interval : %d\n", ssid->radius.interim_to                );
	printf("       nas id       : %s\n", ssid->radius.nas_id                    );
	printf("called sta id       : %s\n", ssid->radius.called_sta_id             );
	printf("       nas type     : %d\n", ssid->radius.nas_type                  );
	printf("       packet id    : %d\n", ssid->radius.packet_id                 );
	printf("       packet_sent  : %d\n", ssid->radius.packet_sent               );
	printf("       packet_rcvd  : %d\n", ssid->radius.packet_rcvd               );
	printf("sta_idle_to         : %d\n", ssid->sta_idle_to                      );
	printf("sta_session_to      : %d\n", ssid->sta_session_to                   );
	printf("sta_speed_to        : %d\n", ssid->sta_speed_to                     );
	printf("sta_speed_min       : %d\n", ssid->sta_speed_min                    );
	printf("packet_filter_mask  : %x\n", ssid->packet_filter_mask               );
	printf("dhcp_option_mask    : %x\n", ssid->dhcp_option_mask                 );
	printf("ignore_max_cpe      : %d\n", ssid->ignore_max_cpe                   );
	printf("station info flags  : %x\n", ssid->stainfo_flags);
	printf("\n---------------------------------------------------------------\n");
}

/* Get home hotspot setting by interface name from NVRAM */
int
get_hhsinfo(hhs_info_t *info, char *osifname)
{
	int radio;
	char nv_name[16], wl_prefix[16], comb[32];
	char akm[16], *akms, *akmnext, *value;

	if (info == NULL || osifname == NULL)
		return WLIFU_ERR_INVALID_PARAMETER;

	if (osifname_to_nvifname(osifname, nv_name, sizeof(nv_name)))
		return WLIFU_ERR_INVALID_PARAMETER;

	/* check if i/f exists and retrieve the i/f index */
	if (wl_probe(osifname) ||
		wl_ioctl(osifname, WLC_GET_INSTANCE, &radio, sizeof(radio)))
		return WLIFU_ERR_NOT_WL_INTERFACE;

	strncpy(wl_prefix, nv_name, 16);
	strcat(wl_prefix, "_");

	strncpy(info->interface, osifname, IFNAMSIZ+1);

	/* radio id */
	info->radio = radio;
	/* ssid */
	value = nvram_safe_get(strcat_r(wl_prefix, "ssid", comb));
	strncpy(info->ssid, value, MAX_SSID_LEN+1);

	if (nvram_invmatch(strcat_r(wl_prefix, "radius_acc_ipaddr", comb),"0.0.0.0")) {
		/* Use radius accounting settings */
		info->radius_addr = nvram_safe_get(strcat_r(wl_prefix, "radius_acc_ipaddr", comb));
		info->secret = nvram_safe_get(strcat_r(wl_prefix, "radius_acc_key", comb));
		value = nvram_safe_get(strcat_r(wl_prefix, "radius_acc_port", comb));
		info->radius_port = (int)strtoul(value, NULL, 0);
		value = nvram_safe_get(strcat_r(wl_prefix, "radius_acc_interval", comb));
		info->radius_acc_interval = (int)strtoul(value, NULL, 0);
	} else {
		/* Use radius authentication settings */
		info->radius_addr = nvram_safe_get(strcat_r(wl_prefix, "radius_ipaddr", comb));
		info->secret = nvram_safe_get(strcat_r(wl_prefix, "radius_key", comb));
		value = nvram_safe_get(strcat_r(wl_prefix, "radius_port", comb));
		info->radius_port = (int)strtoul(value, NULL, 0) + 1;
		value = nvram_safe_get(strcat_r(wl_prefix, "radius_acc_interval", comb));
		info->radius_acc_interval = (int)strtoul(value, NULL, 0);
	}

	if (nvram_invmatch(strcat_r(wl_prefix, "hhs_sta_idle_to", comb),"0")) {
		value = nvram_safe_get(strcat_r(wl_prefix, "hhs_sta_idle_to", comb));
		info->sta_idle_to = (int)strtoul(value, NULL, 0);
	}

	if (nvram_invmatch(strcat_r(wl_prefix, "hhs_sta_session_to", comb),"0")) {
		value = nvram_safe_get(strcat_r(wl_prefix, "hhs_sta_session_to", comb));
		info->sta_session_to = (int)strtoul(value, NULL, 0);
	}

	if (nvram_invmatch(strcat_r(wl_prefix, "hhs_sta_speed_to", comb),"0")) {
		value = nvram_safe_get(strcat_r(wl_prefix, "hhs_sta_speed_to", comb));
		info->sta_speed_to = (int)strtoul(value, NULL, 0);
	}

	if (nvram_invmatch(strcat_r(wl_prefix, "hhs_sta_speed_min", comb),"0")) {
		value = nvram_safe_get(strcat_r(wl_prefix, "hhs_sta_speed_min", comb));
		info->sta_speed_min = (int)strtoul(value, NULL, 0);
	}

	if (nvram_invmatch(strcat_r(wl_prefix, "hhs_packet_filter_mask", comb),"0")) {
		value = nvram_safe_get(strcat_r(wl_prefix, "hhs_packet_filter_mask", comb));
		info->packet_filter_mask = (int)strtoul(value, NULL, 0);
	}

	if (nvram_invmatch(strcat_r(wl_prefix, "hhs_dhcp_option_mask", comb),"0")) {
		value = nvram_safe_get(strcat_r(wl_prefix, "hhs_dhcp_option_mask", comb));
		info->dhcp_option_mask = (int)strtoul(value, NULL, 0);
	}

	if (nvram_invmatch(strcat_r(wl_prefix, "hhs_ignore_max_cpe", comb),"0")) {
		value = nvram_safe_get(strcat_r(wl_prefix, "hhs_ignore_max_cpe", comb));
		info->ignore_max_cpe = (int)strtoul(value, NULL, 0);
	}

	if (nvram_invmatch(strcat_r(wl_prefix, "hhs_mode", comb),"0")) {
		value = nvram_safe_get(strcat_r(wl_prefix, "hhs_mode", comb));
		info->mode = (int)strtoul(value, NULL, 0);
	}

	info->nas_id = nvram_safe_get(strcat_r(wl_prefix, "nas_id", comb));

	info->called_sta_id = nvram_safe_get(strcat_r(wl_prefix, "radius_called_sta_id", comb));

	akms = nvram_safe_get(strcat_r(wl_prefix, "akm", comb));
	foreach(akm, akms, akmnext) {
		if (!strcmp(akm, "wpa"))
			info->akm |= WPA_AUTH_UNSPECIFIED;
		if (!strcmp(akm, "psk"))
			info->akm |= WPA_AUTH_PSK;
		if (!strcmp(akm, "wpa2"))
			info->akm |= WPA2_AUTH_UNSPECIFIED;
		if (!strcmp(akm, "psk2"))
			info->akm |= WPA2_AUTH_PSK;
	}
	return 0;
}

/* init one SSID instance */
static int
hhs_init_ssid(hhs_wksp_t *hwksp, hhs_ssid_t *ssid)
{
	hhs_info_t info;

	memcpy(&info, &hhs_info_default, sizeof(hhs_info_t));
	get_hhsinfo(&info, ssid->interface);
	//dump_hhsinfo(&info);
	if (info.mode <= MODE_DISABLE)
		return -1;
	ssid->hwksp = hwksp;
	strncpy(ssid->ssid, info.ssid, MAX_SSID_LEN);
	ssid->mode = info.mode;
	ssid->sta_idle_to = info.sta_idle_to;
	ssid->sta_session_to = info.sta_session_to;
	ssid->packet_filter_mask = info.packet_filter_mask;
	ssid->dhcp_option_mask = info.dhcp_option_mask;
	ssid->ignore_max_cpe = info.ignore_max_cpe;
	ssid->stainfo_flags = WL_STA_AUTHE | WL_STA_ASSOC;
	ssid->akm = info.akm;
	if (info.akm)
		ssid->stainfo_flags |= WL_STA_AUTHO;
	ssid->radius.interim_to = info.radius_acc_interval;
	if (ssid->radius.interim_to) {
		if (ssid->radius.interim_to < ACC_INTERIM_INTERVAL_MIN_SEC)
			ssid->radius.interim_to = ACC_INTERIM_INTERVAL_MIN_SEC;
		ssid->radius.nas_type = NAS_PORTTYPE_WIRELESS_IEEE_80211;
	}
	if (1/*info.akm & (WPA2_AUTH_UNSPECIFIED|WPA_AUTH_UNSPECIFIED)*/) {
		if (hhs_setAddr(&ssid->radius.server, info.radius_addr, info.radius_port) == 0 )
		{
			((struct sockaddr_in *)&ssid->radius.server)->sin_addr.s_addr = 0;
		}
		HHSDBG("new ssid's nas radius server address %s, port %d\n",
			info.radius_addr, info.radius_port);
	}
	ssid->radius.wan = -1;
	/* user-supplied radius server secret */
	if (strlen(info.secret)) {
		strncpy((char *)ssid->radius.secret.data, info.secret, MAX_USER_KEY_LEN);
		ssid->radius.secret.data[MAX_USER_KEY_LEN] = 0;
		ssid->radius.secret.length = strlen((char*)ssid->radius.secret.data);
		HHSDBG("new ssid's secret %s\n", ssid->radius.secret.data);
	}
	if (info.nas_id && strlen(info.nas_id)) {
		strncpy(ssid->radius.nas_id, info.nas_id, MAX_NAS_ID_LEN);
		HHSDBG("new ssid's nas nas_id %s\n", ssid->radius.nas_id);
	}
	if (info.called_sta_id && strlen(info.called_sta_id)) {
		strncpy(ssid->radius.called_sta_id, info.called_sta_id, MAX_CALLED_STA_ID_LEN);
		HHSDBG("new ssid's nas called_sta_id %s\n", ssid->radius.called_sta_id);
	}
	if (wl_hwaddr(ssid->interface, ssid->ea.octet))
		HHSDBG("%s: failed to get hwaddr\n", ssid->interface);

	return 0;
}

enum {
	INSERT_DHCPOPTION_82_CIRCUITID=1,
	INSERT_DHCPOPTION_82_REMOTEID=2,
	INSERT_DHCPOPTION_82_CIRCUITID_NULLDELIMT=0x100,
	INSERT_DHCPOPTION_82_CIRCUITID_SSIDTYPE_NUMBER=0x200,
	INSERT_DHCPOPTION_60=4,
};
#define CMD_STR_LEN 512

/* Add ebtable rule for dhcp snooping */
static int
hhs_dhcpsnoop_init(hhs_wksp_t *hwksp, hhs_ssid_t *ssid)
{
	int cmd_len, i;
	char cmd[CMD_STR_LEN];
	static int dhcpsnoop_chain_init = 0;
	char delimiter;

	if (dhcpsnoop_chain_init==0){
		cmd_len = snprintf(cmd, CMD_STR_LEN,
				   "ebtables --concurrent -t nat -D PREROUTING -p 0x800 --ip-proto udp -j DHCPSNOOP 2>/dev/null");
		while (rut_doSystemAction(__FUNCTION__, cmd)==0);
		cmd_len = snprintf(cmd, CMD_STR_LEN,
				   "ebtables --concurrent -t nat -D POSTROUTING -p 0x800 --ip-proto udp -j DHCPSNOOP 2>/dev/null");
		while (rut_doSystemAction(__FUNCTION__, cmd)==0);
		cmd_len = snprintf(cmd, CMD_STR_LEN,
				   "ebtables --concurrent -t nat -X DHCPSNOOP 2>/dev/null");
		while (rut_doSystemAction(__FUNCTION__, cmd)==0);
		cmd_len = snprintf(cmd, CMD_STR_LEN, "ebtables --concurrent -t nat -N DHCPSNOOP");
		rut_doSystemAction(__FUNCTION__, cmd);
		cmd_len = snprintf(cmd, CMD_STR_LEN, "ebtables --concurrent -t nat -I PREROUTING -p 0x800 --ip-proto udp -j DHCPSNOOP");
		rut_doSystemAction(__FUNCTION__, cmd);
		cmd_len = snprintf(cmd, CMD_STR_LEN, "ebtables --concurrent -t nat -I POSTROUTING -p 0x800 --ip-proto udp -j DHCPSNOOP");
		rut_doSystemAction(__FUNCTION__, cmd);
		dhcpsnoop_chain_init = 1;
	}

	if (ssid->dhcp_option_mask & INSERT_DHCPOPTION_60) {
		cmd_len = snprintf(cmd, CMD_STR_LEN, "ebtables --concurrent -t nat -I DHCPSNOOP -i %s -p 0x800 --ip-proto udp "
				   "-j %s --%s-target CONTINUE --%s-type 0x85 --%s-option replace %d:%d:",
				   ssid->interface, "dhcpsnoop", "dhcpsnoop", "dhcpsnoop", "dhcpsnoop",
				   60, strlen(ssid->ssid));
		for (i = 0; i<strlen(ssid->ssid); i++) {
			cmd_len += snprintf(cmd + cmd_len, CMD_STR_LEN-cmd_len, "%02x", ssid->ssid[i]);
		}
		if (rut_doSystemAction(__FUNCTION__, cmd)<0)
			cmsLog_error("%s: Failed %s\n", __FUNCTION__, cmd);
		cmsLog_notice("%s", cmd);
	}
	if (ssid->dhcp_option_mask & (INSERT_DHCPOPTION_82_REMOTEID|INSERT_DHCPOPTION_82_CIRCUITID)) {
		int total_len, circuitid_len=0, remoteid_len=0;
		char eabuf[ETHER_ADDR_STR_LEN];

		total_len = 0;
		if (ssid->dhcp_option_mask & INSERT_DHCPOPTION_82_CIRCUITID) {
			/* Circuit ID: AP-MAC-ADDRESS;SSID-NAME;SSID-TYPE */
			circuitid_len = ETHER_ADDR_STR_LEN-1 + 1 + strlen(ssid->ssid) + 1 + 1;
			total_len += 2+circuitid_len;
		}
		if (ssid->dhcp_option_mask & INSERT_DHCPOPTION_82_REMOTEID) {
			/* Remote ID: MAC Address of client */
			remoteid_len = ETHER_ADDR_STR_LEN-1;
			total_len += 2+remoteid_len;
		}
		cmd_len = snprintf(cmd, CMD_STR_LEN, "ebtables --concurrent -t nat -I DHCPSNOOP -i %s -p 0x800 --ip-proto udp "
				   "-j %s --%s-target CONTINUE --%s-type 0x85 --%s-option-autofill --%s-option replace %d:%d:",
				   ssid->interface, "dhcpsnoop", "dhcpsnoop", "dhcpsnoop", "dhcpsnoop", "dhcpsnoop",
				   82, total_len);
		if (ssid->dhcp_option_mask & INSERT_DHCPOPTION_82_CIRCUITID) {
			/* Circuit ID: AP-MAC-ADDRESS + delimiter + SSID-NAME + delimiter + SSID-TYPE */
			if(ssid->dhcp_option_mask & INSERT_DHCPOPTION_82_CIRCUITID_NULLDELIMT)
				delimiter = 0;
			else
				delimiter = ';';

			cmd_len += snprintf(cmd + cmd_len, CMD_STR_LEN-cmd_len, "%02x%02x", 1, circuitid_len);
			/* AP-MAC-ADDRESS */
			ether_etoa((unsigned char *)&ssid->ea, eabuf);
			for (i = 0; i<ETHER_ADDR_STR_LEN-1; i++)
			cmd_len += snprintf(cmd + cmd_len, CMD_STR_LEN-cmd_len, "%02x", eabuf[i]);

			/* delimiter */
			cmd_len += snprintf(cmd + cmd_len, CMD_STR_LEN-cmd_len, "%02x", delimiter);

			/* SSID-NAME */
			for (i = 0; i<strlen(ssid->ssid); i++) {
				cmd_len += snprintf(cmd + cmd_len, CMD_STR_LEN-cmd_len, "%02x", ssid->ssid[i]);
			}

			/* delimiter */
			cmd_len += snprintf(cmd + cmd_len, CMD_STR_LEN-cmd_len, "%02x", delimiter);

			/* SSID-TYPE: */
			if(ssid->dhcp_option_mask & INSERT_DHCPOPTION_82_CIRCUITID_SSIDTYPE_NUMBER)
				/* 0 - open; 1 - close */
				cmd_len += snprintf(cmd + cmd_len, CMD_STR_LEN-cmd_len, "%02x", !!ssid->akm);
			else
				/* o - open; c - close */
				cmd_len += snprintf(cmd + cmd_len, CMD_STR_LEN-cmd_len, "%02x", ssid->akm ? 's' : 'o');

		}

		if (ssid->dhcp_option_mask & INSERT_DHCPOPTION_82_REMOTEID) {
			/* Remote ID: MAC Address of client */
			cmd_len += snprintf(cmd + cmd_len, CMD_STR_LEN-cmd_len, "%02x%02x", 2, remoteid_len);
			for (i = 0; i<ETHER_ADDR_STR_LEN-1; i++)
				cmd_len += snprintf(cmd + cmd_len, CMD_STR_LEN-cmd_len, "%02x", 0);
		}
		if (rut_doSystemAction(__FUNCTION__, cmd)<0)
			cmsLog_error("%s: Failed %s\n", __FUNCTION__, cmd);
		cmsLog_notice("%s", cmd);
	}
	cmd_len = snprintf(cmd, CMD_STR_LEN, "ebtables --concurrent -t nat -I DHCPSNOOP -o %s -p 0x800 --ip-proto udp "
			   "-j %s --%s-target CONTINUE --%s-b2u --%s-clientdb",
			   ssid->interface, "dhcpsnoop", "dhcpsnoop", "dhcpsnoop", "dhcpsnoop");
	if (rut_doSystemAction(__FUNCTION__, cmd)<0)
		cmsLog_error("%s: Failed %s\n", __FUNCTION__, cmd);
	cmsLog_notice("%s", cmd);
	//cmd_len = snprintf(cmd, CMD_STR_LEN, "ebtables --concurrent -t nat -I DHCPSNOOP -i %s -p 0x800 --ip-proto udp "
	//		   "-j %s --%s-target CONTINUE --%s-client-verify",
	//		   ssid->interface, "dhcpsnoop", "dhcpsnoop", "dhcpsnoop");
	//if (rut_doSystemAction(__FUNCTION__, cmd)<0)
	//	cmsLog_error("%s: Failed %s\n", __FUNCTION__, cmd);
	//cmsLog_notice("%s", cmd);
	return 0;
}

enum {
	PACKETFILTER_IPV4=0x01,
	PACKETFILTER_IPV6=0x02,
	PACKETFILTER_IPX =0x04,
	PACKETFILTER_ARP =0x08,
	PACKETFILTER_RARP=0x10,
	PACKETFILTER_VLAN=0x20,
};
/* Add ebtable rule for filtering packets */
static int
hhs_packetfilter_init(hhs_wksp_t *hwksp, hhs_ssid_t *ssid)
{
	char cmd[CMD_STR_LEN];
	char ipaddr[INET6_ADDRSTRLEN] = {0};

	snprintf(cmd, CMD_STR_LEN,
	         "ebtables --concurrent -t broute -D BROUTING -i %s -p 0x800  -j DROP 2>/dev/null",
	         ssid->interface);
	while (rut_doSystemAction(__FUNCTION__, cmd)==0);
	snprintf(cmd, CMD_STR_LEN,
	         "ebtables --concurrent -t broute -D BROUTING -i %s -p 0x86dd -j DROP 2>/dev/null",
	         ssid->interface);
	while (rut_doSystemAction(__FUNCTION__, cmd)==0);
	snprintf(cmd, CMD_STR_LEN,
	         "ebtables --concurrent -t broute -D BROUTING -i %s -p 0x8137 -j DROP 2>/dev/null",
	         ssid->interface);
	while (rut_doSystemAction(__FUNCTION__, cmd)==0);
	snprintf(cmd, CMD_STR_LEN,
	         "ebtables --concurrent -t broute -D BROUTING -i %s -p 0x806  -j DROP 2>/dev/null",
	         ssid->interface);
	while (rut_doSystemAction(__FUNCTION__, cmd)==0);
	snprintf(cmd, CMD_STR_LEN,
	         "ebtables --concurrent -t broute -D BROUTING -i %s -p 0x8035 -j DROP 2>/dev/null",
	         ssid->interface);
	while (rut_doSystemAction(__FUNCTION__, cmd)==0);
	snprintf(cmd, CMD_STR_LEN,
	         "ebtables --concurrent -t broute -D BROUTING -i %s -p 0x8100 -j DROP 2>/dev/null",
	         ssid->interface);
	while (rut_doSystemAction(__FUNCTION__, cmd)==0);

	if (!(ssid->packet_filter_mask & PACKETFILTER_IPV4)) {
		snprintf(cmd, CMD_STR_LEN,
		         "ebtables --concurrent -t broute -I BROUTING -i %s -p 0x800  -j DROP",
		         ssid->interface);
		rut_doSystemAction(__FUNCTION__, cmd);
	}
	if (!(ssid->packet_filter_mask & PACKETFILTER_IPV6)) {
		snprintf(cmd, CMD_STR_LEN,
		         "ebtables --concurrent -t broute -I BROUTING -i %s -p 0x86dd -j DROP",
		         ssid->interface);
		rut_doSystemAction(__FUNCTION__, cmd);
	}
	if (!(ssid->packet_filter_mask & PACKETFILTER_IPX)) {
		snprintf(cmd, CMD_STR_LEN,
		         "ebtables --concurrent -t broute -I BROUTING -i %s -p 0x8137 -j DROP",
		         ssid->interface);
		rut_doSystemAction(__FUNCTION__, cmd);
	}
	if (!(ssid->packet_filter_mask & PACKETFILTER_ARP)) {
		snprintf(cmd, CMD_STR_LEN,
		         "ebtables --concurrent -t broute -I BROUTING -i %s -p 0x806  -j DROP",
		         ssid->interface);
		rut_doSystemAction(__FUNCTION__, cmd);
	}
	if (!(ssid->packet_filter_mask & PACKETFILTER_RARP)) {
		snprintf(cmd, CMD_STR_LEN,
		         "ebtables --concurrent -t broute -I BROUTING -i %s -p 0x8035 -j DROP",
		         ssid->interface);
		rut_doSystemAction(__FUNCTION__, cmd);
	}
	if (!(ssid->packet_filter_mask & PACKETFILTER_VLAN)) {
		snprintf(cmd, CMD_STR_LEN,
		         "ebtables --concurrent -t broute -I BROUTING -i %s -p 0x8100 -j DROP",
		         ssid->interface);
		rut_doSystemAction(__FUNCTION__, cmd);
	}

	if (hhs_getAddr(&ssid->radius.server, ipaddr, sizeof(ipaddr)) &&
		(ssid->radius.nas_type == NAS_PORTTYPE_WIRELESS_IEEE_80211))
	{
		/* Filter user initiated radius traffic to this radius server */
		snprintf(cmd, CMD_STR_LEN,
		         "ebtables --concurrent -t broute -D BROUTING -i %s -p 0x800 --ip-destination %s -j DROP 2>/dev/null",
		         ssid->interface, ipaddr);
		while (rut_doSystemAction(__FUNCTION__, cmd) == 0);
		snprintf(cmd, CMD_STR_LEN,
		         "ebtables --concurrent -t broute -I BROUTING -i %s -p 0x800 --ip-destination %s -j DROP",
		         ssid->interface, ipaddr);
		rut_doSystemAction(__FUNCTION__, cmd);
	}

	return 0;
}

/* AP Isolation Enable/Disable per SSID */
static void
hhs_ssid_isolation(char *ifname, int enable)
{
	char cmd[CMD_STR_LEN];
	snprintf(cmd, CMD_STR_LEN, "wlctl -i %s ap_isolate %d", ifname, enable);
	rut_doSystemAction(__FUNCTION__, cmd);
}

/* Enable/Disable SSID */
static void
hhs_ssid_enable(hhs_ssid_t *ssid, int enable)
{
	int j;
	char cmd[CMD_STR_LEN];
	snprintf(cmd, CMD_STR_LEN, "wlctl -i %s bss %s", ssid->interface, enable ? "up":"down");
	rut_doSystemAction(__FUNCTION__, cmd);
	ssid->status = enable;
	if (!enable) {
		/* Toss All STAs */
		for (j = 0; j < MAX_SUPPLICANTS; j ++) {
			hhs_sta_t *sta;
			for (sta = ssid->sta_hashed[j]; sta; sta = sta->next)
			{
				toss_sta(ssid, sta, DOT11_RC_UNSPECIFIED, 1);
				radius_forward(RADIUS_ACC_STOP, RADIUS_ACC_TERM_ADMIN_RESET, ssid, sta);
				if (ssid->mode == MODE_BRIDGE)
					send_remove_cpe_msg_to_cm(sta->ea.octet);
			}
		}
	}
}

/* add new SSID instance */
hhs_ssid_t *
hhs_wksp_add_ssid(hhs_wksp_t *hwksp, char *osifname)
{
	hhs_ssid_t *ssid=NULL;
	if (hwksp->nssid < HHS_MAX_NUM_INTERFACES) {
		ssid = (hhs_ssid_t *)malloc(sizeof(hhs_ssid_t));
		if (!ssid) {
			HHSMSG("Memory allocate failed for adding new ssid\n");
			return NULL;
		}
		memset(ssid, 0, sizeof(hhs_ssid_t));
		strncpy(ssid->interface, osifname, IFNAMSIZ);
		/* init new instance */
		if (hhs_init_ssid(hwksp, ssid)==0) {
			/* save to list */
			hwksp->ssid[hwksp->nssid++] = ssid;
			hhs_dhcpsnoop_init(hwksp, ssid);
			hhs_packetfilter_init(hwksp, ssid);
			/* Enable AP Isolation */
			hhs_ssid_isolation(osifname, 1);
		} else {
			free(ssid);
			return NULL;
		}
	}
	return ssid;
}

/* find SSID instance */
hhs_ssid_t *
hhs_wksp_find_ssid(hhs_wksp_t *hwksp, char *osifname)
{
	int i;
	for (i = 0; i < hwksp->nssid; i ++) {
		if (strncmp(hwksp->ssid[i]->interface, osifname, IFNAMSIZ)==0)
			return hwksp->ssid[i];
	}
	return NULL;
}

/* allocate HHS workspace for <nifs> interfaces/instances */
hhs_wksp_t *
hhs_wksp_alloc_workspace(void)
{
	hhs_wksp_t *hwksp = (hhs_wksp_t *)malloc(sizeof(hhs_wksp_t));

	if (!hwksp)
		return NULL;

	memset(hwksp, 0, sizeof(hhs_wksp_t));

	hwksp->mac_list_size = sizeof(hwksp->mac_list->count) + MAX_SUPPLICANTS * sizeof(struct ether_addr);
	hwksp->mac_list = malloc(hwksp->mac_list_size);

	if (!hwksp->mac_list)
		return NULL;

	HHSDBG("allocated HHS workspace %d bytes\n", sizeof(hhs_wksp_t));
	return hwksp;
}

/* free HHS workspace */
void
hhs_wksp_free_workspace(hhs_wksp_t *hwksp)
{
	int i;
	HHSDBG("free HHS workspace %08x\n", (int)hwksp);
	hhs_wksp_close_radius(hwksp);
	for (i = 0; i < hwksp->nssid; i ++) {
		if (hwksp->ssid[i])
			free(hwksp->ssid[i]);
	}
	if (hwksp->mac_list)
		free(hwksp->mac_list);
	free(hwksp);
}

/* enable HHS workspace */
int
hhs_wksp_enable(hhs_wksp_t *hwksp, int enable, int mode)
{
	int i;
	for (i = 0; i < hwksp->nssid; i ++) {
		hhs_ssid_t *ssid = hwksp->ssid[i];
		if (ssid->mode == mode) {
			hhs_ssid_enable(ssid, enable);
			if (ssid->radius.nas_type && enable)
			{
				hhs_radius_open(hwksp, ssid);
			}
			if (ssid->radius.nas_type && !enable)
			{
				hhs_radius_close(hwksp, ssid);
			}
		}
	}
	return 0;
}

/* init HHS workspace */
int
hhs_wksp_init(hhs_wksp_t *hwksp)
{
	int i, j;
	char wl_prefix[16], comb[32];
	if (nvram_match("hhs_enable", "1"))
	{
		/* Read nvram for all WiFi interfaces */
		for (i = 0; i < MAX_RADIO; i++)
		{
			snprintf(wl_prefix, 16, "wl%d", i);
			if (nvram_match(strcat_r(wl_prefix, "_radio", comb), "1"))
				if (nvram_match(strcat_r(wl_prefix, "_bss_enabled", comb), "1"))
					if (nvram_invmatch(strcat_r(wl_prefix, "_hhs_mode", comb), "1"))
						hhs_wksp_add_ssid(hwksp, wl_prefix);
			for (j = 0; j < MAX_SSID_RADIO - 1; j++)
			{
				snprintf(wl_prefix, 16, "wl%d.%d", i, j);
				if (nvram_match(strcat_r(wl_prefix, "_radio", comb), "1"))
					if (nvram_match(strcat_r(wl_prefix, "_bss_enabled", comb), "1"))
						if (nvram_invmatch(strcat_r(wl_prefix, "_hhs_mode", comb), "1"))
							hhs_wksp_add_ssid(hwksp, wl_prefix);
			}
		}
	}
	return 0;
}

#ifdef BCMDBG
void
dump_rateset(uint8 *rates, uint count)
{
	uint i;
	uint r;
	bool b;

	printf("[ ");
	for (i = 0; i < count; i++)
	{
		r = rates[i] & 0x7f;
		b = rates[i] & 0x80;
		if (r == 0) break;
		printf("%d%s%s ", (r / 2), (r % 2) ? ".5" : "", b ? "(b)" : "");
	}
	printf("]");
}

int
dump_sta_info(sta_info_t *sta, int mac)
{
	int i;
	char eabuf[ETHER_ADDR_STR_LEN];
	printf("\t -- Driver Info --\n");
	if (mac)
	printf("\t mac: %s\n", ether_etoa((unsigned char *)&sta->ea, eabuf));
	printf("\t aid: %d ", WL_STA_AID(sta->aid));
	printf("\n\t rateset ");
	dump_rateset(sta->rateset.rates, sta->rateset.count);
	printf("\n\t idle %d seconds\n", sta->idle);
	printf("\t in network %d seconds\n", sta->in);
	printf("\t state:%s%s%s\n",
		   (sta->flags & WL_STA_AUTHE) ? " AUTHENTICATED" : "",
		   (sta->flags & WL_STA_ASSOC) ? " ASSOCIATED" : "",
		   (sta->flags & WL_STA_AUTHO) ? " AUTHORIZED" : "");

	printf("\t flags 0x%x:%s%s%s%s%s%s%s%s%s%s%s%s%s%s%s\n",
		   sta->flags,
		   (sta->flags & WL_STA_BRCM) ? " BRCM" : "",
		   (sta->flags & WL_STA_WME) ? " WME" : "",
		   (sta->flags & WL_STA_PS) ? " PS" : "",
		   (sta->flags & WL_STA_NONERP) ? " No-ERP" : "",
		   (sta->flags & WL_STA_APSD_BE) ? " APSD_BE" : "",
		   (sta->flags & WL_STA_APSD_BK) ? " APSD_BK" : "",
		   (sta->flags & WL_STA_APSD_VI) ? " APSD_VI" : "",
		   (sta->flags & WL_STA_APSD_VO) ? " APSD_VO" : "",
		   (sta->flags & WL_STA_N_CAP) ? " N_CAP" : "",
		   (sta->flags & WL_STA_VHT_CAP) ? " VHT_CAP" : "",
		   (sta->flags & WL_STA_AMPDU_CAP) ? " AMPDU" : "",
		   (sta->flags & WL_STA_AMSDU_CAP) ? " AMSDU" : "",
		   (sta->flags & WL_STA_MIMO_PS) ? " MIMO-PS" : "",
		   (sta->flags & WL_STA_MIMO_RTS) ? " MIMO-PS-RTS" : "",
		   (sta->flags & WL_STA_RIFS_CAP) ? " RIFS" : "");

	printf("\t HT caps 0x%x:%s%s%s%s%s%s%s%s%s\n",
		   sta->ht_capabilities,
		   (sta->ht_capabilities & WL_STA_CAP_LDPC_CODING) ? " LDPC" : "",
		   (sta->ht_capabilities & WL_STA_CAP_40MHZ) ? " 40MHz" : " ",
		   (sta->ht_capabilities & WL_STA_CAP_GF) ? " GF" : "",
		   (sta->ht_capabilities & WL_STA_CAP_SHORT_GI_20) ? " SGI20" : "",
		   (sta->ht_capabilities & WL_STA_CAP_SHORT_GI_40) ? " SGI40" : "",
		   (sta->ht_capabilities & WL_STA_CAP_TX_STBC) ? " STBC-Tx" : "",
		   (sta->ht_capabilities & WL_STA_CAP_RX_STBC_MASK) ? " STBC-Rx" : "",
		   (sta->ht_capabilities & WL_STA_CAP_DELAYED_BA) ? " D-BlockAck" : "",
		   (sta->ht_capabilities & WL_STA_CAP_40MHZ_INTOLERANT) ? " 40-Intl" : "");

	if (sta->flags & WL_STA_VHT_CAP)
	{
		printf("\t VHT caps 0x%x:%s%s%s%s%s%s%s%s%s%s%s\n",
			   sta->vht_flags,
			   (sta->vht_flags & WL_STA_VHT_LDPCCAP) ? " LDPC" : "",
			   (sta->vht_flags & WL_STA_SGI80) ? " SGI80" : "",
			   (sta->vht_flags & WL_STA_SGI160) ? " SGI160" : "",
			   (sta->vht_flags & WL_STA_VHT_TX_STBCCAP) ? " STBC-Tx" : "",
			   (sta->vht_flags & WL_STA_VHT_RX_STBCCAP) ? " STBC-Rx" : "",
			   (sta->vht_flags & WL_STA_SU_BEAMFORMER) ? " SU-BFR" : "",
			   (sta->vht_flags & WL_STA_SU_BEAMFORMEE) ? " SU-BFE" : "",
			   (sta->vht_flags & WL_STA_MU_BEAMFORMER) ? " MU-BFR" : "",
			   (sta->vht_flags & WL_STA_MU_BEAMFORMEE) ? " MU-BFE" : "",
			   (sta->vht_flags & WL_STA_VHT_TXOP_PS) ? " TXOPPS" : "",
			   (sta->vht_flags & WL_STA_HTC_VHT_CAP) ? " VHT-HTC" : "");
	}

	/* Driver didn't return extended station info */
	if (sta->len < sizeof(sta_info_t)) return 0;

	if (sta->flags & WL_STA_SCBSTATS)
	{
		printf("\t tx data pkts: %d\n", sta->tx_tot_pkts);
		printf("\t tx data bytes: %llu\n", sta->tx_tot_bytes);
		printf("\t tx ucast pkts: %d\n", sta->tx_pkts);
		printf("\t tx ucast bytes: %llu\n", sta->tx_ucast_bytes);
		printf("\t tx mcast/bcast pkts: %d\n", sta->tx_mcast_pkts);
		printf("\t tx mcast/bcast bytes: %llu\n", sta->tx_mcast_bytes);
		printf("\t tx failures: %d\n", sta->tx_failures);
		printf("\t rx data pkts: %d\n", sta->rx_tot_pkts);
		printf("\t rx data bytes: %llu\n", sta->rx_tot_bytes);
		printf("\t rx ucast pkts: %d\n", sta->rx_ucast_pkts);
		printf("\t rx ucast bytes: %llu\n", sta->rx_ucast_bytes);
		printf("\t rx mcast/bcast pkts: %d\n", sta->rx_mcast_pkts);
		printf("\t rx mcast/bcast bytes: %llu\n", sta->rx_mcast_bytes);
		printf("\t rate of last tx pkt: %d kbps\n", sta->tx_rate);
		printf("\t rate of last rx pkt: %d kbps\n", sta->rx_rate);
		printf("\t rx decrypt succeeds: %d\n", sta->rx_decrypt_succeeds);
		printf("\t rx decrypt failures: %d\n", sta->rx_decrypt_failures);
		//printf("\t tx data pkts retried: %d\n", sta->tx_pkts_retried);
		printf("\t tx data pkts retry exhausted: %d\n", (sta->tx_pkts_retry_exhausted));
		for (i = WL_ANT_IDX_1; i < WL_RSSI_ANT_MAX; i++)
		{
			if (i == WL_ANT_IDX_1) printf("\t per antenna rssi of last rx data frame:");
			printf(" %d", sta->rx_lastpkt_rssi[i]);
			if (i == WL_RSSI_ANT_MAX - 1) printf("\n");
		}
		for (i = WL_ANT_IDX_1; i < WL_RSSI_ANT_MAX; i++)
		{
			if (i == WL_ANT_IDX_1) printf("\t per antenna average rssi of rx data frames:");
			printf(" %d", sta->rssi[i]);
			if (i == WL_RSSI_ANT_MAX - 1) printf("\n");
		}
		for (i = WL_ANT_IDX_1; i < WL_RSSI_ANT_MAX; i++)
		{
			if (i == WL_ANT_IDX_1) printf("\t per antenna noise floor:");
			printf(" %d", sta->nf[i]);
			if (i == WL_RSSI_ANT_MAX - 1) printf("\n");
		}
	}
	return  0;
}
#endif

int
dump_hhs_sta(hhs_sta_t *sta)
{
	char eabuf[ETHER_ADDR_STR_LEN];
	printf("\n");
	printf("STATION MAC ADDR: %s\n", ether_etoa((unsigned char *)&sta->ea, eabuf));
	printf("            ssid: %s\n", sta->ssid->ssid);
	printf("            used: %d\n", sta->used);
	printf("           flags: %d\n", sta->flags);
	printf("          status: %d\n", sta->status);
	printf("   last use time: %s", ctime(&sta->last_use));
	/* dhcp_lease_t lease */
	/* Accounting Info */
	//printf("   accounting id: %s\n", sta->acct.id);
	/* Sesion Timer */
	printf("   session timer: %d\n", sta->sess_timer.value);
	/* Idle Timer */
	printf("      idle timer: %d\n", sta->idle_timer.value);
	/* Connection Monitoring */
	printf("      cmon timer: %d\n", sta->cmon.timer.value);
	printf("cmon cur rx rate: %d\n", sta->cmon.cur_rate);
#ifdef BCMDBG
	dump_sta_info(&sta->stainfo, 0);
#endif
	printf("\n---------------------------------------------------------------\n");
	return  0;
}

/* Update STA timers */
void
hhs_sta_update_timer(hhs_sta_t *sta, sta_info_t *stainfo, time_t delta)
{
	memcpy(&sta->stainfo, stainfo, sizeof(sta_info_t));
	sta->idle_timer.value = stainfo->idle;
	sta->sess_timer.value = stainfo->in;
	sta->acct.interim_timer.value += delta;
	sta->cmon.cur_rate = stainfo->rx_rate;

	if ((sta->acct.interim_timer.threshold) &&
	    (sta->acct.interim_timer.value > sta->acct.interim_timer.threshold)) {
		/* Send Radius Accounting Interim Message */
		sta->acct.interim_timer.value = 0;
	}

	if ((sta->idle_timer.threshold) &&
	    (sta->idle_timer.value > sta->idle_timer.threshold)) {
		/* Idle Timer Expired */
		/* Send Radius Accounting Stop Message */
		HHSDBG("Idle Timer Expired\n");
		toss_sta(sta->ssid, sta, DOT11_RC_INACTIVITY, 1);
		radius_forward(RADIUS_ACC_STOP, RADIUS_ACC_TERM_IDLE_TO, sta->ssid, sta);
		if (sta->ssid->mode == MODE_BRIDGE)
			send_remove_cpe_msg_to_cm(sta->ea.octet);
	} else if ((sta->sess_timer.threshold) &&
	    (sta->sess_timer.value > sta->sess_timer.threshold)) {
		/* Session Timer Expired */
		HHSDBG("Session Timer Expired\n");
		/* Send Radius Accounting Stop Message */
		toss_sta(sta->ssid, sta, DOT11_RC_INACTIVITY, 1);
		radius_forward(RADIUS_ACC_STOP, RADIUS_ACC_TERM_SESSION_TO, sta->ssid, sta);
		if (sta->ssid->mode == MODE_BRIDGE)
			send_remove_cpe_msg_to_cm(sta->ea.octet);
	} else if (sta->cmon.min_rate && sta->cmon.timer.threshold) {
		if (sta->cmon.cur_rate < sta->cmon.min_rate) {
			sta->cmon.timer.value += delta;
			if (sta->cmon.timer.value  > sta->cmon.timer.threshold) {
				/* Bad Connection Speed */
				/* Send Radius Accounting Stop Message */
				HHSDBG("Connection Speed Timer Expired\n");
				toss_sta(sta->ssid, sta, DOT11_RC_UNSPECIFIED_QOS, 1);
				radius_forward(RADIUS_ACC_STOP, RADIUS_ACC_TERM_ADMIN_RESET, sta->ssid, sta);
				if (sta->ssid->mode == MODE_BRIDGE)
					send_remove_cpe_msg_to_cm(sta->ea.octet);
			}
		} else {
			sta->cmon.timer.value = 0;
		}
	}
}

/* Update STA session info */
void
hhs_wksp_update_session_info(hhs_wksp_t *hwksp, time_t delta)
{
	int i, j;
	hhs_sta_t *sta;
	char buf[sizeof(sta_info_t)];

	for (i = 0; i < hwksp->nssid; i ++) {
		hhs_ssid_t *ssid = hwksp->ssid[i];
		for (j = 0; j < MAX_SUPPLICANTS; j ++) {
			for (sta = ssid->sta_hashed[j]; sta; sta = sta->next) {
				char *interface = ssid->interface;
				sta_info_t *stainfo = (sta_info_t *)buf;
				strcpy(buf, "sta_info");
				memcpy(buf + strlen(buf) + 1, (unsigned char *)&sta->ea, ETHER_ADDR_LEN);
				if (!wl_ioctl(interface, WLC_GET_VAR, buf, sizeof(buf))) {
					/* Station active - Update */
					if ((stainfo->flags & ssid->stainfo_flags) == ssid->stainfo_flags) {
						hhs_sta_update_timer(sta, stainfo, delta);
						//dump_sta_info(stainfo, 1);
					} else {
						/* Send Radius Accounting Stop Message */
						HHSDBG("STA not AUTHE/ASSOC/AUTHO\n");
						toss_sta(ssid, sta, 0, 0);
						radius_forward(RADIUS_ACC_STOP, RADIUS_ACC_TERM_USER_REQ, ssid, sta);
						if (ssid->mode == MODE_BRIDGE)
							send_remove_cpe_msg_to_cm(sta->ea.octet);
					}
				} else {
					/* Send Radius Accounting Stop Message */
					HHSDBG("STA not in driver list\n");
					toss_sta(ssid, sta, 0, 0);
					radius_forward(RADIUS_ACC_STOP, RADIUS_ACC_TERM_USER_REQ, ssid, sta);
					if (ssid->mode == MODE_BRIDGE)
						send_remove_cpe_msg_to_cm(sta->ea.octet);
				}
			}
		}
	}
}

/* Get List of STAs from driver */
int
get_sta_list(hhs_ssid_t *ssid, struct maclist *mac_list, int mac_list_size)
{
	mac_list->count=MAX_SUPPLICANTS;

	return wl_ioctl(ssid->interface, WLC_GET_ASSOCLIST, mac_list, mac_list_size);
}

/* Update Active STA List */
void
hhs_wksp_update_sta_list(hhs_wksp_t *hwksp)
{
	int i, j;

	for (i = 0; i < hwksp->nssid; i ++) {
		hhs_ssid_t *ssid = hwksp->ssid[i];
		if (!get_sta_list(ssid, hwksp->mac_list, hwksp->mac_list_size)) {
			for (j = 0; j < hwksp->mac_list->count; j ++) {
				hhs_sta_t *hhs_sta = NULL;
				struct ether_addr *ea = &hwksp->mac_list->ea[j];
				hhs_sta = lookup_sta(ssid, ea, SEARCH_ENTER);
				if (!hhs_sta->flags) {
					hhs_sta->flags=1;
				}
			}
		}
	}
}

/* Signal Handler for SIGTERM */
void
terminalsignalhandler(SINT32 signum)
{
	cmsLog_notice("Home Hotspot Service stopped");
	keepLooping = FALSE;
}

/* Signal Handler for SIGUSR1 - for debugging */
void
usr1signalhandler(SINT32 signum)
{
	int i;
	for (i = 0; i < hwksp->nssid; i++)
	{
		dump_ssid(hwksp->ssid[i]);
	}
}

/* Signal Handler for SIGUSR2 - for debugging */
void
usr2signalhandler(SINT32 signum)
{
	int i, j;
	for (i = 0; i < hwksp->nssid; i++) {
		hhs_ssid_t *ssid = hwksp->ssid[i];
		for (j = 0; j < MAX_SUPPLICANTS; j ++) {
			hhs_sta_t *sta;
			for (sta = ssid->sta_hashed[j]; sta; sta = sta->next) {
				dump_hhs_sta(sta);
			}
		}
	}
}

/* Register for CMS events */
static void
register_for_event(int event)
{
	CmsMsgHeader msg;
	CmsRet ret;

	memset(&msg, 0, sizeof(msg));

	msg.type = CMS_MSG_REGISTER_EVENT_INTEREST;
	msg.src = EID_WLHHS;
	msg.dst = EID_SMD;
	msg.flags_request = 1;
	msg.wordData = event;
	ret = cmsMsg_sendAndGetReply(msgHandle, &msg);
	if (ret != CMSRET_SUCCESS)
		cmsLog_error("EVENT_INTEREST for 0x%x failed, ret=%d",  event, ret);
	else
	   cmsLog_debug("EVENT_INTEREST for 0x%x succeeded", event);
}

UBOOL8 isConnectionUp(int type)
{
	CmsMsgHeader msg = EMPTY_MSG_HEADER;
	CmsRet ret;

	msg.type = type;
	msg.src = EID_WLHHS;
	msg.dst = EID_SSK;
	msg.flags_request = 1;

	/*
	 * ssk will reply with TRUE or FALSE for wan connection up.
	 * Need to check for that instead of the usual CMSRET enum.
	 */
	ret = cmsMsg_sendAndGetReply(msgHandle, &msg);

	if (ret == TRUE)
	{
		cmsLog_debug("ssk says WAN Connection is up. ret=%d", ret);
		return TRUE;
	}
	else
	{
		cmsLog_debug("ssk says WAN Connection is not up. ret=%d", ret);
		return FALSE;
	}
}

#define L2OGRE_LOCK_TIMEOUT     (15*MSECS_IN_SEC)

static void
l2ogre_keepalive_enable(int enable)
{
	CmsRet ret = CMSRET_SUCCESS;
	InstanceIdStack iidStack = EMPTY_INSTANCE_ID_STACK;
	_L2OGREObject *greObj = NULL;

	if ((ret = cmsLck_acquireLockWithTimeout(L2OGRE_LOCK_TIMEOUT)) != CMSRET_SUCCESS)
	{
		cmsLog_error("failed to get lock, ret=%d", ret);
		return;
	}

	if ((ret = cmsObj_get(MDMOID_L2OGRE, &iidStack, OGF_NO_VALUE_UPDATE, (void **)&greObj)) != CMSRET_SUCCESS)
	{
		cmsLog_error("Failed to get greObj, ret = %d", ret);
		goto end_unlock;
	}
	if (enable || !(greObj->keepAliveStatus & KEEP_ALIVE_FAIL_BIT))
	{
		greObj->keepAliveEnable = enable;
		ret = cmsObj_set(greObj, &iidStack);
		if (ret != CMSRET_SUCCESS)
		{
			cmsLog_error("Failed to set greObj. ret=%d", ret);
		}
	}
	cmsObj_free((void **)&greObj);

end_unlock:
	cmsLck_releaseLock();
}

/*Check the l2ogre proxy settings and take action*/
void update_radius_proxy()
{

#ifdef DMP_X_BROADCOM_COM_WIFIHOMEHOTSPOT_1
   _Dev2WifiObject *wifiObj = NULL;
   InstanceIdStack iidStack = EMPTY_INSTANCE_ID_STACK;
   CmsRet ret = CMSRET_SUCCESS;

   ret = cmsLck_acquireLockWithTimeout(EROUTER_MDM_LOCK_TIMEOUT);

   if (ret != CMSRET_SUCCESS) {
   cmsLog_error("Could not get lock!\n");
   return;
   }

   ret = cmsObj_get(MDMOID_DEV2_WIFI, &iidStack, 0, (void **) &wifiObj);
   cmsLog_debug("wifiObj->X_BROADCOM_COM_WlHomeHotspotEnable (%d), origif(%d)\n",
      wifiObj->X_BROADCOM_COM_WlHomeHotspotEnable, wifiObj->X_BROADCOM_COM_WlHomeHotspotRadiusOrigIf);

   if(wifiObj->X_BROADCOM_COM_WlHomeHotspotEnable != 1)
   {
     cmsObj_free((void **)&wifiObj);
     cmsLck_releaseLock();
     return;
   }
   #ifdef HOTSPOTRADIUS_PROXY
   if (wifiObj->X_BROADCOM_COM_WlHomeHotspotRadiusOrigIf == 2)
       ret = rut_homeHotspotRadiusStartProxy(wifiObj);
   else
       ret = rut_homeHotspotRadiusStopProxy(wifiObj);
   #endif
      cmsObj_free((void **)&wifiObj);
      cmsLck_releaseLock();
#else
      return;
#endif
}

int main( int argc, char *argv[] )
{
	SINT32 c, logLevelNum;
	SINT32 shmId=UNINITIALIZED_SHM_ID;
	CmsLogLevel logLevel=DEFAULT_LOG_LEVEL;
	fd_set rfds;
	int msg_fd, max_fd;
	int retval;
	struct timeval tv;
	time_t prev_time, curr_time, delta_time;
	CmsRet ret;

	cmsLog_initWithName(EID_WLHHS, argv[0]);
	hwksp = hhs_wksp_alloc_workspace();

	signal(SIGINT, terminalsignalhandler);
	signal(SIGUSR1, usr1signalhandler);
	signal(SIGUSR2, usr2signalhandler);

	while ((c = getopt(argc, argv, "v:m:d:i:")) != -1) {
		switch(c) {
		case 'm':
			shmId = atoi(optarg);
			break;

		case 'v':
			logLevelNum = atoi(optarg);
			if (logLevelNum == 0)
			   logLevel = LOG_LEVEL_ERR;
			else if (logLevelNum == 1)
			   logLevel = LOG_LEVEL_NOTICE;
			else
			   logLevel = LOG_LEVEL_DEBUG;
			cmsLog_setLevel(logLevel);
			break;
		case 'd':
			debug_hhs = atoi(optarg);
			break;
		case 'i':
			manual_inf_selection = TRUE;
			hhs_wksp_add_ssid(hwksp, optarg);
			break;

		default:
			cmsLog_error("bad arguments, exit");
			cmsLog_cleanup();
			exit(-1);
		}
	}

	if ((ret = cmsMsg_initWithFlags(EID_WLHHS, 0, &msgHandle)) != CMSRET_SUCCESS) {
		cmsLog_error("could not initialize msg, ret=%d", ret);
		cmsLog_cleanup();
		exit(-1);
	}

	if (shmId == UNINITIALIZED_SHM_ID) {
		CmsMsgHeader msg = EMPTY_MSG_HEADER;
		msg.src = EID_WLHHS;
		msg.dst = EID_SMD;
		msg.type = CMS_MSG_GET_SHMID;
		msg.flags_request = 1;
		shmId = (SINT32) cmsMsg_sendAndGetReply(msgHandle, &msg);
		cmsLog_debug("got smdId=%d uninit=%d", shmId, UNINITIALIZED_SHM_ID);
	}

	if (shmId == UNINITIALIZED_SHM_ID) {
		cmsLog_error("shmId not set, cannot run!");
		cmsMsg_cleanup(&msgHandle);
		cmsLog_cleanup();
		exit(-1);
	}

	if ((ret = cmsMdm_init(EID_WLHHS, msgHandle, &shmId)) != CMSRET_SUCCESS)
	{
		cmsLog_error("Could not initialize mdm, ret=%d", ret);
		cmsLog_cleanup();
		exit(-1);
	}

	cmsLog_notice(" Home Hotspot Service started");

	time(&prev_time);
	if (!manual_inf_selection)
		hhs_wksp_init(hwksp);

	if (isConnectionUp(CMS_MSG_GET_WAN_CONN_STATUS))
		hhs_wksp_enable(hwksp, 1, MODE_BRIDGE);

#ifdef DMP_X_BROADCOM_COM_L2OGRE_1
	if (isConnectionUp(CMS_MSG_L2OGRE_GET_STATUS))
		hhs_wksp_enable(hwksp, 1, MODE_L2OGRE);
#endif

	cmsMsg_getEventHandle(msgHandle, &msg_fd);

	register_for_event(CMS_MSG_WAN_CONNECTION_UP);
	register_for_event(CMS_MSG_WAN_CONNECTION_DOWN);
	register_for_event(CMS_MSG_WAN6_CONNECTION_UP);
	register_for_event(CMS_MSG_WAN6_CONNECTION_DOWN);
#ifdef DMP_X_BROADCOM_COM_L2OGRE_1
	register_for_event(CMS_MSG_L2OGRE_STATE_CHANGED);
#endif
	while (keepLooping) {
		FD_ZERO(&rfds);
		FD_SET(msg_fd, &rfds);
		max_fd = msg_fd;
		hhs_wksp_select_radius(hwksp, &rfds, &max_fd);

		/* Wait up to MONITOR_INTERVAL_SEC seconds. */
		tv.tv_sec = MONITOR_INTERVAL_SEC;
		tv.tv_usec = 0;
		retval = select(max_fd+1,&rfds,NULL,NULL,&tv);
		if (retval < 0)
		{
			if (errno != EINTR) perror("select()");
			continue;
		}
		else if (retval == 0)
		{
			/* Timeout */
			time(&curr_time);
			delta_time = prev_time - curr_time;
			prev_time = curr_time;

			/* Update Session Timer with delta time */
			hhs_wksp_update_session_info(hwksp, delta_time);

			/* Update Client list */
			hhs_wksp_update_sta_list(hwksp);

			if (hwksp->nactive_sta_gre) {
				if (!hwksp->l2ogre_keepalive_state) {
					/* Start GRE Keep Alive */
					cmsLog_banner("GRE Keep alive Start");
					hwksp->l2ogre_keepalive_state = 1;
					l2ogre_keepalive_enable(1);
				}
			} else {
				/* Stop GRE Keep Alive */
				if (hwksp->l2ogre_keepalive_state) {
					cmsLog_banner("GRE Keep alive Stop");
					hwksp->l2ogre_keepalive_state = 0;
					l2ogre_keepalive_enable(0);
				}
			}
		}

		/* Is there a CMS message received? */
		if (FD_ISSET(msg_fd, &rfds)) {
			CmsMsgHeader *msg;
			CmsRet ret;
			ret = cmsMsg_receiveWithTimeout(msgHandle, &msg, 0);
			if (ret == CMSRET_SUCCESS) {
				switch (msg->type)
				{
				case CMS_MSG_SYSTEM_BOOT:
					break;
				case CMS_MSG_WAN_CONNECTION_UP:
					{
						cmsLog_notice("WAN Connection Up....");

						update_radius_proxy();

						hhs_wksp_enable(hwksp, 1, MODE_BRIDGE);

						break;
					}
				case CMS_MSG_WAN6_CONNECTION_UP:
					{
						cmsLog_notice("WAN6 Connection Up....");
						hhs_wksp_enable(hwksp, 1, MODE_BRIDGE);
						break;
					}
				case CMS_MSG_WAN_CONNECTION_DOWN:
					{
						cmsLog_notice("WAN Connection Down....");

						update_radius_proxy();

						hhs_wksp_enable(hwksp, 0, MODE_BRIDGE);
						hhs_wksp_enable(hwksp, 0, MODE_L2OGRE);
						break;
					}
				case CMS_MSG_WAN6_CONNECTION_DOWN:
					{
						cmsLog_notice("WAN6 Connection Down....");
						hhs_wksp_enable(hwksp, 0, MODE_BRIDGE);
						hhs_wksp_enable(hwksp, 0, MODE_L2OGRE);
						break;
					}
#ifdef DMP_X_BROADCOM_COM_L2OGRE_1
				case CMS_MSG_L2OGRE_STATE_CHANGED:
					{
						cmsLog_notice("GRE tunnel changed state to: %d", msg->wordData);
						if (msg->wordData) hhs_wksp_enable(hwksp, 1, MODE_L2OGRE);
						else hhs_wksp_enable(hwksp, 0, MODE_L2OGRE);
						break;
					}
#endif
				default:
					cmsLog_notice("Rcvd CMS Msg Type %d\n", msg->type);
					break;
				}
				CMSMEM_FREE_BUF_AND_NULL_PTR(msg);
			}
		}

		hhs_wksp_dispatch_radius(hwksp, &rfds);

	}
	cmsMdm_cleanup();
	cmsMsg_cleanup(&msgHandle);
	cmsLog_cleanup();
	hhs_wksp_free_workspace(hwksp);
	return 0;
}

bool hhs_getAddr(struct sockaddr_storage* hhsServer, char *hostBuf, size_t hostLen)
{
	bool ret = FALSE;

	if (!hhsServer)
	{
		cmsLog_debug("%s@%d: hhsServer is NULL\n", __FUNCTION__, __LINE__);
		return ret;
	}

	if ( hhsServer->ss_family == AF_INET )
	{
		if ( inet_ntop(hhsServer->ss_family, &(((struct sockaddr_in *)hhsServer)->sin_addr),
			           hostBuf, hostLen) == NULL )
		{
			cmsLog_debug("%s@%d: hhsServer IPv4 error\n", __FUNCTION__, __LINE__);
			perror("wlmngr_getAddr");
		}
		else
		{
			ret = TRUE;
		}
	}
	else if ( hhsServer->ss_family == AF_INET6 )
	{
		if ( inet_ntop(hhsServer->ss_family, &(((struct sockaddr_in6 *)hhsServer)->sin6_addr),
			           hostBuf, hostLen) == NULL )
		{
			cmsLog_debug("%s@%d: hhsServer IPv6 error\n", __FUNCTION__, __LINE__);
			perror("wlmngr_getAddr");
		}
		else
		{
			ret = TRUE;
		}
	}
	else
	{
		cmsLog_debug("%s@%d: address has no IP family\n",__FUNCTION__, __LINE__);
	}

	return ret;
}

bool hhs_setAddr(struct sockaddr_storage* hhsServer, const char *address, const unsigned short port)
{
	bool ret = FALSE;
	struct addrinfo hint, *res = NULL;
	int gai_ret;
	char portBuf[6] = {0};

	if ( !hhsServer )
	{
		cmsLog_debug("%s@%d: hhsServer is NULL, returning\n", __FUNCTION__, __LINE__);
		return ret;
	}

	if ( !address )
	{
		cmsLog_debug("%s@%d: address is NULL, returning\n", __FUNCTION__, __LINE__);
		return ret;
	}

	memset(&hint, 0, sizeof(hint));
	hint.ai_family = AF_UNSPEC;
	hint.ai_flags  = AI_NUMERICHOST;
	sprintf(portBuf, "%hu", port);

	if ( inet_pton(AF_INET, address, &(((struct sockaddr_in *)hhsServer)->sin_addr)) == 1 )
	{
		if ( port )
		{
			((struct sockaddr_in *)hhsServer)->sin_port = htons(port);
		}
		hhsServer->ss_family = AF_INET;
		ret = TRUE;
	}
	else if ( inet_pton(AF_INET6, address, &(((struct sockaddr_in6 *)hhsServer)->sin6_addr)) == 1 )
	{
		if ( port )
		{
			((struct sockaddr_in6 *)hhsServer)->sin6_port = htons(port);
		}
		hhsServer->ss_family = AF_INET6;
		ret = TRUE;
	}
	else if ( (gai_ret = getaddrinfo(address, portBuf, &hint, &res)) != 0 )
	{
		cmsLog_debug("%s@%d: getaddrinfo failed on address [%s], port [%s], %s\n",
			__FUNCTION__, __LINE__, address, portBuf, gai_strerror(gai_ret) );
	}
	else
	{
		memcpy(hhsServer, res->ai_addr, res->ai_addrlen);
		freeaddrinfo(res);
		ret = TRUE;
	}

	return ret;
}
