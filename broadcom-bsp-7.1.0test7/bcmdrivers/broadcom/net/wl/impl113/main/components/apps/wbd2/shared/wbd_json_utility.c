/*
 * WBD JSON format creation and parsing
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
 * $Id: wbd_json_utility.c 871270 2026-04-21 11:40:09Z $
 */

#include "wbd_json_utility.h"
#include "wbd_ds.h"
#include "wbd_com.h"
#include "ieee1905_utils.h"
#include "ieee1905_wlcfg.h"

#define JSON_SAFE_TOCKENER_PARSE(object_main, data, ERR, ret_val) \
		do { \
			object_main = json_tokener_parse(data); \
			if (object_main == NULL) { \
				WBD_JSON("Main %s\n", wbderrorstr(ERR)); \
				return ret_val; \
			} \
		} while (0)

#define JSON_SAFE_GET_DATAOBJ(object_main, object_data, TAG, ERR) \
		do { \
			object_data = json_object_object_get(object_main, TAG); \
			if (object_data == NULL) { \
				WBD_JSON("For Tag %s : Data %s\n", TAG, wbderrorstr(ERR)); \
				ret = ERR; \
				goto end; \
			} \
		} while (0)

/* ------------------------------ HEALPER FUNCTIONS ------------------------------------- */

/* Gets the int Value for the given tag name */
int
wbd_json_get_intval_fm_tag(json_object *object, char *tag)
{
	int ret = WBDE_OK;
	json_object *object_tag;
	WBD_ENTER();

	/* Validate arg */
	WBD_ASSERT_ARG(object, WBDE_JSON_NULL_OBJ);

	/* Get Data object */
	JSON_SAFE_GET_DATAOBJ(object, object_tag, tag, WBDE_JSON_NULL_OBJ);

	ret = json_object_get_int(object_tag);

end:
	WBD_EXIT();
	return ret;
}

/* Gets the boolean Value for the given tag name */
static bool
wbd_json_get_booleanval_fm_tag(json_object *object, char *tag, int *error)
{
	int ret = WBDE_OK;
	bool obj_val = 0;
	json_object *object_tag;
	WBD_ENTER();

	/* Validate arg */
	WBD_ASSERT_ARG(object, WBDE_JSON_NULL_OBJ);

	/* Get Data object */
	JSON_SAFE_GET_DATAOBJ(object, object_tag, tag, WBDE_JSON_NULL_OBJ);

	obj_val = json_object_get_boolean(object_tag);

end:
	if (error) {
		*error = ret;
	}
	WBD_EXIT();
	return obj_val;
}

/* Gets the String Value for the given tag name */
int
wbd_json_get_stringval_fm_tag(json_object *object, char *tag, char *buf, int buflen)
{
	int ret = WBDE_OK;
	const char *tmpval;
	json_object *object_tag;
	WBD_ENTER();

	bzero(buf, buflen);

	/* Validate arg */
	WBD_ASSERT_ARG(object, WBDE_JSON_NULL_OBJ);

	/* Get Data object */
	JSON_SAFE_GET_DATAOBJ(object, object_tag, tag, WBDE_JSON_NULL_OBJ);

	tmpval = json_object_get_string(object_tag);
	if (tmpval)
		snprintf(buf, buflen, "%s", tmpval);

	if (strlen(buf) <= 0) {
		WBD_JSON("%s for Tag[%s]\n", wbderrorstr(WBDE_JSON_INV_TAG_VAL), tag);
		ret = WBDE_JSON_INV_TAG_VAL;
		goto end;
	}

end:
	WBD_EXIT();
	return ret;
}

/* Gets the Allocated String Value for the given tag name */
static char*
wbd_json_get_malloced_stringval_fm_tag(json_object *object, char *tag)
{
	int ret = WBDE_OK;
	uint32 len = 0;
	const char *tmpval;
	char* data = NULL;
	json_object *object_tag;
	WBD_ENTER();

	/* Validate arg */
	WBD_ASSERT_ARG(object, WBDE_JSON_NULL_OBJ);

	/* Get Data object */
	JSON_SAFE_GET_DATAOBJ(object, object_tag, tag, WBDE_JSON_NULL_OBJ);

	len = json_object_get_string_len(object_tag);
	if (len == 0) {
		WBD_JSON("%s for Tag[%s]\n", wbderrorstr(WBDE_JSON_INV_TAG_VAL), tag);
		ret = WBDE_JSON_INV_TAG_VAL;
		goto end;
	}

	data = (char*)wbd_malloc((len + 1), &ret);
	if (data == NULL) {
		goto end;
	}

	tmpval = json_object_get_string(object_tag);
	if (tmpval) {
		snprintf(data, (len + 1), "%s", tmpval);
	}

end:
	WBD_EXIT();
	return data;
}

/* Gets the JSON string from JSON object and retruns the strrdup string */
static char*
wbd_json_get_jsonstring_fm_object(json_object **object, bool free_object)
{
	char* data = NULL;
	const char* strdata = NULL;
	WBD_ENTER();

	strdata = json_object_to_json_string(*object);

	if (strdata) {
		data = strdup(strdata);
		WBD_JSON("Data : %s\n", data);
	}
	if (free_object)
		json_object_put(*object);

	WBD_EXIT();
	return data;
}

/* Converts ether_addr structure to MAC string and adds it to object */
static void
wbd_json_add_mac_to_object(json_object **object, char* tag, struct ether_addr *mac)
{
	char tmpmac[ETHER_ADDR_LEN * 3] = {0};
	WBD_ENTER();

	snprintf(tmpmac, (ETHER_ADDR_LEN * 3), MACF, ETHERP_TO_MACF(mac));
	json_object_object_add(*object, tag, json_object_new_string(tmpmac));

	WBD_EXIT();
}

/* Get the ether_addr structure obj from JSON object & TAG */
static int
wbd_json_get_mac_fm_object(json_object *object, char *tag, struct ether_addr *mac)
{
	int ret = WBDE_OK;
	char tmpmac[ETHER_ADDR_LEN * 3] = {0};
	WBD_ENTER();

	/* Validate arg */
	WBD_ASSERT_ARG(object, WBDE_JSON_NULL_OBJ);

	/* Get the MAC string from the JSON object */
	ret = wbd_json_get_stringval_fm_tag(object, tag, tmpmac, sizeof(tmpmac));
	WBD_ASSERT();

	/* Get & Validate MAC */
	WBD_GET_VALID_MAC(tmpmac, mac, "", WBDE_JSON_INV_TAG_VAL);

end:
	WBD_EXIT();
	return ret;
}

/* Parses the common header for command name and MAC address */
static int
wbd_json_parse_cmd_header(json_object *object, wbd_cmd_param_t *param)
{
	int ret = WBDE_OK;
	char tmpname[WBD_MAX_CMD_LEN] = {0};
	WBD_ENTER();

	/* Get the command name from the JSON object */
	ret = wbd_json_get_stringval_fm_tag(object, JSON_TAG_CMD, tmpname, sizeof(tmpname));
	WBD_ASSERT();

	param->cmdtype = wbd_get_command_id(tmpname);

	/* Get the src MAC address from the JSON object */
	wbd_json_get_mac_fm_object(object, JSON_TAG_SRC_MAC, &param->src_mac);

	/* Get the dst MAC address from the JSON object */
	wbd_json_get_mac_fm_object(object, JSON_TAG_DST_MAC, &param->dst_mac);

	/* Get valid Band from the JSON object */
	param->band = wbd_json_get_intval_fm_tag(object, JSON_TAG_BAND);
	if (!WBD_BAND_VALID((param->band))) {
		ret = WBDE_JSON_INV_TAG_VAL;
	}
end:
	WBD_EXIT();
	return ret;
}

