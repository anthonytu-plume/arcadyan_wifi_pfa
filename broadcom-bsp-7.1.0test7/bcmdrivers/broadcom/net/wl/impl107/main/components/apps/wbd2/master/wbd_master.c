/*
 * WBD daemon (Linux)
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
 * $Id: wbd_master.c 874372 2026-06-16 06:03:53Z $
 */

#include <signal.h>
#include <getopt.h>
#include "wbd.h"
#include "wbd_shared.h"
#include "wbd_ds.h"
#include "wbd_com.h"
#include "wbd_json_utility.h"
#include "wbd_sock_utility.h"
#include "wbd_master_com_hdlr.h"
#include "wbd_master_control.h"
#include "blanket.h"
#include "ieee1905.h"
#include <common_utils.h>
#include <wlif_utils.h>
#ifdef BCM_APPEVENTD
#include "wbd_appeventd.h"
#include "appeventd_wbd.h"
#endif /* BCM_APPEVENTD */
#include "wbd_master_vndr_brcm.h"

wbd_info_t *g_wbdinfo = NULL;
unsigned int wbd_msglevel = WBD_DEBUG_DEFAULT;
char g_wbd_process_name[BKT_MAX_PROCESS_NAME];

/* Get config params for backhaul BSS */
static void wbd_master_create_fh_bh_configurator_params(char *params, uint32 params_sz);
/* Add confg params to hostapd */
static void wbd_master_hapd_add_fh_bh_configurator_params(wbd_hs_ctrl_t *hs_ctrl, char *params);

/* Values for MAP_NVRAM_MLO. for ex: fh_mlo=0/1/2/3/4 */
#define WBD_MASTER_BSS_INFO_MLO_DISABLED		0	/* Disable MLO on SSID on a band */
#define WBD_MASTER_BSS_INFO_MLO_ENABLED			1	/* Enable MLO on SSID on a band */
#define WBD_MASTER_BSS_INFO_PSEUDO_MLO_ENABLED		2	/* Pseudo MLO on SSID on a band */
#define WBD_MASTER_BSS_INFO_VS_BSS_MLO_ENABLED		3	/* Vendor Specific: Enable MLO (pseudo), Disable EHT */
#define WBD_MASTER_BSS_INFO_VS_BSS_EHT_ENABLED		4	/* Vendor Specific: Enable EHT, Disable MLO */

/* Get Master module info */
wbd_info_t *
wbd_get_ginfo()
{
	return (g_wbdinfo);
}

/* Gets Blanket Master NVRAM settings */
static int
wbd_master_retrieve_blanket_nvram_config(wbd_blanket_master_t *wbd_master)
{
	char *str;
	int ret = WBDE_OK, num = 0;
	uint16 flags = 0;
	WBD_ENTER();

	/* Read bouncing STA CFG */
	str = blanket_nvram_safe_get(WBD_NVRAM_BOUNCE_DETECT);
	if (str) {
		num = sscanf(str, "%d %d %d",
			&wbd_master->bounce_cfg.window, &wbd_master->bounce_cfg.cnt,
			&wbd_master->bounce_cfg.dwell_time);
		if (num != 3) {
			wbd_master->bounce_cfg.window = BSD_BOUNCE_DETECT_WIN;
			wbd_master->bounce_cfg.cnt = BSD_BOUNCE_DETECT_CNT;
			wbd_master->bounce_cfg.dwell_time = BSD_BOUNCE_DETECT_DWELL;
			WBD_WARNING("%s : %s = %s\n",
				wbderrorstr(WBDE_INV_NVVAL), WBD_NVRAM_BOUNCE_DETECT, str);
		}
	}

	/* Read bouncing STA CFG for Backhaul */
	str = blanket_nvram_safe_get(WBD_NVRAM_BOUNCE_DETECT_BH);
	if (str) {
		num = sscanf(str, "%d %d %d",
			&wbd_master->bounce_cfg_bh.window, &wbd_master->bounce_cfg_bh.cnt,
			&wbd_master->bounce_cfg_bh.dwell_time);
		if (num != 3) {
			wbd_master->bounce_cfg_bh.window = WBD_BOUNCE_DETECT_WIN_BH;
			wbd_master->bounce_cfg_bh.cnt = WBD_BOUNCE_DETECT_CNT_BH;
			wbd_master->bounce_cfg_bh.dwell_time = WBD_BOUNCE_DETECT_DWELL_BH;
			WBD_WARNING("%s : %s = %s\n",
				wbderrorstr(WBDE_INV_NVVAL), WBD_NVRAM_BOUNCE_DETECT_BH, str);
		}
	}

	/* Get NVRAM : Number of TBSS retries for STA in backhaul optimization */
	wbd_master->max_bh_opt_try = (uint8)blanket_get_config_val_uint(NULL,
		WBD_NVRAM_BH_OPT_TRY, WBD_BH_OPT_MAX_TRY);

	/* Get NVRAM : Number of backhaul optimization retries allowed upon weak STA processing
	 * failure due to formation of loop
	 */
	wbd_master->max_bh_opt_try_on_weak = (uint8)blanket_get_config_val_uint(NULL,
		WBD_NVRAM_BH_OPT_TRY_ON_WEAK, WBD_BH_OPT_MAX_TRY_ON_WEAK);

	/* If backhaul optimization is enabled, set the flag as enabled */
	if (blanket_get_config_val_int(NULL, WBD_NVRAM_BH_OPT, WBD_DEF_BH_OPT)) {
		wbd_master->flags |= WBD_FLAGS_BKT_BH_OPT_ENABLED;
	} else {
		wbd_master->flags &= ~WBD_FLAGS_BKT_BH_OPT_ENABLED;
	}

	/* Get NVRAM : Master flags */
	flags = blanket_get_config_val_uint(NULL, WBD_NVRAM_MASTER_FLAGS, 0);
	if (flags & WBD_NVRAM_FLAGS_MASTER_DONT_SEND_BCN_QRY) {
		wbd_master->flags |= WBD_FLAGS_BKT_DONT_SEND_BCN_QRY;
	} else {
		wbd_master->flags &= ~WBD_FLAGS_BKT_DONT_SEND_BCN_QRY;
	}
	if (flags & WBD_NVRAM_FLAGS_MASTER_DONT_USE_BCN_RPT) {
		wbd_master->flags |= WBD_FLAGS_BKT_DONT_USE_BCN_RPT;
	} else {
		wbd_master->flags &= ~WBD_FLAGS_BKT_DONT_USE_BCN_RPT;
	}
	if (flags & WBD_NVRAM_FLAGS_MASTER_DONT_UPDATE_MEDIA_INFO) {
		wbd_master->flags |= WBD_FLAGS_BKT_DONT_UPDATE_MEDIA_INFO;
	} else {
		wbd_master->flags &= ~WBD_FLAGS_BKT_DONT_UPDATE_MEDIA_INFO;
	}
	if (flags & WBD_NVRAM_FLAGS_MASTER_DONT_SET_DFS_PREF_CHAN) {
		wbd_master->flags |= WBD_FLAGS_BKT_DONT_SET_DFS_PREF_CHAN;
	} else {
		wbd_master->flags &= ~WBD_FLAGS_BKT_DONT_SET_DFS_PREF_CHAN;
	}
	if (flags & WBD_NVRAM_FLAGS_MASTER_SEND_MCAST_RENEW) {
		wbd_master->flags |= WBD_FLAGS_BKT_SEND_MCAST_RENEW;
	} else {
		wbd_master->flags &= ~WBD_FLAGS_BKT_SEND_MCAST_RENEW;
	}

	/* Independent Channel Scan Reporting is enabled or not */
	if (blanket_get_config_val_int(NULL, NVRAM_MAP_CHSCAN_INDEP_SCAN,
		DEF_MAP_CHSCAN_INDEP_SCAN)) {
		wbd_master->flags |= WBD_FLAGS_BKT_INDEP_CHSCAN_ENAB;
	} else {
		wbd_master->flags &= ~WBD_FLAGS_BKT_INDEP_CHSCAN_ENAB;
	}

	WBD_DEBUG("%s window[%d] cnt[%d] dwell_time[%d] %s window[%d] cnt[%d] dwell_time[%d] "
		"BH OPT Try[%d] Flags[0x%08x]\n",
		WBD_NVRAM_BOUNCE_DETECT, wbd_master->bounce_cfg.window, wbd_master->bounce_cfg.cnt,
		wbd_master->bounce_cfg.dwell_time,
		WBD_NVRAM_BOUNCE_DETECT_BH, wbd_master->bounce_cfg_bh.window,
		wbd_master->bounce_cfg_bh.cnt, wbd_master->bounce_cfg_bh.dwell_time,
		wbd_master->max_bh_opt_try, wbd_master->flags);

	WBD_EXIT();
	return ret;
}

/* Add Ignore MACs to the IEEE1905 controller */
static void
wbd_add_ignore_maclist_to_controller(wbd_info_t *info)
{
	int ret = WBDE_OK, sz = 0, idx = 0;
	wbd_mac_item_t *mac_item = NULL;
	dll_t *mac_item_p;
	unsigned char *macs;

	WBD_ENTER();

	BCM_REFERENCE(ret);

	if (info->wbd_master->ignore_maclist.count <= 0) {
		WBD_INFO("Ignore List is empty\n");
		goto end;
	}

	/* Allocate memory for all the MAC addresses */
	sz = (info->wbd_master->ignore_maclist.count * ETHER_ADDR_LEN);
	macs = (unsigned char*)wbd_malloc(sz, &ret);
	if (!macs) {
		WBD_ERROR("Failed to allocate MAC List of size %d\n", sz);
		goto end;
	}
	/* Traverse Ignore MAC List */
	foreach_glist_item(mac_item_p, info->wbd_master->ignore_maclist) {

		mac_item = (wbd_mac_item_t*)mac_item_p;
		eacopy(&mac_item->mac, &macs[idx]);
		idx += ETHER_ADDR_LEN;
	}

	/* Send all the MACs to the controller */
	ieee1905_add_mac_to_local_steering_disallowed_list(macs,
		info->wbd_master->ignore_maclist.count);

	free(macs);
end:
	WBD_EXIT();
}

/* Got 1905 Encap EAPOL message. Send it to Hostapd */
static void
wbd_ieee1905_encap_1905_eapol_cb(i5_1905_encap_eapol_t *encap_1905_eapol,
	unsigned char *neighbor_al_mac)
{
	wbd_info_t *info = wbd_get_ginfo();
	wbd_eapol_msg_type_t eapol_type;
	WBD_ENTER();

	WBD_INFO("Received 1905 Encap EAPOL Frame from "MACF"\n", ETHERP_TO_MACF(neighbor_al_mac));

	eapol_type = wbd_get_1905_eapol_msg_type(encap_1905_eapol->frame,
		encap_1905_eapol->frame_length);
	if (eapol_type == WBD_EAPOL_MSG_TYPE_M1) {
		WBD_WARNING("Recieved M1 from "MACDBG" at Controller. So, Ignore it.\n",
			MAC2STRDBG(neighbor_al_mac));
		goto end;
	}

	if (wbd_hapd_supp_send_map_eapol(&info->hapd_ctrl_hdl, neighbor_al_mac, encap_1905_eapol)
		!= WBDE_OK) {
	}

end:
	WBD_EXIT();

	return;
}

/* Callback function to process dpp bootstrap uri */
static void
wbd_ieee1905_process_dpp_bootstrap_uri_obj_cb(i5_dm_device_type *device,
	i5_dpp_bootstrap_uri_notification_t *uri_data)
{
	wbd_master_process_dpp_bootstrap_uri_data(device, uri_data);
}

/* Callback function to process dpp bootstrap uri */
static void
wbd_ieee1905_notify_command_cb(uint32 action_id, void *arg)
{
	wbd_info_t *info = wbd_get_ginfo();
	char configurator_params[2 * WBD_MAX_CONFIG_PARAMS_LEN] = {0};

	switch (action_id) {
		case I5_NOTIFY_CMD_BSS_INFO_UPDATE:
		{
			WBD_INFO("IEEE1905 notification for BSS info update\n");
			/* Store backhaul BSS config params which are required for configuring the
			 * backhaul STA
			 */
			wbd_master_create_fh_bh_configurator_params(configurator_params,
				sizeof(configurator_params));
			if (strlen(configurator_params) > 0) {
				wbd_master_hapd_add_fh_bh_configurator_params(&info->hapd_ctrl_hdl,
					configurator_params);
			}
		}
		break;

		default:
			WBD_INFO("Unhandled Notificaiton(%u) from IEEE1905\n", action_id);
			break;
	}
}

/* Master Send NVRAMs to standalone Hostapd/Supplicant & Reload */
int
wbd_master_hapd_supp_send_nvrams_and_reload(wbd_info_t *info)
{
	int ret, cmd_sz = WBD_MAX_BUF_2048, nvval_len = 0;
	char *cmd = NULL, *nvval = NULL;
	WBD_ENTER();

	WBD_INFO("Controller Sending NVRAMs to standalone Hostapd/Supplicant : Start\n");

	cmd = (char *)wbd_malloc(cmd_sz, &ret);
	WBD_ASSERT();

	/* NVRAM Read dpp_connector */
	nvval = blanket_nvram_prefix_safe_get(WBD_HS_MAP_CONTROLLER_PREFIX, NVRAM_DPP_CONNECTOR);
	nvval_len = strlen(nvval);
	if ((nvval_len <= 0) || (nvval_len > (WBD_MAX_BUF_1024 + WBD_MAX_BUF_512))) {
		WBD_WARNING("NVRAM[%s] Not set or Value too long.\n", NVRAM_DPP_CONNECTOR);
		goto set_dpp_csign;
	}

	/* Send dpp_connector to HAPD via control interface */
	snprintf(cmd, cmd_sz, "SET dpp_connector %s", nvval);
	WBD_INFO("Setting DPP connector via control interface\n");
	ret = wbd_send_wpa_ctrl_command(&info->hapd_ctrl_hdl, cmd, strlen(cmd));
	if (ret != WBDE_OK) {
		WBD_ERROR("Failed to set dpp_connector via control interface\n");
	}

set_dpp_csign:
	/* NVRAM Read dpp_csign */
	nvval = blanket_nvram_prefix_safe_get(WBD_HS_MAP_CONTROLLER_PREFIX, NVRAM_DPP_CSIGN);
	nvval_len = strlen(nvval);
	if ((nvval_len <= 0) || (nvval_len > (WBD_MAX_BUF_1024 + WBD_MAX_BUF_512))) {
		WBD_WARNING("NVRAM[%s] Not set or Value too long.\n", NVRAM_DPP_CSIGN);
		goto set_dpp_netaccesskey;
	}

	/* Send dpp_csign to HAPD via control interface */
	snprintf(cmd, cmd_sz, "SET dpp_csign %s", nvval);
	WBD_INFO("Setting DPP csign via control interface\n");
	ret = wbd_send_wpa_ctrl_command(&info->hapd_ctrl_hdl, cmd, strlen(cmd));
	if (ret != WBDE_OK) {
		WBD_ERROR("Failed to set dpp_csign via control interface\n");
	}

set_dpp_netaccesskey:
	/* NVRAM Read dpp_netaccess_key */
	nvval = blanket_nvram_prefix_safe_get(WBD_HS_MAP_CONTROLLER_PREFIX,
		NVRAM_DPP_NETACCESS_KEY);
	nvval_len = strlen(nvval);
	if ((nvval_len <= 0) || (nvval_len > (WBD_MAX_BUF_1024 + WBD_MAX_BUF_512))) {
		WBD_WARNING("NVRAM[%s] Not set or Value too long.\n", NVRAM_DPP_NETACCESS_KEY);
		goto perform_reload;
	}

	/* Send dpp_netaccesskey to HAPD via control interface */
	snprintf(cmd, cmd_sz, "SET dpp_netaccesskey %s", nvval);
	WBD_INFO("Setting DPP netaccess_key via control interface\n");
	ret = wbd_send_wpa_ctrl_command(&info->hapd_ctrl_hdl, cmd, strlen(cmd));
	if (ret != WBDE_OK) {
		WBD_ERROR("Failed to set dpp_netaccesskey via control interface\n");
	}

	WBD_INFO("Controller Sending NVRAMs to standalone Hostapd/Supplicant : Success\n");

perform_reload:
	/* Reload standalone Hostapd/Supplicant post NVRAM update */
	WBD_INFO("Controller Reloading Standalone Hostapd\n");
	ret = wbd_send_wpa_ctrl_command(&info->hapd_ctrl_hdl, "RELOAD", strlen("RELOAD"));
	if (ret != WBDE_OK) {
		WBD_ERROR("Failed to reload hostapd via control interface\n");
	}

	wbd_hapd_supp_set_own_mac_addr(&info->hapd_ctrl_hdl);

	ret = WBDE_OK;
end:
	if (cmd) {
		free(cmd);
	}
	WBD_EXIT();
	return ret;
}

/* Complete the self sign event once NetAccess Key event is received from Hostapd */
static void
wbd_master_self_sign_event_complete(wbd_hs_ctrl_t *hs_ctrl)
{
	/* This is the last event Controller get for self sign. If the netrole = mapController,
	 * Controller should reload its Standalone Hostapd, to be ready for NIP
	 */
	if (hs_ctrl->netrole == WBD_HS_DPP_NETROLE_MAPCONTROLLER) {
		wbd_master_hapd_supp_send_nvrams_and_reload(wbd_get_ginfo());
	}

	hs_ctrl->cur_bss_table = NULL;
	hs_ctrl->netrole = WBD_HS_DPP_NETROLE_NONE;
	hs_ctrl->auth_type = 0;

	/* Decrement the self sign count by one */
	if (hs_ctrl->self_sign_count > 0) {
		hs_ctrl->self_sign_count--;
		WBD_DEBUG("Still %d BSS configs remaining\n", hs_ctrl->self_sign_count);
		/* When the self sign count becomes o, that means we got all the DPP credentials
		 * from Hostapd for all the BSS from Hostapd
		 */
		if (hs_ctrl->self_sign_count == 0) {
			hs_ctrl->flags &= ~WBD_HS_FLAGS_WAIT_CONNECTOR;
			WBD_INFO("All the self signed BSS configs received\n");
		}
	}
}

