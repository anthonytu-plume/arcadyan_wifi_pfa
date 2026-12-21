/*
 * WBD Shared code between master and slave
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
 * $Id: wbd_shared.h 872285 2026-05-12 11:47:57Z $
 */

#ifndef _WBD_SHARED_H_
#define _WBD_SHARED_H_

#define WBD_MAX_BUF_64			64

#define CLI_CMD_I5_BSS_FMT \
"    BSSID: "MACDBG", SSID: %.*s, %s, %s\n"
#define CLI_CMD_I5_DEV_FMT "Device "MACDBG"    %s%s%s\n"
#define CLI_CMD_I5_ASSOCLIST_BSSID_FMT "    BSS: "MACDBG" Total STAs: %d\n"
#define CLI_CMD_I5_ASSOCLIST_DTL_FMT "        STA[%d]: "MACDBG" [%s] %s\n"

#define CLI_CMD_I5_STA_FMT \
"        STA[%d]: "MACDBG" [%s]\n\
                RSSI(dBm) : %d\n\
                DownLink Rate(Mbps) : %d\n\
                UpLink Rate(Mbps) : %d\n\
                Last DownLink Rate(Mbps) : %d\n\
                Last UpLink Rate(Mbps) : %d\n\
                Tx Bytes%s : %llu\n\
                Rx Bytes%s : %llu\n\
                Tx Packets : %u\n\
                Rx Packets : %u\n\
                Tx Packet_Err : %u\n\
                Rx Packet_Err : %u\n\
                Re-Transmit Count : %u\n"

#define CLI_CMD_CLILST_MONITOR_INFO \
"        Monitored STA[%d]:  "MACF"   Rssi: %d\n"

/* Cli logs message format. */
#define CLI_CMD_LOGS_ASSOC "%s Assoc: by "MACDBG" on "MACDBG"\n"
#define CLI_CMD_LOGS_DISASSOC "%s Disassoc: by "MACDBG" on "MACDBG"\n"
#define CLI_CMD_LOGS_WEAK "%s Weak STA: "MACDBG" on "MACDBG" RSSI=%d/%d TxRate=%d/%d TxFail=%d/%d\n"
#define CLI_CMD_LOGS_STEER "%s Steer: "MACDBG" from "MACDBG" to "MACDBG"\n"
#define CLI_CMD_LOGS_WEAK_CANCEL "%s Weak cancel: STA "MACF" on "MACF"\n"
#define CLI_CMD_LOGS_STEER_RESP "%s For STA "MACDBG" Steer response: %s[%d]\n"
#define CLI_CMD_LOGS_STEER_RESP_TBSS "%s For STA "MACDBG" Steer response: %s[%d] TBSS "MACDBG"\n"
#define CLI_CMD_LOGS_STEER_NO_RESP "%s Steer: No response form STA "MACDBG"\n"
#define CLI_CMD_LOGS_MAP_INIT_START "%s MAP Init Start: DeviceID "MACDBG"\n"
#define CLI_CMD_LOGS_MAP_INIT_END "%s MAP Init End: DeviceID "MACDBG"\n"
#define CLI_CMD_LOGS_FOUND_TBSS_ALGO_SOF "%s For WEAK_STA "MACDBG" Found Target TBSS "MACDBG" \
	by using SOF algorithm \n"
#define CLI_CMD_LOGS_FOUND_TBSS_ALGO_BEST_RSSI "%s For WEAK_STA "MACDBG" Found Target TBSS "MACDBG"\
	RSSI:[%d] by using Best RSSI algorithm\n"
#define CLI_CMD_LOGS_FOUND_TBSS_ALGO_NWS "%s WBD_TBSS: For WEAK STA["MACDBG"] on Node["MACDBG"]: by\
	using NWS algorithm : weight_flags = 0x%x, rssi = %d, n_rssi = %d, n_hops = %d, \
	tot_sta = %d, assoc_cnt = %d, n_sta_cnt = %d, phyrate = %d, n_phyrate = %d, bss_nss = %d, \
	max_nss = %d, n_nss = %d, slave_txrate = %d, max_txrate = %d, n_tx_rate = %d, score = %d\n"
#define CLI_CMD_LOGS_STRONG "%s Strong STA: "MACDBG" on "MACDBG" RSSI=%d/%d\n"

#define WBD_IS_DESC_TYPE_MSCS(desc)	(((desc)[0] == DOT11_MNG_ID_EXT_ID) && \
					((desc)[2] == MSCS_EXTID_MNG_DESCR_ID)) /* 255 & 88 */
#define WBD_IS_DESC_TYPE_SCS(desc)	((desc)[0] == DOT11_MNG_SCS_DESCR_ID) /* 185 */
#define WBD_IS_DESC_TYPE_MSCS_OR_SCS(desc)	(WBD_IS_DESC_TYPE_MSCS((desc)) || \
						WBD_IS_DESC_TYPE_SCS((desc)))
#define WBD_IS_DESC_TYPE_QOSMGMT(desc)	((desc)[0] == DOT11_MNG_VS_ID) /* 221 */

#define WBD_DESC_TYPE_STR(desc)	\
	(WBD_IS_DESC_TYPE_MSCS_OR_SCS((desc)) ? \
	(WBD_IS_DESC_TYPE_MSCS((desc)) ? \
	"MSCS" : "SCS"): "QOSMGMT")