/* Get the command ID from the json data */
wbd_com_cmd_type_t
wbd_json_parse_cmd_name(const void *data)
{
	int ret = WBDE_OK;
	json_object *object_main;
	int cmdid = -1;
	char tmpname[WBD_MAX_CMD_LEN] = {0};
	WBD_ENTER();

	/* Load Main object fm string data */
	JSON_SAFE_TOCKENER_PARSE(object_main, data, WBDE_JSON_NULL_OBJ, cmdid);

	/* Get the command name from the JSON object */
	ret = wbd_json_get_stringval_fm_tag(object_main, JSON_TAG_CMD, tmpname, sizeof(tmpname));
	WBD_ASSERT();

	cmdid = wbd_get_command_id(tmpname);

end:
	json_object_put(object_main);
	WBD_EXIT();
	return cmdid;
}

/* Get the CLI command ID from the json data */
wbd_com_cmd_type_t
wbd_json_parse_cli_cmd_name(const void *data)
{
	int ret = WBDE_OK;
	json_object *object_main;
	int cmdid = -1;
	char tmpname[WBD_MAX_CMD_LEN] = {0};
	WBD_ENTER();

	/* Load Main object fm string data */
	JSON_SAFE_TOCKENER_PARSE(object_main, data, WBDE_JSON_NULL_OBJ, cmdid);

	/* Get the command name from the JSON object */
	ret = wbd_json_get_stringval_fm_tag(object_main, JSON_TAG_CMD, tmpname, sizeof(tmpname));
	WBD_ASSERT();

	cmdid = wbd_get_cli_command_id(tmpname);

end:
	json_object_put(object_main);
	WBD_EXIT();
	return cmdid;
}

/* ------------------------------ HEALPER FUNCTIONS ------------------------------------- */

/* ------------------------------- CREATE FUNCTIONS ------------------------------------- */

/* Create CLI command request and get the JSON data in string format */
void*
wbd_json_create_cli_cmd(void *data)
{
	json_object *object_main;
	wbd_cli_send_data_t *cmdcli = (wbd_cli_send_data_t*)data;
	WBD_ENTER();

	object_main = json_object_new_object();

	json_object_object_add(object_main, JSON_TAG_CMD,
		json_object_new_string(wbd_get_cli_command_name(cmdcli->cmd)));

	json_object_object_add(object_main, JSON_TAG_CLI_SUBCMD,
		json_object_new_string(wbd_get_cli_sub_command_name(cmdcli->sub_cmd)));

	json_object_object_add(object_main, JSON_TAG_MAC, json_object_new_string(cmdcli->mac));

	json_object_object_add(object_main, JSON_TAG_ALMAC, json_object_new_string(cmdcli->almac));

	json_object_object_add(object_main, JSON_TAG_BSSID, json_object_new_string(cmdcli->bssid));

	json_object_object_add(object_main, JSON_TAG_BAND, json_object_new_int(cmdcli->band));

	json_object_object_add(object_main, JSON_TAG_CLI_STA_PRIORITY,
		json_object_new_int(cmdcli->priority));

	json_object_object_add(object_main, JSON_TAG_FLAGS, json_object_new_int(cmdcli->flags));

	json_object_object_add(object_main, JSON_TAG_MSGLEVEL,
		json_object_new_int(cmdcli->msglevel));

	json_object_object_add(object_main, JSON_TAG_DISABLE, json_object_new_int(cmdcli->disable));

	json_object_object_add(object_main, JSON_TAG_SSID, json_object_new_string(cmdcli->ssid));

	json_object_object_add(object_main, JSON_TAG_URI,
		json_object_new_string(cmdcli->uri ? cmdcli->uri : ""));

	WBD_EXIT();
	return wbd_json_get_jsonstring_fm_object(&object_main, TRUE);
}

/* Crete JSON object from master info */
char*
wbd_json_create_cli_info(wbd_info_t *info, wbd_cli_send_data_t *clidata)
{
	int band;
	char *outdata = NULL, *ptr;
	wbd_assoc_sta_item_t *assoc_sta = NULL;
	json_object *bssobj, *staobj, *dataobj, *mainobj;
	json_object *arr_stalist, *arr_2G, *arr_5GL, *arr_5GH;
	i5_dm_network_topology_type *i5_topology = NULL;
	i5_dm_device_type *device = NULL;
	i5_dm_interface_type *ifr = NULL;
	i5_dm_bss_type *bss = NULL;
	i5_dm_clients_type *client = NULL;

	WBD_ENTER();

	/* json objects */
	arr_2G = json_object_new_array();
	arr_5GL = json_object_new_array();
	arr_5GH = json_object_new_array();
	dataobj = json_object_new_object();
	mainobj = json_object_new_object();

	/* Get the info data from i5 topology */
	i5_topology = ieee1905_get_datamodel();
	foreach_i5glist_item(device, i5_dm_device_type, i5_topology->device_list) {
		foreach_i5glist_item(ifr, i5_dm_interface_type, device->interface_list) {
			int wbd_band, bw = 0;
			char chan_info[WBD_MAX_BUF_32] = {0};
			/* Skip non-wireless or interfaces with zero bss count */
			if (!I5_IS_IFR_WIRELESS(ifr->flags) ||
				!ifr->BSSNumberOfEntries) {
				continue;
			}
			wbd_band = ieee1905_get_band_from_channel(ifr->opClass,
				CHSPEC_CHANNEL(ifr->chanspec));
			band = WBD_BAND_DIGIT(wbd_band);

			if (CHSPEC_IS20(ifr->chanspec)) {
				bw = 20;
			} else if (CHSPEC_IS40(ifr->chanspec)) {
				bw = 40;
			} else if (CHSPEC_IS80(ifr->chanspec)) {
				bw = 80;
			} else if (CHSPEC_IS160(ifr->chanspec)) {
				bw = 160;
			} else if (CHSPEC_IS320(ifr->chanspec)) {
				bw = 320;
			} else {
				bw = 10;
				continue;	/* Invalid Chanspec just continue */
			}
			snprintf(chan_info, sizeof(chan_info), "%d/%d",
				wf_chspec_ctlchan(ifr->chanspec), bw);

			foreach_i5glist_item(bss, i5_dm_bss_type, ifr->bss_list) {
				char map[WBD_MAX_BUF_32] = {0};
				/* Fill bss(band/bssid/stalist) json object */
				bssobj = json_object_new_object();

				json_object_object_add(bssobj, JSON_TAG_BAND,
					json_object_new_int(band));
				wbd_json_add_mac_to_object(&bssobj, JSON_TAG_BSSID,
					(struct ether_addr*)&bss->BSSID);
				json_object_object_add(bssobj, JSON_TAG_SLAVE_TYPE,
					json_object_new_string("Bss"));
				json_object_object_add(bssobj, JSON_TAG_CHANNEL,
					json_object_new_string(chan_info));
				if (bss->mapFlags > 0) {
					char *ptr = " ";
					if (I5_IS_BSS_FRONTHAUL(bss->mapFlags)) {
						ptr = "FH";
					} else if (I5_IS_BSS_BACKHAUL(bss->mapFlags)) {
						ptr = "BH";
					}
					snprintf(map, sizeof(map), "%s", ptr);
				}
				json_object_object_add(bssobj, JSON_TAG_MAP_FLAGS,
					json_object_new_string(map));
				arr_stalist = json_object_new_array();
				foreach_i5glist_item(client, i5_dm_clients_type,
					bss->client_list) {
					int rssi = 0;
					/* Fill sta(mac/rssi/status) object */
					staobj = json_object_new_object();

					wbd_json_add_mac_to_object(&staobj, JSON_TAG_MAC,
						(struct ether_addr*)&client->mac);
					if (client->link_metric.rcpi[0] != 0) {
						rssi = WBD_RCPI_TO_RSSI(
							client->link_metric.rcpi[0]);
					}
					json_object_object_add(staobj, JSON_TAG_RSSI,
						json_object_new_int(rssi));
					assoc_sta = (wbd_assoc_sta_item_t*)client->vndr_data;
					if (assoc_sta) {
						ptr = (assoc_sta->status == WBD_STA_STATUS_STRONG) ?
							"STRONG":
							(assoc_sta->status == WBD_STA_STATUS_WEAK) ?
							"Weak" : " ";
					} else {
						ptr = " ";
					}
					json_object_object_add(staobj, JSON_TAG_STATUS,
						json_object_new_string(ptr));

					json_object_array_add(arr_stalist, staobj);
				}
				/* Add sta list to bssobj */
				json_object_object_add(bssobj, JSON_TAG_MACLIST, arr_stalist);
				/* Add bssobj to the band specific list */
				json_object_array_add(((wbd_band & WBD_BAND_LAN_2G) ? arr_2G :
					((wbd_band & WBD_BAND_LAN_5GL) ? arr_5GL :
					arr_5GH)), bssobj);
			}
		}
	}

	/* Add both band slave objects to data object */
	json_object_object_add(dataobj, JSON_TAG_FIVEG_LOW, arr_5GL);
	json_object_object_add(dataobj, JSON_TAG_FIVEG_HIGH, arr_5GH);
	json_object_object_add(dataobj, JSON_TAG_TWOG, arr_2G);

	/* Add both cmd tag and data object to main  object */
	json_object_object_add(mainobj, JSON_TAG_CMD, json_object_new_string("info"));
	json_object_object_add(mainobj, JSON_TAG_DATA, dataobj);

	/* Get the string from main json object */
	outdata = wbd_json_get_jsonstring_fm_object(&mainobj, TRUE);

	WBD_EXIT();

	return outdata;
}