/* Process the events received on the hostapd/wpa-supplicant control interface */
static void
wbd_master_process_hapd_supp_ctrl_events(wbd_hs_ctrl_t *hs_ctrl)
{
	WBD_ENTER();

	if (hs_ctrl->hs_cmd_type == WBD_HS_CMD_TYPE_UNKNOWN) {
		goto end;
	} else if (hs_ctrl->hs_cmd_type == WBD_HS_CMD_TYPE_EAPOL) {
		wbd_handle_hapd_supp_eapol_frame(hs_ctrl);
	} else if (hs_ctrl->hs_cmd_type == WBD_HS_CMD_TYPE_PTK) {
		wbd_handle_hapd_supp_ptk_gtk(hs_ctrl);
	} else if (hs_ctrl->hs_cmd_type == WBD_HS_CMD_TYPE_GTK) {
		wbd_handle_hapd_supp_ptk_gtk(hs_ctrl);
	} else if ((hs_ctrl->hs_cmd_type == WBD_HS_CMD_TYPE_4WAY_COMPLETE) ||
		(hs_ctrl->hs_cmd_type == WBD_HS_CMD_TYPE_CONNECTED) ||
		(hs_ctrl->hs_cmd_type == WBD_HS_CMD_TYPE_AP_STA_CONNECTED)) {
		wbd_handle_hapd_supp_eapol_complete(hs_ctrl);
	} else if (hs_ctrl->hs_cmd_type == WBD_HS_CMD_TYPE_DISCONNECTED) {
		wbd_handle_hapd_supp_cmd_disconnected(hs_ctrl);
	} else if (hs_ctrl->hs_cmd_type == WBD_HS_CMD_TYPE_ACTION) {
		wbd_handle_hapd_supp_action_frame(hs_ctrl);
	} else if (hs_ctrl->hs_cmd_type == WBD_HS_CMD_TYPE_DPP_CONFOBJ_NETROLE) {
		wbd_handle_dpp_conf_obj_netrole(hs_ctrl);
	} else if (hs_ctrl->hs_cmd_type == WBD_HS_CMD_TYPE_DPP_CONFOBJ_SSID) {
		wbd_handle_conf_object_ssid(hs_ctrl);
	} else if (hs_ctrl->hs_cmd_type == WBD_HS_CMD_TYPE_DPP_CONNECTOR) {
		wbd_handle_dpp_connector_object(hs_ctrl);
	} else if (hs_ctrl->hs_cmd_type == WBD_HS_CMD_TYPE_DPP_C_SIGN_KEY) {
		wbd_handle_dpp_csign_object(hs_ctrl);
	} else if (hs_ctrl->hs_cmd_type == WBD_HS_CMD_TYPE_DPP_NET_ACCESS_KEY) {
		wbd_handle_dpp_netaccess_key_object(hs_ctrl);
		wbd_master_self_sign_event_complete(hs_ctrl);
	} else if (hs_ctrl->hs_cmd_type == WBD_HS_CMD_TYPE_DPP_CONFOBJ_AKM) {
		wbd_handle_conf_object_akm(hs_ctrl);
	}
end:
	WBD_EXIT();
}

/* Create config params which will be sent to Hostapd while issuing DPP_CONFIGURATOR_SIGN command */
static void
wbd_master_hapd_create_configurator_params(char *prefix, char *params, int params_len)
{
	char *cptr = NULL;
	char ssid_hex[(2 * IEEE1905_MAX_SSID_LEN) + 1] = {0};
	char pass_hex[(2 * IEEE1905_MAX_KEY_LEN) + 1] = {0};
	char dpp_conf[WBD_MAX_BUF_128];

	cptr = blanket_nvram_prefix_safe_get(prefix, NVRAM_SSID);
	wl_ascii_str_to_hex_str(cptr, strlen(cptr) + 1, ssid_hex, sizeof(ssid_hex));
	WBD_DEBUG("ssid_hex %s\n", ssid_hex);

	cptr = blanket_nvram_prefix_safe_get(prefix, NVRAM_WPA_PSK);
	wl_ascii_str_to_hex_str(cptr, strlen(cptr) + 1, pass_hex, sizeof(pass_hex));

	cptr = blanket_nvram_prefix_safe_get(prefix, NVRAM_AKM);

	akms_to_dpp_conf(cptr, dpp_conf);

	/* If AKM is DPP, no need to set passphrase */
	if (!strcmp(cptr, "dpp")) {
		snprintf(params, params_len, "%s ssid=%s ", dpp_conf, ssid_hex);
	} else {
		snprintf(params, params_len, "%s ssid=%s pass=%s ", dpp_conf, ssid_hex, pass_hex);
	}
	WBD_INFO("config params %s\n", params);
}

/* Self sign the BSS */
static int
wbd_master_hapd_self_configurator(wbd_hs_ctrl_t *hs_ctrl, char *netrole_str, char *params)
{
	char cmd[WBD_MAX_BUF_1024 * 2] = {0};
	int ret = -1;

	snprintf(cmd, sizeof(cmd), "DPP_CONFIGURATOR_SIGN conf=%s%s configurator=1",
		netrole_str, params);
	WBD_INFO("cmd %s\n", cmd);
	ret = wbd_send_wpa_ctrl_command(hs_ctrl, cmd, strlen(cmd));
	WBD_ASSERT_MSG("%s: %s\n", wbderrorstr(ret), cmd);
end:
	return ret;
}

/* Add confgigurator in hostapd */
static void
wbd_master_hapd_add_configurator(wbd_hs_ctrl_t *hs_ctrl, char *dpp_priv_key)
{
	char cmd[WBD_MAX_BUF_1024 * 2] = {0};

	snprintf(cmd, sizeof(cmd), "DPP_CONFIGURATOR_ADD key=%s", dpp_priv_key);
	WBD_INFO("cmd %s\n", cmd);
	wbd_send_wpa_ctrl_command(hs_ctrl, cmd, strlen(cmd));
}

/* Add confg params to hostapd */
static void
wbd_master_hapd_add_fh_bh_configurator_params(wbd_hs_ctrl_t *hs_ctrl, char *params)
{
	char cmd[WBD_MAX_BUF_1024 * 2] = {0};

	snprintf(cmd, sizeof(cmd), "SET dpp_configurator_params \" %s configurator=1\"",
		params);
	WBD_INFO("cmd %s\n", cmd);
	wbd_send_wpa_ctrl_command(hs_ctrl, cmd, strlen(cmd));
}

/* Get config params for backhaul BSS */
static void
wbd_master_create_fh_bh_configurator_params(char *params, uint32 params_sz)
{
	char *nvval, *next = NULL, name[NVRAM_MAX_VALUE_LEN], prefix[WBD_MAX_BUF_512];
	uint8 map_flag;
	bool bh_done = FALSE, fh_done = FALSE;
	char bh_configurator_params[WBD_MAX_CONFIG_PARAMS_LEN] = {0};	/* BackhaulBSS DPP config params */
	char fh_configurator_params[WBD_MAX_CONFIG_PARAMS_LEN] = {0};	/* Fronthaul DPP config params */
	WBD_ENTER();

	nvval = blanket_nvram_safe_get(NVRAM_MAP_BSS_NAMES);
	if (strlen(nvval) <= 0) {
		WBD_WARNING("NVRAM[%s] Not set. Cannot read BSS details\n", NVRAM_MAP_BSS_NAMES);
		goto end;
	}

	/* For each bss info names */
	foreach(name, nvval, next) {
		snprintf(prefix, sizeof(prefix), "%s_", name);

		map_flag = (uint8)blanket_get_config_val_uint(prefix, NVRAM_MAP, 0);

		if (I5_IS_BSS_GUEST(map_flag)) {
			continue;
		}

		/* Cretae configurator params for backhual STAs */
		if (!bh_done && I5_IS_BSS_BACKHAUL(map_flag)) {
			wbd_master_hapd_create_configurator_params(prefix, bh_configurator_params,
				sizeof(bh_configurator_params));
			bh_done = TRUE;
		}

		/* Cretae configurator params for fronthaul clients */
		if (!fh_done && I5_IS_BSS_FRONTHAUL(map_flag)) {
			wbd_master_hapd_create_configurator_params(prefix, fh_configurator_params,
				sizeof(fh_configurator_params));
			fh_done = TRUE;
		}

		if (fh_done && bh_done) {
			break;
		}
	}

	/* Add fronthaul configurator params */
	if (strlen(fh_configurator_params) > 0) {
		snprintf(params + strlen(params), params_sz - 1, "conf=sta%s @CONF-OBJ-SEP@ ",
				fh_configurator_params);
	} else {
		WBD_ERROR("No Fronthaul configurator params\n");
	}

	/* Add backhaul configurator params */
	if (strlen(bh_configurator_params) > 0) {
		snprintf(params + strlen(params), params_sz - 1, "conf=map%s",
				bh_configurator_params);
	} else {
		WBD_ERROR("No Backhaul configurator params\n");
	}

end:
	WBD_EXIT();
}

/* Self sign the BSS for a neighbor */
static int
wbd_master_self_sign_bss_names(wbd_hs_ctrl_t *hs_ctrl, unsigned char *neighbor_al_mac,
	char *pub_key)
{
	int is_signed = 0, ret_signed = -1;
	char *nvval, *next = NULL, name[NVRAM_MAX_VALUE_LEN], prefix[WBD_MAX_BUF_512];
	char params[WBD_MAX_BUF_1024 + WBD_MAX_BUF_128] = {0}, conf_params[WBD_MAX_BUF_512] = {0};
	char *cptr = NULL;
	uint8 map_flag;

	/* Get MAP BSS names */
	nvval = blanket_nvram_safe_get(NVRAM_MAP_BSS_NAMES);
	if (strlen(nvval) <= 0) {
		WBD_WARNING("NVRAM[%s] Not set. Cannot read BSS details\n",
		NVRAM_MAP_BSS_NAMES);
		goto end;
	}

	/* For each bss info names */
	foreach(name, nvval, next) {
		snprintf(prefix, sizeof(prefix), "%s_", name);

		/* Continue only if the AKM has DPP */
		cptr = blanket_nvram_prefix_safe_get(prefix, NVRAM_AKM);
		if (!find_in_list(cptr, "dpp")) {
			continue;
		}

		/* Continue only if the DPP credentials are not set */
		if (wbd_hapd_is_dpp_nvrams_set(prefix, neighbor_al_mac)) {
			continue;
		}

		/* Create the config params of the BSS */
		wbd_master_hapd_create_configurator_params(prefix, conf_params,
			sizeof(conf_params));
		snprintf(params, sizeof(params), "%s pubkey=%s", conf_params, pub_key);
		WBD_INFO("Params with public key %s\n", params);

		/* Self sign */
		map_flag = (uint8)blanket_get_config_val_uint(prefix, NVRAM_MAP, 0);
		ret_signed = wbd_master_hapd_self_configurator(hs_ctrl,
			(I5_IS_BSS_BACKHAUL(map_flag) ? "mapbh" : "ap"), params);
		if (ret_signed != WBDE_OK) {
			continue;
		}
		is_signed = 1;
		/* Increment the self sign counter */
		hs_ctrl->self_sign_count++;
	}

	/* If it is signed, store the AL MAC address to derive teh NVRAM name for storing the
	 * DPP connector
	 */
	if (is_signed) {
		eacopy(neighbor_al_mac, hs_ctrl->pub_key_al_mac);
		hs_ctrl->flags |= WBD_HS_FLAGS_WAIT_CONNECTOR;
	}

end:
	WBD_EXIT();
	return is_signed;
}

/* Initialize the configurator in hostapd */
static void
wbd_master_configurator_init(wbd_hs_ctrl_t *hs_ctrl)
{
	char *nvval, map_dpp_qrcode[WBD_HAPD_SUPP_MAX_REPLY_LEN];
	char configurator_params[2 * WBD_MAX_CONFIG_PARAMS_LEN] = {0};

	/* Get the private key to start the configurator */
	nvval = blanket_nvram_safe_get(NVRAM_MAP_DPP_PRIV_KEY);
	wbd_master_hapd_add_configurator(hs_ctrl, nvval);

	/* If the DPP credentials are not there for 1905 security of controller, ask for it */
	if (!wbd_hapd_is_dpp_nvrams_set(WBD_HS_MAP_CONTROLLER_PREFIX, NULL)) {
		wbd_master_hapd_self_configurator(hs_ctrl, "map", "Controller");
	}

	/* Generate QR Code using DPP Private Key & Fetch DPP QR Code URI */
	wbd_hapd_supp_bootstrap_gen_and_get_uri(hs_ctrl,
		map_dpp_qrcode, sizeof(map_dpp_qrcode));

	/* Master Set Local Agent's Bootstrap Info */
	if (strlen(map_dpp_qrcode) > 0) {
		WBD_INFO("Setting Local Agent's bootstrap info[%s]\n", map_dpp_qrcode);
		wbd_master_set_enrollee_dppbootstrap_info(map_dpp_qrcode, NULL, 0);
	}

	/* Store backhaul BSS config params which are required for configuring the backhaul STA */
	wbd_master_create_fh_bh_configurator_params(configurator_params,
		sizeof(configurator_params));
	if (strlen(configurator_params) > 0) {
		wbd_master_hapd_add_fh_bh_configurator_params(hs_ctrl, configurator_params);
	}

	WBD_EXIT();
}

/* Initialize hostapd/wpa-supplicant */
static int
wbd_master_init_hostapd_supp(wbd_info_t *info)
{
	int ret = WBDE_OK;
	wbd_hs_ctrl_t *hapd_ctrl_hdl;
	char cmd[WBD_MAX_BUF_512] = {0};
	WBD_ENTER();

	if (!WBD_IS_DPP_ENABLED(info->flags)) {
		WBD_WARNING("DPP is not enabled\n");
		goto end;
	}

	/* Kill the Hostapd instance if it is already running and remove the control interface */
	ret = wbd_kill_hostapd_supp("hostapd", WBD_CTRL_HOSTAPD_FILE,
		WBD_HAPD_CONTROLLER_CTRL_IFACE);
	WBD_ASSERT();

	/* Create Hostapd Config file */
	ret = wbd_hapd_create_config_file(MAP_MODE_FLAG_CONTROLLER, WBD_CTRL_HOSTAPD_FILE,
		WBD_HAPD_CONTROLLER_CTRL_IFACE);
	WBD_ASSERT();

	/* Start Hostapd */
	if (atoi(blanket_nvram_safe_get(MAP_NVRAM_CTRL_HAPD_DBG))) {
		snprintf(cmd, sizeof(cmd), "hostapd -dddtK %s &", WBD_CTRL_HOSTAPD_FILE);
	} else {
		snprintf(cmd, sizeof(cmd), "hostapd -B %s &", WBD_CTRL_HOSTAPD_FILE);
	}
	WBD_INFO("%s\n", cmd);
	system(cmd);

	/* Give 2 seconds for Hostapd and Supplicant to start */
	sleep(2);

	hapd_ctrl_hdl = &info->hapd_ctrl_hdl;
	hapd_ctrl_hdl->flags |= WBD_HS_FLAGS_HAPD;

	/* Create Hostapd WPA Control Handle */
	snprintf(hapd_ctrl_hdl->wpa_ctrl_dir, sizeof(hapd_ctrl_hdl->wpa_ctrl_dir),
		"%s/%s/map", WBD_HAPD_SUPP_CTRL_DIR, WBD_HAPD_CONTROLLER_CTRL_IFACE);

	WBD_INFO("Hostapd WPA Control Directory %s\n", hapd_ctrl_hdl->wpa_ctrl_dir);

	ret = wbd_create_wpa_control_handle(info, hapd_ctrl_hdl,
		wbd_process_hapd_supp_ctrl_evt_fd_cb);
	WBD_ASSERT();
	hapd_ctrl_hdl->hs_ctrl_events_handler = wbd_master_process_hapd_supp_ctrl_events;

	wbd_master_configurator_init(hapd_ctrl_hdl);

	/* Inform hostapd to create TCP server to recieve DPP TCP Messages */
	wbd_hapd_supp_start_stop_controller(TRUE, hapd_ctrl_hdl,
		info->hostapd_dpp_ctrl_tcp_port, "configurator");

	/* Timer to add predefined bootstrap info from nvram to controller */
	ret = wbd_add_timers(info->hdl, info, WBD_SEC_MICROSEC(WBD_TM_ADD_DPP_BOOTSTRAP),
		wbd_master_bootstrap_info_add_timer_cb, 0);
	if (ret != WBDE_OK) {
		WBD_WARNING("Timeout[%d] Failed to create bootstrap info add timer: %d\n",
			WBD_TM_ADD_DPP_BOOTSTRAP, ret);
		goto end;
	}

end:
	WBD_EXIT();
	return ret;
}

/* Initialize the Master module */
static int
wbd_init_master(wbd_info_t *info, bool reload)
{
	int ret = WBDE_OK;
	WBD_ENTER();

	if (reload) {
		goto skipalloc;
	}

	/* Try to open the server FD for CLI */
	info->cli_server_fd = wbd_try_open_server_fd(EAPD_WKSP_WBD_TCP_MASTERCLI_PORT, &ret);
	WBD_ASSERT_MSG("Failed to create server socket at port (0x%x) for CLI. Err=%d (%s)\n",
		EAPD_WKSP_WBD_TCP_MASTERCLI_PORT, ret, wbderrorstr(ret));

	/* Initialize the communication module for slave */
	ret = wbd_init_master_com_handle(info);
	WBD_ASSERT_MSG("wbd_init_master_com_handle failed: %d (%s)\n", ret, wbderrorstr(ret));

	/* Reset backhaul optimization complete flag */
	blanket_nvram_prefix_set(NULL, WBD_NVRAM_BH_OPT_COMPLETE, "0");

	/* Get the igonred MAClist from NVRAM */
	ret = wbd_retrieve_maclist_from_nvram(WBD_NVRAM_IGNR_MACLST,
		&info->wbd_master->ignore_maclist);

	/* Add Ignore MACs to the IEEE1905 controller */
	wbd_add_ignore_maclist_to_controller(info);

	ret = wbd_add_timers(info->hdl, info, WBD_SEC_MICROSEC(info->max.tm_probe),
		wbd_ds_timeout_prbsta, 1);

skipalloc:
	/* Gets Blanket Master NVRAM settings */
	wbd_master_retrieve_blanket_nvram_config(info->wbd_master);

	/* Create the List of NVRAMs and values for All Fronthaul map_bss_names */
	wbd_master_read_fh_ssid_nvrams(&info->wbd_master->fh_cmd);

end:
	WBD_EXIT();
	return ret;
}

/* Exit the Master module */
static void
wbd_exit_master(wbd_info_t *info)
{
	int ret = WBDE_OK;
	WBD_ENTER();

	BCM_REFERENCE(ret);

	ieee1905_deinit();

	/* Reset backhaul optimization complete flag */
	blanket_nvram_prefix_set(NULL, WBD_NVRAM_BH_OPT_COMPLETE, "0");

	WBD_ASSERT_ARG(info, WBDE_INV_ARG);

	wbd_ds_blanket_master_cleanup(info);
	wbd_com_deinit(info->com_cli_hdl);
	wbd_com_deinit(info->com_serv_hdl);
	wbd_info_cleanup(info);
	g_wbdinfo = NULL;

end:
	WBD_EXIT();
}

/* Signal handler to display tty output. */
void
wbd_master_tty_hdlr(int sig)
{
	BCM_REFERENCE(sig);

	wbd_tty_hdlr(WBD_MASTER_FILE_TTY);
}