/* CLI format flags String/JSON default is string */
#define WBD_CLI_FLAGS_STRING	0x01
#define WBD_CLI_FLAGS_JSON	0x02
#define WBD_CLI_CLEAR_LOGS	0x04	/* To clear master logs */
#define WBD_CLI_FLAGS_FORCE	0x08	/* To add Force option to a command */
#define WBD_CLI_FLAGS_QUERY	0x10	/* To send Query to Daemon */

/* Minimum delay between consecutive beacon requests (in ms) */
#define WBD_MIN_BCN_REQ_DELAY		400

/* Minimum delay between beacon metric query (in seconds) */
#define WBD_MIN_BCN_METRIC_QUERY_DELAY	16

/* Is beacon report rssi recent enough to consider for tbss calculation? */
#define BEACON_RSSI_RECENT(bcn_tm, info) ((time(NULL)) <= \
	(bcn_tm + (info)->max.tm_bcn_rssi))

/* Multiap oui length and offset */
#define MIN_MAP_IE_LEN				4 /* OUI[3] + OUI_TYEP[1] */
/* MBO oui length and offset */
#define MIN_MBO_IE_LEN				4 /* OUI[3] + OUI_TYEP[1] */
#define MAP_ATTR_VAL_OFFESET			2
#define MAP_IE_TYPE				0x1B

/* Structure represents DPP Public Action Frames (as per Table 30 DPP SPEC) */
typedef struct wbd_dpp_pub_act_frame {
	uint8   action;         /* DOT11_PUB_ACTION_VENDOR_SPEC */
	uint8   oui[3];         /* WBD_DPP_OUI(WFA_OUI) */
	uint8   oui_type;       /* OUI type - DPP_VER */
	uint8   crypto_suite;   /* OUI subtype - DPP_TYPE_* */
	uint8   dpp_frame_type; /* nonzero, identifies req/rsp transaction */
	uint8   attributes[1];  /* A series of one or more DPP Attributes */
} __attribute__ ((packed)) wbd_dpp_pub_act_frame_t;
#define WBD_DPP_PUB_AF_HDR_LEN			7 /* DPP Public Action Frame Header Length */
#define WBD_DPP_PUB_AF_CRYPTO_SUITE		1 /* DPP Public Action Frame Crypto Suite */
#define WBD_DPP_PUB_AF_ACTION_OUI_TYPE		0x1A
#define WBD_DPP_PUB_AF_GAS_INITIAL_REQ		0x0A
#define WBD_DPP_PUB_AF_GAS_INITIAL_RESP		0x0B
#define WBD_DPP_PRESENCE_ANNOUNCE_HASH_OFFSET	(WBD_DPP_PUB_AF_HDR_LEN + 4) /* Offset of
		 * Chirp Hash in Presence Announcement Frame, sent by Enrollee to Controller
		 */
#define WBD_DPP_WLC_PUB_AF_DPP_ATTR_OFFSET	(WBD_DPP_PUB_AF_HDR_LEN + 1)	/* 1 for action
										 * category
										 */

#define WBD_IS_DPP_VALID_AF_HEADER(pub_ptr, frame_length) \
	((((pub_ptr)->action) == DOT11_PUB_ACTION_VENDOR_SPEC) && \
	(memcmp(((pub_ptr)->oui), WFA_OUI, WFA_OUI_LEN) == 0) && \
	(((pub_ptr)->oui_type) == WBD_DPP_PUB_AF_ACTION_OUI_TYPE) && \
	((frame_length) > WBD_DPP_PUB_AF_HDR_LEN))

#define wbd_wl_format_ssid(ssidbuf, ssidbuf_len, ssid, ssid_len) \
	wbd_wl_format_txt(ssidbuf, ssidbuf_len, ssid, ssid_len)
#define wbd_wl_format_psk(keybuf, keybuf_len, key, key_len) \
	wbd_wl_format_txt(keybuf, keybuf_len, key, key_len)
/* 1905 4-way handhsake EAPOL frame type */
typedef enum wbd_eapol_msg_type {
	WBD_EAPOL_MSG_TYPE_UNKNOWN = 0,
	WBD_EAPOL_MSG_TYPE_M1 = 1,
	WBD_EAPOL_MSG_TYPE_M2 = 2,
	WBD_EAPOL_MSG_TYPE_M3 = 3,
	WBD_EAPOL_MSG_TYPE_M4 = 4
} wbd_eapol_msg_type_t;

/* Type of the command used for Master and Slave communication */
typedef enum wbd_cmd_type {
	WBD_CMD_WEAK_CLIENT_BSD_REQ = 0,
	WBD_CMD_WEAK_CANCEL_BSD_REQ,
	WBD_CMD_BLOCK_CLIENT_RESP,
	WBD_CMD_STA_STATUS_BSD_REQ,
	WBD_CMD_BLOCK_CLIENT_BSD_REQ,
	WBD_CMD_STRONG_CLIENT_BSD_REQ,
	WBD_CMD_STRONG_CANCEL_BSD_REQ
} wbd_cmd_type_t;

