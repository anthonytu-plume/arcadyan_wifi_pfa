/***********************************************************************
 *
 *  Copyright (c) 2020  Broadcom
 *  All Rights Reserved
 *
<:label-BRCM:2020:proprietary:standard

 This program is the proprietary software of Broadcom and/or its
 licensors, and may only be used, duplicated, modified or distributed pursuant
 to the terms and conditions of a separate, written license agreement executed
 between you and Broadcom (an "Authorized License").  Except as set forth in
 an Authorized License, Broadcom grants no license (express or implied), right
 to use, or waiver of any kind with respect to the Software, and Broadcom
 expressly reserves all rights in and to the Software and all intellectual
 property rights therein.  IF YOU HAVE NO AUTHORIZED LICENSE, THEN YOU HAVE
 NO RIGHT TO USE THIS SOFTWARE IN ANY WAY, AND SHOULD IMMEDIATELY NOTIFY
 BROADCOM AND DISCONTINUE ALL USE OF THE SOFTWARE.

 Except as expressly set forth in the Authorized License,

 1. This program, including its structure, sequence and organization,
    constitutes the valuable trade secrets of Broadcom, and you shall use
    all reasonable efforts to protect the confidentiality thereof, and to
    use this information only in connection with your use of Broadcom
    integrated circuit products.

 2. TO THE MAXIMUM EXTENT PERMITTED BY LAW, THE SOFTWARE IS PROVIDED "AS IS"
    AND WITH ALL FAULTS AND BROADCOM MAKES NO PROMISES, REPRESENTATIONS OR
    WARRANTIES, EITHER EXPRESS, IMPLIED, STATUTORY, OR OTHERWISE, WITH
    RESPECT TO THE SOFTWARE.  BROADCOM SPECIFICALLY DISCLAIMS ANY AND
    ALL IMPLIED WARRANTIES OF TITLE, MERCHANTABILITY, NONINFRINGEMENT,
    FITNESS FOR A PARTICULAR PURPOSE, LACK OF VIRUSES, ACCURACY OR
    COMPLETENESS, QUIET ENJOYMENT, QUIET POSSESSION OR CORRESPONDENCE
    TO DESCRIPTION. YOU ASSUME THE ENTIRE RISK ARISING OUT OF USE OR
    PERFORMANCE OF THE SOFTWARE.

 3. TO THE MAXIMUM EXTENT PERMITTED BY LAW, IN NO EVENT SHALL BROADCOM OR
    ITS LICENSORS BE LIABLE FOR (i) CONSEQUENTIAL, INCIDENTAL, SPECIAL,
    INDIRECT, OR EXEMPLARY DAMAGES WHATSOEVER ARISING OUT OF OR IN ANY
    WAY RELATING TO YOUR USE OF OR INABILITY TO USE THE SOFTWARE EVEN
    IF BROADCOM HAS BEEN ADVISED OF THE POSSIBILITY OF SUCH DAMAGES;
    OR (ii) ANY AMOUNT IN EXCESS OF THE AMOUNT ACTUALLY PAID FOR THE
    SOFTWARE ITSELF OR U.S. $1, WHICHEVER IS GREATER. THESE LIMITATIONS
    SHALL APPLY NOTWITHSTANDING ANY FAILURE OF ESSENTIAL PURPOSE OF ANY
    LIMITED REMEDY.
:>
 *
************************************************************************/

#ifndef __WBD_ACCESS__
#define __WBD_ACCESS__

#include "genutil_regex.h"


/* Clone from wbd_shared.h */
/* ==================================================================== */

#ifndef MACDBG
#define MACDBG "%02hhX:%02hhX:%02hhX:%02hhX:%02hhX:%02hhX"
#endif

#ifndef MACF
#define MACF "%02hhX:%02hhX:%02hhX:%02hhX:%02hhX:%02hhX"
#endif

#define MACREG "[0-9A-Fa-f][0-9A-Fa-f]:[0-9A-Fa-f][0-9A-Fa-f]:[0-9A-Fa-f][0-9A-Fa-f]:" \
	"[0-9A-Fa-f][0-9A-Fa-f]:[0-9A-Fa-f][0-9A-Fa-f]:[0-9A-Fa-f][0-9A-Fa-f]"