/* Creates master logs in JSON format to display in UI. */
char*
wbd_json_create_cli_logs(wbd_info_t *info, wbd_cli_send_data_t *clidata)
{
	char *outdata = NULL, *logsdata = NULL;
	int logslen = WBD_MAX_BUF_8192 * 4;
	int ret = WBDE_OK;
	json_object *mainobj, *dataobj;

	WBD_ENTER();

	BCM_REFERENCE(ret);

	/* Validate info arg */
	WBD_ASSERT_ARG(info, WBDE_INV_ARG);

	logsdata = (char*)wbd_malloc(logslen, &ret);
	WBD_ASSERT();

	/* Fetch the logs from the master. */
	(void)wbd_ds_get_logs_from_master(info->wbd_master, logsdata, logslen);

	/* Create data obj and add master logs to it. */
	dataobj = json_object_new_object();
	json_object_object_add(dataobj, JSON_TAG_MASTER_LOGS, json_object_new_string(logsdata));

	/* Create main obj and add data obj to it. */
	mainobj = json_object_new_object();
	json_object_object_add(mainobj, JSON_TAG_CMD, json_object_new_string("logs"));
	json_object_object_add(mainobj, JSON_TAG_DATA, dataobj);

	/* Create json string from main obj. */
	outdata = wbd_json_get_jsonstring_fm_object(&mainobj, TRUE);

	free(logsdata);
	logsdata = NULL;

end:
	WBD_EXIT();

	return outdata;
}

/* Creates dpp config request obj for ieee1905 */
char*
wbd_json_create_dpp_config_req_obj()
{
	json_object *config_req;
	char *obj_str;
	char *device_name, *map_device_name;
	char buf[] = "BRCM Agent XXXXXXXX", *tmp;
	WBD_ENTER();

	/* Create config request object and add data to it */
	config_req = json_object_new_object();

	/* If nvram map_device_name is defined use it else check for wps_device_name.
	 * If both the nvrams are not defined generate it based on al mac.
	 */
	map_device_name = blanket_nvram_safe_get(NVRAM_MAP_DEVICE_NAME);
	if (map_device_name[0] == '\0') {
		map_device_name = blanket_nvram_safe_get(NVRAM_WPS_DEVICE_NAME);
	}
	device_name = map_device_name;
	if (device_name[0] == '\0') {
		unsigned char al_mac[IEEE1905_MAC_ADDR_LEN];

		tmp = blanket_nvram_safe_get(WBD_NVRAM_MULTIAP_ALMAC);
		if ((tmp[0] != '\0') && (sscanf(tmp, ""I5_MAC_SCANF"",
			I5_MAC_SCANF_PRM(al_mac)) == IEEE1905_MAC_ADDR_LEN)) {
			snprintf(buf, sizeof(buf), "BRCM Agent %02x%02x", al_mac[4], al_mac[5]);
		}
		device_name = buf;
	}
	json_object_object_add(config_req, JSON_TAG_NAME, json_object_new_string(device_name));
	json_object_object_add(config_req, JSON_TAG_WIFI_TECH, json_object_new_string("map"));
	json_object_object_add(config_req, JSON_TAG_NETROLE, json_object_new_string("mapAgent"));

	/* Create json string from config request obj. */
	obj_str = wbd_json_get_jsonstring_fm_object(&config_req, TRUE);

	WBD_EXIT();

	return obj_str;
}

/* Helper function to create bcm vendor specific obj for dpp config response from client bss info */
static json_object*
wbd_json_create_brcm_vs_obj(ieee1905_client_bssinfo_type *bss_info)
{
	json_object *vs_obj;
	char tmp[WBD_MAX_BUF_128] = {0};

	WBD_ENTER();

	vs_obj = json_object_new_object();

	/* After RSNO support we have SSID Advertisement object */
	if (!(bss_info->pAgentDevice->BasicCaps & IEEE1905_AP_CAPS_FLAGS_RSNO)) {
		json_object_object_add(vs_obj, JSON_TAG_CLOSED,
			json_object_new_int(bss_info->Closed));
	}

	json_object_object_add(vs_obj, JSON_TAG_DISABLE, json_object_new_int(bss_info->disabled));

	json_object_object_add(vs_obj, JSON_TAG_AP_ISOLATE, json_object_new_int(bss_info->isolate));

	json_object_object_add(vs_obj, JSON_TAG_MDID, json_object_new_int(bss_info->fbt_info.mdid));

	json_object_object_add(vs_obj, JSON_TAG_FBT_POLICY,
		json_object_new_int(bss_info->fbt_info.ft_cap_policy));

	if (!(bss_info->pAgentDevice->BasicCaps & IEEE1905_AP_CAPS_FLAGS_RSNO)) {
		json_object_object_add(vs_obj, JSON_TAG_ENCRTYPE,
			json_object_new_int(bss_info->EncryptType));
	}

	snprintf(tmp, sizeof(tmp), "%u", bss_info->fbt_info.tie_reassoc_interval);
	json_object_object_add(vs_obj, JSON_TAG_REASSOC_INTERVAL, json_object_new_string(tmp));

	if (IS_MAP_BSSINFO_MRSNO_ENAB(bss_info->flags)) {
		json_object_object_add(vs_obj, JSON_TAG_MRSNO, json_object_new_int(1));
	}

	WBD_EXIT();

	return vs_obj;
}