typedef enum wbd_cli_cmd_type {
	WBD_CMD_CLI_VERSION = 0,
	WBD_CMD_CLI_SLAVELIST,
	WBD_CMD_CLI_STEER,
	WBD_CMD_CLI_INFO,
	WBD_CMD_CLI_CLIENTLIST,
	WBD_CMD_CLI_MONITORLIST,
	WBD_CMD_CLI_MONITORADD,
	WBD_CMD_CLI_MONITORDEL,
	WBD_CMD_CLI_LOGS,
	WBD_CMD_CLI_MSGLEVEL,
	WBD_CMD_CLI_BHOPT,
	WBD_CMD_CLI_EXIT,
	WBD_CMD_CLI_RELOAD,
	WBD_CMD_CLI_DPPBOOTSTRAP,
	WBD_CMD_CLI_DPP_CHIRP,
	WBD_CMD_CLI_HS_RELOAD,
	WBD_CMD_CLI_AFC,
	WBD_CMD_CLI_HLD,
#ifdef WBD_DATAELMS
	WBD_CMD_CLI_DATAELEMS
#endif /* WBD_DATAELMS */
} wbd_cli_cmd_type_t;

typedef enum wbd_cli_sub_cmd_type {
	WBD_SUB_CMD_CLI_AFC_REQ = 0,
	WBD_SUB_CMD_CLI_AFC_RESP = 1,
#ifdef WBD_DATAELMS
	WBD_SUB_CMD_CLI_DATAELEMS_WFA = 2, /* collect datamodel complied with WFA DE */
	WBD_SUB_CMD_CLI_DATAELEMS_TR181 = 3, /* collect datamodel complied with TR-181 DE */
#endif /* WBD_DATAELMS */
	WBD_SUB_CMD_CLI_AFC_REQ_RESP = 4	/* Both AFC Request and Response JSON Data */
} wbd_cli_sub_cmd_type_t;

/* Common parameters for all the commands */
typedef struct wbd_cmd_param {
	wbd_cmd_type_t cmdtype;			/* Type of the command */
	struct ether_addr src_mac;		/* MAC address of the source slave */
	int band;				/* Band of the msg sender */
	struct ether_addr dst_mac;		/* MAC address of the destination slave */
} wbd_cmd_param_t;

/* To hold the list of mac addresses */
typedef struct wbd_maclist {
	uint count;
	struct ether_addr mac[1]; /* List of mac addresses of the STA */
} wbd_maclist_t;

/* Information of the CLI command */
typedef struct wbd_cli_send_data {
	wbd_cli_cmd_type_t cmd;
	wbd_cli_sub_cmd_type_t sub_cmd;
	char mac[ETHER_ADDR_LEN * 3];
	char bssid[ETHER_ADDR_LEN * 3];
	char almac[ETHER_ADDR_LEN * 3];
	int band;
	int priority;
	chanspec_t chanspec;
	int flags;
	int msglevel;
	int disable;
	char ssid[IEEE1905_MAX_SSID_LEN + 1];
	char *uri;
	char *afc_data;	/* AFC request or response data when sub command is WBD_SUB_CMD_CLI_AFC_REQ
			 * or WBD_SUB_CMD_CLI_AFC_RESP.
			 * AFC request when the sub command is WBD_SUB_CMD_CLI_AFC_REQ_RESP
			 */
	char *afc_resp;	/* AFC Response data when sub command is WBD_SUB_CMD_CLI_AFC_REQ_RESP.
			 * else this field will be NULL. AFC Request will be in afc_data.
			 */
} wbd_cli_send_data_t;

/* Information of the HLD command */
typedef struct wbd_hld_proto {
	uint16 port;
	uint8 protocol;
} wbd_hld_proto_t;

typedef struct wbd_cmd_weak_client_resp {
	wbd_cmd_param_t cmdparam;
	wbd_wc_resp_reason_code_t error_code;	/* Error code */
	struct ether_addr sta_mac;	/* MAC address of the STA */
	struct ether_addr BSSID;	/* BSSID of the BSS where STA is associated STA */
	int dwell_time;			/* no. of seconds the STA should be blocked from steering */
} wbd_cmd_weak_strong_client_resp_t;

/* For command WEAK_CLIENT_BSD */
typedef struct wbd_cmd_weak_client_bsd {
	wbd_cmd_param_t cmdparam;
	struct ether_addr mac;	/* MAC address of the STA */
	int32 rssi;
	uint32 tx_rate;
	uint32 tx_failures;
	int32 reported_rssi;
	uint32 datarate;
	uint32 rx_tot_pkts;
	uint32 rx_tot_bytes;
	uint32 tx_tot_failures;
	uint8 band;
} wbd_cmd_weak_client_bsd_t;

/* For command WEAK_CANCEL_BSD */
typedef struct wbd_cmd_weak_cancel_bsd {
	wbd_cmd_param_t cmdparam;
	struct ether_addr mac;	/* MAC address of the STA */
	int32 rssi;
	uint32 tx_rate;
	uint32 tx_failures;
	int32 reported_rssi;
	uint32 datarate;
	uint32 rx_tot_pkts;
	uint32 rx_tot_bytes;
	uint32 tx_tot_failures;
} wbd_cmd_weak_cancel_bsd_t;

/* For command STA_STATUS_BSD */
typedef struct wbd_cmd_sta_status_bsd {
	wbd_cmd_param_t cmdparam;
	struct ether_addr sta_mac;	/* MAC address of the STA */
} wbd_cmd_sta_status_bsd_t;

/* For command Block_Client */
typedef struct wbd_cmd_block_client {
	wbd_cmd_param_t cmdparam;
	struct ether_addr mac;		/* MAC address of STA to be block */
	struct ether_addr tbss_mac;	/* MAC address of the target bss. */
} wbd_cmd_block_client_t;