#define CLI_CMD_I5_BSS_FMT \
"    BSSID: "MACDBG", SSID: %s, %s, %s\n"
#define CLI_CMD_I5_DEV_FMT "Device "MACDBG"    %s%s%s\n"
#define CLI_CMD_I5_ASSOCLIST_BSSID_FMT "    BSS: "MACDBG" Total STAs: %d\n"
#define CLI_CMD_I5_ASSOCLIST_DTL_FMT "        STA[%d]: "MACDBG" [%s] %s\n"

#define CLI_CMD_INFO_SLAVES_FMT \
"Slave %d: "MACF"\n\
\tBand(GHz)\t\t: %d\n\
\tChannel\t\t\t: %d\n\
\tBandWidth(MHz)\t\t: %d\n\
\tSSID\t\t\t: %s\n\
\tRSSI(dBm)\t\t: %d\n\
\tTx Rate(Mbps)\t\t: %d\n\
\tActive Since(Sec)\t: %d\n\
\tActive Before(Sec)\t: %d\n"

#define CLI_CMD_INFO_SLAVES_INFO "\nTotal Slaves in %dG %s Blanket : %d\n\n"
#define CLI_CMD_INFO_ASOCLIST_INFO "\tTotal Associated STAs\t: %d\n\n"
#define CLI_CMD_INFO_MONLIST_INFO \
"\tTotal Monitored STAs\t: %2d     MAC                      RSSI\n"

#define CLI_CMD_CLILST_CLIENTS_INFO_MTR "\nTotal STAs in %dG %s Blanket : %d\n\n"
#define CLI_CMD_CLILST_CLIENTS_FMT \
"STA %d: "MACF"\n\
\tBSSID\t\t\t: "MACF"\n\
\tRSSI\t\t\t: %d\n\
\tTx Rate(Mbps)\t\t: %0.2f\n\
\tTx Failures\t\t: %d\n\
\tStatus\t\t\t: %s\n"

#define CLI_CMD_CLILST_MONITOR_INFO \
"        Monitored STA[%d]:  "MACF"   Rssi: %d\n"
#define CLI_CMD_CLILST_MONITOR_FMT \
"\t\t         "MACF"        %d\n"

/* Cli logs message format. */
#define CLI_CMD_LOGS_ASSOC "%s Assoc: by "MACDBG" on "MACDBG"\n"
#define REGPATN_LOGS_ASSOC " Assoc: by "MACREG" on "MACREG"\n$"

#define CLI_CMD_LOGS_DISASSOC "%s Disassoc: by "MACDBG" on "MACDBG"\n"
#define REGPATN_LOGS_DISASSOC " Disassoc: by "MACREG" on "MACREG"\n$"


#define CLI_CMD_LOGS_WEAK "%s Weak STA: "MACDBG" on "MACDBG" RSSI=%d/%d TxRate=%d/%d TxFail=%d/%d\n"

#define CLI_CMD_LOGS_STEER "%s Steer: "MACDBG" from "MACDBG" to "MACDBG"\n"
#define REGPATN_LOGS_STEER " Steer: "MACREG" from "MACREG" to "MACREG"\n$"

#define CLI_CMD_LOGS_WEAK_CANCEL "%s Weak cancel: STA "MACF" on "MACF"\n"

#define CLI_CMD_LOGS_STEER_RESP "%s For STA "MACDBG" Steer response: %s[%d]\n"
#define REGPATN_LOGS_STEER_RESP " For STA "MACREG" Steer response: [a-zA-Z]+\\[[0-9]+\\]\n$"

#define CLI_CMD_LOGS_STEER_RESP_TBSS "%s For STA "MACDBG" Steer response: %s[%d] TBSS "MACDBG"\n"
#define REGPATN_LOGS_STEER_RESP_TBSS " For STA "MACREG" Steer response: [a-zA-Z]+\\[[0-9]+\\] TBSS \
	"MACREG"\n$"

#define CLI_CMD_LOGS_STEER_NO_RESP "%s Steer: No response form STA "MACDBG"\n"
#define REGPATN_LOGS_STEER_NO_RESP " Steer: No response form STA "MACREG"\n$"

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


/* MulitAP Modes */
#define WBD_NVRAM_MULTIAP_MODE              "multiap_mode"