/* Helper function to insert CSIGN in JWK format */
static void
wbd_json_add_csign_jwk(json_object *csign_obj, ieee1905_client_bssinfo_type *bss_info)
{
	uint32 frame_length, hex_len, csign_len = 0;
	uint8 *csign = NULL, *frame = NULL;
	char *x = NULL, *y = NULL, *kid = NULL;
	const uint8 *addr[1];
	size_t len[1];
	uint8 kid_hash[WBD_SHA256_MAC_LEN];
	WBD_ENTER();

	hex_len = strlen(bss_info->dpp_csign);
	frame_length = hex_len / 2;
	frame = (uint8*)wbd_malloc(frame_length, NULL);
	if (frame == NULL) {
		goto end;
	}

	hex_to_bytes(frame, frame_length, (uint8*)bss_info->dpp_csign, hex_len);

	csign = wbd_get_pubkey_point(frame, frame_length, &csign_len);
	if (csign == NULL) {
		WBD_ERROR("Failed to get public key point\n");
		goto end;
	}

	x = wbd_base64_url_enc((const char*)csign, csign_len/2, NULL);
	if (x == NULL) {
		WBD_ERROR("Failed to get 1st half of base64 from public key\n");
		goto end;
	}
	y = wbd_base64_url_enc((const char*)csign + (csign_len/2), csign_len/2, NULL);
	if (y == NULL) {
		WBD_ERROR("Failed to get 2nd half of base64 from public key\n");
		goto end;
	}

	json_object_object_add(csign_obj, JSON_TAG_X, json_object_new_string(x));
	json_object_object_add(csign_obj, JSON_TAG_Y, json_object_new_string(y));

	/* kid = SHA256(ANSI X9.63 uncompressed C-sign-key) */
	addr[0] = csign;
	len[0] = csign_len;
	if (wbd_sha256_vector(1, addr, len, kid_hash) < 0) {
		goto end;
	}

	kid = wbd_base64_url_enc((const char*)kid_hash, sizeof(kid_hash), NULL);
	if (kid == NULL) {
		WBD_ERROR("Failed to get kid base64 from kid hash\n");
		goto end;
	}
	json_object_object_add(csign_obj, JSON_TAG_KID, json_object_new_string(kid));

end:
	if (frame) {
		free(frame);
	}
	if (x) {
		free(x);
	}
	if (y) {
		free(y);
	}
	if (kid) {
		free(kid);
	}
	if (csign) {
		free(csign);
	}

	WBD_EXIT();
	return;
}

/* Helper function to create csign obj for dpp config response from client bss info */
static json_object*
wbd_json_create_csign_obj(ieee1905_client_bssinfo_type *bss_info)
{
	json_object *csign;

	WBD_ENTER();

	csign = json_object_new_object();

	json_object_object_add(csign, JSON_TAG_KTY, json_object_new_string("EC"));
	json_object_object_add(csign, JSON_TAG_CRV, json_object_new_string("P-256"));

	wbd_json_add_csign_jwk(csign, bss_info);

	WBD_EXIT();

	return csign;
}

/* Helper function to create cred obj for dpp config response from client bss info */
static json_object*
wbd_json_create_cred_obj(ieee1905_client_bssinfo_type *bss_info)
{
	json_object *creds_obj, *csign;
	char tmp[WBD_MAX_BUF_512] = {0};
	char prefix[IFNAMSIZ + 2] = {0}, nvname[WBD_MAX_BUF_128];
	unsigned char *security_ie = NULL;
	unsigned short security_ie_len = 0;
	bool owe_transition_enab;

	WBD_ENTER();

	creds_obj = json_object_new_object();

	owe_transition_enab = (bss_info->owe_transition_bss_name[0] != '\0') &&
		(bss_info->AuthType & (IEEE1905_AUTH_OPEN | IEEE1905_AUTH_INVALID));
	/* If the agent supports RSNO, add security ies string and akm field can be either
	 * missing or set empty string.
	 */
	if ((bss_info->pAgentDevice->BasicCaps & IEEE1905_AP_CAPS_FLAGS_RSNO) &&
		!owe_transition_enab) {
		if (i5WlCfgEncodeSecurityIe(bss_info, &security_ie, &security_ie_len)) {
			WBD_ERROR("Failed to encode security ie \n");
			goto end;
		}

		// Convert ie into hex string before adding to json object.
		i5_dm_bytes_to_hex(security_ie, security_ie_len, (unsigned char*)tmp, sizeof(tmp));
		WBD_JSON("Security Ie %s len %zu\n", tmp, strlen(tmp));
		json_object_object_add(creds_obj, JSON_TAG_SECURITY_IES,
			json_object_new_string(tmp));
		free(security_ie);
	} else {
		if (owe_transition_enab) {
			snprintf(tmp, sizeof(tmp), "%s", "open");
		} else {
			wbd_auth_to_akm_str(bss_info->AuthType, tmp, sizeof(tmp));
		}
		json_object_object_add(creds_obj, JSON_TAG_AKM, json_object_new_string(tmp));
	}

	if (bss_info->AuthType & IEEE1905_AUTH_PASS_REQ) {
		snprintf(tmp, sizeof(tmp), "%s", bss_info->NetworkKey.key);
		json_object_object_add(creds_obj, JSON_TAG_PASS,
			json_object_new_string(tmp));
	}

	/* Add SSID Advertisement object */
	json_object_object_add(creds_obj, JSON_TAG_SSIDADVERTISEMENT,
		json_object_new_boolean((bss_info->Closed ? 1 : 0)));

	/* Proceed further only if the AKM is DPP */
	if (!(bss_info->AuthType & IEEE1905_AUTH_DPP)) {
		goto end;
	}

	snprintf(prefix, sizeof(prefix), "%s_", bss_info->bss_name);
	wbd_get_dpp_connector_prefix(bss_info->pAgentDevice->DeviceId, prefix, nvname,
		sizeof(nvname));
	json_object_object_add(creds_obj, JSON_TAG_SIGNEDCONNECTOR,
		json_object_new_string(blanket_nvram_prefix_safe_get(nvname, NVRAM_DPP_CONNECTOR)));

	/* csign object */
	csign = wbd_json_create_csign_obj(bss_info);
	json_object_object_add(creds_obj, JSON_TAG_CSIGN, csign);

end:
	WBD_EXIT();

	return creds_obj;
}

/* Helper function to create discovery obj for dpp config response from client bss info */
static json_object*
wbd_json_create_discovery_obj(ieee1905_client_bssinfo_type *bss_info)
{
	json_object *discovery_obj;
	char tmp[WBD_MAX_BUF_128] = {0};

	WBD_ENTER();

	discovery_obj = json_object_new_object();

	snprintf(tmp, sizeof(tmp), ""I5_MAC_FMT"", I5_MAC_PRM(bss_info->RUID));
	json_object_object_add(discovery_obj, JSON_TAG_RUID, json_object_new_string(tmp));

	snprintf(tmp, sizeof(tmp), "%s", bss_info->ssid.SSID);
	json_object_object_add(discovery_obj, JSON_TAG_SSID, json_object_new_string(tmp));

	if (!bss_info->TearDown) {
		snprintf(tmp, sizeof(tmp), ""I5_MAC_FMT"", I5_MAC_PRM(bss_info->BSSID));
		json_object_object_add(discovery_obj, JSON_TAG_BSSID, json_object_new_string(tmp));
	}

	WBD_EXIT();

	return discovery_obj;
}

/* Create dpp config response obj and get the JSON data in string format
 * Sample dpp config resp obj
 * {
 *	"wi-fi_tech": "map",
 *	"discovery": { "RUID": "DE00ADBE00EF", "ssid": "myWi-Fi","BSSID": "000000000000"},
 *	"cred": { "akm": "dpp+psk+sae", "pass": "supersecret",}
 * }
 */
void*
wbd_json_create_dpp_config_resp_obj(ieee1905_client_bssinfo_type *bss_info)
{
	json_object *config_resp_obj, *discovery_obj, *creds_obj, *vs_obj;
	int is_backhaul_bss;
	char *wifi_tech;

	WBD_ENTER();

	is_backhaul_bss = bss_info->map_flag & IEEE1905_MAP_FLAG_BACKHAUL;

	wifi_tech = (bss_info->TearDown || !is_backhaul_bss) ? "inframap" : "map";

	/* Config response object */
	config_resp_obj = json_object_new_object();
	json_object_object_add(config_resp_obj, JSON_TAG_WIFI_TECH,
		json_object_new_string(wifi_tech));

	/* Discovery object */
	discovery_obj = wbd_json_create_discovery_obj(bss_info);
	json_object_object_add(config_resp_obj, JSON_TAG_DISCOVERY, discovery_obj);

	if (!bss_info->TearDown) {
		/* Cred object */
		creds_obj = wbd_json_create_cred_obj(bss_info);
		json_object_object_add(config_resp_obj, JSON_TAG_CRED, creds_obj);

		/* Vendor Specific object */
		vs_obj = wbd_json_create_brcm_vs_obj(bss_info);
		json_object_object_add(config_resp_obj, JSON_TAG_BRCM_VS, vs_obj);
	}

	WBD_EXIT();

	return wbd_json_get_jsonstring_fm_object(&config_resp_obj, TRUE);
}