/* For command REMOVE_CLIENT_REQ */
typedef struct wbd_cmd_remove_client {
	wbd_cmd_param_t cmdparam;
	struct ether_addr stamac;	/* MAC address of the associated STA */
	struct ether_addr bssid;	/* lastest BSSId of client  */
} wbd_cmd_remove_client_t;

/* For command STEER RESP */
typedef struct wbd_cmd_steer_resp_rpt {
	unsigned char bssid[MAC_ADDR_LEN];	/* BSSID of the BSS */
	unsigned char sta_mac[MAC_ADDR_LEN];	/* STA mac address */
	unsigned char status;			/* Status code */
} wbd_cmd_steer_resp_rpt_t;

/* For commands ASSOC_STA_METRIC_VNDR, actual STA_METRIC_VNDR data */
typedef struct wbd_assoc_sta_metric_vndr {
	unsigned int idle_rate;		/* data rate to measure STA is idle */
	unsigned int tx_failures;	/* tx failures */
	unsigned int tx_tot_failures;	/* tx total failures */
	unsigned char sta_cap;		/* STA Capability */
} wbd_assoc_sta_metric_vndr_t;

/* For commands VNDR_ASSOC_STA_METRICS */
typedef struct wbd_cmd_vndr_assoc_sta_metric {
	unsigned char sta_mac[MAC_ADDR_LEN];	/* MAC address of the associated STA */
	unsigned char num_bss;			/* Number of BSSIDs reported for this STA */
	unsigned char src_bssid[MAC_ADDR_LEN];	/* BSSID of BSS for which the STA is associated */

	wbd_assoc_sta_metric_vndr_t vndr_metrics; /* STA_METRIC_VNDR data */

} wbd_cmd_vndr_assoc_sta_metric_t;

/* Metric report policy configuration for a band */
typedef struct wbd_vndr_metric_rpt_policy {
	unsigned int t_idle_rate;	/* data rate threshold to measure STA is idle */
	unsigned int t_tx_rate;		/* Tx rate threshold in Mbps */
	unsigned int t_tx_failures;	/* threshold for tx retry */
	unsigned int flags;		/* WBD_WC_XX, Flags indicates which params to consider */
} wbd_vndr_metric_rpt_policy_t;

/* For command VNDR_METRIC_POLICY, IFR List entry */
typedef struct wbd_metric_policy_ifr_entry {
	dll_t node;	/* self referencial (next,prev) pointers of type dll_t */

	unsigned char ifr_mac[MAC_ADDR_LEN];	/* MAC of the Interface */
	wbd_vndr_metric_rpt_policy_t vndr_policy; /* Vendor Metric Reporting Policy Config */

} wbd_metric_policy_ifr_entry_t;

/* For command VNDR_METRIC_POLICY */
struct wbd_cmd_vndr_metric_policy_config {
	int num_entries;	/* Number of wbd_metric_policy_ifr_entry_t type objects */
	wbd_glist_t entry_list; /* List of wbd_metric_policy_ifr_entry_t type objects */
};

/* Strong STA Metric report policy configuration for a band */
typedef struct wbd_vndr_strong_sta_rpt_policy {
	unsigned int t_idle_rate;	/* data rate threshold to measure STA is idle */
	unsigned int t_rssi;		/* RSSI threshold to measure STA is strong */
	unsigned int t_hysterisis;	/* RSSI Hysterisis Margin */
	unsigned int flags;		/* WBD_STRONG_STA_POLICY_FLAG_XXX,
					 * Flags indicates which params to consider
					*/
} wbd_vndr_strong_sta_rpt_policy_t;

/* For command VNDR_METRIC_POLICY, IFR List entry */
typedef struct wbd_strong_sta_policy_ifr_entry {
	dll_t node;	/* self referencial (next,prev) pointers of type dll_t */

	unsigned char ifr_mac[MAC_ADDR_LEN];	/* MAC of the Interface */
	wbd_vndr_strong_sta_rpt_policy_t vndr_policy; /* Vendor Strong Sta Report Policy Config */

} wbd_strong_sta_policy_ifr_entry_t;

/* For command VNDR_STRONG_STA_POLICY */
struct wbd_cmd_vndr_strong_sta_policy_config {
	int num_entries;	/* Number of wbd_strong_sta_policy_ifr_entry_t type objects */
	wbd_glist_t entry_list; /* List of wbd_strong_sta_policy_ifr_entry_t type objects */
};

/* zero wait dfs vendor message */
typedef struct wbd_cmd_vndr_zwdfs_msg {
	struct ether_addr mac;	/* issue on interface */
	wl_chan_change_reason_t reason;	/* CSA or DFS_AP_MOVE */
	uint8 cntrl_chan;	/* control channel */
	uint8 opclass;		/* regulatory class index from global regulatory class table */
} wbd_cmd_vndr_zwdfs_msg_t;

/* 5g specific Controller's chan info for all agent's interface in same band
 * running in single chan mode
 */
typedef struct wbd_cmd_vndr_controller_5g_chan_info {
	struct ether_addr mac;	/* interface mac */
	uint8 band;
	wbd_dfs_chan_info_t *chan_info;
} wbd_cmd_vndr_controller_dfs_chan_info_t;

/* For command AFC_REQUEST */
typedef struct wbd_cmd_afc_request {
	char* afc_req_data;	/* Pointer to AFC Request Data */
} wbd_cmd_afc_request_t;