/* Signal handler. It will stop the scheduler.
 * This causes a return from the scheduler in the main loop, which will
 * cleanup up any resources from the application and exit.
 */
void
wbd_signal_hdlr(int sig)
{
	WBD_ERROR("Signal : %d WBD Master going to shutdown\n", sig);
	bcm_usched_stop(g_wbdinfo->hdl);
}

/* Initialize the FBT NVRAMs for a map BSS name */
static uint32
wbd_uap_init_fbt_nvram_config(char *prefix, ieee1905_fbt_info_type *in_fbt_info,
	ieee1905_fbt_info_type *out_fbt_info, int *out_fbt_enab)
{
	char *nvval = NULL;
	char strnvval[WBD_MAX_BUF_256] = {0};
	char new_value[WBD_MAX_BUF_256] = {0};
	char data[WBD_MAX_BUF_256];
	int fbt = 0, fbt_overds;
	uint32 rc_flags = 0;

	WBD_INFO("Prefix[%s]\n", prefix);

	bzero(data, sizeof(data));

	/* [1] If wbd_fbt NVRAM is not defined. Enable the FBT by setting the wbd_fbt */
	if (!wbd_is_fbt_possible(prefix)) {
		WBD_INFO("Prefix[%s] FBT is not possible\n", prefix);
		goto end;
	}

	fbt = blanket_get_config_val_int(prefix, WBD_NVRAM_FBT, WBD_FBT_NOT_DEFINED);
	if (fbt == WBD_FBT_NOT_DEFINED) {
		WBD_INFO("Prefix[%s]\n Enabling FBT...", prefix);
		fbt = wbd_enable_fbt(prefix);
		rc_flags |= WBD_FLG_NV_COMMIT;
	}

	/* If wbd_fbt is disabled, no need to continue further */
	if (fbt <= 0) {
		WBD_INFO("Prefix[%s] WBD_FBT[%d] is disabled\n", prefix, fbt);
		wbd_unset_self_fbt_nvrams(prefix);
		goto end;
	}

	/* [6] Get MDID from NVRAM, if not present generate the mdid, If Passed Re-use */
	if (in_fbt_info) {
		out_fbt_info->mdid = in_fbt_info->mdid;
	} else {
		out_fbt_info->mdid = wbd_get_mdid(prefix);
	}
	bzero(new_value, sizeof(new_value));
	snprintf(new_value, sizeof(new_value), "%d", out_fbt_info->mdid);
	rc_flags |= blanket_nvram_prefix_match_set(prefix, NVRAM_FBT_MDID, new_value, FALSE);

	/* [7] If FBT OVERDS NVRAM is not defined. set it to default, If Passed Re-use */
	if (in_fbt_info) {
		out_fbt_info->ft_cap_policy = in_fbt_info->ft_cap_policy;
		bzero(new_value, sizeof(new_value));
		snprintf(new_value, sizeof(new_value), "%d",
			((out_fbt_info->ft_cap_policy & FBT_MDID_CAP_OVERDS) ? 1 : 0));
		rc_flags |= blanket_nvram_prefix_match_set(prefix, NVRAM_FBT_OVERDS,
			new_value, FALSE);
	} else {
		nvval = nvram_get(strcat_r_s(prefix, NVRAM_FBT_OVERDS, data, sizeof(data)));
		if (!nvval) {
			bzero(strnvval, sizeof(strnvval));
			snprintf(strnvval, sizeof(strnvval), "%d", WBD_FBT_DEF_OVERDS);
			blanket_nvram_prefix_set(prefix, NVRAM_FBT_OVERDS, strnvval);
			rc_flags |= WBD_FLG_NV_COMMIT;
			fbt_overds = WBD_FBT_DEF_OVERDS;
		} else {
			fbt_overds = (int)strtol(nvval, NULL, 0);
		}

		if (fbt_overds) {
			out_fbt_info->ft_cap_policy |= FBT_MDID_CAP_OVERDS;
		} else {
			out_fbt_info->ft_cap_policy &= ~FBT_MDID_CAP_OVERDS;
		}
	}

	/* [8] Read fbt reassoc time NVRAM and set default, If Passed Re-use */
	if (in_fbt_info) {
		out_fbt_info->tie_reassoc_interval = in_fbt_info->tie_reassoc_interval;
		bzero(new_value, sizeof(new_value));
		snprintf(new_value, sizeof(new_value), "%u", out_fbt_info->tie_reassoc_interval);
		rc_flags |= blanket_nvram_prefix_match_set(prefix, NVRAM_FBT_REASSOC_TIME,
			new_value, FALSE);
	} else {
		nvval = nvram_get(strcat_r_s(prefix, NVRAM_FBT_REASSOC_TIME, data, sizeof(data)));
		if (!nvval) {
			bzero(strnvval, sizeof(strnvval));
			snprintf(strnvval, sizeof(strnvval), "%d", WBD_FBT_DEF_REASSOC_TIME);
			blanket_nvram_prefix_set(prefix, NVRAM_FBT_REASSOC_TIME, strnvval);
			rc_flags |= WBD_FLG_NV_COMMIT;
			out_fbt_info->tie_reassoc_interval = WBD_FBT_DEF_REASSOC_TIME;
		} else {
			out_fbt_info->tie_reassoc_interval = (unsigned int)strtoul(nvval, NULL, 0);
		}
	}

end:
	if (out_fbt_enab) {
		*out_fbt_enab = fbt;
	}
	return rc_flags;

}

/* Add bssinfo table in controller */
static void
wbd_master_add_bssinfo_to_controller(bool reload)
{
	ieee1905_client_bssinfo_type bss;
	char prefix[IFNAMSIZ+2] = {0};
	char *nvval = NULL;
	char bss_info_names[NVRAM_MAX_VALUE_LEN] = {0};
	char bss_name[IFNAMSIZ] = {0}, akm[WBD_MAX_BUF_32];
	char *next_name, *next_akm;
	uint8 bkt_id = 0;
	int fbt = 0, mlo;
	uint32 rc_flags = 0;

	/* If reload, remove the previously added BSS info details */
	if (reload) {
		ieee1905_cleanup_controller_bss_info_table();
	}

	/* Read and update bss info for each bss name provided */
	WBDSTRNCPY(bss_info_names, blanket_nvram_safe_get(NVRAM_MAP_BSS_NAMES),
		sizeof(bss_info_names));

	foreach(bss_name, bss_info_names, next_name) {

		bzero(&bss, sizeof(bss));

		snprintf(bss.bss_name, sizeof(bss.bss_name), "%s", bss_name);
		sprintf(prefix, "%s_", bss_name);
		bss.band_flag = (uint8)blanket_get_config_val_uint(prefix, NVRAM_BAND_FLAG,
			WBD_BAND_LAN_INVALID);

		nvval = blanket_nvram_prefix_safe_get(prefix, NVRAM_SSID);
		strlcpy((char *)bss.ssid.SSID, nvval, sizeof(bss.ssid.SSID));
		bss.ssid.SSID_len = strlen((char *)bss.ssid.SSID);

		nvval = blanket_nvram_prefix_safe_get(prefix, NVRAM_AKM);
		foreach(akm, nvval, next_akm) {
			if (!strcmp(akm, "wpa2")) {
				bss.AuthType |= IEEE1905_AUTH_WPA2;
			} else if (!strcmp(akm, "wpa")) {
				bss.AuthType |= IEEE1905_AUTH_WPA;
			} else if (!strcmp(akm, "shared")) {
				bss.AuthType |= IEEE1905_AUTH_SHARED;
			} else if (!strcmp(akm, "psk")) {
				bss.AuthType |= IEEE1905_AUTH_WPAPSK;
			} else if (!strcmp(akm, "psk2")) {
				bss.AuthType |= IEEE1905_AUTH_WPA2PSK;
			} else if (!strcmp(akm, "sae")) {
				bss.AuthType |= IEEE1905_AUTH_SAE;
			} else if (!strcmp(akm, "dpp")) {
				bss.AuthType |= IEEE1905_AUTH_DPP;
			} else if (!strcmp(akm, "sae-ext")) {
				bss.AuthType |= IEEE1905_AUTH_SAE_EXT;
			}
		}

		/* Set to open if none of the above is set */
		if (bss.AuthType == 0) {
			bss.AuthType = IEEE1905_AUTH_OPEN;
		}

		bss.EncryptType = IEEE1905_ENCR_NONE;
		nvval = blanket_nvram_prefix_safe_get(prefix, NVRAM_CRYPTO);
		if (!strcmp(nvval, "wep")) {
			bss.EncryptType = IEEE1905_ENCR_WEP;
		} else if (!strcmp(nvval, "tkip")) {
			bss.EncryptType = IEEE1905_ENCR_TKIP;
		} else if (!strcmp(nvval, "aes")) {
			bss.EncryptType = IEEE1905_ENCR_AES;
		} else if (!strcmp(nvval, "tkip+aes")) {
			bss.EncryptType = IEEE1905_ENCR_TKIP | IEEE1905_ENCR_AES;
		} else if (!strcmp(nvval, "gcmp256")) {
			bss.EncryptType = IEEE1905_ENCR_GCMP256;
		} else if (!strcmp(nvval, "aes+gcmp256") || !strcmp(nvval, "gcmp256+aes")) {
			bss.EncryptType = IEEE1905_ENCR_GCMP256 | IEEE1905_ENCR_AES;
		}

		nvval = blanket_nvram_prefix_safe_get(prefix, NVRAM_WPA_PSK);
		bss.NetworkKey.key_len = strlen(nvval);
		snprintf((char*)bss.NetworkKey.key, sizeof(bss.NetworkKey.key), "%s", nvval);

		bss.map_flag = (uint8)blanket_get_config_val_uint(prefix, NVRAM_MAP, 0);

		nvval = blanket_nvram_prefix_safe_get(prefix, NVRAM_CLOSED);
		if (strcmp(nvval, "1") == 0)
			bss.Closed = 1;
		/* If it is dedicated backhaul and the closed NVRAM is not defined then by
		 * default set it to closed
		 */
		if (I5_IS_BSS_BACKHAUL(bss.map_flag) && !I5_IS_BSS_FRONTHAUL(bss.map_flag) &&
			(nvval[0] == '\0')) {
			bss.Closed = 1;
		}

		nvval = blanket_nvram_prefix_safe_get(prefix, NVRAM_ISOLATE);
		if (strcmp(nvval, "1") == 0)
			bss.isolate = 1;

		nvval = blanket_nvram_prefix_safe_get(prefix, NVRAM_BSS_ENABLED);
		if (strcmp(nvval, "0") == 0) {
			bss.disabled = 1;
		}

		/* Check MAP_NVRAM_STEER,if zero set MAP BSS config support to disable steering */
		if (!blanket_get_config_val_int(prefix, MAP_NVRAM_STEER,
			WBD_DEF_BSS_CONFIG_STEER)) {
			bss.flags |= MAP_BSSINFO_CONFIG_STEER_DISABLED;
		}

		/* Check MAP_NVRAM_MLO, if set to zero disable MLO on this MAP BSS. If set to 2
		 * then make it as pseudo MLO.
		 * Note: If the band_flag contains only one band for a particular SSID, then also
		 * by default withoout mlo NVRAM, it acts as pseudo MLO
		 */
		mlo = blanket_get_config_val_int(prefix, MAP_NVRAM_MLO, WBD_DEF_MAP_MLO);
		if (mlo == WBD_MASTER_BSS_INFO_MLO_DISABLED) {
			/* Does not send Agent AP MLD configuration.
			 * In the agent, bss_mlo_mode and eht_bssehtmode NVRAMs will be 0.
			 * That means ML IE and EHT IE will not be there.
			 */
			bss.flags |= MAP_BSSINFO_MLO_DISABLED;
		} else if (mlo == WBD_MASTER_BSS_INFO_PSEUDO_MLO_ENABLED) {
			/* Send Agent AP MLD configuration. FH ssid will have multiple RUIDs to
			 * indicate it is a regular MLO
			 */
			bss.flags |= MAP_BSSINFO_PSEUDO_MLO;
		} else if (mlo == WBD_MASTER_BSS_INFO_VS_BSS_MLO_ENABLED) {
			/* Does not send Agent AP MLD configuration.
			 * In the agent, bss_mlo_mode NVRAM will be 1 but
			 * eht_bssehtmode NVRAM will be 0.
			 * That means ML IE will be there but not EHT IE.
			 */
			bss.flags |= MAP_BSSINFO_MLO_DISABLED;
			bss.flags |= MAP_BSSINFO_VS_BSS_MLO_ENABLED;
		} else if (mlo == WBD_MASTER_BSS_INFO_VS_BSS_EHT_ENABLED) {
			/* Does not send Agent AP MLD configuration.
			 * In the agent, bss_mlo_mode NVRAM will be 0 but
			 * eht_bssehtmode NVRAM will be 1.
			 * That means ML IE will not be there but EHT IE will be there.
			 */
			bss.flags |= MAP_BSSINFO_MLO_DISABLED;
			bss.flags |= MAP_BSSINFO_VS_BSS_EHT_ENABLED;
		}

		/* Check NVRAM_MRSNO, if set, enable MRSNO on this MAP BSS */
		if (blanket_get_config_val_int(prefix, NVRAM_MRSNO, WBD_DEF_MAP_MRSNO)) {
			bss.flags |= MAP_BSSINFO_MRSNO;
			WBD_INFO("%s: Disabling FBT because MRSNO is enabled\n", prefix);
			wbd_disable_fbt(prefix);
		}

#ifdef WLHOSTFBT
		if (I5_IS_BSS_FRONTHAUL(bss.map_flag)) {
			/* If same SSID is set in previously configured map_bss_name,
			 * Re-use that FBT Settings of that map_bss_name
			 */
			ieee1905_client_bssinfo_type *bss_matching_ssid = NULL;
			bss_matching_ssid = i5DmFindSSIDInBSSTable(&bss.ssid);
			rc_flags |= wbd_uap_init_fbt_nvram_config(prefix,
				(bss_matching_ssid ? &bss_matching_ssid->fbt_info : NULL),
				&bss.fbt_info, &fbt);
		}
#endif /* WLHOSTFBT */

		snprintf(bss.dpp_csign, sizeof(bss.dpp_csign), "%s",
			blanket_nvram_prefix_safe_get(prefix, NVRAM_DPP_CSIGN));

		WBD_INFO("prefix: [%s] band: [0x%x] SSID: [%s] AuthType [0x%x] EncryptType: [0x%x] "
			"key [%s] map_flag [0x%x] closed [%d] MDID [%d] ft_cap_policy [%d] "
			"tie_reassoc_interval[%d] disabled[%d] isolate[%d] csign[%s] flags[0x%x]\n",
			prefix, bss.band_flag, bss.ssid.SSID,
			bss.AuthType, bss.EncryptType, bss.NetworkKey.key,
			bss.map_flag, bss.Closed, bss.fbt_info.mdid,
			bss.fbt_info.ft_cap_policy, bss.fbt_info.tie_reassoc_interval,
			bss.disabled, bss.isolate, bss.dpp_csign, bss.flags);

		ieee1905_add_bssto_controller_table(&bss);

		/* If it supports fronthaul BSS, then create a blanket out of that */
		if (!reload && I5_IS_BSS_FRONTHAUL(bss.map_flag)) {
			bkt_id = WBD_BKT_ID_BR0; /* Default Blanket ID for now */
			wbd_master_create_master_info(g_wbdinfo, bkt_id, bss_name);
		}
	}

	/* If any NVRAM is updated, do NVRAM commit */
	if (rc_flags & WBD_FLG_NV_COMMIT) {
		nvram_commit();
		WBD_INFO("NVRAMs Modified. nvram_commit\n");
	}

	/* Load the configurations for all the master_info */
	wbd_master_load_all_master_info_configurations(g_wbdinfo);
}

/* Callback from IEEE 1905 module to init the device */
static void
wbd_ieee1905_device_init_cb(i5_dm_device_type *i5_device)
{
	WBD_ENTER();

	WBD_DEBUG("Received callback: Device["MACDBG"] got added\n",
		MAC2STRDBG(i5_device->DeviceId));

	wbd_ds_device_init(i5_device);
	/* Handle device removal and getting added. */
	wbd_master_create_ap_autoconfig_renew_timer(g_wbdinfo);

	/* Create OnBoot Channel Scan Request timer to Get Channel Scan Report from this Agent */
	wbd_master_create_onboot_channel_scan_req_timer(g_wbdinfo, i5_device);

	WBD_EXIT();
}

/* Callback from IEEE 1905 module to update the device */
static void
wbd_ieee1905_device_update_cb(i5_dm_device_type *i5_device)
{
	WBD_ENTER();

	WBD_DEBUG("Received callback: Device["MACDBG"] got updated\n",
		MAC2STRDBG(i5_device->DeviceId));

#ifdef BCM_APPEVENTD
	/* If Device is AGENT, Report New Agent got Added */
	if (I5_IS_MULTIAP_AGENT(i5_device->flags)) {
		wbd_appevetd_agent_status_changed(APP_E_WBD_MASTER_AGENT_STATUS_CHANGED,
			(struct ether_addr*)i5_device->DeviceId, MAP_AGENT_ADDED);
	}
#endif	/* BCM_APPEVENTD */

	WBD_EXIT();
}

/* Callback from IEEE 1905 module to deinit the device */
static void
wbd_ieee1905_device_deinit_cb(i5_dm_device_type *i5_device)
{
	int ret = WBDE_OK;
	wbd_device_item_t *device_vndr;
	WBD_ENTER();

	WBD_ASSERT_ARG(i5_device, WBDE_INV_ARG);
	WBD_ASSERT_ARG(i5_device->vndr_data, WBDE_INV_ARG);

	WBD_DEBUG("Received callback: Device["MACDBG"] got removed\n",
		MAC2STRDBG(i5_device->DeviceId));

	device_vndr = (wbd_device_item_t*)i5_device->vndr_data;

#ifdef BCM_APPEVENTD
	/* If Device is AGENT, Report Existing Agent got Removed */
	if (I5_IS_MULTIAP_AGENT(i5_device->flags)) {
		wbd_appevetd_agent_status_changed(APP_E_WBD_MASTER_AGENT_STATUS_CHANGED,
			(struct ether_addr*)i5_device->DeviceId, MAP_AGENT_REMOVED);
	}
#endif	/* BCM_APPEVENTD */

	/* Remove some of the timers created for which the device pointer is passed as an
	 * argument to the timer callback. If we don't remove here then in timer callback it
	 * will use the freed pointer
	 */
	if (device_vndr->flags & WBD_DEV_FLAG_CHAN_PREFERENCE_TIMER)  {
		wbd_remove_timers(g_wbdinfo->hdl, wbd_master_send_channel_preference_query_cb,
			i5_device);
	}
	if (device_vndr->flags & WBD_DEV_FLAG_CHAN_SELECT_TIMER)  {
		wbd_remove_timers(g_wbdinfo->hdl, wbd_master_send_channel_select_cb, i5_device);
	}

	if (device_vndr->flags & WBD_DEV_FLAG_ONBOOT_CHSCAN_TIMER)  {
		wbd_remove_timers(g_wbdinfo->hdl, wbd_master_send_onboot_channel_scan_req_cb,
			i5_device);
	}
	wbd_remove_timers(g_wbdinfo->hdl, wbd_master_send_vndr_nvram_set_cmd_cb, i5_device);
	wbd_remove_timers(g_wbdinfo->hdl, wbd_master_create_policy_config_timer_cb, i5_device);

	wbd_ds_device_deinit(i5_device);

	/* Do below activity only when Agent Devices of Repeaters LEAVE */
	if (!(I5_IS_MULTIAP_CONTROLLER(i5_device->flags) ||
		WBD_ONBOOT_NOT_FORCED_ON_CTRLAGENT(i5_device->flags))) {

		/* Average Stats of All Existing Repeaters for same 20 MHz Channel,
		 * excluding this Device, and Send it to ACSD
		 */
		wbd_master_average_and_send_pry_info_to_acsd(i5_device->DeviceId,
			i5_device, &i5_device->stored_chscan_results);
	}

end:
	WBD_EXIT();
}