/* ------------------------------- CREATE FUNCTIONS ------------------------------------- */

/* ------------------------------ PARSING FUNCTIONS ------------------------------------- */

/* Parse CLI command and fill the structure */
void*
wbd_json_parse_cli_cmd(void *data)
{
	int ret = WBDE_OK;
	json_object *object_main;
	wbd_cli_send_data_t *clidata = NULL;
	char tmpname[WBD_MAX_CMD_LEN] = {0};
	WBD_ENTER();

	/* Load Main object fm string data */
	JSON_SAFE_TOCKENER_PARSE(object_main, data, WBDE_JSON_NULL_OBJ, NULL);

	clidata = (wbd_cli_send_data_t*)wbd_malloc(sizeof(*clidata), &ret);
	WBD_ASSERT();

	/* Get the command name from the JSON object */
	ret = wbd_json_get_stringval_fm_tag(object_main, JSON_TAG_CMD, tmpname, sizeof(tmpname));
	WBD_ASSERT();

	clidata->cmd = wbd_get_cli_command_id(tmpname);

	/* Get the sub command name from the JSON object */
	ret = wbd_json_get_stringval_fm_tag(object_main, JSON_TAG_CLI_SUBCMD,
		tmpname, sizeof(tmpname));
	WBD_ASSERT();

	clidata->sub_cmd = wbd_get_cli_sub_command_id(tmpname);

	/* Get the MAC address from the JSON object */
	wbd_json_get_stringval_fm_tag(object_main, JSON_TAG_MAC, clidata->mac,
		sizeof(clidata->mac));

	/* Get the ALMAC address from the JSON object */
	wbd_json_get_stringval_fm_tag(object_main, JSON_TAG_ALMAC, clidata->almac,
		sizeof(clidata->almac));

	/* Get the BSSID address from the JSON object */
	wbd_json_get_stringval_fm_tag(object_main, JSON_TAG_BSSID, clidata->bssid,
		sizeof(clidata->bssid));

	/* Get the Band from the JSON object */
	clidata->band = wbd_json_get_intval_fm_tag(object_main, JSON_TAG_BAND);

	clidata->priority = wbd_json_get_intval_fm_tag(object_main, JSON_TAG_CLI_STA_PRIORITY);
	clidata->chanspec = wbd_json_get_intval_fm_tag(object_main, JSON_TAG_CHANSPEC);
	clidata->flags |= wbd_json_get_intval_fm_tag(object_main, JSON_TAG_FLAGS);
	clidata->msglevel = wbd_json_get_intval_fm_tag(object_main, JSON_TAG_MSGLEVEL);
	clidata->disable = wbd_json_get_intval_fm_tag(object_main, JSON_TAG_DISABLE);

	if (clidata->cmd == WBD_CMD_CLI_DPPBOOTSTRAP) {
		clidata->uri = (char *) wbd_malloc(WBD_MAX_BUF_4096, &ret);
		WBD_ASSERT();
		/* Get the BSSID address from the JSON object */
		wbd_json_get_stringval_fm_tag(object_main, JSON_TAG_URI,
			clidata->uri, WBD_MAX_BUF_4096);
		wbd_json_get_stringval_fm_tag(object_main, JSON_TAG_SSID,
			clidata->ssid, sizeof(clidata->ssid));
	} else if (clidata->cmd == WBD_CMD_CLI_AFC) {
		clidata->afc_data = wbd_json_get_malloced_stringval_fm_tag(object_main,
			JSON_TAG_CMD_DATA);
		if (clidata->sub_cmd == WBD_SUB_CMD_CLI_AFC_REQ_RESP) {
			clidata->afc_resp = wbd_json_get_malloced_stringval_fm_tag(object_main,
				JSON_TAG_AFC_RESP_DATA);
		}
	}
end:
	json_object_put(object_main);

	if ((ret != WBDE_OK) && (clidata != NULL)) {
		if (clidata->uri) {
			free(clidata->uri);
		}
		if (clidata->afc_data) {
			free(clidata->afc_data);
		}
		if (clidata->afc_resp) {
			free(clidata->afc_resp);
		}
		free(clidata);
		clidata = NULL;
	}

	WBD_EXIT();
	return (void*)clidata;
}

/* Parse HLD command and fill the structure */
void*
wbd_json_parse_hld_cmd(void *data)
{
	int ret = WBDE_OK;
	json_object *object_main;
	wbd_hld_proto_t *hlddata = NULL;
	WBD_ENTER();

	/* Load Main object fm string data */
	JSON_SAFE_TOCKENER_PARSE(object_main, data, WBDE_JSON_NULL_OBJ, NULL);

	hlddata = (wbd_hld_proto_t*)wbd_malloc(sizeof(*hlddata), &ret);
	WBD_ASSERT();

	hlddata->port = (uint16)wbd_json_get_intval_fm_tag(object_main, JSON_TAG_PORT);
	hlddata->protocol = (uint8)wbd_json_get_intval_fm_tag(object_main, JSON_TAG_PROTOCOL);

	WBD_JSON("Received the Port[%d] and Protocol[%d] \n", hlddata->port, hlddata->protocol);
end:
	json_object_put(object_main);

	if (ret != WBDE_OK) {
		if (hlddata) {
			free(hlddata);
			hlddata = NULL;
		}
	}
	WBD_EXIT();
	return (void*)hlddata;
}

/* Parse WEAK_CLIENT_BSD/STRONG_CLIENT_BSD command and fill the structure */
void*
wbd_json_parse_weak_strong_client_bsd_cmd(void *data)
{
	int ret = WBDE_OK;
	json_object *object_main, *object_data;
	wbd_cmd_weak_client_bsd_t *cmdweakclient = NULL;
	WBD_ENTER();

	/* Load Main object fm string data */
	JSON_SAFE_TOCKENER_PARSE(object_main, data, WBDE_JSON_NULL_OBJ, NULL);

	/* Get Data object */
	JSON_SAFE_GET_DATAOBJ(object_main, object_data, JSON_TAG_DATA, WBDE_JSON_NULL_OBJ);

	/* Allocate WEAK_CLIENT_BSD structure */
	cmdweakclient = (wbd_cmd_weak_client_bsd_t*)wbd_malloc(sizeof(*cmdweakclient), &ret);
	WBD_ASSERT();

	/* Get command name and MAC address from header */
	wbd_json_parse_cmd_header(object_main, &cmdweakclient->cmdparam);

	wbd_json_get_mac_fm_object(object_data, JSON_TAG_MAC, &cmdweakclient->mac);

	/* RSSI JSON object */
	cmdweakclient->rssi = wbd_json_get_intval_fm_tag(object_data, JSON_TAG_RSSI);
	cmdweakclient->tx_rate = wbd_json_get_intval_fm_tag(object_data, JSON_TAG_TX_RATE);
	cmdweakclient->tx_failures = wbd_json_get_intval_fm_tag(object_data, JSON_TAG_TX_FAILURES);
	cmdweakclient->reported_rssi = wbd_json_get_intval_fm_tag(object_data, JSON_TAG_REP_RSSI);
	cmdweakclient->datarate = wbd_json_get_intval_fm_tag(object_data, JSON_TAG_DATA_RATE);
	cmdweakclient->rx_tot_pkts = wbd_json_get_intval_fm_tag(object_data, JSON_TAG_RX_TOT_PKTS);
	cmdweakclient->rx_tot_bytes = wbd_json_get_intval_fm_tag(object_data,
		JSON_TAG_RX_TOT_BYTES);
	cmdweakclient->tx_tot_failures = wbd_json_get_intval_fm_tag(object_data,
		JSON_TAG_TX_TOT_FAILURES);
	cmdweakclient->band = (uint8)wbd_json_get_intval_fm_tag(object_data, JSON_TAG_BAND);

	WBD_JSON("Command %s From["MACF"] STA MAC["MACF"] RSSI[%d] TxRate[%d] TxFailures[%d] "
		"ReportedRSSI[%d] DataRate[%d] RxTotPkts[%d] RxTotBytes[%d] TxTotFailures[%d] "
		"StaBand[%d]\n",
		wbd_get_command_name(cmdweakclient->cmdparam.cmdtype),
		ETHER_TO_MACF(cmdweakclient->cmdparam.src_mac), ETHER_TO_MACF(cmdweakclient->mac),
		cmdweakclient->rssi, cmdweakclient->tx_rate, cmdweakclient->tx_failures,
		cmdweakclient->reported_rssi, cmdweakclient->datarate, cmdweakclient->rx_tot_pkts,
		cmdweakclient->rx_tot_bytes, cmdweakclient->tx_tot_failures, cmdweakclient->band);
end:
	json_object_put(object_main);
	WBD_EXIT();
	return (void*)cmdweakclient;
}