/* For command AFC_RESPONSE */
typedef struct wbd_cmd_afc_response {
	char* afc_resp_data;	/* Pointer to AFC Response Data */
} wbd_cmd_afc_response_t;

/* Information of Quit STA Item */
typedef struct quit_sta_item {
	struct ether_addr mac;		/* STA MAC address */
	int app_evt;			/* Appevent Event ID to be raised */
} quit_sta_item_t;

/* Gets the command ID from the command name */
extern wbd_cmd_type_t wbd_get_command_id(const char *cmd);

/* Gets the command name from the command ID */
extern const char* wbd_get_command_name(const wbd_cmd_type_t id);

/* Gets the CLI command ID from the command name */
extern wbd_cli_cmd_type_t wbd_get_cli_command_id(const char *cmd);

/* Gets the CLI sub command ID from the command name */
extern wbd_cli_sub_cmd_type_t wbd_get_cli_sub_command_id(const char *cmd);

/* Gets the CLI command name from the command ID */
extern const char* wbd_get_cli_command_name(const wbd_cli_cmd_type_t id);

/* Gets the CLI Sub command name from the command ID */
extern const char* wbd_get_cli_sub_command_name(const wbd_cli_sub_cmd_type_t id);

/* Try to open the server FD's till it succeeds */
extern int wbd_try_open_server_fd(int portno, int* error);

/* Try to open the Event FD's till it succeeds */
extern int wbd_try_open_event_fd(int portno, int* error);

/* Parse common cli arguments for mastre and slave apps */
extern void wbd_parse_cli_args(int argc, char *argv[]);

/* Generic memory Allocation function for WBD app */
extern void* wbd_malloc(unsigned int len, int *error);

/* Generic memory ReAllocation function for WBD app */
extern void* wbd_realloc(void *buf, unsigned int old_len, unsigned int new_len, int *error);

/* Creates akm string from auth type */
extern int wbd_auth_to_akm_str(unsigned short auth_type, char *akm, size_t akm_len);

/* Creates auth type from the akm string */
extern int wbd_akm_str_to_auth(char *akm, size_t akm_len, unsigned short *out_auth_type);

/* Allocate & Initialize the info structure */
extern wbd_info_t* wbd_info_init(int *error, wbd_info_t *g_info, bool reload);

/* Cleanup all the sockets and allocated memory */
extern void wbd_info_cleanup(wbd_info_t *info);

/* Main loop which keeps on checking for the timers and fd's */
extern void wbd_run(bcm_usched_handle *hdl);

/* Add FD to micro scheduler */
extern int wbd_add_fd_to_schedule(bcm_usched_handle *hdl,
	int fd, void *arg, bcm_usched_fdscbfn *cbfn);

/* Add timers to micro scheduler with compare function which can be used to find the timer */
extern int wbd_add_timers_ex(bcm_usched_handle *hdl, void *arg, unsigned long long timeout,
	bcm_usched_timerscbfn *cbfn, int repeat_flag, void *comparefn);

/* Add timers to micro scheduler */
extern int wbd_add_timers(bcm_usched_handle *hdl,
	void *arg, unsigned long long timeout, bcm_usched_timerscbfn *cbfn, int repeat_flag);

/* Remove timers fm micro scheduler */
extern int wbd_remove_timers(bcm_usched_handle *hdl, bcm_usched_timerscbfn *cbfn, void *arg);

/* Gets list of mac list from NVRAM and store it in glist */
extern int wbd_retrieve_maclist_from_nvram(const char *nvramval, wbd_glist_t *list);

/* To get the digit of Bridge in which Interface belongs */
extern int wbd_get_ifname_bridge(char* ifname, int *out_bridge);

/* Gets WBD Band Enumeration from ifname's Chanspec */
extern int wbd_identify_wbd_band_type(chanspec_t ifr_chanspec, int *out_band);

/* Processes the Version CLI command */
extern void wbd_process_version_cli_cmd(wbd_com_handle *hndl, int childfd,
	void *cmddata, void *arg);

/* Processes the Set Message Level command */
extern void wbd_process_set_msglevel_cli_cmd(wbd_com_handle *hndl, int childfd,
	void *cmddata, void *arg);

/* Formats the SSID */
extern int wbd_wl_format_txt(char* outbuf, int outbuf_len, uint8* txt, int txt_len);

/* strcat function with relloc buffer functionality in-built */
extern int wbd_strcat_with_realloc_buffer(char **outdata, int* outlen,
	int *totlen, int len_extend, char *tmpline);

/* Get output buffer for I5 Device */
int wbd_snprintf_i5_device(i5_dm_device_type *ifr, char *format, char **outdata, int *outlen,
	int *totlen, int len_extend);

/* Get output buffer for i5_client Item */
int wbd_snprintf_i5_client(i5_dm_clients_type *client, char *format, char **outdata, int *outlen,
	int *totlen, int len_extend, int index);

/* Get output buffer for I5 BSS */
int wbd_snprintf_i5_bss(i5_dm_bss_type *bss, char *format, char **outdata, int *outlen,
	int *totlen, int len_extend, bool include_clients, bool include_monitored_stas);

/* Get output buffer for I5 Clients Item */
int wbd_snprintf_i5_clients(i5_dm_bss_type *bss, char **outdata, int *outlen, int *totlen,
	int len_entended, bool is_bssid_req);