/* Callback from IEEE 1905 module to init the BSS on interface */
static void
wbd_ieee1905_bss_init_cb(i5_dm_bss_type *i5_bss)
{
	int ret = WBDE_OK;
	wbd_master_info_t *master_info;
	i5_dm_device_type *i5_device;
	i5_dm_interface_type *i5_ifr;
	WBD_ENTER();

	WBD_SAFE_GET_MASTER_INFO(g_wbdinfo, WBD_BKT_ID_BR0, master_info, &ret);

	wbd_ds_bss_init(i5_bss);

	master_info->blanket_bss_count++;

	wbd_ds_add_monitorlist_fm_peer_devices_assoclist(i5_bss);

	/* Check if we should start all the backhaul STAs optimization in the network if the BSS
	 * is backhaul
	 */
	i5_ifr = (i5_dm_interface_type*)WBD_I5LL_PARENT(i5_bss);
	i5_device = (i5_dm_device_type*)WBD_I5LL_PARENT(i5_ifr);
	if (I5_HAS_BH_BSS(i5_device->flags)) {
		(void)wbd_master_create_bh_opt_timer(NULL);
	}

end:
	WBD_EXIT();
}

/* Callback from IEEE 1905 module to deinit the BSS on interface */
static void
wbd_ieee1905_bss_deinit_cb(i5_dm_bss_type *i5_bss)
{
	int ret = WBDE_OK;
	wbd_master_info_t *master_info;
	WBD_ENTER();

	WBD_SAFE_GET_MASTER_INFO(g_wbdinfo, WBD_BKT_ID_BR0, master_info, &ret);
	wbd_ds_bss_deinit(i5_bss);
	master_info->blanket_bss_count--;

end:
	WBD_EXIT();
}

/* Callback from IEEE 1905 module when the STA got added in the data model */
static void
wbd_ieee1905_sta_added_cb(i5_dm_clients_type *i5_assoc_sta)
{
	int ret = WBDE_OK;
	wbd_master_info_t *master_info;
	i5_dm_bss_type *i5_bss;
	wbd_wl_sta_stats_t sta_stats;
	char logmsg[WBD_LOGS_BUF_128] = {0}, timestamp[WBD_MAX_BUF_32] = {0};
	i5_dm_interface_type *i5_ifr = NULL, *i5_self_ifr = NULL;
	WBD_ENTER();

	WBD_SAFE_GET_MASTER_INFO(g_wbdinfo, WBD_BKT_ID_BR0, master_info, &ret);

	i5_bss = (i5_dm_bss_type*)WBD_I5LL_PARENT(i5_assoc_sta);
	i5_ifr = (i5_dm_interface_type*)WBD_I5LL_PARENT(i5_bss);
	WBD_INFO("%sSTA "MACDBG" associated on BSS "MACDBG"\n",
		I5_CLIENT_IS_BSTA(i5_assoc_sta)? "Backhaul ": "", MAC2STRDBG(i5_assoc_sta->mac),
		MAC2STRDBG(i5_bss->BSSID));
	wbd_ds_sta_init(g_wbdinfo, i5_assoc_sta);

	master_info->blanket_client_count++;

	/* Remove STA from current BSS's monitor list, Check for Igonre maclist */
	wbd_ds_add_sta_in_controller(g_wbdinfo->wbd_master, i5_assoc_sta);

	/* Inform One STA has joined */
	bzero(&sta_stats, sizeof(sta_stats));
	wbd_controller_refresh_blanket_on_sta_assoc((struct ether_addr*)i5_assoc_sta->mac,
		(struct ether_addr*)i5_bss->BSSID, &sta_stats);

	/* Create and store log message for assoc. */
	snprintf(logmsg, sizeof(logmsg), CLI_CMD_LOGS_ASSOC,
		wbd_get_formated_local_time(timestamp, sizeof(timestamp)),
		MAC2STRDBG(i5_assoc_sta->mac), MAC2STRDBG(i5_bss->BSSID));
	wbd_ds_add_logs_in_master(g_wbdinfo->wbd_master, logmsg);

	/* If the associated STA is backhaul, then start the timer which will start backhaul
	 * optimization
	 */
	if (I5_CLIENT_IS_BSTA(i5_assoc_sta)) {
		if (wbd_master_create_bh_opt_timer(i5_assoc_sta) == WBDE_BH_OPT_RUNNING) {
			master_info->flags |= WBD_FLAGS_MASTER_BH_OPT_PENDING;
		}
	}

	/* ACSD will not change channel in single channel mode
	 * if there is any STAs associated to the rootAP, but it will change the channel
	 * when there are clients associated in repeaters
	 * because it doesn't know about it. So, to avoid this we should inform ACSD
	 * if there is any STAs associated in whole network.
	 * The plan is to inform ACSD when the first STA associates to the network for
	 * a matching band where ACSD is running and also to inform when there are 0
	 * STAs in the network when the last STA disconnects
	 */
	/* Agent's interface band can be invalid if the STA associates before getting
	 * operating channel report from the device. So, do not update the ACSD.
	 * Just set a flag to recalculate whole network's STA count.
	 * The recalculation will happen when operating channel is received
	 */
	/* Multi Channel mode is enabled on interface skip informing acsd about sta assoc */
	if (WBD_MCHAN_ENAB_ON_BAND(wbd_get_ginfo()->mchan_band, i5_ifr->band)) {
		WBD_DEBUG("Multi channel enabled on band %s. IFR["MACDBG"] "
		       " Skip informing ACSD about sta assoc\n",
		       WBD_BAND_NAME(i5_ifr->band), MAC2STRDBG(i5_ifr->InterfaceId));
		goto end;
	}

	if (!i5_ifr->band) {

		master_info->flags |= WBD_FLAGS_MASTER_RECALCULATE_ASSOC_COUNT;

		WBD_DEBUG("IFR["MACDBG"] blanket_count [%d] band not present\n",
			MAC2STRDBG(i5_ifr->InterfaceId), master_info->blanket_client_count);
		goto end;
	}

	/* If the recalculate flag is set, recalculate the associated STA's in the network
	* and store it in controller's matching interface and inform ACSD
	*/
	if (WBD_MINFO_IS_RECALCULATE_ASSOC_COUNT(master_info->flags)) {
		/* Controller recalculate network sta assoc count */
		if (wbd_master_recalculate_staassoc_count(master_info) == WBDE_OK) {
			/* Unset the recalculate flag only if the recalculation is
			 * successfull. Recalculation can fail if some of the interface's
			 * bands are still not updated
			*/
			master_info->flags &= ~WBD_FLAGS_MASTER_RECALCULATE_ASSOC_COUNT;

			WBD_DEBUG("IFR["MACDBG"] blanket_count [%d] reset recalculate "
				" flags\n", MAC2STRDBG(i5_ifr->InterfaceId),
				master_info->blanket_client_count);
		}
		goto end;
	}
	/* When STA associates we should update the count in controller's interface.
	 * So, find the matching interface of controller for the agent's interface
	 * band where the ACSD is running
	 */
	ret = wbd_master_get_acsd_ifname_matching_band(i5_ifr->band, NULL, 0, &i5_self_ifr);

	if (ret == WBDE_OK && i5_self_ifr) {

		/* Controller IFR increment sta assoc count */
		wbd_master_update_interface_and_inform_acsd(i5_self_ifr, 1, 0, 0, 0);

		WBD_INFO("IFR["MACDBG"] ifname [%s] blanket_count [%d] band [%d increment "
			" count\n", MAC2STRDBG(i5_self_ifr->InterfaceId),
			i5_self_ifr->ifname, master_info->blanket_client_count,
			i5_ifr->band);
	}
end:
	WBD_EXIT();
}

/* Callback from IEEE 1905 module when the STA got removed from the data model */
static void
wbd_ieee1905_sta_removed_cb(i5_dm_clients_type *i5_assoc_sta)
{
	int ret = WBDE_OK;
	wbd_master_info_t *master_info;
	i5_dm_bss_type *i5_bss;
	char logmsg[WBD_LOGS_BUF_128] = {0}, timestamp[WBD_MAX_BUF_32] = {0};
	i5_dm_interface_type *i5_ifr = NULL, *i5_self_ifr = NULL;
	WBD_ENTER();

	WBD_SAFE_GET_MASTER_INFO(g_wbdinfo, WBD_BKT_ID_BR0, master_info, &ret);

	i5_bss = (i5_dm_bss_type*)WBD_I5LL_PARENT(i5_assoc_sta);
	i5_ifr = (i5_dm_interface_type*)WBD_I5LL_PARENT(i5_bss);
	WBD_DEBUG("Received callback: STA "MACDBG" got Removed from BSS "MACDBG"\n",
		MAC2STRDBG(i5_assoc_sta->mac), MAC2STRDBG(i5_bss->BSSID));

	master_info->blanket_client_count--;

	/* Master Create Quit STA Timer for this STA */
	wbd_create_quit_sta_timer(g_wbdinfo, (struct ether_addr*)i5_assoc_sta->mac,
		APP_E_WBD_MASTER_CLIENT_STATUS_CHANGED, &ret);

	wbd_ds_remove_beacon_report(g_wbdinfo, (struct ether_addr*)&(i5_assoc_sta->mac));

	/* Remove a STA item from all peer BSS' Monitor STA List based on ssid */

	wbd_ds_remove_sta_fm_peer_devices_monitorlist((struct ether_addr*)i5_bss->BSSID,
		(struct ether_addr*)i5_assoc_sta->mac, &i5_bss->ssid);

	/* Create and store log message for disassoc. */
	snprintf(logmsg, sizeof(logmsg), CLI_CMD_LOGS_DISASSOC,
		wbd_get_formated_local_time(timestamp, sizeof(timestamp)),
		MAC2STRDBG(i5_assoc_sta->mac), MAC2STRDBG(i5_bss->BSSID));
	wbd_ds_add_logs_in_master(g_wbdinfo->wbd_master, logmsg);

	wbd_ds_sta_deinit(i5_assoc_sta);

	/* When STA disassociates we should update the count in controller's interface.
	 * So, find the matching interface of controller for the agent's interface band
	 * where the ACSD is running
	 */
	/* Multi Channel mode is enabled on interfce skip informing acsd about sta disassoc */
	if (WBD_MCHAN_ENAB_ON_BAND(wbd_get_ginfo()->mchan_band, i5_ifr->band)) {
		WBD_DEBUG("Multi channel enabled on band %s. IFR["MACDBG"] "
			" Skip informing ACSD about sta disassoc\n",
			WBD_BAND_NAME(i5_ifr->band), MAC2STRDBG(i5_ifr->InterfaceId));
		goto end;
	}

	ret = wbd_master_get_acsd_ifname_matching_band(i5_ifr->band, NULL, 0, &i5_self_ifr);

	if (ret == WBDE_OK && i5_self_ifr) {
		/* Controller IFR decrement sta assoc count */
		wbd_master_update_interface_and_inform_acsd(i5_self_ifr, 0, 1, 0, 0);

		WBD_INFO("IFR["MACDBG"] ifname [%s] blanket_count [%d] band [%d] "
			" decrement count\n", MAC2STRDBG(i5_self_ifr->InterfaceId),
			i5_self_ifr->ifname, master_info->blanket_client_count,
			i5_ifr->band);
	}

end:
	WBD_EXIT();
}

/* Callback from IEEE 1905 module to init the interface on device */
static void
wbd_ieee1905_interface_init_cb(i5_dm_interface_type *i5_ifr)
{
	i5_dm_device_type *i5_device;

	if (!i5_ifr) {
		return;
	}

	wbd_ds_interface_init(i5_ifr);

	/* If not self device, dont set acsd flag */
	i5_device = (i5_dm_device_type*)WBD_I5LL_PARENT(i5_ifr);
	if (!i5DmDeviceIsSelf(i5_device->DeviceId)) {
		return;
	}
	/* Update the interface whether ACSD is running on that ifname or not */
	wbd_master_set_acsd_flag(i5_ifr);
}

/* Callback from IEEE 1905 module to deinit the interface on device */
static void
wbd_ieee1905_interface_deinit_cb(i5_dm_interface_type *i5_ifr)
{
	wbd_ds_interface_deinit(i5_ifr);
}

/* Callback from IEEE 1905 module when the controller gets Associated STA link metric response */
static void
wbd_ieee1905_assoc_sta_metric_resp_cb(i5_dm_clients_type *i5_assoc_sta,
	ieee1905_sta_link_metric *metric)
{
	if (!i5_assoc_sta) {
		return;
	}

	WBD_DEBUG("Received callback: Assocated STA Link Metrics Response\n");
	return (wbd_master_process_assoc_sta_metric_resp(g_wbdinfo, i5_assoc_sta, metric));
}

/* Callback from IEEE 1905 module when the controller gets UnAssociated STA link metric response */
static void
wbd_ieee1905_unassoc_sta_metric_resp_cb(i5_dm_device_type *i5_device,
	ieee1905_unassoc_sta_link_metric *metric)
{
	if (!i5_device) {
		return;
	}

	WBD_DEBUG("Received callback: UnAssocated STA Link Metrics Response\n");
	return (wbd_master_unassoc_sta_metric_resp(i5_device, metric));
}

/* Callback from IEEE 1905 module when the controller gets beacon metric response */
static void
wbd_ieee1905_beacon_metric_resp_cb(i5_dm_device_type *i5_device, ieee1905_beacon_report *report)
{
	if (!i5_device) {
		return;
	}

	WBD_DEBUG("Received callback: Beacon Metrics Response\n");
	wbd_master_store_beacon_metric_resp(g_wbdinfo, i5_device->DeviceId, report);
	return (wbd_master_beacon_metric_resp(i5_device, report));
}

/* Callback from IEEE 1905 module to inform AP auto configuration */
static void
wbd_ieee1905_ap_configured_cb(i5_dm_device_type *i5_device, i5_dm_interface_type *i5_ifr,
	int if_band)
{
	if (!i5_device || !i5_ifr) {
		return;
	}

	WBD_INFO("Received callback: AP autoconfigured on Device ["MACDBG"] Radio["MACDBG"]"
		"in band [%d]\n", MAC2STRDBG(i5_device->DeviceId), MAC2STRDBG(i5_ifr->InterfaceId),
		if_band);
	wbd_master_set_ap_configured(i5_device, i5_ifr, if_band);
	wbd_master_send_bss_capability_query(g_wbdinfo, i5_device->DeviceId, i5_ifr->InterfaceId);
	wbd_master_send_backhaul_sta_metric_policy_vndr_cmd(g_wbdinfo, i5_device, i5_ifr);
	wbd_master_create_send_vndr_nvram_set_cmd_timer(g_wbdinfo, i5_device);
	wbd_master_create_channel_select_timer(g_wbdinfo, i5_device);
	ieee1905_send_backhaul_sta_capability_query(i5_device);
	wbd_master_add_metric_report_policy(g_wbdinfo, i5_ifr->InterfaceId, if_band);
	wbd_master_create_policy_config_req_timer(g_wbdinfo, i5_device->DeviceId);
}

/* Callback from IEEE 1905 module when the controller gets Channel Selection Response */
static void
wbd_ieee1905_recv_chan_selection_response_cb(i5_dm_device_type *i5_device,
	i5_dm_interface_type *pdmif, t_I5_CHAN_SEL_RESP_CODE chan_sel_resp_code)
{
	if (!i5_device || !pdmif) {
		return;
	}

	WBD_DEBUG("Received callback for Channel Selection Response from Device ["MACDBG"] \n",
		MAC2STRDBG(i5_device->DeviceId));
	wbd_master_process_chan_selection_response_cb(i5_device, pdmif, chan_sel_resp_code);
}

/* Callback from IEEE 1905 module to inform operating channel report updation on the radio */
static void
wbd_ieee1905_operating_channel_report_cb(i5_dm_interface_type *i5_ifr,
	ieee1905_operating_chan_report *chan_report)
{
	if (!i5_ifr) {
		return;
	}

	WBD_DEBUG("Received callback for operating channel report for Interface ["MACDBG"] \n",
		MAC2STRDBG(i5_ifr->InterfaceId));
	wbd_master_process_operating_chan_report(g_wbdinfo, i5_ifr, chan_report);
	wbd_master_update_lowest_tx_pwr(g_wbdinfo, i5_ifr, chan_report);
}

/* Callback from IEEE 1905 module to get interface info */
static int
wbd_ieee1905_get_interface_info_cb(char *ifname, ieee1905_ifr_info *info)
{
	return (wbd_master_get_interface_info_cb(ifname, info));
}

/* Callback from IEEE 1905 module to get steering response */
static void
wbd_ieee1905_steering_btm_report_cb(ieee1905_btm_report *btm_report)
{
	char logmsg[WBD_LOGS_BUF_128] = {0}, timestamp[WBD_MAX_BUF_32] = {0};

	WBD_DEBUG("Received callback for steering btm report for sta ["MACDBG"] \n",
		MAC2STRDBG(btm_report->sta_mac));

	/* Create and store log message for steer response. */
	if (ETHER_ISNULLADDR((struct ether_addr*)&btm_report->trgt_bssid)) {
		snprintf(logmsg, sizeof(logmsg), CLI_CMD_LOGS_STEER_RESP,
			wbd_get_formated_local_time(timestamp, sizeof(timestamp)),
			MAC2STRDBG(btm_report->sta_mac),
			btm_report->status == 0 ? "Accept" : "Reject", btm_report->status);
	} else {
		snprintf(logmsg, sizeof(logmsg), CLI_CMD_LOGS_STEER_RESP_TBSS,
			wbd_get_formated_local_time(timestamp, sizeof(timestamp)),
			MAC2STRDBG(btm_report->sta_mac),
			btm_report->status == 0 ? "Accept" : "Reject", btm_report->status,
			MAC2STRDBG(btm_report->trgt_bssid));
	}

	wbd_ds_add_logs_in_master(g_wbdinfo->wbd_master, logmsg);
}