/* Parse WEAK_CANCEL_BSD/STRONG_CANCEL_BSD command and fill the structure */
void*
wbd_json_parse_weak_strong_cancel_bsd_cmd(void *data)
{
	int ret = WBDE_OK;
	json_object *object_main, *object_data;
	wbd_cmd_weak_cancel_bsd_t *cmdweakcancel = NULL;
	WBD_ENTER();

	/* Load Main object fm string data */
	JSON_SAFE_TOCKENER_PARSE(object_main, data, WBDE_JSON_NULL_OBJ, NULL);

	/* Get Data object */
	JSON_SAFE_GET_DATAOBJ(object_main, object_data, JSON_TAG_DATA, WBDE_JSON_NULL_OBJ);

	/* Allocate WEAK_CANCEL_BSD structure */
	cmdweakcancel = (wbd_cmd_weak_cancel_bsd_t*)wbd_malloc(sizeof(*cmdweakcancel), &ret);
	WBD_ASSERT();

	/* Get command name and MAC address from header */
	wbd_json_parse_cmd_header(object_main, &cmdweakcancel->cmdparam);

	wbd_json_get_mac_fm_object(object_data, JSON_TAG_MAC, &cmdweakcancel->mac);
	cmdweakcancel->rssi = wbd_json_get_intval_fm_tag(object_data, JSON_TAG_RSSI);
	cmdweakcancel->tx_rate = wbd_json_get_intval_fm_tag(object_data, JSON_TAG_TX_RATE);
	cmdweakcancel->tx_failures = wbd_json_get_intval_fm_tag(object_data, JSON_TAG_TX_FAILURES);
	cmdweakcancel->reported_rssi = wbd_json_get_intval_fm_tag(object_data, JSON_TAG_REP_RSSI);
	cmdweakcancel->datarate = wbd_json_get_intval_fm_tag(object_data, JSON_TAG_DATA_RATE);
	cmdweakcancel->rx_tot_pkts = wbd_json_get_intval_fm_tag(object_data, JSON_TAG_RX_TOT_PKTS);
	cmdweakcancel->rx_tot_bytes = wbd_json_get_intval_fm_tag(object_data,
		JSON_TAG_RX_TOT_BYTES);
	cmdweakcancel->tx_tot_failures = wbd_json_get_intval_fm_tag(object_data,
		JSON_TAG_TX_TOT_FAILURES);

	WBD_JSON("Command %s From["MACF"] STA MAC["MACF"] RSSI[%d] TxRate[%d] TxFailures[%d] "
		"ReportedRSSI[%d] DataRate[%d] RxTotPkts[%d] RxTotBytes[%d] TxTotFailures[%d]\n",
		wbd_get_command_name(cmdweakcancel->cmdparam.cmdtype),
		ETHER_TO_MACF(cmdweakcancel->cmdparam.src_mac), ETHER_TO_MACF(cmdweakcancel->mac),
		cmdweakcancel->rssi, cmdweakcancel->tx_rate, cmdweakcancel->tx_failures,
		cmdweakcancel->reported_rssi, cmdweakcancel->datarate, cmdweakcancel->rx_tot_pkts,
		cmdweakcancel->rx_tot_bytes, cmdweakcancel->tx_tot_failures);
end:
	json_object_put(object_main);
	WBD_EXIT();
	return (void*)cmdweakcancel;
}

/* Parse STA_STATUS_BSD command and fill the structure */
void*
wbd_json_parse_sta_status_bsd_cmd(void *data)
{
	int ret = WBDE_OK;
	json_object *object_main, *object_data;
	wbd_cmd_sta_status_bsd_t *cmdstastatus = NULL;
	WBD_ENTER();

	/* Load Main object fm string data */
	JSON_SAFE_TOCKENER_PARSE(object_main, data, WBDE_JSON_NULL_OBJ, NULL);

	/* Get Data object */
	JSON_SAFE_GET_DATAOBJ(object_main, object_data, JSON_TAG_DATA, WBDE_JSON_NULL_OBJ);

	/* Allocate STA_STATUS_BSD structure */
	cmdstastatus = (wbd_cmd_sta_status_bsd_t*)wbd_malloc(sizeof(*cmdstastatus), &ret);
	WBD_ASSERT();

	/* Get command name and MAC address from header */
	wbd_json_parse_cmd_header(object_main, &cmdstastatus->cmdparam);

	wbd_json_get_mac_fm_object(object_data, JSON_TAG_MAC, &cmdstastatus->sta_mac);

	WBD_JSON("Command %s From["MACF"] STA MAC["MACF"]\n",
		wbd_get_command_name(cmdstastatus->cmdparam.cmdtype),
		ETHER_TO_MACF(cmdstastatus->cmdparam.src_mac),
		ETHER_TO_MACF(cmdstastatus->sta_mac));
end:
	json_object_put(object_main);
	WBD_EXIT();
	return (void*)cmdstastatus;
}

/* Parse BLOCK_CLIENT_BSD command and fill the structure */
void*
wbd_json_parse_blk_client_bsd_cmd(void *data)
{
	int ret = WBDE_OK;
	json_object *object_main, *object_data;
	wbd_cmd_block_client_t *cmdblkclient = NULL;
	WBD_ENTER();

	/* Load Main object fm string data */
	JSON_SAFE_TOCKENER_PARSE(object_main, data, WBDE_JSON_NULL_OBJ, NULL);

	/* Get Data object */
	JSON_SAFE_GET_DATAOBJ(object_main, object_data, JSON_TAG_DATA, WBDE_JSON_NULL_OBJ);

	/* Allocate BLOCK_CLIENT_BSD structure */
	cmdblkclient = (wbd_cmd_block_client_t*)wbd_malloc(sizeof(*cmdblkclient), &ret);
	WBD_ASSERT();

	/* Get command name, sta and tbss MAC address from header */
	wbd_json_parse_cmd_header(object_main, &cmdblkclient->cmdparam);

	wbd_json_get_mac_fm_object(object_data, JSON_TAG_MAC, &cmdblkclient->mac);

	wbd_json_get_mac_fm_object(object_data, JSON_TAG_BSSID, &cmdblkclient->tbss_mac);

	WBD_JSON("Command %s From["MACF"] STA MAC["MACF"] TBSS["MACF"]\n",
		wbd_get_command_name(cmdblkclient->cmdparam.cmdtype),
		ETHER_TO_MACF(cmdblkclient->cmdparam.src_mac), ETHER_TO_MACF(cmdblkclient->mac),
		ETHER_TO_MACF(cmdblkclient->tbss_mac));
end:
	json_object_put(object_main);
	WBD_EXIT();
	return (void*)cmdblkclient;
}