/* Get Bridge MAC */
extern int wbd_get_bridge_mac(struct ether_addr* addr);

/* Replace all occurrences of a character "old" with "new" */
extern void wbd_strrep(char *list, char c_old, char c_new);

/* In the space-separated/null-terminated list(haystack), find total number of "needle" s */
extern int wbd_count_needles(char *haystack);

/* Concatinate 2 space-separated/null-terminated lists(haystack) by removing duplicates */
extern void wbd_concat_list(char *list1, char *list2, char *out_list, int out_sz);

/* Function to display tty output. */
extern void wbd_tty_hdlr(char *file);

/* Checks whether FBT is enabled or not from NVRAMs */
extern int wbd_is_fbt_nvram_enabled(char *prefix);

#ifdef WLHOSTFBT
/* Add a FBT BSS item in a Slave's FBT Request List */
extern int wbd_add_item_in_fbt_cmdlist(wbd_fbt_bss_entry_t *in_fbt_bss,
	wbd_cmd_fbt_config_t *fbt_config, wbd_fbt_bss_entry_t **out_fbt_bss,
	bool prepend);
/* Find matching fbt_info for this bss */
extern wbd_fbt_bss_entry_t* wbd_find_fbt_bss_item_for_bssid(unsigned char *bssid,
	wbd_cmd_fbt_config_t *fbt_config);
#endif /* WLHOSTFBT */

/* Get IEEE1905_MAP_FLAG_XXX flag value for a interface */
unsigned char wbd_get_map_flags(char *prefix);

/* Add a Metric Policy item in a Metric Policy List */
extern int wbd_add_item_in_metric_policylist(wbd_metric_policy_ifr_entry_t *in_policy_ifr,
	wbd_cmd_vndr_metric_policy_config_t *policy_config,
	wbd_metric_policy_ifr_entry_t **out_policy_ifr);

/* Find matching Metric Policy for this radio */
extern wbd_metric_policy_ifr_entry_t *
wbd_find_vndr_metric_policy_for_radio(unsigned char *in_ifr_mac,
	wbd_cmd_vndr_metric_policy_config_t *policy_config);

/* Convert WBD error code to weak client response reason code */
wbd_wc_resp_reason_code_t wbd_error_to_wc_resp_reason_code(int error_code);

/* Convert weak client response reason code to WBD error code */
int wbd_wc_resp_reason_code_to_error(wbd_wc_resp_reason_code_t error_code);

/* Read the basic common VLAN configurations required for both controller and agent */
void wbd_get_basic_common_vlan_config(ieee1905_config *config, uint16 *sec_vlan_id);

/** @brief Initialize the IEEE1905 module.
 *
 * @param info			Application Handle
 * @param supServiceFlag	Flag to indicate supported service(Controller and/or Agent)
 *              of type BLANKET_FLAG_SUPP_XXX
 * @param isRegistrar		1 If it is registrar
 * @param cbs			Callbacks to be registered
 * @param config		Config to be passed to IEEE1905 module
 *
 * @return			status of the call. 0 Success. Non Zero Failure
 */
int ieee1905_module_init(wbd_info_t *info, unsigned int supServiceFlag, int isRegistrar,
	ieee1905_call_bks_t *cbs, ieee1905_config *config);

/** @brief Start MultiAP Messaging.
 *
 * @return		Void.
 */
void blanket_start_multiap_messaging();

/* Gets NVRAM settings for backhaul */
extern int wbd_retrieve_backhaul_nvram_config(wbd_weak_sta_policy_t *metric_policy);

/* Free memory allocated for NVRAM set vendor specific command */
extern void wbd_free_nvram_sets(wbd_cmd_vndr_nvram_set_t *cmd_nvram_set);

/* NVRAM Security Policy now implemented dynamically using shared parameter arrays
 * wbd_is_nvram_key_allowed_for_remote_config() uses wbd_nvram_params[] and wbd_ssid_nvram_params[]
 * This ensures perfect consistency between master transmission and slave validation
 */

/* NVRAM validation flags */
#define WBD_NVRAM_VALIDATE_COMMON   0x01    /* Check common NVRAM parameters */
#define WBD_NVRAM_VALIDATE_SSID     0x02    /* Check SSID NVRAM parameters */
#define WBD_NVRAM_VALIDATE_ALL      0x03    /* Check both common and SSID parameters */

/* NVRAM Security validation function for vendor messages (ID-0188 fix) */
extern int wbd_is_nvram_key_allowed_for_remote_config(const char *nvram_key,
	uint8 flags);

/* NVRAM parameter flags */
#define WBD_NVRAM_FLAG_VALINT	0x01	/* NVRAM value is of type integer */
#define WBD_NVRAM_FLAG_STR	0x02	/* NVRAM value is of type string */

/* Common NVRAM parameter structure - shared between master and slave */
typedef struct nvram_list {
	char name[NVRAM_MAX_PARAM_LEN];	/* Name of the NVRAM */
	uint8 flags;			/* Flags of type WBD_NVRAM_FLAG_XXX */
	int def;			/* Default value in case WBD_NVRAM_FLAG_VALINT flag */
} nvram_list_t;

/* Shared NVRAM parameter arrays - moved from master for consistency */
extern nvram_list_t nvram_params[];
extern nvram_list_t ssid_nvram_params[];
extern const int nvram_params_count;
extern const int ssid_nvram_params_count;