/* Callback from IEEE 1905 module to inform the DFS status update on the operating channel of an
 * interface
 */
static void
wbd_ieee1905_operating_channel_dfs_update_cb(i5_dm_interface_type *i5_ifr, unsigned char old_flags,
	unsigned char new_flags)
{
	int has_bh_bss = 0;
	i5_dm_bss_type *i5_bss;

	/* Check if it has backhaul BSS or not */
	foreach_i5glist_item(i5_bss, i5_dm_bss_type, i5_ifr->bss_list) {
		if (I5_IS_BSS_BACKHAUL(i5_bss->mapFlags)) {
			has_bh_bss = 1;
			break;
		}
	}

	WBD_INFO("IFR["MACDBG"] DFS status changed old_flags[%x] new_flags[%x] has_bh_bss[%d]\n",
		MAC2STRDBG(i5_ifr->InterfaceId), old_flags, new_flags, has_bh_bss);

	/* If the CAC is completed, start backhaul optimization */
	if (has_bh_bss && (I5_IS_IFR_CAC_PENDING(old_flags)) &&
		!(I5_IS_IFR_CAC_PENDING(new_flags))) {
		(void)wbd_master_create_bh_opt_timer(NULL);
	}
}

/* Callback from IEEE 1905 module to inform the Non-operable Channels update of an interface */
static void
wbd_ieee1905_nonoperable_channel_update_cb(i5_dm_interface_type *i5_ifr, int dynamic)
{
	i5_dm_interface_type *i5_self_ifr = NULL;
	int ret = WBDE_OK;
	wbd_ifr_item_t *ifr_vndr_data = (wbd_ifr_item_t*)i5_ifr->vndr_data;
	if (!ifr_vndr_data) {
		return;
	}
	WBD_INFO("IFR["MACDBG"] Updating %s Non-operable Channels of an interface.\n",
		MAC2STRDBG(i5_ifr->InterfaceId), dynamic ? "DYNAMIC" : "STATIC");

	if (!dynamic) {
		/* Update STATIC Non-operable Chanspec List of an interface */
		blanket_update_static_nonoperable_chanspec_list(i5_ifr->band,
			&i5_ifr->ApCaps.RadioCaps, &ifr_vndr_data->static_exclude_chlist);

	} else {
		/* Update DYNAMIC Non-operable Chanspec List of an interface */
		i5_self_ifr = wbd_ds_get_self_i5_interface((unsigned char *)&i5_ifr->InterfaceId,
			&ret);
		if (ret == WBDE_OK) {
			blanket_update_dynamic_nonoperable_chanspec_list(i5_ifr->band,
				i5_self_ifr->ifname, &i5_ifr->ChanPrefs,
				&ifr_vndr_data->dynamic_exclude_chlist);
		}
	}

	/* Send Consolidated Exclude list to ACSD (filled/empty list to set/reset) */
	wbd_master_process_nonoperable_channel_update(i5_ifr, dynamic);
}

/* Callback from IEEE 1905 module to process tunnel message */
static void
wbd_ieee1905_process_tunneled_msg_cb(i5_dm_device_type *i5_device, ieee1905_tunnel_msg_t *msg)
{
	if (!i5_device) {
		return;
	}

	WBD_DEBUG("Received callback for handle tunnel message from Device ["MACDBG"] \n",
		MAC2STRDBG(i5_device->DeviceId));
	wbd_master_process_tunneled_msg(g_wbdinfo, i5_device, msg);
}

/* Callback from IEEE 1905 module to Process Channel Scan Report by Controller */
static void
wbd_ieee1905_channel_scan_rpt_cb(i5_dm_device_type *i5_device, time_t ts_chscan_rpt,
	ieee1905_chscan_report_msg *chscan_rpt)
{
	WBD_DEBUG("Received callback: Process Channel Scan Report by Controller\n");
	return wbd_master_process_channel_scan_rpt_cb(i5_device, ts_chscan_rpt, chscan_rpt);
}

/* Callback from IEEE 1905 module to inform 1905 AP-Autoconfiguration Response message from
 * controller
 */
static int
wbd_ieee1905_ap_auto_config_resp_cb(i5_dm_device_type *i5_device,
	i5_dpp_chirp_value_t *recv_dpp_chirp)
{
	char *ptr, *nvval;
	int len = WBD_STR_MAC_LEN + 1 /* Space */ + 1 /* Null terminator */;
	int ret = WBDE_OK;
	char ctrl_al_mac[WBD_STR_MAC_LEN + 1 /* Null terminator */] = {0};
	int is_controller_shutdown_in_progress = 0;

	WBD_ENTER();

	WBD_ASSERT_ARG(i5_device, WBDE_INV_ARG);

	snprintf(ctrl_al_mac, sizeof(ctrl_al_mac), ""MACDBG"", MAC2STRDBG(i5_device->DeviceId));

	WBD_ERROR("Detected another controller[%s] in the network.\n", ctrl_al_mac);

#ifdef BCM_APPEVENTD
	wbd_appevetd_controller_detected(APP_E_WBD_MASTER_ANOTHER_CONTROLLER_FOUND,
		(struct ether_addr*)i5_device->DeviceId);
#endif	/* BCM_APPEVENTD */

	/* Check if there are already duplicate controllers found, if yes than append currently
	 * found controller's al mac to the existing value of the nvram.
	 */
	ptr = blanket_nvram_prefix_safe_get(NULL, NVRAM_MAP_DUP_CONTROLLER);

	/* If first entry in the nvram value is same as controller mac no need to update again */
	if (ptr == strstr(ptr, ctrl_al_mac)) {
		goto end;
	}

	len += strlen(ptr) + 1 /* Null terminator */;
	nvval = (char*)wbd_malloc(len, &ret);
	WBD_ASSERT_MSG("Mem alloc of %d bytes failed for buffer to store "
		"duplicate controller mac\n", len);

	if (ptr[0] != '\0') {
		char *tmp;

		/* Update the nvram value with ctrl_al_mac as first entry in nvram */
		if ((tmp = strdup(ptr)) != NULL) {
			remove_from_list(ctrl_al_mac, tmp, strlen(tmp));
			snprintf(nvval, len, "%s %s", ctrl_al_mac, tmp);
			free(tmp);
		} else {
			WBD_ERROR("Mem alloc failed for buffer to store nvram value\n");
			free(nvval);
			goto end;
		}
	} else {
		snprintf(nvval, len, "%s", ctrl_al_mac);
	}

	/* Set nvram value, followed by nvram commit and free the nvval buffer */
	blanket_nvram_prefix_set(NULL, NVRAM_MAP_DUP_CONTROLLER, nvval);
	wbd_do_rc_restart_reboot(WBD_FLG_NV_COMMIT);
	free(nvval);

end:
	if (blanket_get_config_val_int(NULL, NVRAM_MAP_BRINGDOWN_CONTROLLER, 0)) {
		wbd_master_update_multiap_mode_to_agent();
		wbd_do_rc_restart_reboot(WBD_FLG_NV_COMMIT | WBD_FLG_RC_RESTART);
		is_controller_shutdown_in_progress = 1;
	}

	WBD_EXIT();

	return is_controller_shutdown_in_progress;
}

/* Callback function to receive CAC completion. All the status except RADAR found are ignored here.
 * If the status is RADAR DETECTED, this fucntion will send CAC termination message to all other
 * R2 agents so that CAC can be stopped.
 */
static void
wbd_ieee1905_process_cac_complete_cb(i5_dm_device_type *device,
	ieee1905_cac_completion_list_t *cac_list)
{
	int i;
	int ret = WBDE_OK;
	ieee1905_radio_cac_completion_t *cac_compl;
	i5_dm_interface_type *src_ifr;

	WBD_ENTER();

	if (!device || !cac_list) {
		WBD_ERROR("NULL callback data\n");
		return;
	}
	WBD_INFO("CAC completion received from ["MACDBG"] radio count [%d]\n",
		MAC2STRDBG(device->DeviceId), cac_list->count);

	for (i = 0; i < cac_list->count; i++) {
		cac_compl = &cac_list->params[i];

		src_ifr = wbd_ds_get_i5_ifr_in_device(device, cac_compl->mac, &ret);
		WBD_ASSERT();

		WBD_INFO("CAC completion on Interface["MACDBG"] Opclass[%d] "
			"Channel[%d] status [%d] radar pairs count [%d]\n",
			MAC2STRDBG(cac_compl->mac), cac_compl->opclass, cac_compl->chan,
			cac_compl->status, cac_compl->n_opclass_chan);

		/* If the status is RADAR detected, propagate it to all the other agents so that any
		 * running CAC on this channel can be stopped. wbd_master_broadcast_vendor_msg_zwdfs
		 * will send zwdfs vendor command for R1 agents and CAC termination to
		 * R2 and above agents
		 */
		if (cac_compl->status == MAP_CAC_STATUS_RADAR_DETECTED) {
			wbd_cmd_vndr_zwdfs_msg_t zwdfs_msg;
			uint bw = 0;

			bzero(&zwdfs_msg, sizeof(zwdfs_msg));
			if (cac_compl->opclass > REGCLASS_5G_40MHZ_LAST) {
				blanket_get_bw_from_rc(cac_compl->opclass, &bw);
				zwdfs_msg.cntrl_chan = wf_chspec_ctlchan(CHBW_CHSPEC(
					bw, cac_compl->chan, WL_CHANSPEC_BAND_5G));
			} else {
				zwdfs_msg.cntrl_chan = cac_compl->chan;
			}
			zwdfs_msg.opclass = cac_compl->opclass;
			//TODO:add a vendor TLV to CAC completion reason for backward compatiability
			zwdfs_msg.reason = WL_CHAN_REASON_DFS_AP_MOVE_RADAR_FOUND;
			wbd_master_broadcast_vendor_msg_zwdfs(device->DeviceId, &zwdfs_msg,
				src_ifr->band);
		}
	}
end:
	WBD_EXIT();

}

/* Callback funtion to indicate active channels are updated for the device. So prepare common
 * active channels across device again and send it to all the agents
 */
static void
wbd_ieee1905_process_cac_status_cb(i5_dm_device_type *device)
{
	wbd_master_prepare_and_send_dfs_chan_info(device);
	wbd_master_set_dfs_channel_inactive(device);
}

/* Receive the DPP TCP message from the HOSTAPD. This is for Controller */
static void
wbd_master_process_dpp_tcp_client_rx(bcm_usched_handle *handle, void *arg,
	bcm_usched_fds_entry_t *entry)
{
	int ret = WBDE_OK;
	wbd_dpp_chirp_item_t *dpp_chirp_item = (wbd_dpp_chirp_item_t*)arg;
	int sockfd = entry->fd;
	WBD_ENTER();

	WBD_DEBUG("Client Socket %d got DPP TCP message\n", sockfd);

	ret = wbd_receive_and_process_dpp_tcp_data(sockfd, (void*)dpp_chirp_item,
		WBD_HAPD_STANDALONE);

	if (ret != WBDE_OK) {
		wbd_ds_clear_master_dpp_onboarding_state(dpp_chirp_item);
	}

	WBD_EXIT();
}

/* Timer callback to remove chirp item if we don't get any response(i.e. Authentication Request)
 * from Hostapd after sending the presence announcement data to Hostapd
 */
static void
wbd_master_dpp_chirp_reply_wait_timeout(bcm_usched_handle *hdl, void *arg)
{
	int ret = WBDE_OK;
	struct ether_addr *enrollee_mac = (struct ether_addr*)arg;
	wbd_dpp_chirp_item_t *dpp_chirp_item;
	wbd_info_t *info = wbd_get_ginfo();
	WBD_ENTER();

	/* Validate arg */
	WBD_ASSERT_ARG(arg, WBDE_INV_ARG);

	WBD_INFO("DPP Chirp Timeout(Authentication Request Not recieved after sending presence "
		"announcement) Timer Callback for enrollee "MACF"\n",
		ETHERP_TO_MACF(enrollee_mac));

	/* Find the chirp item from enrollee MAC */
	dpp_chirp_item = wbd_ds_find_dpp_chirp(info, INVALID_SOCKET, enrollee_mac, NULL, 0);
	if (!dpp_chirp_item) {
		WBD_WARNING("Did not find DPP chirp item for enrollee "MACF"\n",
			ETHERP_TO_MACF(enrollee_mac));
		goto end;
	}

	/* If the Authentication request is received do not remove the chirp item */
	if (dpp_chirp_item->flags & WBD_DPP_CHIRP_FLAGS_RECV_AUTH) {
		WBD_DEBUG("Already received Authentication Request for enrollee "MACF"\n",
			ETHERP_TO_MACF(enrollee_mac));
		goto end;
	}

	wbd_ds_free_dpp_chirp_item(dpp_chirp_item->info, dpp_chirp_item);

end:
	if (enrollee_mac) {
		free(enrollee_mac);
	}
	WBD_EXIT();
}

/* Create timer to remove chirp item. Controller sends only one Chirp Notification message to
 * Hostapd. When next chirp notification message comes, if it is already sent, controller don't send
 * it bcoz if controller sends it again, Hostapd will print error message "Ignore Presence
 * Announcement during ongoing Authentication" and closes the socket. If hostapd closes the socket,
 * controller will also remove chirp item bcoz controller gets some error in socket. So, in case of
 * any error if controller don't get authentication request from hostapd controller should remove
 * the chirp item so that after removing this chirp item, controller can send the presence
 * announcement to Hostapd when the next chirp happens from enrollee.
 */
static void
wbd_master_create_dpp_chirp_reply_wait_timeout_timer(wbd_info_t *info,
	struct ether_addr *enrollee_mac)
{
	int ret = WBDE_OK;
	struct ether_addr *arg_enrollee_mac = NULL;
	WBD_ENTER();

	arg_enrollee_mac = (struct ether_addr*)wbd_malloc(sizeof(*arg_enrollee_mac), &ret);
	WBD_ASSERT_MSG("%s for storing enrollee MAC\n", wbderrorstr(ret));

	eacopy(enrollee_mac, arg_enrollee_mac);
	ret = wbd_add_timers(info->hdl, arg_enrollee_mac, WBD_SEC_MICROSEC(2),
		wbd_master_dpp_chirp_reply_wait_timeout, 0);
	if (ret != WBDE_OK) {
		WBD_WARNING("Interval[2] Failed to create DPP chirp reply wait timer "
			"Error: %d\n", ret);
		goto end;
	}

end:
	if ((ret != WBDE_OK) && arg_enrollee_mac) {
		free(arg_enrollee_mac);
	}
	WBD_EXIT();
	return;
}

/* Process Chirp Notification Message recieved from Proxy Agent and send it to Hostapd */
static void
wbd_master_process_dpp_chirp_notification(i5_dpp_chirp_value_t *dpp_chirp,
	unsigned char *neighbor_al_mac)
{
	int ret = WBDE_OK, presence_announcement_len = 0;
	wbd_info_t *info = wbd_get_ginfo();
	int fdbits = 0;
	wbd_dpp_chirp_item_t *dpp_chirp_item;
	uint8 *presence_announcement = NULL;
	WBD_ENTER();

	WBD_INFO("Received Chirp Notification Message from "MACF". Flags[0x%x], "
		"EnrolleMAC["MACF"], Hash Length[%d]\n",
		ETHERP_TO_MACF(neighbor_al_mac), dpp_chirp->flags,
		ETHERP_TO_MACF(dpp_chirp->enrollee_mac), dpp_chirp->hash_len);

	/* Add chirp item for the enrollee if it is not found in the list */
	dpp_chirp_item = wbd_ds_find_dpp_chirp(info, INVALID_SOCKET,
		(struct ether_addr*)dpp_chirp->enrollee_mac, NULL, 0);
	if (!dpp_chirp_item) {
		WBD_INFO("Didn't find DPP chirp item for enrollee "MACF" after getting Chirp "
			"Notification Message. Add it\n",
			ETHERP_TO_MACF(dpp_chirp->enrollee_mac));

		dpp_chirp_item = wbd_ds_dpp_chirp_item_add(info,
			(struct ether_addr*)dpp_chirp->enrollee_mac, dpp_chirp->hash,
			dpp_chirp->hash_len, &ret);
		WBD_ASSERT();

		eacopy(neighbor_al_mac, &dpp_chirp_item->proxy_agt_al_mac);
	} else {
		WBD_INFO("Found DPP chirp item for enrollee "MACF"\n",
			ETHERP_TO_MACF(dpp_chirp->enrollee_mac));
		/* If the authentication confirm is already received and if the enrollee starts
		 * chirp again, controller should close the existing socket and start the chirp
		 * again. Next chirp will start when controller receives chirp notification message
		 * again from the proxy agent
		 */
		if (dpp_chirp_item->flags & WBD_DPP_CHIRP_FLAGS_RECV_AUTH_CONF) {
			WBD_INFO("Authentication Confirm sent already for enrollee "MACF". Close "
				"the existing socket so that next chirp is sent to Hostapd\n",
				ETHERP_TO_MACF(dpp_chirp->enrollee_mac));
			/* initialize to -1 and go to end so that in the end it removes the chirp
			 * item
			 */
			ret = -1;
			goto end;
		}
	}

	/* If the socket is invalid means, controller has not sent the Chirp Notification Message to
	 * Hostapd. So, connect to server and send the data
	 */
	if (dpp_chirp_item->sockfd == INVALID_SOCKET) {
		WBD_INFO("New DPP onboarding attempt. So, connect to server for sending Chirp "
			"Notification message to Hostapd for enrollee "MACF"\n",
			ETHERP_TO_MACF(dpp_chirp->enrollee_mac));
		/* Connect to the server */
		dpp_chirp_item->sockfd = wbd_connect_to_server(WBD_LOOPBACK_IP,
			info->hostapd_dpp_ctrl_tcp_port);
		if (dpp_chirp_item->sockfd == INVALID_SOCKET) {
			WBD_WARNING("Failed to connect to Hostapd server. ipaddr[%s] portno[%d]\n",
				WBD_LOOPBACK_IP, info->hostapd_dpp_ctrl_tcp_port);
			ret = WBDE_SOCK_ERROR;
			goto end;
		}

		/* Add new socket to scheduler */
		BCM_USCHED_SETFDMASK(fdbits, BCM_USCHED_MASK_READFD);
		ret = bcm_usched_add_fd_schedule(info->hdl, dpp_chirp_item->sockfd, fdbits,
			wbd_master_process_dpp_tcp_client_rx, (void*)dpp_chirp_item);
		if (ret != BCM_USCHEDE_OK) {
			WBD_WARNING("Failed to add client socket %d to scheduler. Error : %s\n",
				dpp_chirp_item->sockfd, bcm_usched_strerror(ret));
			goto end;
		}
	} else {
		/* If the Chirp Notification Message is already sent, Do not send it again. Or "
		 * else Hostapd will print error message "Ignore Presence Announcement during "
		 * ongoing Authentication" and close the socket
		 */
		WBD_INFO("Already sent chirp notification message for enrollee "MACF". Do not "
			"send it again to Hostapd\n",
			ETHERP_TO_MACF(dpp_chirp->enrollee_mac));
		goto end;
	}

	/* Send Chirp Notification as Presence Announcement via DPP TCP message to Hostapd */
	presence_announcement_len = (WBD_DPP_PRESENCE_ANNOUNCE_HASH_OFFSET +
		dpp_chirp->hash_len);
	ret = wbd_create_presence_announcement(&presence_announcement,
		dpp_chirp->hash, dpp_chirp->hash_len);
	WBD_ASSERT();

	ret = wbd_sock_send_dpp_tcp_message(dpp_chirp_item->sockfd, presence_announcement,
		presence_announcement_len);
	if (ret == WBDE_OK) {
		/* Controller expects the Authentication Request from Hostapd within some time
		 * frame. If not recieved, controller should remove chirp item so that the next
		 * chirp notification message goes to Hostapd
		 */
		wbd_master_create_dpp_chirp_reply_wait_timeout_timer(info,
			&dpp_chirp_item->enrollee_mac);
	}

end:
	/* If any error remove chirp item */
	if (ret != WBDE_OK) {
		wbd_ds_free_dpp_chirp_item(info, dpp_chirp_item);
	}
	if (presence_announcement) {
		free(presence_announcement);
	}
	WBD_EXIT();
	return;
}