/* Parse dpp config request object */
void*
wbd_json_parse_dpp_config_req_obj(void *data, i5_bss_config_req_attrs_t *out_attrs)
{
	json_object *config_req;
	int ret = WBDE_OK;

	WBD_ENTER();

	JSON_SAFE_TOCKENER_PARSE(config_req, data, WBDE_JSON_NULL_OBJ, NULL);

	/* name object is not mandatory */
	(void)wbd_json_get_stringval_fm_tag(config_req, JSON_TAG_NAME,
		out_attrs->name, sizeof(out_attrs->name));

	ret = wbd_json_get_stringval_fm_tag(config_req, JSON_TAG_WIFI_TECH,
		out_attrs->wifi_tech, sizeof(out_attrs->wifi_tech));
	WBD_ASSERT();

	ret = wbd_json_get_stringval_fm_tag(config_req, JSON_TAG_NETROLE,
		out_attrs->netrole, sizeof(out_attrs->netrole));
	WBD_ASSERT();

	WBD_INFO("%s:[%s] %s:[%s] %s:[%s]\n", JSON_TAG_NAME, out_attrs->name,
		JSON_TAG_WIFI_TECH, out_attrs->wifi_tech, JSON_TAG_NETROLE, out_attrs->netrole);

end:
	json_object_put(config_req);

	WBD_EXIT();

	return NULL;
}

/* Helper function to parse brcm vs object enbeded within dpp config response object */
static int
wbd_json_parse_brcm_vs_obj(json_object *vs_object, ieee1905_client_bssinfo_type *out_bss_info)
{
	int ret = WBDE_OK;
	char tmp[WBD_MAX_BUF_128] = {0};

	WBD_ENTER();

	out_bss_info->flags |= MAP_BSSINFO_BRCM_VS_TLV;
	ret = wbd_json_get_intval_fm_tag(vs_object, JSON_TAG_CLOSED);
	if (ret != WBDE_JSON_NULL_OBJ) {
		out_bss_info->Closed = (unsigned char)ret;
	}

	ret = wbd_json_get_intval_fm_tag(vs_object, JSON_TAG_DISABLE);
	if (ret != WBDE_JSON_NULL_OBJ) {
		out_bss_info->disabled = (unsigned char)ret;
	}

	ret = wbd_json_get_intval_fm_tag(vs_object, JSON_TAG_AP_ISOLATE);
	if (ret != WBDE_JSON_NULL_OBJ) {
		out_bss_info->isolate = (unsigned char)ret;
	}

	ret = wbd_json_get_intval_fm_tag(vs_object, JSON_TAG_MDID);
	if (ret != WBDE_JSON_NULL_OBJ) {
		out_bss_info->fbt_info.mdid = (unsigned short)ret;
		out_bss_info->flags |= MAP_BSSINFO_BRCM_VS_FBT_TLV;
	}

	ret = wbd_json_get_intval_fm_tag(vs_object, JSON_TAG_FBT_POLICY);
	if (ret != WBDE_JSON_NULL_OBJ) {
		out_bss_info->fbt_info.ft_cap_policy = (unsigned char)ret;
	}

	if (out_bss_info->AuthType != IEEE1905_AUTH_INVALID &&
		out_bss_info->AuthType != IEEE1905_AUTH_OPEN) {
		ret = wbd_json_get_intval_fm_tag(vs_object, JSON_TAG_ENCRTYPE);
		if (ret != WBDE_JSON_NULL_OBJ) {
			out_bss_info->EncryptType = (unsigned short)ret;
		}
	}

	ret = wbd_json_get_stringval_fm_tag(vs_object, JSON_TAG_REASSOC_INTERVAL, tmp, sizeof(tmp));
	if (ret == WBDE_OK) {
		out_bss_info->fbt_info.tie_reassoc_interval = (unsigned int)strtoul(tmp, NULL, 0);
	}

	ret = wbd_json_get_intval_fm_tag(vs_object, JSON_TAG_MRSNO);
	if (ret == 1) {
		out_bss_info->flags |= MAP_BSSINFO_MRSNO;
	}

	WBD_INFO("Closed[%d] disabled[%d] isolate[%d] mdid[%u] ft_cap_policy[%u] "
		"tie_reassoc_interval[%u] flags[0x%x]\n",
		out_bss_info->Closed, out_bss_info->disabled, out_bss_info->isolate,
		out_bss_info->fbt_info.mdid, out_bss_info->fbt_info.ft_cap_policy,
		out_bss_info->fbt_info.tie_reassoc_interval, out_bss_info->flags);

	WBD_EXIT();

	return ret;
}

/* Helper function to parse JWK object */
static int
wbd_json_parse_jwk_obj(json_object *jwk_object, char *key, uint32 key_size)
{
	int ret = WBDE_OK;
	char xstr[WBD_MAX_BUF_256] = {0}, ystr[WBD_MAX_BUF_256] = {0};
	char *xdec = NULL, *ydec = NULL;
	size_t xdec_len = 0, ydec_len = 0;

	WBD_ENTER();

	ret = wbd_json_get_stringval_fm_tag(jwk_object, JSON_TAG_X, xstr, sizeof(xstr));
	WBD_ASSERT();

	ret = wbd_json_get_stringval_fm_tag(jwk_object, JSON_TAG_Y, ystr, sizeof(ystr));
	WBD_ASSERT();

	xdec = wbd_base64_url_dec(xstr, strlen(xstr), &xdec_len);
	if (xdec == NULL) {
		WBD_ERROR("Failed to decode base 64 from x\n");
		goto end;
	}
	ydec = wbd_base64_url_dec(ystr, strlen(ystr), &ydec_len);
	if (ydec == NULL) {
		WBD_ERROR("Failed to decode base 64 from y\n");
		goto end;
	}

	ret = wbd_get_hex_public_key_from_public_buf_points((uint8*)xdec, (uint8*)ydec,
		xdec_len, key, key_size);

end:
	if (xdec) {
		free(xdec);
	}
	if (ydec) {
		free(ydec);
	}
	WBD_EXIT();

	return ret;
}

/* Helper function to parse cred object enbeded within dpp config response object */
static int
wbd_json_parse_cred_obj(json_object *creds_object, ieee1905_client_bssinfo_type *out_bss_info)
{
	int ret = WBDE_OK;
	char tmp[WBD_MAX_BUF_512] = {0};
	json_object *csign_object;
	unsigned char *security_ie;
	unsigned short security_ie_len = 0;
	bool ssid_adv = FALSE;

	WBD_ENTER();

	ret = wbd_json_get_stringval_fm_tag(creds_object, JSON_TAG_AKM, tmp, sizeof(tmp));
	// In case AKM tag is not present or it has empty value than check for SecurityIes tag.
	if (ret != WBDE_OK) {
		ret = wbd_json_get_stringval_fm_tag(creds_object, JSON_TAG_SECURITY_IES,
			tmp, sizeof(tmp));
		WBD_ASSERT();

		WBD_JSON("Security Ie[len %zu]:  %s\n", strlen(tmp), tmp);
		security_ie_len = strlen(tmp) / 2;
		security_ie = (unsigned char*)wbd_malloc(security_ie_len, &ret);
		if (!security_ie) {
			WBD_ERROR("Failed to allocate memory of %u bytes\n", security_ie_len);
			goto end;
		}

		out_bss_info->AuthType = IEEE1905_AUTH_INVALID;
		// Before passing the ie to decode convert it from hex string to bytes.
		hex_to_bytes(security_ie, security_ie_len, (unsigned char*)tmp, strlen(tmp));
		ret = i5WlCfgDecodeSecurityIe(security_ie, security_ie_len, out_bss_info);
		if (ret) {
			WBD_JSON("Failed to decode security ie %s\n", tmp);
		}
		free(security_ie);
	} else {
		(void)wbd_akm_str_to_auth(tmp, strlen(tmp), &out_bss_info->AuthType);
		if (out_bss_info->AuthType != IEEE1905_AUTH_OPEN) {
			out_bss_info->EncryptType = IEEE1905_ENCR_AES;
		}
	}

	if (out_bss_info->AuthType & IEEE1905_AUTH_PASS_REQ) {
		ret = wbd_json_get_stringval_fm_tag(creds_object, JSON_TAG_PASS, tmp, sizeof(tmp));
		WBD_ASSERT();
		out_bss_info->NetworkKey.key_len = strlen(tmp);

		/* Secure NetworkKey copy with bounds checking */
		if (memcpy_s(&out_bss_info->NetworkKey.key, sizeof(out_bss_info->NetworkKey.key),
			     tmp, out_bss_info->NetworkKey.key_len) != 0) {
			WBD_ERROR("NetworkKey copy failed: length %d exceeds buffer size %zu\n",
				out_bss_info->NetworkKey.key_len,
				sizeof(out_bss_info->NetworkKey.key));
			ret = WBDE_JSON_INV_TAG_VAL;
			WBD_ASSERT();
		}
	}

	ssid_adv = wbd_json_get_booleanval_fm_tag(creds_object, JSON_TAG_SSIDADVERTISEMENT, &ret);
	if (ret == WBDE_OK) {
		out_bss_info->Closed = ssid_adv ? 1 : 0;
	}

	/* Proceed only if the AKM is DPP */
	if (!(out_bss_info->AuthType & IEEE1905_AUTH_DPP)) {
		ret = WBDE_OK;
		goto end;
	}

	ret = wbd_json_get_stringval_fm_tag(creds_object, JSON_TAG_SIGNEDCONNECTOR,
		out_bss_info->dpp_connector, sizeof(out_bss_info->dpp_connector));
	WBD_ASSERT();

	/* Parse csign obj embeded in config cred obj and store the DPP settings to the bssinfo */
	JSON_SAFE_GET_DATAOBJ(creds_object, csign_object, JSON_TAG_CSIGN, WBDE_JSON_NULL_OBJ);
	ret = wbd_json_parse_jwk_obj(csign_object, out_bss_info->dpp_csign,
		sizeof(out_bss_info->dpp_csign));
	WBD_ASSERT();

end:
	WBD_EXIT();

	return ret;
}