/* Convenience macros for backward compatibility */
#define WBD_GET_NVRAMS_COUNT()		(nvram_params_count)
#define WBD_GET_SSID_NVRAMS_COUNT()	(ssid_nvram_params_count)

/* Check whether the current channel from chan info is good channel to consider or not
 */
extern bool wbd_check_chan_good_candidate(int sub_channel, wbd_dfs_chan_info_t* chan_info);

/* debug: print hex bytes of message */
extern void prhex(const char *msg, const uchar *buf, uint nbytes);

/* Find ie for given id and type */
extern bcm_tlv_t *wbd_wl_find_ie(uint8 id, void *tlvs, int tlvs_len, const char *voui, uint8 *type,
	int type_len);

/* Add a Strong Sta Policy item in a Metric Policy List */
extern int wbd_add_item_in_strong_sta_policylist(wbd_strong_sta_policy_ifr_entry_t *in_policy_ifr,
	wbd_cmd_vndr_strong_sta_policy_config_t *policy_config,
	wbd_strong_sta_policy_ifr_entry_t **out_policy_ifr);

/* Find matching Strong Sta Policy for this radio */
extern wbd_strong_sta_policy_ifr_entry_t *
wbd_find_vndr_strong_sta_policy_for_radio(unsigned char *in_ifr_mac,
	wbd_cmd_vndr_strong_sta_policy_config_t *policy_config);

/* API to Convert Chanspec List to String of Hex Chanspecs separated by space */
extern int wbd_convert_chspeclist_to_string(char *s_chlist, unsigned int s_chlist_size,
	ieee1905_glist_t *p_chlist);

/* Convert akm to hostapd dpp configuration type */
extern void akms_to_dpp_conf(char *akms, char *dpp_conf);

/* Read DPP TCP message from Hostapd and process it */
int wbd_receive_and_process_dpp_tcp_data(int sockfd, void *arg, uint8 hapd_type);

/* Send a command to wpa_supplicant/hostapd */
int wbd_send_wpa_ctrl_command(wbd_hs_ctrl_t *hs_ctrl, char *cmd, size_t cmd_len);

/* Send a command to wpa_supplicant */
int wbd_supp_send_wpa_ctrl_command(wbd_info_t *info, char *cmd, size_t cmd_len);

/* Send MAP_ADD_DEV command to hostapd */
int wbd_hapd_send_map_add_dev(wbd_info_t *info, unsigned char *al_mac,
	i5_direct_encap_dpp_t *dpp_direct_encap);

/* Send MAP_ADD_DEV command to wpa_supplicant */
int wbd_supp_send_map_add_dev(wbd_info_t *info, unsigned char *al_mac, bool is_peer_controller,
	i5_direct_encap_dpp_t *dpp_direct_encap);

/* Send MAP_START_NIP command to wpa_supplicant */
int wbd_supp_send_map_start_nip(wbd_info_t *info, unsigned char *al_mac);

/* Send MAP_RX_EAPOL command to Hostapd/wpa_supplicant */
int wbd_hapd_supp_send_map_eapol(wbd_hs_ctrl_t *hs_ctrl, unsigned char *al_mac,
	i5_1905_encap_eapol_t *encap_1905_eapol);

/* Create wpa_supplicant/hostapd control interface */
int wbd_create_wpa_control_handle(wbd_info_t *info, wbd_hs_ctrl_t *hs_ctrl,
	bcm_usched_fdscbfn *cbfn);

/* Create control interface for interface specific hostapd */
int wbd_create_wpa_hapd_control_handle(wbd_info_t *info, wbd_hapd_ctrl_t *hapd_ctrl,
	bcm_usched_fdscbfn *cbfn);

/* Cleanup Hostapd/Supplicant's control interface */
void wbd_info_cleanup_hapd_wpa_ctrl(wbd_info_t *info, wbd_hapd_ctrl_t *hapd_ctrl);

/* Handle PTK/GTK command from Hostapd/Supplicant */
int wbd_handle_hapd_supp_ptk_gtk(wbd_hs_ctrl_t *hs_ctrl);

/* Handle 1905 4-way handshake complete command from Hostapd/Supplicant */
i5_dm_device_type *wbd_handle_hapd_supp_eapol_complete(wbd_hs_ctrl_t *hs_ctrl);

/* Handle disconnect command from Hostapd/Supplicant */
i5_dm_device_type *wbd_handle_hapd_supp_cmd_disconnected(wbd_hs_ctrl_t *hs_ctrl);

/* Get EAPOL Message type */
wbd_eapol_msg_type_t wbd_get_1905_eapol_msg_type(uint8 *frame, uint16 frame_length);

/* Process and send the EAPOL frame to Controller/Agent which is received from
 * Hostapd/Supplicant
 */
void wbd_handle_hapd_supp_eapol_frame(wbd_hs_ctrl_t *hs_ctrl);

/* Handle DPP Action Frame sent from Hostapd/Supplicant */
int wbd_handle_hapd_supp_action_frame(wbd_hs_ctrl_t *hs_ctrl);

/* Handle netrole config object received from Hostapd/Supplicant */
void wbd_handle_dpp_conf_obj_netrole(wbd_hs_ctrl_t *hs_ctrl);

/* Handle SSID config object received from Hostapd/Supplicant */
void wbd_handle_conf_object_ssid(wbd_hs_ctrl_t *hs_ctrl);