/* Process Matching Ethernet Enrollee Chirp found in 1905 AP-Autoconfiguration Search */
static void
wbd_master_process_ap_auto_config_search_chirp(i5_dpp_chirp_value_t *dpp_chirp,
	unsigned char *neighbor_al_mac)
{
	int ret = WBDE_OK, fdbits = 0, presence_announcement_len = 0;
	wbd_info_t *info = wbd_get_ginfo();
	wbd_dpp_chirp_item_t *dpp_chirp_item = NULL;
	uint8 *presence_announcement = NULL;
	WBD_ENTER();

	WBD_INFO("Controller Received Peer Chirp in 1905 AP-Autoconfiguration Search: "
		"Flags[0x%x], Enrollee Agent["MACF"], Hash Length[%d]. Send it to Hostapd\n",
		dpp_chirp->flags, ETHERP_TO_MACF(neighbor_al_mac), dpp_chirp->hash_len);

	/* Find chirp item matching Enrollee Agent AL MAC */
	dpp_chirp_item = wbd_ds_find_dpp_chirp(info, INVALID_SOCKET,
		(struct ether_addr*)neighbor_al_mac, NULL, 0);

	/* Add chirp item for the enrollee if it is not found in the list */
	if (!dpp_chirp_item) {
		WBD_INFO("Didn't find DPP chirp item for Enrollee Agent["MACF"] after getting "
			"Peer Chirp in 1905 AP-Autoconfiguration Search. Add it\n",
			ETHERP_TO_MACF(neighbor_al_mac));

		dpp_chirp_item = wbd_ds_dpp_chirp_item_add(info,
			NULL, dpp_chirp->hash, dpp_chirp->hash_len, &ret);
		WBD_ASSERT();

		eacopy(neighbor_al_mac, &dpp_chirp_item->enrollee_mac);
		dpp_chirp_item->flags |= WBD_DPP_CHIRP_FLAGS_USE_DIRECT_ENCAP;
	} else {
		WBD_INFO("Found Peer DPP chirp item for Enrollee Agent["MACF"]. "
			"Skip Processing this AP-Autoconfiguration Search Chirp.\n",
			ETHERP_TO_MACF(neighbor_al_mac));
		goto end;
	}

	/* If the socket is invalid means, controller has not sent the Chirp Notification Message to
	 * Hostapd. So, connect to server and send the data
	 */
	if (dpp_chirp_item->sockfd == INVALID_SOCKET) {
		WBD_INFO("New DPP Ethernet Onboarding attempt. "
			"So, connect to server for sending Peer Chirp as "
			"PRESENCE ANNOUNCEMENT to Hostapd for Enrollee Agent["MACF"]\n",
			ETHERP_TO_MACF(neighbor_al_mac));
		/* Connect to the server */
		dpp_chirp_item->sockfd = wbd_connect_to_server(WBD_LOOPBACK_IP,
			info->hostapd_dpp_ctrl_tcp_port);
		if (dpp_chirp_item->sockfd == INVALID_SOCKET) {
			WBD_WARNING("Failed to connect to Hostapd server. "
				"ipaddr[%s] portno[%d]\n",
				WBD_LOOPBACK_IP, info->hostapd_dpp_ctrl_tcp_port);
			ret = WBDE_SOCK_ERROR;
			goto end;
		}

		/* Add new socket to scheduler */
		BCM_USCHED_SETFDMASK(fdbits, BCM_USCHED_MASK_READFD);
		ret = bcm_usched_add_fd_schedule(info->hdl, dpp_chirp_item->sockfd, fdbits,
			wbd_master_process_dpp_tcp_client_rx, (void*)dpp_chirp_item);
		if (ret != BCM_USCHEDE_OK) {
			WBD_WARNING("Failed to add client socket %d to scheduler. Error : %s\n",
				dpp_chirp_item->sockfd, bcm_usched_strerror(ret));
			goto end;
		}
	} else {
		/* If the PRESENCE ANNOUNCEMENT is already sent, Do not send it again */
		WBD_INFO("Already sent Peer Chirp as PRESENCE ANNOUNCEMENT "
			"to Hostapd for Enrollee Agent["MACF"]. Do not send it again.\n",
			ETHERP_TO_MACF(neighbor_al_mac));
		goto end;
	}

	/* Send Enrollee Agent's Chirp as Presence Announcement via DPP TCP message to Hostapd */
	presence_announcement_len = (WBD_DPP_PRESENCE_ANNOUNCE_HASH_OFFSET +
		dpp_chirp->hash_len);
	ret = wbd_create_presence_announcement(&presence_announcement,
		dpp_chirp->hash, dpp_chirp->hash_len);
	WBD_ASSERT();

	ret = wbd_sock_send_dpp_tcp_message(dpp_chirp_item->sockfd, presence_announcement,
		presence_announcement_len);
	if (ret == WBDE_OK) {
		/* Controller expects the Authentication Request from Hostapd within some time
		 * frame. If not recieved, controller should remove chirp item so that the next
		 * chirp notification message goes to Hostapd
		 */
		wbd_master_create_dpp_chirp_reply_wait_timeout_timer(info,
			(struct ether_addr*)neighbor_al_mac);
		WBD_INFO("PRESENCE ANNOUNCEMENT Created & Sent to Hostapd for "
			"Enrollee Agent["MACF"].\n", ETHERP_TO_MACF(neighbor_al_mac));
	}

end:
	/* If any error remove chirp item */
	if (ret != WBDE_OK) {
		wbd_ds_free_dpp_chirp_item(info, dpp_chirp_item);
	}
	if (presence_announcement) {
		free(presence_announcement);
	}
	WBD_EXIT();
}

/* Process the Reconfig announcement DPP Message recieved from the Proxy Agent and send it to
 * Hostapd
 */
static void
wbd_master_process_reconfig_announcement(i5_1905_encap_dpp_t *dpp_1905_encap,
	unsigned char *neighbor_al_mac)
{
	int ret = WBDE_OK;
	wbd_info_t *info = wbd_get_ginfo();
	int fdbits = 0;
	wbd_dpp_chirp_item_t *dpp_chirp_item;
	uint8 *csign_hash = NULL;
	uint16 csign_hash_len = 0;
	WBD_ENTER();

	WBD_INFO("Received Reconfig announcement Message from "MACF". EnrolleMAC["MACF"], "
		"Message Length[%d]\n",
		ETHERP_TO_MACF(neighbor_al_mac), ETHERP_TO_MACF(dpp_1905_encap->enrollee_mac),
		dpp_1905_encap->frame_length);

	/* Add chirp item for the enrollee if it is not found in the list */
	dpp_chirp_item = wbd_ds_find_dpp_chirp(info, INVALID_SOCKET,
		(struct ether_addr*)dpp_1905_encap->enrollee_mac, NULL, 0);
	if (!dpp_chirp_item) {
		WBD_INFO("Didn't find DPP chirp item for enrollee "MACF" after getting Reconfig "
			"Announcement Message. Add it\n",
			ETHERP_TO_MACF(dpp_1905_encap->enrollee_mac));

		/* Validate frame length to prevent underflow */
		if (dpp_1905_encap->frame_length < WBD_DPP_PUB_AF_HDR_LEN) {
			WBD_ERROR("Frame length %u too short, minimum required %u\n",
				dpp_1905_encap->frame_length, WBD_DPP_PUB_AF_HDR_LEN);
			ret = WBDE_INV_ARG;
			goto end;
		}

		csign_hash = (uint8*)wbd_get_dpp_frame_attr(
			(dpp_1905_encap->frame + WBD_DPP_PUB_AF_HDR_LEN),
			(dpp_1905_encap->frame_length - WBD_DPP_PUB_AF_HDR_LEN),
			I5_DPP_ATTR_CSIGNKEY_HASH, &csign_hash_len);
		if (!(csign_hash && csign_hash_len)) {
			WBD_WARNING("NOT found csign hash len %u\n", csign_hash_len);
			goto end;
		}

		dpp_chirp_item = wbd_ds_dpp_chirp_item_add(info,
			(struct ether_addr*)dpp_1905_encap->enrollee_mac, csign_hash,
			csign_hash_len, &ret);
		WBD_ASSERT();

		eacopy(neighbor_al_mac, &dpp_chirp_item->proxy_agt_al_mac);
		dpp_chirp_item->flags |= WBD_DPP_CHIRP_FLAGS_RECONFIG;
	}

	/* If the socket is invalid means, controller has not sent the Reconfig Announcement
	 * Message to Hostapd. So, connect to server and send the data
	 */
	if (dpp_chirp_item->sockfd == INVALID_SOCKET) {
		WBD_INFO("New Reconfig Announcement attempt. So, connect to server for sending "
			"Reconfig Announcement to Hostapd for enrollee "MACF"\n",
			ETHERP_TO_MACF(dpp_1905_encap->enrollee_mac));
		/* Connect to the server */
		dpp_chirp_item->sockfd = wbd_connect_to_server(WBD_LOOPBACK_IP,
			info->hostapd_dpp_ctrl_tcp_port);
		if (dpp_chirp_item->sockfd == INVALID_SOCKET) {
			WBD_WARNING("Failed to connect to Hostapd server. ipaddr[%s] portno[%d]\n",
				WBD_LOOPBACK_IP, info->hostapd_dpp_ctrl_tcp_port);
			ret = WBDE_SOCK_ERROR;
			goto end;
		}

		/* Add new socket to scheduler */
		BCM_USCHED_SETFDMASK(fdbits, BCM_USCHED_MASK_READFD);
		ret = bcm_usched_add_fd_schedule(info->hdl, dpp_chirp_item->sockfd, fdbits,
			wbd_master_process_dpp_tcp_client_rx, (void*)dpp_chirp_item);
		if (ret != BCM_USCHEDE_OK) {
			WBD_WARNING("Failed to add client socket %d to scheduler. Error : %s\n",
				dpp_chirp_item->sockfd, bcm_usched_strerror(ret));
			goto end;
		}
	} else {
		/* If the Reconfig Announcement is already sent, Do not send it again */
		WBD_INFO("Already sent Reconfig Announcement for enrollee "MACF". Do not "
			"send it again to Hostapd\n",
			ETHERP_TO_MACF(dpp_1905_encap->enrollee_mac));
		goto end;
	}

	ret = wbd_sock_send_dpp_tcp_message(dpp_chirp_item->sockfd, dpp_1905_encap->frame,
		dpp_1905_encap->frame_length);
	if (ret == WBDE_OK) {
		/* Controller expects the Reconfiguration Authentication Request from Hostapd within
		 * some time frame. If not recieved, controller should remove chirp item so that
		 * the next reconfig announcement message goes to Hostapd
		 */
		wbd_master_create_dpp_chirp_reply_wait_timeout_timer(info,
			&dpp_chirp_item->enrollee_mac);
	}

end:
	/* If any error remove chirp item */
	if (ret != WBDE_OK) {
		wbd_ds_free_dpp_chirp_item(info, dpp_chirp_item);
	}
	WBD_EXIT();
	return;
}

/* Process the Authentication Request recieved from the DPP capable STA via proxy agent
 * and send it to Hostapd
 */
static void
wbd_master_process_authentication_request(i5_1905_encap_dpp_t *dpp_1905_encap,
	i5_dpp_chirp_value_t *dpp_chirp, unsigned char *neighbor_al_mac)
{
	int ret = WBDE_OK;
	wbd_info_t *info = (wbd_info_t*)wbd_get_ginfo();
	int fdbits = 0;
	wbd_dpp_chirp_item_t *dpp_chirp_item = NULL;
	WBD_ENTER();

	WBD_INFO("Received Authentication_resquest from "MACF". Enrolle MAC["MACF"], "
		"Message Length[%u]\n",	ETHERP_TO_MACF(neighbor_al_mac),
		ETHERP_TO_MACF(dpp_1905_encap->enrollee_mac), dpp_1905_encap->frame_length);
	if (!dpp_1905_encap->frame_length) {
		WBD_INFO("Received invalid frame length %u \n", dpp_1905_encap->frame_length);
		goto end;
	}

	dpp_chirp_item = wbd_ds_find_dpp_chirp(info, INVALID_SOCKET, NULL,
		dpp_chirp->hash, dpp_chirp->hash_len);
	if (dpp_chirp_item) {
		WBD_INFO("Found DPP chirp item for enrollee "MACF"\n",
			ETHERP_TO_MACF(dpp_chirp->enrollee_mac));
		goto end;
	}
	WBD_INFO("Didn't find DPP chirp item for enrollee "MACF" after"
		"getting Aunthentication Request Message. Add it\n",
		ETHERP_TO_MACF(dpp_chirp->enrollee_mac));

	dpp_chirp_item = wbd_ds_dpp_chirp_item_add(info,
		(struct ether_addr*)dpp_chirp->enrollee_mac,
		dpp_chirp->hash, dpp_chirp->hash_len, &ret);
	WBD_ASSERT();
	eacopy(neighbor_al_mac, &dpp_chirp_item->proxy_agt_al_mac);

	WBD_INFO("New DPP onboarding attempt. So, connect to server for"
		"sending Authentication Request message to Hostapd for"
		"enrollee "MACF"\n", ETHERP_TO_MACF(dpp_chirp->enrollee_mac));
	/* Connect to the server */
	dpp_chirp_item->sockfd = wbd_connect_to_server(WBD_LOOPBACK_IP,
		info->hostapd_dpp_ctrl_tcp_port);
	if (dpp_chirp_item->sockfd == INVALID_SOCKET) {
		WBD_WARNING("Failed to connect to Hostapd server. ipaddr[%s]"
			"portno[%d]\n", WBD_LOOPBACK_IP, info->hostapd_dpp_ctrl_tcp_port);
		ret = WBDE_SOCK_ERROR;
		goto end;
	}
	WBD_INFO("Master created SOCKET %d to connect to Hostapd server"
		"ipaddr[%s] portno[%d]\n ", dpp_chirp_item->sockfd,
		WBD_LOOPBACK_IP, info->hostapd_dpp_ctrl_tcp_port);

	/* Add new socket to scheduler */
	BCM_USCHED_SETFDMASK(fdbits, BCM_USCHED_MASK_READFD);
	ret = bcm_usched_add_fd_schedule(info->hdl, dpp_chirp_item->sockfd, fdbits,
		wbd_master_process_dpp_tcp_client_rx, (void*)dpp_chirp_item);
	if (ret != BCM_USCHEDE_OK) {
		WBD_WARNING("Failed to add client socket %d to scheduler. Error : %s\n",
			dpp_chirp_item->sockfd, bcm_usched_strerror(ret));
		goto end;
	}

	dpp_chirp_item->flags |= WBD_DPP_CHIRP_FLAGS_RECV_AUTH;
	dpp_chirp_item->flags |= WBD_DPP_CHIRP_FLAGS_DPP_CAP_STA;
	/* Send the proxied encap DPP message as DPP TCP message to Hostapd */
	ret = wbd_sock_send_dpp_tcp_message(dpp_chirp_item->sockfd, dpp_1905_encap->frame,
		dpp_1905_encap->frame_length);

end:
	/* If any error remove chirp item */
	if (ret != WBDE_OK) {
		wbd_ds_free_dpp_chirp_item(info, dpp_chirp_item);
	}
	WBD_EXIT();
	return;
}

/* Process the DPP  Proxied Encap Message recieved from the Proxy Agent and send it to Hostapd */
static void
wbd_master_process_dpp_proxied_encap(i5_1905_encap_dpp_t *dpp_1905_encap,
	i5_dpp_chirp_value_t *dpp_chirp, unsigned char *neighbor_al_mac)
{
	int ret = WBDE_OK;
	wbd_info_t *info = (wbd_info_t*)wbd_get_ginfo();
	wbd_dpp_chirp_item_t *dpp_chirp_item;
	WBD_ENTER();

	WBD_INFO("Received Proxied Encap DPP Message from "MACF". Flags[0x%x], EnrolleMAC["MACF"], "
		"Frame Type[%d], Frame Length[%d]\n",
		ETHERP_TO_MACF(neighbor_al_mac), dpp_1905_encap->flags,
		ETHERP_TO_MACF(dpp_1905_encap->enrollee_mac), dpp_1905_encap->frame_type,
		dpp_1905_encap->frame_length);

	/* Process reconfig announcement frame recieved as proxied encap message */
	if (dpp_1905_encap->frame_type == I5_DPP_PUB_AF_RECONFIG_ANNOUNCEMENT) {
		wbd_master_process_reconfig_announcement(dpp_1905_encap, neighbor_al_mac);
		ret = WBDE_OK;
		goto end;
	} else if (dpp_1905_encap->frame_type == I5_DPP_PUB_AF_AUTHENTICATION_REQ) {
		/* Controller will receive authentication request in proxied encap message from
		 * proxy agent only incase of DPP capable STA acting as initiator. Process and
		 * send it to Hostapd.
		 */
		wbd_master_process_authentication_request(dpp_1905_encap, dpp_chirp,
			neighbor_al_mac);
		ret = WBDE_OK;
		goto end;
	}

	/* Find the chirp item which gets created when controller receives Chirp Notification
	 * Message from proxy agent to send the proxied encap messages on same socket
	 */
	dpp_chirp_item = wbd_ds_find_dpp_chirp(info, INVALID_SOCKET,
		(struct ether_addr*)dpp_1905_encap->enrollee_mac, NULL, 0);
	if (!dpp_chirp_item) {
		WBD_WARNING("Didn't find DPP chirp item for enrollee "MACF" to send DPP TCP "
			"message to Hostapd of type %u\n",
			ETHERP_TO_MACF(dpp_1905_encap->enrollee_mac), dpp_1905_encap->frame_type);
		ret = 1;
		goto end;
	}

	/* Do not send data if the socket is invalid */
	if (dpp_chirp_item->sockfd == INVALID_SOCKET) {
		WBD_WARNING("Client Socket is Invalid for enrollee "MACF" to send DPP TCP message "
			"to Hostapd of type %u\n",
			ETHERP_TO_MACF(dpp_1905_encap->enrollee_mac), dpp_1905_encap->frame_type);
		ret = WBDE_SOCK_ERROR;
		goto end;
	}

	/* Send the proxied encap DPP message as DPP TCP message to Hostapd */
	ret = wbd_sock_send_dpp_tcp_message(dpp_chirp_item->sockfd, dpp_1905_encap->frame,
		dpp_1905_encap->frame_length);

end:
	/* If any error clear the DPP onboarding state by removing chirp item */
	if (ret != WBDE_OK) {
		wbd_ds_clear_master_dpp_onboarding_state(dpp_chirp_item);
	}
	WBD_EXIT();
	return;
}