/* Helper function to parse discovery object enbeded within dpp config response object */
static int
wbd_json_parse_discovery_obj(json_object *discovery_object,
	ieee1905_client_bssinfo_type *out_bss_info)
{
	int ret = WBDE_OK;
	char tmp[WBD_MAX_BUF_128] = {0};

	WBD_ENTER();

	ret = wbd_json_get_stringval_fm_tag(discovery_object, JSON_TAG_SSID, tmp, sizeof(tmp));
	out_bss_info->ssid.SSID_len = strlen(tmp);
	if (!out_bss_info->ssid.SSID_len) {
		out_bss_info->TearDown = 1;
	} else {
		/* Secure SSID copy with bounds checking */
		if (memcpy_s(out_bss_info->ssid.SSID, sizeof(out_bss_info->ssid.SSID),
			tmp, out_bss_info->ssid.SSID_len) != 0) {
			WBD_ERROR("SSID copy failed: length %d exceeds buffer size %zu\n",
				out_bss_info->ssid.SSID_len, sizeof(out_bss_info->ssid.SSID));
			ret = WBDE_JSON_INV_TAG_VAL;
			WBD_ASSERT();
		}
	}

	ret = wbd_json_get_stringval_fm_tag(discovery_object, JSON_TAG_RUID, tmp, sizeof(tmp));
	WBD_ASSERT();
	if (sscanf(tmp, ""I5_MAC_SCANF2"", I5_MAC_SCANF_PRM(out_bss_info->RUID))
			!= IEEE1905_MAC_ADDR_LEN) {
		ret = WBDE_JSON_INV_TAG_VAL;
		WBD_ASSERT();
	}

	/* In case of teardown bssid will be empty so no need to parse it */
	if (out_bss_info->TearDown == 1) {
		goto end;
	}

	ret = wbd_json_get_stringval_fm_tag(discovery_object, JSON_TAG_BSSID, tmp, sizeof(tmp));
	if (ret == WBDE_OK) {
		if (sscanf(tmp, ""I5_MAC_SCANF2"", I5_MAC_SCANF_PRM(out_bss_info->BSSID))
			!= IEEE1905_MAC_ADDR_LEN) {
			ret = WBDE_JSON_INV_TAG_VAL;
			WBD_ASSERT();
		}
	}

end:
	WBD_EXIT();

	return ret;
}

/* Parse dpp config response obj and fills the bss info object
 * Sample dpp config resp obj
 * {
 *	"wi-fi_tech": "map",
 *	"discovery": { "RUID": "DE00ADBE00EF", "ssid": "myWi-Fi","BSSID": "000000000000"},
 *	"cred": { "akm": "dpp+psk+sae", "pass": "supersecret",}
 * }
 */
void*
wbd_json_parse_dpp_config_resp_obj(void *data, ieee1905_client_bssinfo_type *out_bss_info)
{
	json_object *config_resp_object, *discovery_object, *creds_object, *vs_object;
	char tmp[WBD_MAX_BUF_128] = {0};
	int ret = WBDE_OK;

	WBD_ENTER();

	/* Parse config resp obj and update map flags based on wi-fi_tech tag value */
	JSON_SAFE_TOCKENER_PARSE(config_resp_object, data, WBDE_JSON_NULL_OBJ, NULL);
	ret = wbd_json_get_stringval_fm_tag(config_resp_object,
		JSON_TAG_WIFI_TECH, tmp, sizeof(tmp));
	WBD_ASSERT();
	if (!strcmp(tmp, "map")) {
		out_bss_info->map_flag |= IEEE1905_MAP_FLAG_BACKHAUL;
	} else if (!strcmp(tmp, "inframap")) {
		out_bss_info->map_flag |= IEEE1905_MAP_FLAG_FRONTHAUL;
	} else {
		ret = WBDE_JSON_INV_TAG_VAL;
		WBD_ASSERT();
	}

	/* Parse discovery obj embeded in config resp obj and store ssid, ruid and bssid */
	JSON_SAFE_GET_DATAOBJ(config_resp_object, discovery_object,
		JSON_TAG_DISCOVERY, WBDE_JSON_NULL_OBJ);
	ret = wbd_json_parse_discovery_obj(discovery_object, out_bss_info);
	WBD_ASSERT();
	if (out_bss_info->TearDown == 1) {
		goto end;
	}

	/* Parse creds obj embeded in config resp obj and store the akm settings to the bssinfo */
	JSON_SAFE_GET_DATAOBJ(config_resp_object, creds_object, JSON_TAG_CRED, WBDE_JSON_NULL_OBJ);
	ret = wbd_json_parse_cred_obj(creds_object, out_bss_info);
	WBD_ASSERT();

	/* Parse brcm vs obj embeded in config resp obj and store the vs settings to the bssinfo */
	JSON_SAFE_GET_DATAOBJ(config_resp_object, vs_object, JSON_TAG_BRCM_VS, WBDE_JSON_NULL_OBJ);
	ret = wbd_json_parse_brcm_vs_obj(vs_object, out_bss_info);

end:
	WBD_EXIT();
	return out_bss_info;
}

/* get netaccess key from JSW format string */
int
wbd_json_get_netaccesskey(void *data, char *dpp_netaccess_key, uint32 dpp_netaccess_key_sz)
{
	json_object *connector_object, *net_access_key_object;
	int ret = WBDE_OK;

	WBD_ENTER();

	/* Parse object to get net access key object */
	JSON_SAFE_TOCKENER_PARSE(connector_object, data, WBDE_JSON_NULL_OBJ, ret);

	JSON_SAFE_GET_DATAOBJ(connector_object, net_access_key_object, JSON_TAG_NETACCESSKEY,
		WBDE_JSON_NULL_OBJ);
	ret = wbd_json_parse_jwk_obj(net_access_key_object, dpp_netaccess_key,
		dpp_netaccess_key_sz);
	WBD_ASSERT();

end:
	json_object_put(connector_object);
	WBD_EXIT();
	return ret;
}

/* ------------------------------ PARSING FUNCTIONS ------------------------------------- */