#define MAP_MODE_FLAG_DISABLED       0x0000  /* Disabled */
#define MAP_MODE_FLAG_CONTROLLER     0x0001  /* Controller */
#define MAP_MODE_FLAG_AGENT          0x0002  /* Agent */


/* ==================================================================== */

typedef enum
{
	WBD_LOG_TYPE_ASSO,
	WBD_LOG_TYPE_DIASSO,
	WBD_LOG_TYPE_STEER,
	WBD_LOG_TYPE_STEER_RESP,
	WBD_LOG_TYPE_STEER_TBSS,
	WBD_LOG_TYPE_STEER_NORESP,
	WBD_LOG_TYPE_MAX
} WBD_LOG_TYPE;

static char* WBD_LOG_TYPE_STRING[WBD_LOG_TYPE_MAX+1] __attribute__ ((unused)) =
{
	ENUM_TO_SPECFIC_STR(WBD_LOG_TYPE_ASSO,       "ASSO"),
	ENUM_TO_SPECFIC_STR(WBD_LOG_TYPE_DIASSO,     "DIASSO"),
	ENUM_TO_SPECFIC_STR(WBD_LOG_TYPE_STEER,      "STEER"),
	ENUM_TO_SPECFIC_STR(WBD_LOG_TYPE_STEER_RESP, "STEER_RESP"),
	ENUM_TO_SPECFIC_STR(WBD_LOG_TYPE_STEER_TBSS, "STEER_TBSS"),
	ENUM_TO_SPECFIC_STR(WBD_LOG_TYPE_STEER_NORESP, "STEER_NORP"),
	ENUM_TO_SPECFIC_STR(WBD_LOG_TYPE_MAX, "MAX")
};

//static char *last_wbd_log_collect_time = NULL;
typedef struct wbd_log_classfy_data
{
	WBD_LOG_TYPE type;
	time_t timestamp;
	union {
		//ASSO/DIASSO
		struct
		{
			char sta_mac[MAC_STR_LEN+1];
			char bss_mac[MAC_STR_LEN+1];
		} sta_info;

		//STEER/STEER_RESP/STEER_REST_TBSS/STEER_NORESP
		struct
		{
			char sta_mac[MAC_STR_LEN+1];
			char src_bss_mac[MAC_STR_LEN+1];
			char dst_bss_mac[MAC_STR_LEN+1];
			int resp;
			int reject;
		} steer_info;
	};
} WBD_LOG_CLASSIFY_DATA;

#define STA_STEER_START  (1<<0)
#define STA_STEER_RESP   (1<<1)
#define STA_STEER_NORESP (1<<2)
#define STA_STEER_ASSO   (1<<3)
#define STA_STEER_DIASSO (1<<4)

typedef struct steer_sta_state
{
	struct list_head hook;
	time_t timestamp;
	unsigned int flag;
	char sta_mac[MAC_STR_LEN+1];
	char src_bss_mac[MAC_STR_LEN+1];
	char dst_bss_mac[MAC_STR_LEN+1];
} STEER_STA_STATE;

typedef struct wbd_log_entry
{
	struct list_head hook;
	time_t timestamp;
	unsigned int flag;
	char *raw_str;
	WBD_LOG_CLASSIFY_DATA *classify_data;
} WBD_LOG_ENTRY;


typedef struct wbd_log_classify_pattern WBD_LOG_CLASSIFY_PATTERN;

typedef int (*WBD_CLASSIFY_CB)(WBD_LOG_ENTRY *entry, WBD_LOG_CLASSIFY_PATTERN *pat);

struct wbd_log_classify_pattern
{
	WBD_LOG_TYPE type;
	char* parse_format;
	RE_NODE* regex;
	char* regex_pattern;
	WBD_CLASSIFY_CB fill_cb;
};

#define STA_STEER_TIMEOUT (20)  //sec

int wbd_log_collect(void);
int classify_stainfo_fill(WBD_LOG_ENTRY *entry, WBD_LOG_CLASSIFY_PATTERN *pat);
int classify_steerinfo_fill(WBD_LOG_ENTRY *entry, WBD_LOG_CLASSIFY_PATTERN *pat);
int wbd_is_multiap_controler(void);

#endif /* __WBD_ACCESS__ */