/* Process Direct Encap DPP Message recieved from the Enrollee Agent, and send it to Hostapd */
static void
wbd_master_process_dpp_direct_encap_common(i5_direct_encap_dpp_t *dpp_direct_encap,
	unsigned char *neighbor_al_mac)
{
	int ret = WBDE_OK;
	wbd_info_t *info = (wbd_info_t*)wbd_get_ginfo();
	wbd_dpp_chirp_item_t *dpp_chirp_item = NULL;
	WBD_ENTER();

	WBD_ASSERT_ARG(dpp_direct_encap, WBDE_INV_ARG);

	WBD_INFO("Controller Received Direct Encap DPP Message from Enrollee Agent["MACF"]"
		": Frame Type[%u], Frame Length[%d]. Forward it to Hostapd.\n",
		ETHERP_TO_MACF(neighbor_al_mac),
		dpp_direct_encap->frame_type, dpp_direct_encap->frame_length);

	/* Find chirp item matching Enrollee Agent AL MAC */
	dpp_chirp_item = wbd_ds_find_dpp_chirp(info, INVALID_SOCKET,
		(struct ether_addr*)neighbor_al_mac, NULL, 0);

	if (!dpp_chirp_item) {
		WBD_WARNING("Didn't find DPP chirp item for Enrollee Agent["MACF"] to send "
			"DPP TCP message to Hostapd. Frame Type[%u]\n",
			ETHERP_TO_MACF(neighbor_al_mac), dpp_direct_encap->frame_type);
		ret = WBDE_INV_ARG;
		goto end;
	}

	/* If the socket is invalid Controller cannot send the data to Hostapd */
	if (dpp_chirp_item->sockfd == INVALID_SOCKET) {
		WBD_WARNING("Client Socket is Invalid for Enrollee Agent["MACF"] to send "
			"DPP TCP message to Hostapd. Frame Type[%u]\n",
			ETHERP_TO_MACF(neighbor_al_mac), dpp_direct_encap->frame_type);
		ret = WBDE_SOCK_ERROR;
		goto end;
	}

	/* Send the Direct Encap DPP message as DPP TCP message to Hostapd */
	ret = wbd_sock_send_dpp_tcp_message(dpp_chirp_item->sockfd, dpp_direct_encap->frame,
		dpp_direct_encap->frame_length);

end:
	/* If any error clear the DPP onboarding state by removing chirp item */
	if (ret != WBDE_OK) {
		wbd_ds_clear_master_dpp_onboarding_state(dpp_chirp_item);
	}
	WBD_EXIT();
	return;
}

/* Process DPP Peer Discovery Request Frame recieved from Enrollee Agent */
static void
wbd_master_process_dpp_direct_peer_disc_req(i5_direct_encap_dpp_t *dpp_direct_encap,
	unsigned char *neighbor_al_mac)
{
	wbd_info_t *info = wbd_get_ginfo();
	char dpp_netaccess_key[I5_DPP_PARAMS_MAX_SIZE] = {0};
	WBD_ENTER();

	WBD_INFO("Controller Received DPP Peer Discovery Request Frame from "MACF". "
		"Process it. payload[%p] payload_len[%d]\n",
		ETHERP_TO_MACF(neighbor_al_mac),
		dpp_direct_encap->frame, dpp_direct_encap->frame_length);

	/* If any of the BSS has AKM as DPP, then we should send DPP credentials(connector) in BSS
	 * configuration response. These credentials has to be derived using public key of peer.
	 * Netaccess Key inside the connector has public key. So, get the public key and self sign
	 * the BSS using that public key
	 */
	wbd_get_dpp_netaccess_key_from_peer_discovery(dpp_direct_encap->frame,
		dpp_direct_encap->frame_length, dpp_netaccess_key, sizeof(dpp_netaccess_key));
	WBD_DEBUG("dpp_netaccess_key %s\n", dpp_netaccess_key);

	/* Self signing means, send a request to hostapd to generate the DPP credentials.
	 * The Hostapd will send the crednetials as events which will be received through socket.
	 * From WBD what we are doing is when we do self sign for the BSS, we store the AL MAC of
	 * the peer in HAPD control handle, when we get the event we derive NVRAM name from that
	 * AL MAC to store the DPP connecotor. So, we cannot handle multiple peer's at same time as
	 * we dont get AL MAC in the event from hostapd. So, we are not processing further with the
	 * other agent if the self sign count is not 0. Master increments slef_sign_count for each
	 * self sign call to hostapd and decrements it when we receive all the credentials for that
	 * BSS.
	 */
	if (info->hapd_ctrl_hdl.self_sign_count) {
		WBD_INFO("Do not proceed with NIP as the controller yet to receive DPP "
			"credentials for %d BSS for neighbor "MACF"\n",
			info->hapd_ctrl_hdl.self_sign_count,
			ETHERP_TO_MACF(info->hapd_ctrl_hdl.pub_key_al_mac));
		goto end;
	}
	wbd_master_self_sign_bss_names(&info->hapd_ctrl_hdl, neighbor_al_mac, dpp_netaccess_key);

	/* Process NIP, Controller Process Peer Discovery Req Frame, Send Peer Discovery Resp */
	WBD_INFO("Controller Processing Network Introduction Protocol to derive PMKSA "
		"for Peer Device["MACF"]\n", ETHERP_TO_MACF(neighbor_al_mac));
	wbd_hapd_send_map_add_dev(info, neighbor_al_mac, dpp_direct_encap);

end:
	WBD_EXIT();
	return;
}

/* Process the Direct Encap DPP Message recieved from the Enrollee Agent */
static void
wbd_master_process_dpp_direct_encap(i5_direct_encap_dpp_t *dpp_direct_encap,
	unsigned char *neighbor_al_mac)
{
	wbd_dpp_pub_act_frame_t *pub_ptr;
	WBD_ENTER();

	/* Decode DPP Action Frame Header */
	pub_ptr = (wbd_dpp_pub_act_frame_t *)dpp_direct_encap->frame;
	WBD_INFO("Controller Received Direct Encap DPP Message from "MACDBG". "
		"Action[%d] Length[%d]\n", MAC2STRDBG(neighbor_al_mac),
		pub_ptr->action, dpp_direct_encap->frame_length);

	switch (pub_ptr->action) {

		case WBD_DPP_PUB_AF_GAS_INITIAL_REQ:
		case WBD_DPP_PUB_AF_GAS_INITIAL_RESP:
		{
			/* Process DPP GAS Public Action Frame Received from Enrollee Agent */
			wbd_master_process_dpp_direct_encap_common(
				dpp_direct_encap, neighbor_al_mac);
			break;
		}

		case DOT11_PUB_ACTION_VENDOR_SPEC:
		{
			/* Process DPP Public Action Frame Received from Enrollee Agent */
			dpp_direct_encap->frame_type = pub_ptr->dpp_frame_type;
			switch (dpp_direct_encap->frame_type) {

				case I5_DPP_PUB_AF_PEER_DISCOVERY_REQ:
					wbd_master_process_dpp_direct_peer_disc_req(
						dpp_direct_encap, neighbor_al_mac);
					break;

				default:
					wbd_master_process_dpp_direct_encap_common(
						dpp_direct_encap, neighbor_al_mac);
					break;
			}
			break;
		}

		default:
		{
			WBD_INFO("Unknown Action Frame Received from Enrollee Agent. "
				"Skip Processing.\n");
			break;
		}
	}

	WBD_EXIT();
	return;
}

/* Got chirp notification message. Send it to Hostapd */
static void
wbd_ieee1905_dpp_chirp_notification_cb(i5_dpp_chirp_value_t *dpp_chirp,
	unsigned char *neighbor_al_mac)
{
	wbd_master_process_dpp_chirp_notification(dpp_chirp, neighbor_al_mac);
}

/* Got Proxied Encap DPP Message. Send it to Hostapd */
static void
wbd_ieee1905_dpp_proxied_encap_cb(i5_1905_encap_dpp_t *dpp_1905_encap,
	i5_dpp_chirp_value_t *dpp_chirp, unsigned char *neighbor_al_mac)
{
	wbd_master_process_dpp_proxied_encap(dpp_1905_encap, dpp_chirp, neighbor_al_mac);
}

/* Got Direct Encap DPP Message. Process it. */
static void
wbd_ieee1905_dpp_direct_encap_cb(i5_direct_encap_dpp_t *dpp_direct_encap,
	unsigned char *neighbor_al_mac)
{
	wbd_master_process_dpp_direct_encap(dpp_direct_encap, neighbor_al_mac);
}

/* Callback from ieee1905 to parse dpp config request obj */
static void
wbd_ieee1905_parse_dpp_config_req_obj_cb(void *obj, i5_bss_config_req_attrs_t *out_attrs)
{
	int ret = WBDE_OK;

	WBD_ENTER();

	WBD_ASSERT_ARG(obj, WBDE_INV_ARG);
	WBD_ASSERT_ARG(out_attrs, WBDE_INV_ARG);

	(void)wbd_json_parse_dpp_config_req_obj(obj, out_attrs);

end:
	WBD_EXIT();
}

/* Callback function to create JSON encoded dpp config resp obj */
static void
wbd_ieee1905_create_dpp_config_resp_obj_cb(ieee1905_client_bssinfo_type *bss_info,
	char **obj, unsigned int *obj_len)
{
	int ret = WBDE_OK;
	char *config_resp_obj;

	WBD_ENTER();
	WBD_ASSERT_ARG(bss_info, WBDE_INV_ARG);
	WBD_ASSERT_ARG(obj, WBDE_INV_ARG);
	WBD_ASSERT_ARG(obj_len, WBDE_INV_ARG);

	*obj = NULL;
	*obj_len = 0;

	config_resp_obj = wbd_json_create_dpp_config_resp_obj(bss_info);
	if (config_resp_obj) {
		*obj = config_resp_obj;
		*obj_len = strlen(config_resp_obj);
		WBD_DEBUG("DPP config resp obj %s \n", *obj);
	}
end:
	WBD_EXIT();
}

/* Callback from IEEE 1905 module to process 1905 AP-Autoconfiguration Search Chirp by
 * controller
 */
static int
wbd_ieee1905_process_ap_auto_config_search_chirp_cb(i5_dpp_chirp_value_t *peer_dpp_chirp,
	unsigned char *neighbor_al_mac)
{
	int ret = WBDE_OK, peer_bi_id = 0;
	unsigned char *pkhash_chirp = NULL;
	wbd_dpp_bootstrap_item_t *dpp_bootstrap_item = NULL;
	wbd_info_t *info = wbd_get_ginfo();
	WBD_ENTER();

	WBD_ASSERT_ARG(peer_dpp_chirp, WBDE_INV_ARG);
	WBD_ASSERT_ARG(peer_dpp_chirp->hash, WBDE_INV_ARG);
	WBD_ASSERT_ARG(peer_dpp_chirp->hash_len, WBDE_INV_ARG);
	pkhash_chirp = &peer_dpp_chirp->hash[0];

	if (WBD_MSGLEVL_DEBUG_ENAB) {
		prhex("Controller Received Peer Chirp in AP-Autoconfiguration Search",
			peer_dpp_chirp->hash, peer_dpp_chirp->hash_len);
	}

	/* Controller finds Enrollee's DPP Chirp in its Local Bootstrap List */
	dpp_bootstrap_item = wbd_ds_find_dpp_bootstrap_item(info, NULL, pkhash_chirp);
	peer_bi_id = (dpp_bootstrap_item ? dpp_bootstrap_item->bi_id : 0);
	WBD_INFO("%s : Find Peer Bootstrap ID[%d] URI[%s] matching with ChirpHash\n",
		wbderrorstr(dpp_bootstrap_item ? WBDE_OK : -1), peer_bi_id,
		(dpp_bootstrap_item ? dpp_bootstrap_item->uri : ""));

	if (peer_bi_id) {

		/* Process Matching Ethernet Enrollee Chirp found in AP-AutoconfigSearch */
		wbd_master_process_ap_auto_config_search_chirp(peer_dpp_chirp, neighbor_al_mac);
	}
end:
	WBD_EXIT();
	return peer_bi_id;
}

/* Got Error Response Message. Process it. */
static void
wbd_ieee1905_process_err_resp_msg_cb()
{
	ieee1905_err_code_t *err_resp = NULL;
	ieee1905_glist_t *err_code_list =
		(&((i5_config_type*)ieee1905_get_i5_config())->err_code_list);
	WBD_ENTER();

	foreach_iglist_item(err_resp, ieee1905_err_code_t, *err_code_list) {

		WBD_INFO("Controller Process Error Response Msg : ReasonCode[0x%02x] "
			"BSSID["MACDBG"] service_prio_rule_id[%d] qm_id[%d]\n",
			err_resp->err_code, MAC2STRDBG(err_resp->bssid),
			err_resp->service_prio_rule_id, err_resp->qm_id);
	}
	WBD_EXIT();
}

/* Got QoS Management Notification Message. Process it. */
static void
wbd_ieee1905_process_qosmgmt_notif_msg_cb(i5_qosmgmt_notif_msg_t *in_qosmgmt_notif,
	unsigned char *neighbor_al_mac)
{
	i5_qosmgmt_desc_t *qosmgmt_desc = NULL;
	ieee1905_glist_t *qosmgmt_desc_list = (&in_qosmgmt_notif->qosmgmt_desc_list);
	i5_serv_prio_req_msg_t sp_req;
	i5_dm_network_topology_type *ctlr_topology;
	i5_dm_device_type *iter_dev;
	WBD_ENTER();

	WBD_INFO("Controller Received QoS Management Notification Message from "MACF"\n",
		ETHERP_TO_MACF(neighbor_al_mac));

	/* Init Service Prioritization Request Message */
	ieee1905_init_serv_prio_req_msg(&sp_req);

	/* Check if Valid, QoS Management Descriptor Items are Avalilable */
	foreach_iglist_item(qosmgmt_desc, i5_qosmgmt_desc_t, *qosmgmt_desc_list) {

		WBD_INFO("Controller Process QoS Management Descriptor : QMID[%d] "
			"BSSID["MACDBG"] STA_MAC["MACDBG"] "
			"Descriptor_Len[%d] Descriptor_Type[%s]\n",
			qosmgmt_desc->qm_id, MAC2STRDBG(qosmgmt_desc->bssid),
			MAC2STRDBG(qosmgmt_desc->client_mac), qosmgmt_desc->descriptor_len,
			WBD_DESC_TYPE_STR(qosmgmt_desc->descriptor));
		if (WBD_MSGLEVL_DEBUG_ENAB) {
			prhex("Controller Received QoS Management Descriptor",
				qosmgmt_desc->descriptor, qosmgmt_desc->descriptor_len);
		}

		/* If QoS Management Descriptor is of Type MSCS/SCS */
		if (WBD_IS_DESC_TYPE_MSCS_OR_SCS(qosmgmt_desc->descriptor)) {

			/* Add Descriptor to Service Prioritization Request Msg Descriptor List */
			ieee1905_add_qosmgmt_desc_to_list(&sp_req.qosmgmt_desc_list,
				qosmgmt_desc->qm_id,
				qosmgmt_desc->bssid, qosmgmt_desc->client_mac,
				qosmgmt_desc->descriptor, qosmgmt_desc->descriptor_len);
			WBD_INFO("Added MSCS/SCS Type QoS Management Descriptor "
				"for QMID[%d]\n", qosmgmt_desc->qm_id);
		}
	}

	/* If New Service Prioritization Request Msg Descriptor List is empty, Skip Broadcast */
	if (sp_req.qosmgmt_desc_list.count <= 0) {
		WBD_INFO("Controller Received QoS Management Notification Message "
			"from "MACF", Do not contains any MSCS/SCS Elements "
			"to forward to Agents.\n", ETHERP_TO_MACF(neighbor_al_mac));
		goto end;
	}
	WBD_INFO("Controller Broadcasting Service Prioritization Request Message "
		"on Receipt of QoS Management Notification Message from "MACF"\n",
		ETHERP_TO_MACF(neighbor_al_mac));

	ctlr_topology = (i5_dm_network_topology_type *)ieee1905_get_datamodel();

	/* Broadcast Service Prioritization Request Message to all Agents */
	foreach_i5glist_item(iter_dev, i5_dm_device_type, ctlr_topology->device_list) {

		/* Send to Only Agents other than Sender Agent */
		if (!I5_IS_MULTIAP_AGENT(iter_dev->flags)) {
			continue;
		}
		if (eacmp(neighbor_al_mac, iter_dev->DeviceId) == 0) {
			continue;
		}

		/* Send Service Prioritization Request Message */
		i5MessageServicePrioritizationRequestSend(iter_dev, &sp_req);
		WBD_INFO("Controller Broadcasting Service Prioritization Request Message "
			"to "MACF"\n", ETHERP_TO_MACF(iter_dev->DeviceId));
	}

	/* Clean up after sending Service Prioritization Request Message */
	ieee1905_cleanup_serv_prio_req_msg(&sp_req);

end:
	WBD_EXIT();
}

/* Callback from IEEE 1905 module to send chanel selection request to Repeater on
 * that interface
 */