/* Handle Connector config object received from Hostapd/Supplicant */
void wbd_handle_dpp_connector_object(wbd_hs_ctrl_t *hs_ctrl);

/* Handle CSIGN config object received from Hostapd/Supplicant */
void wbd_handle_dpp_csign_object(wbd_hs_ctrl_t *hs_ctrl);

/* Handle NetAccess Key config object received from Hostapd/Supplicant */
void wbd_handle_dpp_netaccess_key_object(wbd_hs_ctrl_t *hs_ctrl);

/* Handle AKM config object received from Hostapd/Supplicant */
void wbd_handle_conf_object_akm(wbd_hs_ctrl_t *hs_ctrl);

/* Callback routine to process the events received on the hostapd/wpa-supplicant
 * control interface
 */
void wbd_process_hapd_supp_ctrl_evt_fd_cb(bcm_usched_handle *hdl, void *arg,
	bcm_usched_fds_entry_t *entry);

/* Create Hostapd Config file required to individual instance of Hostapd using driver none */
int wbd_hapd_create_config_file(unsigned int mode, const char *filename, const char *ctrl_iface);

/* Create Supplicant Config file required to individual instance of Supplicant using driver none */
int wbd_supp_create_config_file(const char *filename, const char *ctrl_iface);

/* Kill Hostapd or Supplicant exe */
int wbd_kill_hostapd_supp(const char *exe_name, const char *conf_name, const char *ctrl_iface);

/* Set own address to wpa_supplicant/hostapd */
int wbd_hapd_supp_set_own_mac_addr(wbd_hs_ctrl_t *hs_ctrl);

/* Allocate and Get Hex string from binary data */
uint8* wbd_get_hex_strbuff_from_bytes(uint8 *data, uint32 data_len, int *error);

/* Get public key points as buffer */
uint8* wbd_get_pubkey_point(const uint8 *pub, uint32 pub_len, uint32 *out_len);

/* Get hex public key in SubjectPublicKeyInfo format from public key points */
int wbd_get_hex_public_key_from_public_buf_points(uint8 *buf_x, uint8 *buf_y, uint32 point_len,
	char *key, uint32 key_size);

/* Get Attribute from DPP frame body */
const uint8* wbd_get_dpp_frame_attr(uint8 *buf, const uint32 len, uint16 attr_id, uint16 *ret_len);

/* Get Net access key(Public key of enrollee) from peer discovery which has have DPP connector */
int wbd_get_dpp_netaccess_key_from_peer_discovery(const uint8 *frame, const uint16 frame_length,
	char *dpp_netaccess_key, uint32 dpp_netaccess_key_sz);

/* This is to get the DPP connector prefix which will have map BSS name + neighbor AL MAC address.
 * For ex : fh_02904C3241DF_
 */
char* wbd_get_dpp_connector_prefix(unsigned char *al_mac, char *prefix, char *connector_prefix,
	uint32 connector_prefix_sz);

/* Inform Standalone Hostapd/Supplicant to Start/Stop Controller (TCP Server) */
void wbd_hapd_supp_start_stop_controller(bool start, wbd_hs_ctrl_t *hs_ctrl,
	int tcp_port, char *role);

/* Send command to hostapd/supplicant via WPA control interface */
int wbd_send_wpa_ctrl_command(wbd_hs_ctrl_t *hs_ctrl, char *cmd, size_t cmd_len);

/* Check if the DPP connector, Csign and Net access key's are set or not.
 * Note: Prefix should be without "_"
 */
int wbd_hapd_is_dpp_nvrams_set(char *prefix, unsigned char *al_mac);

/* Unset DPP Connector, CSign, NetAccessKey, PPKey NVRAMs */
void wbd_unset_dpp_nvrams(char *prefix);

/* Use OpenSSL API to Fetch Public Key Hash & Public Key */
int wbd_sha256_vector(size_t num_elem, const uint8 *addr[], const size_t *len, uint8 *mac);

/* Parse DPP QR Code URI and Fetch Public Key Hash & Public Key Hash Chirp */
int wbd_dpp_parse_uri(const char *uri, uint8 *pubkey_hash, uint8 *pubkey_hash_chirp);

/* Generate Presence Announcement Frame from Public Key Hash Chirp */
int wbd_create_presence_announcement(uint8 **presence_announcement,
	uint8 *pkhash_chirp, int pkhash_chirp_len);

/* Generate QR Code using DPP Private Key & Fetch DPP QR Code URI */
int wbd_hapd_supp_bootstrap_gen_and_get_uri(wbd_hs_ctrl_t *hs_ctrl,
	char *out_uri, int out_uri_size);

/* Generate Bootstrap for Standalone Supplicant and Save Own Chirp */
extern int wbd_supp_bootstrap_gen_and_save_own_chirp(wbd_hs_ctrl_t *hs_ctrl);

/* Set map_ctrl_pkhash NVRAM from the csign key. csign is the configurators public key. */
int wbd_dpp_set_controller_pkhash_nvram(char *dpp_csign, size_t hex_len);

/* Create Quit STA Timer for this STA */
quit_sta_item_t* wbd_create_quit_sta_timer(wbd_info_t *info, struct ether_addr *sta_mac,
	int in_app_evt, int *error);

/* Hostapd control interface API function */
int wbd_hapd_ctrl_send_command(wbd_hapd_ctrl_t *hapd_ctrl, const char *command);

#endif /* _WBD_SHARED_H_ */
