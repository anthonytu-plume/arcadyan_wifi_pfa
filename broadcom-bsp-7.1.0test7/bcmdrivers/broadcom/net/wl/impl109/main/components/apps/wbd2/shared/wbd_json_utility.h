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
 * $Id: wbd_json_utility.h 857279 2025-06-16 09:16:46Z $
 */

#ifndef _WBD_JSON_UTILITY_H_
#define _WBD_JSON_UTILITY_H_

#include <json.h>
#include "wbd.h"
#include "wbd_shared.h"

#define JSON_TAG_CMD			"Cmd"
#define JSON_TAG_BAND			"Band"
#define JSON_TAG_DATA			"Data"
#define JSON_TAG_BSSID			"BSSID"
#define JSON_TAG_SSID			"ssid"
#define JSON_TAG_MAC			"MAC"
#define JSON_TAG_ALMAC			"ALMAC"
#ifdef PLC_WBD
#define JSON_TAG_PLC_MAC		"PLCMAC"
#endif /* PLC_WBD */
#define JSON_TAG_RSSI			"RSSI"
#define JSON_TAG_CLI_SUBCMD		"SubCmd"
#define JSON_TAG_MACLIST		"MACList"
#define JSON_TAG_CLI_STA_PRIORITY	"StaPrio"
#define JSON_TAG_CHANSPEC		"Chanspec"
#define JSON_TAG_TX_FAILURES		"TxFailures"
#define JSON_TAG_TX_TOT_FAILURES	"TxTotFailures"
#define JSON_TAG_TX_RATE		"TxRate"
#define JSON_TAG_SLAVE_TYPE		"SlaveType"
#define JSON_TAG_FLAGS			"Flags"
#define JSON_TAG_TWOG			"TwoG"
#define JSON_TAG_FIVEG_LOW		"FiveGLow"
#define JSON_TAG_FIVEG_HIGH		"FiveGHigh"
#define JSON_TAG_STATUS			"Status"
#define JSON_TAG_CHANNEL		"Channel"
#define JSON_TAG_MASTER_LOGS		"MasterLogs"
#define JSON_TAG_SRC_MAC		"SrcMAC"
#define JSON_TAG_DST_MAC		"DstMAC"
#define JSON_TAG_MAP_FLAGS		"MapFlags"
#define JSON_TAG_REP_RSSI		"ReportedRSSI"
#define JSON_TAG_DATA_RATE		"DataRate"
#define JSON_TAG_RX_TOT_PKTS		"RxTotPkts"
#define JSON_TAG_RX_TOT_BYTES		"RxTotBytes"
#define JSON_TAG_MSGLEVEL		"MsgLevel"
#define JSON_TAG_DISABLE		"Disable"
#define JSON_TAG_URI			"URI"
#define JSON_TAG_CMD_DATA		"CMDData"
#define JSON_TAG_AFC_RESP_DATA		"AFCRespData"
/* JSON tag defines for dpp config req/resoponse/result msgs */
#define JSON_TAG_NAME			"name"
#define JSON_TAG_WIFI_TECH		"wi-fi_tech"
#define	JSON_TAG_NETROLE		"netRole"
#define JSON_TAG_AKM			"akm"
#define JSON_TAG_CRED			"cred"
#define JSON_TAG_DISCOVERY		"discovery"
#define JSON_TAG_RUID			"RUID"
#define JSON_TAG_PASS			"pass"
#define JSON_TAG_BRCM_VS		"BrcmVendorSpecific"
#define JSON_TAG_CLOSED			"closed"
#define JSON_TAG_AP_ISOLATE		"ap_isolate"
#define JSON_TAG_MDID			"mdid"
#define JSON_TAG_FBT_POLICY		"fbt_policy"
#define	JSON_TAG_REASSOC_INTERVAL	"reassoc_interval"
#define	JSON_TAG_SIGNEDCONNECTOR	"signedConnector"
#define	JSON_TAG_CSIGN			"csign"
#define	JSON_TAG_KTY			"kty"
#define	JSON_TAG_CRV			"crv"
#define	JSON_TAG_X			"x"
#define	JSON_TAG_Y			"y"
#define	JSON_TAG_KID			"kid"
#define	JSON_TAG_NETACCESSKEY		"netAccessKey"
#define	JSON_TAG_PROTOCOL		"protocol"
#define	JSON_TAG_PORT			"port"
#define	JSON_TAG_MRSNO			"MRSNO"
#define JSON_TAG_SECURITY_IES		"SecurityIEs"
#define JSON_TAG_SSIDADVERTISEMENT	"SSIDAdvertisement"

/* ------------------------------ HEALPER FUNCTIONS ------------------------------------- */

/* Get the command ID from the json data */
extern wbd_com_cmd_type_t wbd_json_parse_cmd_name(const void *data);

/* Get the CLI command ID from the json data */
extern wbd_com_cmd_type_t wbd_json_parse_cli_cmd_name(const void *data);

/* ------------------------------ HEALPER FUNCTIONS ------------------------------------- */

/* ------------------------------- CREATE FUNCTIONS ------------------------------------- */

/* Create CLI command request and get the JSON data in string format */
extern void* wbd_json_create_cli_cmd(void *data);

/* Create HLD command request and get the JSON data in string format */
extern void* wbd_json_create_hld(void *data);

/* Returns cli sata in json format for UI */
extern char* wbd_json_create_cli_info(wbd_info_t *info, wbd_cli_send_data_t *clidata);

/* Create cli logs in json format for UI */
extern char* wbd_json_create_cli_logs(wbd_info_t *info, wbd_cli_send_data_t *clidata);

/* Create dpp config request object */
extern char* wbd_json_create_dpp_config_req_obj();

/* Create dpp config response obj and get the JSON data in string format */
extern void* wbd_json_create_dpp_config_resp_obj(ieee1905_client_bssinfo_type *bss_info);

/* ------------------------------- CREATE FUNCTIONS ------------------------------------- */

/* ------------------------------ PARSING FUNCTIONS ------------------------------------- */

/* Parse CLI command and fill the structure */
extern void* wbd_json_parse_cli_cmd(void *data);

/* Parse HLD command and fill the structure */
extern void* wbd_json_parse_hld_cmd(void *data);

/* Parse WEAK_CLIENT_BSD/STRONG_CLIENT_BSD command and fill the structure */
extern void* wbd_json_parse_weak_strong_client_bsd_cmd(void *data);

/* Parse WEAK_CANCEL_BSD/STRONG_CLIENT_BSD command and fill the structure */
extern void* wbd_json_parse_weak_strong_cancel_bsd_cmd(void *data);

/* Parse STA_STATUS_BSD command and fill the structure */
extern void* wbd_json_parse_sta_status_bsd_cmd(void *data);

/* Parse BLOCK_CLIENT_BSD command and fill the structure */
extern void* wbd_json_parse_blk_client_bsd_cmd(void *data);

/* Parse dpp config request object */
extern void* wbd_json_parse_dpp_config_req_obj(void *data, i5_bss_config_req_attrs_t *out_attrs);

/* Parse dpp config response obj and fills the bss info object */
extern void* wbd_json_parse_dpp_config_resp_obj(void *data,
	ieee1905_client_bssinfo_type *out_bss_info);

/* get netaccess key from JSW format */
int wbd_json_get_netaccesskey(void *data, char *dpp_netaccess_key, uint32 dpp_netaccess_key_sz);

/* ------------------------------ PARSING FUNCTIONS ------------------------------------- */
#endif /* _WBD_JSON_UTILITY_H_ */