static void
wbd_ieee1905_send_channel_select_req_cb(i5_dm_device_type *i5_device,
	unsigned char *InterfaceId)
{
	wbd_device_item_t *device_vndr;
	WBD_ENTER();

	if (!i5_device) {
		return;
	}

	device_vndr = (wbd_device_item_t*)i5_device->vndr_data;
	if (device_vndr->flags &
		(WBD_DEV_FLAG_CHAN_SELECT_TIMER | WBD_DEV_FLAG_CHAN_PREFERENCE_TIMER)) {
		WBD_INFO("Channel selection timer is in progress. Skip Interface specific"
			"channel selection request  device_vndr->flags[%x]\n",
			device_vndr->flags);
		goto end;
	}

	/* send channel selection request for this radio mac */
	wbd_master_send_channel_selection_request(wbd_get_ginfo(),
		i5_device, InterfaceId);

end:
	WBD_EXIT();
}

/* Register ieee1905 callbacks. */
static void
wbd_master_register_ieee1905_callbacks(ieee1905_call_bks_t *cbs)
{
	cbs->device_init = wbd_ieee1905_device_init_cb;
	cbs->device_update = wbd_ieee1905_device_update_cb;
	cbs->device_deinit = wbd_ieee1905_device_deinit_cb;
	cbs->bss_init = wbd_ieee1905_bss_init_cb;
	cbs->bss_deinit = wbd_ieee1905_bss_deinit_cb;
	cbs->client_init = wbd_ieee1905_sta_added_cb;
	cbs->client_deinit = wbd_ieee1905_sta_removed_cb;
	cbs->interface_init = wbd_ieee1905_interface_init_cb;
	cbs->interface_deinit = wbd_ieee1905_interface_deinit_cb;
	cbs->assoc_sta_metric_resp = wbd_ieee1905_assoc_sta_metric_resp_cb;
	cbs->unassoc_sta_metric_resp = wbd_ieee1905_unassoc_sta_metric_resp_cb;
	cbs->beacon_metric_resp = wbd_ieee1905_beacon_metric_resp_cb;
	cbs->ap_configured = wbd_ieee1905_ap_configured_cb;
	cbs->recv_chan_selection_resp = wbd_ieee1905_recv_chan_selection_response_cb;
	cbs->operating_chan_report = wbd_ieee1905_operating_channel_report_cb;
	cbs->get_interface_info = wbd_ieee1905_get_interface_info_cb;
	cbs->steering_btm_rpt = wbd_ieee1905_steering_btm_report_cb;
	cbs->operating_channel_dfs_update = wbd_ieee1905_operating_channel_dfs_update_cb;
	cbs->nonoperable_channel_update = wbd_ieee1905_nonoperable_channel_update_cb;
	cbs->process_tunneled_msg = wbd_ieee1905_process_tunneled_msg_cb;
	cbs->channel_scan_rpt = wbd_ieee1905_channel_scan_rpt_cb;
	cbs->ap_auto_config_resp = wbd_ieee1905_ap_auto_config_resp_cb;
	cbs->process_cac_complete = wbd_ieee1905_process_cac_complete_cb;
	cbs->process_cac_status = wbd_ieee1905_process_cac_status_cb;
	cbs->dpp_chirp_notification = wbd_ieee1905_dpp_chirp_notification_cb;
	cbs->dpp_proxied_encap = wbd_ieee1905_dpp_proxied_encap_cb;
	cbs->dpp_direct_encap = wbd_ieee1905_dpp_direct_encap_cb;
	cbs->parse_dpp_config_req_obj = wbd_ieee1905_parse_dpp_config_req_obj_cb;
	cbs->get_dpp_config_resp_obj = wbd_ieee1905_create_dpp_config_resp_obj_cb;
	cbs->encap_1905_eapol = wbd_ieee1905_encap_1905_eapol_cb;
	cbs->process_ap_auto_config_search_chirp =
		wbd_ieee1905_process_ap_auto_config_search_chirp_cb;
	cbs->process_dpp_bootstrap_uri_obj = wbd_ieee1905_process_dpp_bootstrap_uri_obj_cb;
	cbs->notify_command = wbd_ieee1905_notify_command_cb;
	cbs->process_err_resp_msg = wbd_ieee1905_process_err_resp_msg_cb;
	cbs->process_qosmgmt_notif_msg = wbd_ieee1905_process_qosmgmt_notif_msg_cb;
	cbs->send_channel_select_req = wbd_ieee1905_send_channel_select_req_cb;
}

/* Initialize the blanket module */
static void
wbd_master_init_blanket_module()
{
	blanket_module_info_t bkt_info;

	/* Initialize blanket module */
	bzero(&bkt_info, sizeof(bkt_info));
	bkt_info.msglevel = blanket_get_config_val_uint(NULL, NVRAM_BKT_MSGLEVEL,
		BKT_DEBUG_DEFAULT);
	blanket_module_init(&bkt_info);
}

/* Create Traffic separation policy from NVRAM */
static int
wbd_master_fill_vlan_policy(ieee1905_config *config, uint16 sec_vlan_id)
{
	unsigned short vlan_id;
	unsigned char map;
	char name[NVRAM_MAX_VALUE_LEN], *nvval, *next = NULL, prefix[NVRAM_MAX_VALUE_LEN+2] = {0};
	ieee1905_ssid_type ssid;
	ieee1905_ts_policy_t *ts_policy = NULL;
	int is_guest_present = 0, ret = -1;
	WBD_ENTER();

	/* Read BSS info names */
	nvval = blanket_nvram_safe_get(NVRAM_MAP_BSS_NAMES);
	if (strlen(nvval) <= 0) {
		WBD_WARNING("NVRAM[%s] Not set. Cannot read BSS details\n", NVRAM_MAP_BSS_NAMES);
		goto end;
	}

	/* For each bss info names */
	foreach(name, nvval, next) {

		snprintf(prefix, sizeof(prefix), "%s_", name);

		map = (unsigned char)blanket_get_config_val_uint(prefix,
			NVRAM_MAP, 0);
		/* No trafic seration, if the bss is not Fronthaul */
		if (!(map & IEEE1905_MAP_FLAG_FRONTHAUL)) {
			continue;
		}
		/* If its guest, set the variable */
		if (map & IEEE1905_MAP_FLAG_GUEST) {
			is_guest_present = 1;
		}

		vlan_id = (unsigned short)blanket_get_config_val_uint(prefix,
			NVRAM_MAP_VLAN_ID, 0);
		/* If VLAN ID is not specified use default VLAN ID's. For non guest, use primary
		 * vlan id else use secondary vlan id
		 */
		if (vlan_id == 0) {
			if (map & IEEE1905_MAP_FLAG_GUEST) {
				vlan_id = sec_vlan_id;
			} else {
				vlan_id = config->prim_vlan_id;
			}
		}

		/* Add VLAN ID to policy list. this return the pointer to the policy if added
		 * successfully or if the VLAN ID is already present in the list
		 */
		WBD_INFO("VLAN ID[%d] for prefix[%s]\n", vlan_id, prefix);
		ts_policy = i5DmAddVLANIDToList(&config->ts_policy_list, vlan_id);
		if (ts_policy == NULL) {
			WBD_WARNING("For prefix[%s] Failed to add VLAN ID[%d] to list\n",
				prefix, vlan_id);
			goto end;
		}

		bzero(&ssid, sizeof(ssid));
		nvval = blanket_nvram_prefix_safe_get(prefix, NVRAM_SSID);
		strlcpy((char *)ssid.SSID, nvval, sizeof(ssid.SSID));
		ssid.SSID_len = strlen((char *)ssid.SSID);

		/* Add SSID to the VLAN policy list */
		WBD_INFO("VLAN ID[%d] for prefix[%s] ssid[%s] len[%d]\n", vlan_id, prefix,
			ssid.SSID, ssid.SSID_len);
		if (i5DmAddSSIDToList(&config->ts_policy_list, &ts_policy->ssid_list,
			&ssid) == NULL) {
			WBD_WARNING("For VLAN ID[%d] prefix[%s] Failed to add SSID[%s] of len[%d] "
				"to list\n", vlan_id, prefix, ssid.SSID, ssid.SSID_len);
			goto end;
		}
	}

	if (is_guest_present) {
		config->flags |= I5_INIT_FLAG_TS_ACTIVE;
		WBD_INFO("Guest Enabled. Primary VLAN ID[%d] Default PCP[%d] Flags[%x]\n\n",
			config->prim_vlan_id, config->default_pcp, config->flags);
		ret = 0;
	} else {
		WBD_INFO("Guest is not enabled\n");
	}

end:
	WBD_EXIT();
	return ret;
}
/* Read the Update Media Info configuration */
static void
wbd_master_read_flag_config(ieee1905_config *config)
{
	uint16 flags = 0;
	WBD_ENTER();

	/* Get NVRAM : wbd_master_flags */
	flags = blanket_get_config_val_uint(NULL, WBD_NVRAM_MASTER_FLAGS, 0);
	if (flags & WBD_NVRAM_FLAGS_MASTER_DONT_UPDATE_MEDIA_INFO) {
		config->flags |= I5_INIT_FLAG_DONT_UPDATE_MEDIA_INFO;
	}

	WBD_EXIT();
}

/* Read the VLAN(Traffic separation) configuration */
static void
wbd_master_read_vlan_config(ieee1905_config *config)
{
	int ret = -1;
	uint16 sec_vlan_id;
	WBD_ENTER();

	ieee1905_glist_init(&config->ts_policy_list);

	wbd_get_basic_common_vlan_config(config, &sec_vlan_id);

	if (config->flags & I5_INIT_FLAG_TS_SUPPORTED) {
		ret = wbd_master_fill_vlan_policy(config, sec_vlan_id);
	}

	if (ret != WBDE_OK) {
		i5DmTSPolicyCleanup(&config->ts_policy_list);
		WBD_INFO("Failed to load traffic separation policy either due to guest is not "
			"enabled or failed to read the data\n");
	}

	WBD_EXIT();
}

/* Read the QoS Management Policy Configuration */
static void
wbd_master_read_qosmgmt_policy_config()
{
	ieee1905_qosmgmt_policy_t *qosmgmt_config = &i5_config.policyConfig.qosmgmt_config;
	char macstr[NVRAM_MAX_VALUE_LEN], *nvval, *next = NULL;
	struct ether_addr sta_mc;
	WBD_ENTER();

	i5DmQoSMgmtPolicyCleanup(qosmgmt_config);
	ieee1905_glist_init(&qosmgmt_config->mscs_disallowed_sta_list);
	ieee1905_glist_init(&qosmgmt_config->scs_disallowed_sta_list);

	/* Read MSCS Disallowed STA List from NVRAM */
	nvval = blanket_nvram_safe_get(NVRAM_QOSMGMT_MSCS_DISALLOWED_LIST);
	if (strlen(nvval) <= 0) {
		WBD_WARNING("NVRAM[%s] Not set. Cannot read List of MAC address of STAs "
			"for which MSCS operation is disallowed\n",
			NVRAM_QOSMGMT_MSCS_DISALLOWED_LIST);
		goto read_scs_blocklist;
	}

	/* For each MSCS Disallowed STA item */
	foreach(macstr, nvval, next) {
		if (!wbd_ether_atoe(macstr, &sta_mc)) {
			WBD_WARNING("Invalid MAC address: %s\n", macstr);
			continue;
		}
		i5DmAddMACInList(&qosmgmt_config->mscs_disallowed_sta_list,
			(unsigned char *)&sta_mc);
		WBD_INFO("MSCS Disallowed STA List : MAC[%d] = [%s]\n",
			qosmgmt_config->mscs_disallowed_sta_list.count, macstr);
	}

read_scs_blocklist:

	/* Read SCS Disallowed STA List from NVRAM */
	nvval = blanket_nvram_safe_get(NVRAM_QOSMGMT_SCS_DISALLOWED_LIST);
	if (strlen(nvval) <= 0) {
		WBD_WARNING("NVRAM[%s] Not set. Cannot read List of MAC address of STAs "
			"for which SCS operation is disallowed\n",
			NVRAM_QOSMGMT_SCS_DISALLOWED_LIST);
		goto end;
	}

	/* For each SCS Disallowed STA item */
	foreach(macstr, nvval, next) {
		if (!wbd_ether_atoe(macstr, &sta_mc)) {
			WBD_WARNING("Invalid MAC address: %s\n", macstr);
			continue;
		}
		i5DmAddMACInList(&qosmgmt_config->scs_disallowed_sta_list,
			(unsigned char *)&sta_mc);
		WBD_INFO("SCS Disallowed STA List : MAC[%d] = [%s]\n",
			qosmgmt_config->scs_disallowed_sta_list.count, macstr);
	}

end:
	WBD_EXIT();
}

/* Load the master. Allocate, Initialize and read all the configurations. This function will
 * get called for both load(initial bootup) as well for reload(CLI option). In case of reload
 * no need to reallocate any memory. So, make sure whether to call your changes in reload or not
 * whenever modifying this part or the functions called from here
 */
static int
wbd_master_load(bool reload)
{
	int ret = WBDE_OK;
	ieee1905_call_bks_t cbs;
	ieee1905_config config;
	i5_dm_network_topology_type *i5_topology;

	bzero(&cbs, sizeof(cbs));
	bzero(&config, sizeof(config));

	/* Allocate & Initialize the info structure */
	g_wbdinfo = wbd_info_init(&ret, wbd_get_ginfo(), reload);
	WBD_ASSERT_MSG("wbd_info_init failed: %d (%s)\n", ret, wbderrorstr(ret));

	wbd_master_read_flag_config(&config);
	wbd_master_read_vlan_config(&config);
	wbd_master_read_qosmgmt_policy_config();

	if (reload) {
		ieee1905_load_ts_policy_config(&config);
	} else {
		/* Allocate & Initialize Blanket Master structure object */
		ret = wbd_ds_blanket_master_init(g_wbdinfo);
		WBD_ASSERT_MSG("wbd_ds_blanket_master_init failed: %d (%s)\n",
			ret, wbderrorstr(ret));

		wbd_master_register_ieee1905_callbacks(&cbs);

		ret = ieee1905_module_init(g_wbdinfo, MAP_MODE_FLAG_CONTROLLER,
			(MAP_IS_CONTROLLER(g_wbdinfo->map_mode) ? 1 : 0), &cbs, &config);
		WBD_ASSERT();
	}

	/* If the guest is enabled, clean the traffic separation policy which is loaded to
	 * local variable
	 */
	if (config.flags & I5_INIT_FLAG_TS_ACTIVE) {
		i5DmTSPolicyCleanup(&config.ts_policy_list);
	}

	wbd_master_add_bssinfo_to_controller(reload);

	i5_topology = ieee1905_get_datamodel();
	i5_topology->bsta_mld_band = (uint8)blanket_get_config_val_uint(NULL,
		WBD_NVRAM_MAP_BSTA_MLD_BAND, I5_BAND_ALL);
	WBD_INFO("bSTA MLD Band 0x%x\n", i5_topology->bsta_mld_band);

	/* Initialize Master */
	ret = wbd_init_master(g_wbdinfo, reload);
	WBD_ASSERT_MSG("wbd_init_master failed: %d (%s)\n", ret, wbderrorstr(ret));

end:
	return ret;
}

/* Reload configurations and push it to all the agents */
void
wbd_master_reload()
{
	i5_dm_network_topology_type *i5_topology;
	i5_dm_device_type *i5_device;

	wbd_master_load(TRUE);

	/* send the renew so, that all the agents gets reconfigured */
	ieee1905_send_ap_autoconfig_renew(NULL);

	i5_topology = ieee1905_get_datamodel();

	/* Traverse Device List to send reconfiguration trigger message */
	foreach_i5glist_item(i5_device, i5_dm_device_type, i5_topology->device_list) {

		if (!(I5_IS_MULTIAP_AGENT(i5_device->flags))) {
			WBD_DEBUG("Device["MACF"] not agent. continue...\n",
				ETHERP_TO_MACF(i5_device->DeviceId));
			continue;
		}

		if ((i5_device->profile == ieee1905_map_profile0) ||
			(i5_device->profile == ieee1905_map_profile2)) {
			WBD_INFO("Device["MACF"] MAP Profile is %d. Not sending Reconfiguration "
				"Trigger Message\n",
				ETHERP_TO_MACF(i5_device->DeviceId), i5_device->profile);
			continue;
		}

		i5MessageReconfigurationTriggerSend(i5_device);
	}
}

/* If vendors want to send/receive additional vendor specific TLVs in any controller messages,
 * they can register their functions here
 */
static void
wbd_master_register_vendors()
{
	wbd_master_vndr_brcm_register();
}

/* main entry point */
int
main(int argc, char *argv[])
{
	int ret = WBDE_OK;
	int map_mode;
	int wbd_master_process_count = 0;
	char fname[WBD_MAX_BUF_256];

	/* wbd_master process duplicate checking */
	if ((wbd_master_process_count = proc_get_instance_count("wbd_master")) > 1) {
		WBD_ERROR("wbd_master process count=%d, already exist ... Aborting ..\n",
			wbd_master_process_count);
		goto end;
	}

	/* Set Process Name */
	WBDSTRNCPY(g_wbd_process_name, "wbd_master", sizeof(g_wbd_process_name));

	/* Copy and set file name */
	blanket_log_get_default_nvram_filename(fname, sizeof(fname));

	/* Filename exists remove to avoid duplication */
	if (remove(fname) != 0) {
		WBD_WARNING("Unable to delete %s: %s...\n", fname, strerror(errno));
	}

	map_mode = blanket_get_config_val_int(NULL, WBD_NVRAM_MULTIAP_MODE, MAP_MODE_FLAG_DISABLED);

	/* If the mode is not controller, the master exe should exit */
	if (!MAP_IS_CONTROLLER(map_mode)) {
		WBD_WARNING("Multi-AP Mode (%d) not configured as controller..\n", map_mode);
		goto end;
	}

	WBD_DEBUG("Starting wbd_master daemon...\n");

	/* Parse common cli arguments */
	wbd_parse_cli_args(argc, argv);

	/* Provide necessary info to debug_monitor for service restart */
	dm_register_app_restart_info(getpid(), argc, argv, NULL);

	wbd_master_init_blanket_module();

	ret = wbd_master_load(FALSE);
	WBD_ASSERT_MSG("Master Load Failed failed: %d (%s)\n", ret, wbderrorstr(ret));

	/* Initialize Hostapd Supplicant */
	ret = wbd_master_init_hostapd_supp(g_wbdinfo);
	WBD_ASSERT();

	wbd_master_register_vendors();

	blanket_start_multiap_messaging();

	/* WBD & 1905 are initialized properly. Now enable signal handlers */
	signal(SIGTERM, wbd_signal_hdlr);
	signal(SIGINT, wbd_signal_hdlr);
	signal(SIGPWR, wbd_master_tty_hdlr);

	/* Main loop which keeps on checking for the timers and fd's */
	wbd_run(g_wbdinfo->hdl);

end:
	/* Exit Master */
	wbd_exit_master(g_wbdinfo);
	WBD_DEBUG("Exited wbd_master daemon...\n");

	return ret;
}
