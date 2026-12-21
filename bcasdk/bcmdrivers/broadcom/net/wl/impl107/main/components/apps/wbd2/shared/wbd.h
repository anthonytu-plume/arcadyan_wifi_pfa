/*
 * WBD (WiFi Blanket Daemon) shared include file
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
 * $Id: wbd.h 872630 2026-05-18 15:58:14Z $
 */

#ifndef _WBD_H_
#define _WBD_H_

#include <stdio.h>
#include <stdlib.h>
#include <unistd.h>
#include <string.h>
#include <signal.h>
#include <errno.h>
#include <assert.h>
#include <time.h>
#include <sys/time.h>
#include <sys/types.h>
#include <syslog.h>

#include <shutils.h>
#include <bcmnvram.h>
#include <bcmendian.h>
#include <bcmutils.h>
#include <bcmstdlib_s.h>
#include <ethernet.h>
#include <wlioctl.h>
#include <security_ipc.h>
#include <common_utils.h>

#include "wpa_ctrl.h"

#include "wbd_error.h"
#include "bcm_usched.h"
#include "bcm_stamon.h"
#include "wbd_com.h"
#include "wbd_ds.h"

/* MulitAP Modes */
#define MAP_MODE_FLAG_DISABLED		0x0000	/* Disabled */
#define MAP_MODE_FLAG_CONTROLLER	0x0001	/* Controller */
#define MAP_MODE_FLAG_AGENT		0x0002	/* Agent */

#define MAP_IS_DISABLED(mode)	((mode) <= MAP_MODE_FLAG_DISABLED)	/* Is Disabled */
#define MAP_IS_CONTROLLER(mode)	((mode) & MAP_MODE_FLAG_CONTROLLER)	/* Is Controller */
#define MAP_IS_AGENT(mode)	((mode) & MAP_MODE_FLAG_AGENT)		/* Is Agent */

/* Macros to handle endianess between dongle and host. */
/* Global variable to indicate endianess, set by wl_endian_probe on wireless interface */
extern bool gg_swap;
#define htod64(i) (gg_swap ? bcmswap64(i) : (uint64)(i))
#define htod32(i) (gg_swap ? bcmswap32(i) : (uint32)(i))
#define htod16(i) (gg_swap ? bcmswap16(i) : (uint16)(i))
#define dtoh64(i) (gg_swap ? bcmswap64(i) : (uint64)(i))
#define dtoh32(i) (gg_swap ? bcmswap32(i) : (uint32)(i))
#define dtoh16(i) (gg_swap ? bcmswap16(i) : (uint16)(i))
#define htodchanspec(i) (gg_swap ? htod16(i) : i)
#define dtohchanspec(i) (gg_swap ? dtoh16(i) : i)
#define htodenum(i) (gg_swap ? ((sizeof(i) == 4) ? htod32(i) :\
	((sizeof(i) == 2) ? htod16(i) : i)) : i)
#define dtohenum(i) (gg_swap ? ((sizeof(i) == 4) ? dtoh32(i) :\
	((sizeof(i) == 2) ? dtoh16(i) : i)) : i)

/* wps attributes being used to parse the dpp uri msg received from hostapd */
enum wbd_wps_attribute {
	ATTR_MAC_ADDR = 0x1020,
	ATTR_DPP_BOOTSTRAP_URI = 0x1bbb
};

/* ---------------------------------- Constant Declarations ------------------------------------ */
/* Max length for the dpp uri data received via wps */
#define WBD_DPP_URI_MAX_LEN		512u
/* Min length for dpp uri */
#define WBD_DPP_URI_MIN_LEN		4u

/* Hostapd and wpa_supplicant control dir path */
#define WBD_HAPD_SUPP_CTRL_DIR		"/var/run"
#define WBD_HAPD_CONTROLLER_CTRL_IFACE	"map_ctrl_hostapd"
#define WBD_HAPD_AGT_CTRL_IFACE		"map_agt_hostapd"
#define WBD_SUPP_AGT_CTRL_IFACE		"map_agt_wpa_supplicant"
#define WBD_HS_MAP_AGENT_PREFIX		"map_agt_"
#define WBD_HS_MAP_CONTROLLER_PREFIX	"map_ctrl_"
#define WBD_HS_MAP_BHSTA_PREFIX		"map_bhsta_"
#define WBD_CTRL_HOSTAPD_FILE		"/tmp/map_ctrl_hapd.conf"
#define WBD_AGT_HOSTAPD_FILE		"/tmp/map_agt_hapd.conf"
#define WBD_AGT_SUPP_FILE		"/tmp/map_agt_wpa_supplicant.conf"
#define MAP_NVRAM_CTRL_HAPD_DBG		"map_ctrl_hapd_dbg"
#define MAP_NVRAM_AGT_HAPD_DBG		"map_agt_hapd_dbg"
#define MAP_NVRAM_AGT_SUPP_DBG		"map_agt_wpasupp_dbg"
#define MAP_HS_DEF_CIPHER_SUITE		"CCMP-256"

/* Wi-Fi Blanket tty file */
#define WBD_MASTER_FILE_TTY            "/tmp/wbd_master_tty.info"
#define WBD_SLAVE_FILE_TTY             "/tmp/wbd_slave_tty.info"

/* Wi-Fi Blanket Application Process info */
#define WBD_MASTER_PROCESS		"wbd_master"
#define WBD_MASTER_PROCESS_NAME1	"/usr/sbin/wbd_master"
#define WBD_MASTER_PROCESS_NAME2	"/bin/wbd_master"
#define WBD_SLAVE_PROCESS		"wbd_slave"
#define WBD_SLAVE_PROCESS_NAME1		"/usr/sbin/wbd_slave"
#define WBD_SLAVE_PROCESS_NAME2		"/bin/wbd_slave"

/* Wi-Fi Blanket Application Version */
#define WBD_VERSION			3

/* WiFi Blanket Bit flags for WBD_INFO structure. */
#define WBD_INFO_FLAGS_BH_CONFIG_APPLIED	0x00000001u	/* Indicates whether backhaul config
								 * received as part of config resp
								 * got applied to backhaul sta
								 * interfaces or not.
								 */
#define WBD_INFO_FLAGS_IS_RC_RESTART_TM	0x00000002u	/* Is rc restart timer created */
#define WBD_INFO_FLAGS_STA_WNM_CHECK	0x00000004u	/* check wnm cap of sta while steering */
#define WBD_INFO_FLAGS_DPP_ENABLED	0x00000008u	/* DPP is enabled. can do DPP onboarding */
#define WBD_INFO_FLAGS_SMART_CONV_RCPI	0x00000010u	/* beacon report - smart rcpi to rssi
							 * converion?
							 */
#define WBD_INFO_FLAGS_BAND_STEER	0x00000020u	/* Local Band steering is allowed or not */
#define WBD_INFO_FLAGS_ALL_AP_CFGRED_TM	0x00000040u	/* Is all_ap_configured timer created */
#define WBD_INFO_FLAGS_REMOVE_CLIENT	0x00000080u	/* remove_client required ? */
#define WBD_INFO_FLAGS_UAP		0x00000100u	/* Upstream AP */
#define WBD_INFO_FLAGS_PER_CHAN_BCN_REQ	0x00000200u	/* Beacon request should be sent on each
							 * channel
							 */
#define WBD_INFO_FLAGS_CLOSING_APP	0x00000800u	/* Closing the application */
#define WBD_INFO_FLAGS_IS_HAPD_ENABLED	0x00001000u	/* Whether hostapd is enabled or not */
#define WBD_INFO_FLAGS_MAP_CERT		0x00002000u	/* MAP certification enabled or not */
#define WBD_INFO_FLAGS_WD_FBT_RESP_TM	0x00004000u	/* FBT Resp watchdog timer created */
#define WBD_INFO_FLAGS_LOG_IN_SYSLOG    0x00008000u	/* WBD logs in syslogd enabled or not */
#define WBD_INFO_FLAGS_SCHAN_BH_ENAB	0x00010000u	/* Is single channel backhaul enabled */
#define WBD_INFO_FLAGS_FORCED_ONBOOT	0x00020000u	/* Is Onboot Channel Scan Forced on
							 * RootAP
							 */
#define WBD_INFO_FLAGS_RC_RESTART_WL0	0x00040000u	/* Flag to Trigger rc restart wl0 */
#define WBD_INFO_FLAGS_RC_RESTART_WL1	0x00080000u	/* Flag to Trigger rc restart wl1 */
#define WBD_INFO_FLAGS_RC_RESTART_WL2	0x00100000u	/* Flag to Trigger rc restart wl2 */
#define WBD_INFO_FLAGS_CONFIG_UPD_TM	0x00200000u	/* Is config update timer created */

/* WiFi Blanket Bit flags for wbd_blanket_slave */
#define WBD_BKT_SLV_FLAGS_BH_WD_WEAK_CLIENT	0x0001u	/* Flag to check if the backhaul STA weak
							 * client watchdog created or not
							 */
#define WBD_BKT_SLV_FLAGS_INITIALIZING		0x0002u	/* Agent is yet to start fully. WLSSK not
							 * yet completed the restart/reboot process
							 */
#define WBD_BKT_SLV_FLAGS_BSTA_CREDS_CHANGED	0x0004u	/* bSTA Credentials changed */
#define WBD_BKT_SLV_FLAGS_FBT_REQ_SENT		0x0008u	/* FBT request sent to controller */
#define WBD_BKT_SLV_FLAGS_FBT_EXCHNG_TRIGRD	0x0010u	/* FBT Exchange Triggered by this Slave */
#define WBD_BKT_SLV_FLAGS_CAC_RUNNING		0x0020u	/* CAC running or CAC timer started */
#define WBD_BKT_SLV_FLAGS_BTM_REPORT_RECV	0x0040u	/* BTM report recieved */
#define WBD_BKT_SLV_FLAGS_SEND_FBT_REQ		0x0080u	/* Send FBT Config Request */
#define WBD_BKT_SLV_FLAGS_KEEP_FH_BSS_UP	0x0100u	/* Keep Fronthaul BSS up upon connection
							 * lost with the controller
							 */
#define WBD_BKT_SLV_FLAGS_TX_IN_CHAN_UTIL	0x0200u	/* Add txduration in channel utilization
							 * calculation
							 */
#define WBD_BKT_SLV_FLAGS_EXCL_PREF0_CH		0x0400u	/* Agent should Exclude Pref = 0 Chspecs */
#define WBD_BKT_SLV_FLAGS_BUSY_100_TXOP		0x0800u	/* Busy = 100 - TxOp; in channel
							 * utilization calculation ?
							 */
#define WBD_BKT_SLV_FLAGS_DPP_ONBOOT_START_CHIRP 0x1000u	/* Start DPP Chirping on Onboot */
#define WBD_BKT_SLV_FLAGS_ONLY_UC_IN_TRAFFIC_STATS	0x2000u	/* Only unicast traffic in
								 * Associated STA Traffic Stats TLV
								 */
#define WBD_BKT_SLV_FLAGS_DPP_ONBOARDED		0x4000u	/* DPP onboarded. Connector is present */
#define WBD_BKT_SLV_FLAGS_CFG_WITH_RESTART	0x8000u	/* Use nvram restart for applying configs */
#define WBD_BKT_SLV_FLAGS_EAPD_RELOAD		0x10000u /* New BSS created on Secondary Bridge */
#define WBD_BKT_SLV_FLAGS_ENB_BSS_MLO_MODE	0x80000u /* Enable MLO mode for BSS */
#define WBD_BKT_SLV_FLAGS_ENB_BSS_EHT_MODE	0x100000u /* Enable EHT mode for BSS */

/* Check whether rc restart is required by checking either restart required or restart tm flag */
#define WBD_IS_RC_RESTART_REQUIRED(x) \
	(((x) & WBD_INFO_FLAGS_IS_RC_RESTART_TM) || \
	 (I5_IS_RESTART_REQUIRED(((i5_config_type *)ieee1905_get_i5_config())->flags)))
/* Check whether WNM STA cap check is enabled or not */
#define WBD_WNM_CHECK_ENAB(flags)	((flags) & (WBD_INFO_FLAGS_STA_WNM_CHECK))
/* Check whether DPP is enabled or not. If enabled, DPP onboarding is possible */
#define WBD_IS_DPP_ENABLED(flags)	((flags) & (WBD_INFO_FLAGS_DPP_ENABLED))
/* Check whether smart rcpi to rssi converion is enabled or not */
#define WBD_SMART_RCPI_CONV_ENAB(flags)	((flags) & (WBD_INFO_FLAGS_SMART_CONV_RCPI))
/* Check whether Local Band steering is enabled or not */
#define WBD_BAND_STEER_ENAB(flags)	((flags) & (WBD_INFO_FLAGS_BAND_STEER))
/* Check whether remove_client is enabled or not */
#define WBD_RMCLIENT_ENAB(flags)	((flags) & (WBD_INFO_FLAGS_REMOVE_CLIENT))
/* Check whether the device is upstream AP or not */
#define WBD_UAP_ENAB(flags)		((flags) & (WBD_INFO_FLAGS_UAP))
/* Check if beacon request should be sent per channel */
#define WBD_PER_CHAN_BCN_REQ(flags)	((flags) & (WBD_INFO_FLAGS_PER_CHAN_BCN_REQ))
/* Check whether application is marked to be closed */
#define WBD_CLOSING_APP(flags)		((flags) & (WBD_INFO_FLAGS_CLOSING_APP))
/* Check whether hostapd is enabled or not */
#define WBD_IS_HAPD_ENABLED(flags)	((flags) & (WBD_INFO_FLAGS_IS_HAPD_ENABLED))
/* Check whether MAP certification is enabled or not */
#define WBD_IS_MAP_CERT(flags)		((flags) & (WBD_INFO_FLAGS_MAP_CERT))
/* Check whether to add txduration in channel utilization calculation */
#define WBD_IS_TX_IN_CHAN_UTIL(flags)	((flags) & (WBD_BKT_SLV_FLAGS_TX_IN_CHAN_UTIL))
/* Check whether Agent should Exclude Pref = 0 Chanspecs */
#define WBD_IS_EXCL_PREF0_CH(flags)	((flags) & (WBD_BKT_SLV_FLAGS_EXCL_PREF0_CH))
/* Check whether to include WBD logs to syslogd */
#define WBD_IS_LOG_IN_SYSLOG(flags)	((flags) & (WBD_INFO_FLAGS_LOG_IN_SYSLOG))
/* Check whether single channel backhaul operation is enabled */
#define WBD_IS_SCHAN_BH_ENABLED(flags)	((flags) & (WBD_INFO_FLAGS_SCHAN_BH_ENAB))
/* Check whether Onboot Channel Scan is Forced on RootAP */
#define WBD_IS_FORCED_ONBOOT(flags)	((flags) & (WBD_INFO_FLAGS_FORCED_ONBOOT))
/* Check whether BH configuration received from controller got applied or not  */
#define WBD_IS_BH_CONFIG_APPLIED(flags)	((flags) & (WBD_INFO_FLAGS_BH_CONFIG_APPLIED))

/* Whether bSTA credentials changed */
#define WBD_IS_BKT_SLV_BSTA_CREDS_CHANGED(flags) \
	((flags) & (WBD_BKT_SLV_FLAGS_BSTA_CREDS_CHANGED))
/* Check whether to use 100 - TxOp for Busy calculation or not */
#define WBD_IS_BUSY_100_TXOP(flags)	((flags) & (WBD_BKT_SLV_FLAGS_BUSY_100_TXOP))
/* Check whether to Start DPP Chirping on Onboot or not */
#define WBD_IS_DPP_ONBOOT_START_CHIRP(flags) ((flags) & (WBD_BKT_SLV_FLAGS_DPP_ONBOOT_START_CHIRP))
/* Check whether only unicast traffic in Associated STA Traffic Stats TLV or not */
#define WBD_IS_ONLY_UC_IN_TRAFFIC_STATS(flags) \
	((flags) & (WBD_BKT_SLV_FLAGS_ONLY_UC_IN_TRAFFIC_STATS))
/* Check whether DPP onboarded or not. Basically DPP connector present or not for IEEE1905 sec */
#define WBD_IS_BKT_SLV_DPP_ONBOARDED(flags)	((flags) & (WBD_BKT_SLV_FLAGS_DPP_ONBOARDED))
/* Check whether to enable MLO mode for BSS if the affiliated AP is not present in agent AP MLD
 * configuration
 */
#define WBD_IS_BKT_SLV_ENB_BSS_MLO_MODE(flags)	((flags) & (WBD_BKT_SLV_FLAGS_ENB_BSS_MLO_MODE))
/* Check whether to enable EHT mode for BSS if the affiliated AP is not present in agent AP MLD
 * configuration
 */
#define WBD_IS_BKT_SLV_ENB_BSS_EHT_MODE(flags)	((flags) & (WBD_BKT_SLV_FLAGS_ENB_BSS_EHT_MODE))

/* Check if the given interface is dedicated backhaul or not */
#define WBD_IS_DEDICATED_BACKHAUL(flags) (!I5_IS_BSS_FRONTHAUL(flags) && I5_IS_BSS_BACKHAUL(flags))

/* Check if Onboot Channel Scan is *NOT* Forced on RootAP's Agent : -VE Condition */
#define WBD_ONBOOT_NOT_FORCED_ON_CTRLAGENT(device_flags) \
	(I5_IS_CTRLAGENT((device_flags)) && !WBD_IS_FORCED_ONBOOT((g_wbdinfo->flags)))

/* Check whether Multi channel mode is enabled or not in the interface */
#define WBD_MCHAN_ENAB_ON_BAND(mchan_band, ifr_band) ((mchan_band) & (ifr_band))
/* Check whether applying configs with nvram restart is enabled or not */
#define WBD_IS_CFG_WITH_RESTART(flags)	((flags) & (WBD_BKT_SLV_FLAGS_CFG_WITH_RESTART))

/* Wi-Fi Blanket Timeouts - Default Values */
#define WBD_TM_SOCKET			10	/* Timeout for Socket's read and write */
#define WBD_TM_SLV_BLOCK_STA		10	/* Timeout for Slave to Unblock a Steering STA */
#define WBD_TM_SLV_WD_WEAK_CLIENT	5	/* Timeout for Slave to run Weak Client Watchdog */
#define WBD_TM_SLV_WD_TARGET_BSS	4	/* Timeout for Slave to run Target BSS Watchdog */
#define WBD_TM_SLV_WD_BCN_RSSI		10	/* Timeout for RSSI received in beacon report */
#define WBD_TM_SLV_OFFCHAN_AF_PERIOD	1100	/* Time period to send actframe to offchannel
						 * weak STA (in ms)
						 */
#define WBD_TM_SLV_OFFCHAN_AF_INTERVAL	100	/* Off-channel actframe interval (in ms) */
#define WBD_TM_MTR_RM_CLIENT_INTERVAL	1	/* Timeout to Remove stale client entry */
#define WBD_TM_MTR_RTRY_RM_CLIENT	30	/* Timeout to Retry the Remove stale client entry */
#define WBD_TM_RC_RESTART		5	/* Timeout for Both to do rc restart gracefully */
#define WBD_TM_STEER_RETRY_INTRVL	4	/* Interval for retrying the STEER */
#define WBD_TM_MAP_MONITOR_READ		3	/* Interval for reading monitored RSSI */
#define WBD_TM_MAP_SEND_BCN_REPORT	1000	/* Timeout for sending beacon report (in ms) */
#define WBD_TM_AUTOCONFIG_RENEW		6	/* Timeout for sending AP autoconfiguration Renew */
#define WBD_TM_MTR_SEND_VNDR_NVRAM	5	/* Timeout for Controller to Send Vendor NVRAMs */
#define WBD_TM_CHANNEL_SELECT		10	/* Timeout for sending channel preference query */
#define WBD_TM_MTR_ONBOOT_CHSCAN_REQ	120	/* Timeout for Master to send ObBoot CH SCAN Req */
#define WBD_TM_PROCESS_AP_CONFIGURE	20	/* Timeout for further process after all AP's are
						 * configurede
						 */
#define WBD_TM_DO_ONBOOT_SCAN		10	/* Timeout for slave to do onboot scan
						 * post all_ap_configured
						 */
#define WBD_TM_PROBE			3600	/* Timeout to remove probe STA entry */
#define WBD_TM_BH_WD_WEAK_CLIENT	30	/* Timeout to run backhaul STA weak client
						 * watchdog
						 */
#define WBD_TM_SLV_WD_BH_TARGET_BSS	30	/* Timeout to run Target BSS Watchdog for Backhaul
						 * STA
						 */
#define WBD_TM_SLV_WD_BH_OPT_TARGET_BSS	20	/* Timeout to run Target BSS Watchdog for Backhaul
						 * Optimization
						 */
#define WBD_TM_BH_OPT			10	/* Tiemout to run the backhaul optimization */

#define WBD_TM_SLV_WD_FBT_RESP		5 /* Default timeout for FBT Resp watchdog timer */
#define WBD_TM_DPP_CHIRP		15 /* Default timeout for DPP Chirp watchdog timer */
#define WBD_TM_DPP_CHIRP_IN_SEARCH	30 /* Default Ivl : Start DPP Chirp in AutoConfSearch */
#define WBD_CNT_DPP_CHIRP_IN_SEARCH	0 /* Default Count : Send DPP Chirp in AutoConfSearch */
#define WBD_TM_DPP_ONBOARDING		60	/* Default timeout for DPP onboarding */
#define WBD_TM_POLICY_CONFIG_REQ	0	/* Default timeout for sending policy config req */
#define WBD_TM_SLV_AUTH_REQ_WAIT	10	/* Default timeout for Agent wait for Auth Req */

#define WBD_TM_ADD_DPP_BOOTSTRAP	2	/* Timeout for adding DPP bootstrap info at
						 * controller once it starts.
						*/
#define WBD_TM_ADD_ASSOCIATED_STAS	1	/* Timeout for adding stas from assoclist */
#define WBD_TM_QUIT_STA			6	/* Timeout for Controller to Check and Acknowledge
						 * that a STA has Quitted from SmartMesh
						*/
#define WBD_TM_DISASSOC_IMMINENT	0	/* timeout for disassoc imminent(ms), 0:disabled */
#define WBD_TM_QMD_RELOAD		10	/* Timeout for Slave to do QMD Reload */

#define WBD_TM_REQUIRED_TO_ONBOARD	15u	/* Time required for a device to onboard */

#define WBD_TM_SLV_ASSOCLIST_MONITOR	0u	/* Default interval for Agent to monitor the
						 * assoclist
						 */

/* Wi-Fi Blanket default NVRAM values */
#define WBD_DEF_STA_WNM_CHECK		0	/* Default for WNM STA cap check */
#define WBD_DEF_MCHAN_SLAVE		0	/* Default for Multi channel */
#define WBD_DEF_SMART_CONV_RCPI		1	/* Default for rcpi to rssi smart converion */
#define WBD_DEF_MCHAN_BAND_FLAG         0	/* Default for Multi channel Band flag */
#define WBD_DEF_NUMBER_OF_PEERS		8	/* Default no. of DPP onboarding capable peers */

#define WBD_DEF_CROSSBAND_RSSI_EST	7
#define WBD_DEF_CROSSBAND_RSSI_EST_5G6G	3
#define WBD_DEF_RSSI_MAX		-10	/* Default maximum value for rssi */
#define WBD_DEF_RSSI_MIN		-95	/* Default minimum value for rssi */
#define WBD_DEF_BAND_STEER		1	/* Default for Local Band steering */
#define WBD_DEF_REMOVE_CLIENT		1	/* Default for remove client */
#define WBD_STEER_RETRY_COUNT		5	/* Default STEER Retry limit */
#define WBD_DEF_CHAN_UTIL_THLD_2G	0	/* Default Channel Utilization Threshold for 2G */
#define WBD_DEF_CHAN_UTIL_THLD_5G	0	/* Default Channel Utilization Threshold for 5G */
#define WBD_DEF_CHAN_UTIL_THLD_6G	0	/* Default Channel Utilization Threshold for 6G */
#define WBD_DEF_UAP			0	/* Default Upstream AP */
#define WBD_DEF_PER_CHAN_BCN_REQ	1	/* Default for per chan bcn request */
#define WBD_BH_OPT_MAX_TRY		1	/* Number of TBSS retries for BH STA */
#define WBD_DEF_BH_OPT			1	/* Default for backhaul optimization. 1-Eanbled */
#define WBD_DEF_AP_CONFIG_SEARCH_THLD	5	/* Number of ap auto config search threshold */
#define WBD_DEF_BSTA_ASSOC_THLD		30	/* Default minimum time bSTA can stay associated
						   without finding controller
						 */
#define WBD_DEF_BSTA_POLL_PERIOD	12	/* Poll period 12 * 5 = 60 seconds */
#define WBD_BH_OPT_MAX_TRY_ON_WEAK	2	/* Default number of backhaul optimization retries
						 * allowed upon weak STA processing failure due to
						 * formation of loop
						 */
#define WBD_DEF_PRIM_VLAN_ID		10	/* Default Primary VLAN ID */
#define WBD_DEF_SEC_VLAN_ID		20	/* Default Secondary VLAN ID */
#define WBD_DEF_VLAN_ETHER_TYPE		0x8100	/* Default VLAN ether type */
#define WBD_DEF_TS_SUPPORTED		1	/* Default for Traffic Separation supported */
#define WBD_DEF_2G_BSTA_BS_RSSI_THLD	-55	/* 2G RSSI for BSTA above which band steer can be
						 * considered
						 */
#define WBD_DEF_MAP_CERT		0	/* Default for map_cert NVRAM. If 1 certification
						 * is in progress else not
						 */
#define WBD_DEF_TX_IN_CHAN_UTIL		0	/* default for adding txduration in channel
						 * utilization
						 */
#define WBD_DEF_BUSY_100_TXOP		1	/* default for busy = 100 - TxOp in channel
						 * utilization
						 */
#define WBD_DEF_LOG_IN_SYSLOG		0	/* default for adding wbd logs to syslog */
#define WBD_DEF_BHSTA_BSSID		"00:00:00:00:00:00"	/* Default bssid value for backhaul
								 * sta when wlx_bssid is empty
								 */
#define WBD_DEF_MAP_PROFILE		1	/* Default MultiAP Profile is 1 now. As per the
						 * spec, whatever the highest profile we support.
						 * As we don't implement all the features of
						 * profile-3 we cannot set to 3
						 */
#define WBD_DEF_BH_STA_ROAM_TRIGGER	-85	/* Default RSSI for the roam to trigger in fw */
#define WBD_SLAVE_BH_STA_SELECT_THLD	-75	/* RSSI threshold to select a best BSTA if multiple
						 * backhaul STAs are connected at bootup
						 */
#define WBD_DEF_BLOCK_BH_AT_BOOTUP	0	/* Default for blocking backhaul in agent */

#define DEF_MAP_AGNT_EXCLD_PREF0_CH	0	/* Default for Map Agent to Report Preference = 0
						 * Channels as Non-Operable to ACSD
						 * by sending exclude list
						 */
#define WBD_DEF_SCHAN_BH		0	/* Default for single channel BH operation */
#define WBD_DEF_ONLY_UC_IN_TRAFFIC_STATS	0	/* default for only unicast traffic in
							 * Associated STA Traffic Stats TLV
							 */
#define WBD_DEF_HOSTAPD_DPP_TCP_PORT	8908	/* Default TCP port for Hostapd DPP TCP Messages */
#define WBD_DEF_HOSTAPD_DPP_CTRL_TCP_PORT	EAPD_WKSP_WBD_HAPD_DPP_CTRL_PORT /* Default
						 * TCP port for Hostapd DPP TCP Messages
						 * when Hostapd is controller in RootAP
						 */
#define WBD_DEF_SUPP_DPP_CTRL_TCP_PORT	EAPD_WKSP_WBD_SUPP_DPP_CTRL_PORT /* Default
						 * TCP port for Supplicant DPP TCP Messages
						 * when Supplicant is controller in RootAP
						 * or Repeater
						 */
#define WBD_DEF_BSS_CONFIG_STEER	1	/* Default for BSS config steer, 1-Enabled */
#define WBD_DEF_MAP_MLO			1	/* Default for MAP BSS config MLO. 1-Enabled */
#define WBD_DEF_MAP_MRSNO		0	/* Default for MAP BSS config MRSNO. 0-Disabled */
#define WBD_DEF_CONFIG_WITH_RESTART	0	/* Default for configs via restart. 0 Disabled */

/* FBT NVRAMs default values */
#define WBD_FBT_NOT_DEFINED		-1
#define WBD_FBT_DEF_FBT_DISABLED	0
#define WBD_FBT_DEF_FBT_ENABLED		1
#define WBD_FBT_DEF_OVERDS		0
#define WBD_FBT_DEF_REASSOC_TIME	1500
#define WBD_FBT_DEF_AP			1
#define WBD_FBT_DEF_GEN_LOCAL		1

/* Channel Scan : Scantypes Supported Flags Options */
#define MAP_CHSCAN_SCANTYPE_DO_ONBOOT	0x0001	/* Agent performs OnBoot scans */
#define MAP_CHSCAN_SCANTYPE_DO_REQ	0x0002	/* Agent performs Requested scans */

/* Check whether Channel Scan Capability is ONLY OnBoot Scans */
#define MAP_CHSCAN_DO_ONBOOT(flags)	((flags) & (MAP_CHSCAN_SCANTYPE_DO_ONBOOT))
/* Check whether Channel Scan Performs OnBoot Scans or not */
#define MAP_CHSCAN_DO_REQ(flags)	((flags) & (MAP_CHSCAN_SCANTYPE_DO_REQ))
/* Check whether Channel Scan Performs Requested Scans or not */
#define MAP_CHSCAN_ONLY_ONBOOT(flags)	((flags) == (MAP_CHSCAN_SCANTYPE_DO_ONBOOT))

/* Channel Scan NVRAMs default values */
#define DEF_MAP_CHSCAN_SCANTYPE_FLAGS	(MAP_CHSCAN_SCANTYPE_DO_ONBOOT | \
					MAP_CHSCAN_SCANTYPE_DO_REQ)
					/* Agent performs both OnBoot & Requested scans */

#define DEF_MAP_CHSCAN_INDEP_SCAN	0	/* Agent cannot perform Independent scans */
#define DEF_MAP_CHSCAN_IMPACT		MAP_CHSCAN_CAP_SCAN_IMPACT_TMSLICE /* Radio
	* may go off channel for a series of short intervals to perform Channel Scans
	*/
#define DEF_MAP_CHSCAN_MIN_SCAN_INT	900 /* Default minimum scan interval */
#define DEF_MAP_CHSCAN_FORCED_ONBOOT	0 /* Default No Force to perform Onboot Scan On RootAP */

/* DPP Onboarding NVRAMs default values */
#define DEF_MAP_DPP_ONBOOT_START_CHIRP	1 /* By Default Start Chirping on Onboot */
#define DEF_MAP_DPP_ONBOOT_CHIRP_COUNT	1 /* Default Onboot Chirp Count */
#define DEF_MAP_DPP_ENR_CURR_BS_ID	1 /* Default Bootstrapping Info ID for this Interface */

/* Channel Scan Timeouts */
#define DEF_MAP_CHSCAN_TM_RESP		300 /* Maximum Time to send Channel Scan Response */
#define DEF_MAP_CHSCAN_TM_SCAN_GRACE	8  /* Start Scan Grace Time for Previous Aborted Scan */
#define DEF_MAP_CHSCAN_TM_RETRY_GRACE	20  /* Retry Scan Grace Time Before 5 Min */
#define DEF_MAP_CHSCAN_TM_RETRY_INC	10  /* Retry Scan Increaments: 10s 20s 30s */
#define DEF_MAP_CHSCAN_MAX_RETRY_ONBOOT	10  /* Max Retry Count for { ONBOOT } Scan */

/* MLO configuration NVRAMs default values */
#define DEF_MAP_MLO_MLD_UNIT		-1

/* Macro to Calc Periodically Increasing Timeout for Channel Scan Per Radio Timer for Retries */
#define MAP_CHSCAN_CALC_TMR_INTRVL(retry_cnt) ((retry_cnt) * DEF_MAP_CHSCAN_TM_RETRY_INC)

/* buffer length needed for wl_format_ssid */
/* 32 SSID chars, max of 4 chars for each SSID char "\xFF", plus NULL */
#define SSID_FMT_BUF_LEN		(4*32+1) /* Length for SSID format string */
/* Wi-Fi Blanket Buffer Lengths */
#define WBD_MAX_BUF_16			16
#define WBD_MAX_BUF_32			32
#define WBD_MAX_BUF_64			64
#define WBD_MAX_BUF_128			128
#define WBD_MAX_BUF_256			256
#define WBD_MAX_BUF_512			512
#define WBD_MAX_BUF_1024		1024
#define WBD_MAX_BUF_2048		2048
#define WBD_MAX_BUF_4096		4096
#define WBD_MAX_BUF_8192		8192
#define WBD_MAX_CMD_LEN			50	/* Maximum length of command */
#define WBD_MAX_NVRAM_NAME		128	/* Maximum length of Name of the NVRAM */
#define WBD_MAX_PROCESS_NAME		30	/* Maximum length of process NAME */
#define WBD_MAX_POSSIBLE_VIRTUAL_BSS	WL_MAXBSSCFG	/* Maximum Number possible of virtual BSS */
#define WBD_MAX_ACSD_SET_CHSPEC_DELAY	2000	/* Maximum delay in acsd to set chanspec (ms) */
#define WBD_GET_CHSPEC_GAP		10	/* Milliseconds gap between each get chanspec */
#define WBD_STR_MAC_LEN			17	/* String representation of MAC address length */
#define WBD_MAX_CHAN_PREF_RC_COUNT	40	/* Max regclass count for individual center chan */
#define WBD_MAX_SUP_CMD_LEN		256	/* Maximum length of supplicant command */
#define WBD_HAPD_SUPP_MAX_REPLY_LEN	WBD_MAX_BUF_2048
#define WBD_MAX_NVRAM_LIST_START_IDX	1	/* wlx_dscp_policy_%d type nvrams starting idx */
#define WBD_MAX_NVRAM_LIST_ENTRIES	128	/* wlx_dscp_policy_%d type max nvrams to read
						 * wlx_dscp_policy_1, wlx_dscp_policy_2 etc.
						 */
#define WBD_MAX_SSID_NV_TOT_ENTRIES	(WBD_MAX_NVRAM_LIST_ENTRIES + 16) /* Max No of NVRAMs,
						 * Controller can propagate to all Agents
						 */

/* Wi-Fi Blanket Sleep Intervals for time taking task failures */
#define WBD_SLEEP_SERVER_FAIL		5 /* Interval between each server creation if fails */
#define WBD_SLEEP_GETIFR_FAIL		1 /* Interval between each get Interface Info fail */
#define WBD_SLEEP_START_M1_OR_NIP_FAIL	500 /* Milliseconds check for slave item enable fail */
#define WBD_NIP_RESPONSE_WAIT_TIMEOUT	2	/* 2 seconds to wait for NIP response */
#define WBD_1905_EAPOL_M1_WAIT_TIMEOUT	10	/* 10 seconds to wait for 1905 EAPOL M1 */
#define WBD_DSPS_IFR_ADD_REM_TIMEOUT	15	/* 15 seconds to wait for handling dsps */
#define WBD_GET_DFS_STATUS_GAP		100	/* Milliseconds gap between each get dfs status */
#define WBD_GET_HOSTAPD_PROC_STATUS_GAP	200	/* Milliseconds gap between each hostapd process
						 * state status check.
						 */

/* Retry count for time taking task failures */
#define WBD_N_RETRIES			10

#define WBD_CMP_BSSID			BCM_BIT(0)
#define WBD_CMP_MAC			BCM_BIT(1)
#ifdef PLC_WBD
#define WBD_CMP_PLC_MAC			BCM_BIT(2)
#endif /* PLC_WBD */
#define WBD_CMP_IFNAME			BCM_BIT(3)

/* Default RSSI for ETH Slaves, as no need to calculate the RSSI for Eth and PLC Slaves */
#define WBD_DEFAULT_ETH_RSSI		-20
/* Default TX_RATE for ethernet slaves, is currently 1 Gbps(1000 Mbps) */
#define WBD_DEFAULT_ETH_TX_RATE		1000

/* Loopback IP address */
#define WBD_LOOPBACK_IP			"127.0.0.1"

/* Default Beacon request Sub Elements */
#define DEF_BCN_REQ_SUB_ELE		"01020000020100"
/* 05(Category: Radio Measurement) 00 (Action: Radio Request) 00(Token) 0000(No. of Repetions)
 * 26(Member ID: measure req) 17(Len) 00(Token) 00(Measurement Request Mode)
 * 05(Measurement Type: Beacon Request) 00(Operating Class) 00(chan Number) 0000(interval)
 * 0001(Duration) 01(Measuremnt Mode: Active) ffffffffffff(BSSID: Wildcard)
 * 01020000(Beacon reporting subelement) 020100(Reporting detail subelement)
 */

/* Weak client response reason code for vendor specific message */
typedef enum wbd_wc_resp_reason_code {
	WBD_WC_RESP_REASON_SUCCESS	= 0x00,
	WBD_WC_RESP_REASON_UNSPECIFIED	= 0x01,
	WBD_WC_RESP_REASON_IGNORE_STA	= 0x02,
	WBD_WC_RESP_REASON_BOUNCINGSTA	= 0x03
} wbd_wc_resp_reason_code_t;

/* NVRAM variable names */
#define WBD_NVRAM_MSGLVL		"wbd_msglevel"
#define WBD_NVRAM_IFNAMES		"wbd_ifnames"
#define WBD_NVRAM_IGNR_MACLST		"wbd_ignr_maclst"
#define WBD_NVRAM_BOUNCE_DETECT		"wbd_bounce_detect"
#define WBD_NVRAM_BOUNCE_DETECT_BH	"wbd_bounce_detect_bh"
#define WBD_NVRAM_REMOVE_CLIENT		"wbd_remove_client"
#define WBD_NVRAM_FBT			"wbd_fbt"
#define WBD_NVRAM_FBT_ON_AGT		"wbd_fbt_on_agent"
#define WBD_NVRAM_MULTIAP_MODE		"multiap_mode"
#define WBD_NVRAM_MULTIAP_MSG_MODULE	"multiap_msglevel_module"
#define WBD_NVRAM_MULTIAP_MSGLEVEL	"multiap_msglevel"
#define WBD_NVRAM_MULTIAP_ALMAC		"multiap_almac"
#define WBD_NVRAM_MASTER_FLAGS		"wbd_master_flags"
#define WBD_NVRAM_SLAVE_FLAGS		"wbd_slave_flags"
#define WBD_NVRAM_UAP			"map_uap"
#define NVRAM_MAP_NO_MULTIHOP		"map_no_multihop"
#define NVRAM_MAP_ONBOARDED		"map_onboarded"
#define NVRAM_MAP_AGENT_CONFIGURED	"map_agent_configured"
#define NVRAM_BKT_MSGLEVEL		WBD_NVRAM_MSGLVL
#define WBD_NVRAM_BH_OPT_TRY		"wbd_bh_opt_try"
#define WBD_NVRAM_BH_OPT		"wbd_bh_opt"
#define WBD_NVRAM_BH_OPT_COMPLETE	"wbd_bh_opt_complete"
#define WBD_NVRAM_AP_CONFIG_SEARCH_THLD	"wbd_ap_config_search_thld"
#define WBD_NVRAM_BSTA_ASSOC_THLD	"wbd_bsta_assoc_thld"
#define WBD_NVRAM_BSTA_POLL_PERIOD	"wbd_bsta_poll_period"
#define WBD_NVRAM_BH_OPT_TRY_ON_WEAK	"wbd_bh_opt_try_on_weak"
#define NVRAM_MAP_TS_PRIM_VLAN_ID	"map_ts_prim_vlan_id"
#define NVRAM_MAP_TS_SEC_VLAN_ID	"map_ts_sec_vlan_id"
#define NVRAM_MAP_VLAN_ETHER_TYPE	"map_vlan_ether_type"
#define NVRAM_MAP_TS_VLANS		"map_ts_vlans"
#define NVRAM_MAP_TS_DEF_PCP		"map_ts_def_pcp"
#define NVRAM_MAP_TS_SUPPORTED		"map_ts_supported"
#define NVRAM_MAP_WNM_NO_BTQ_RESP	"map_wnm_no_btq_resp"
#define NVRAM_MAP_PROFILE		"map_profile"
#define NVRAM_MAP_VLAN_ID		"vlan_id"
#define NVRAM_MAP_DUP_CONTROLLER	"map_dup_controller"
#define NVRAM_MAP_2G_BSTA_BS_RSSI_THLD	"map_2g_bsta_bs_rssi_thld"
#define NVRAM_MAP_CERT			"map_cert"
#define NVRAM_MAP_BHSTA_IFNAMES		"map_bhsta_ifnames"
#define NVRAM_NON_MAP_IFNAMES		"non_map_ifnames"
#define NVRAM_MAP_BRINGDOWN_CONTROLLER	"map_bringdown_controller"
#define NVRAM_MAP_BLOCK_BH_AT_BOOT_UP	"map_block_bh_at_boot_up"
#define NVRAM_MAP_AGNT_EXCLD_PREF0_CH	"map_agent_exclude_pref0_ch"
#define	NVRAM_MAP_DEVICE_NAME		"map_device_name"
#define NVRAM_MAP_OLPC_THRESH		"map_olpc_thresh"
#define NVRAM_MAP_BH_SSID		"map_bh_ssid"
#define NVRAM_MAP_BH_PASSPHRASE		"map_bh_passphrase"
#define NVRAM_IEEE1905_PKT_PRIO_ENAB	"ieee1905_pkt_prio_enab"
#define NVRAM_MAP_GCMP256		"map_gcmp256"
#define NVRAM_MAP_LINK_REMOVED		"map_link_removed"

/* WPS NVRAMS */
#define	NVRAM_WPS_DEVICE_NAME		"wps_device_name"

/* General NVRAMs */
#define NVRAM_SSID			"ssid"
#define NVRAM_AKM			"akm"
#define NVRAM_HWADDR			"hwaddr"
#define NVRAM_WPA_PSK			"wpa_psk"
#define NVRAM_CRYPTO			"crypto"
#define NVRAM_AUTH			"auth"
#define NVRAM_MFP			"mfp"
#define NVRAM_CHANSPEC			"chanspec"
#define NVRAM_BSS_ENABLED		"bss_enabled"
#define NVRAM_RADIO			"radio"
#define NVRAM_LAN_IFNAMES		"lan_ifnames"
#define NVRAM_LAN_HWADDR		"lan_hwaddr"
#define NVRAM_UNIT			"unit"
#define NVRAM_WPS_MODE			"wps_mode"
#define NVRAM_MODE			"mode"
#define NVRAM_MAP			"map"
#define NVRAM_TAF_ENABLE		"taf_enable"
#define NVRAM_CLOSED			"closed"	/* For making a bss hidden */
#define NVRAM_ISOLATE			"ap_isolate" /* For bss isolation */
#define NVRAM_MAP_BH_OPEN		"map_bh_open"	/* Nvram for open bh bss def is hidden */
#define NVRAM_MAP_STA_WNM_CHECK		"map_sta_wnm_check" /* check wnm cap of sta */
#define NVRAM_MAP_PER_CHAN_BCN_REQ	"map_per_chan_bcn_req"	/* Send beacon request per chan */
#define NVRAM_BSSID			"bssid"
#define NVRAM_LAN_WPS_OOB		"lan_wps_oob"
#define NVRAM_WPS_ON_STA		"wps_on_sta"
#define NVRAM_HAPD_ENABLED		"hapd_enable"
#define NVRAM_ROAM_TRIGGER		"roam_trigger"
#define NVRAM_ROAM_DELTA		"roam_delta"
#define NVRAM_MACLIST			"maclist"
#define NVRAM_MACMODE			"macmode"
#define NVRAM_PROBRESP_MF		"probresp_mf"
#define NVRAM_FORCE_ACSD		"force_acsd"
#define NVRAM_ACS_IFNAMES		"acs_ifnames"
#define NVRAM_FORCED_INACTIVE		"forced_inactive"
#define NVRAM_BSTA_MLD_IFNAMES		"mld0_ifnames"
#define NVRAM_MLD_UNIT			"mld_unit"
#define NVRAM_MRSNO			"mrsno"
#define NVRAM_BSS_MLO_MODE		"bss_mlo_mode"
#define NVRAM_EHT_BSSEHTMODE		"eht_bssehtmode"

/* NVRAMs for QoS Management (Service Prioritization) Configuration */
#define NVRAM_QOSMGMT_MSCS_DISALLOWED_LIST	"qosmgmt_mscs_disallowed_list"
#define NVRAM_QOSMGMT_SCS_DISALLOWED_LIST	"qosmgmt_scs_disallowed_list"
#define NVRAM_QOSMAPIE				"qosmapie"

/* NVRAMs for QoS Management (Service Prioritization) Configuration */
#define NVRAM_QOSMGMT_ENABLE		"qosmgmt_enable"
#define NVRAM_DSCP_POLICY		"dscp_policy_%d"

/* NVRAMs for Metrics Reporting Policy Configuration */
#define NVRAM_MAP_MTRC_POL_FLAGS	"map_mtrc_pol_flags"
#define NVRAM_MAP_MTRC_POL_APMETRIC_INT	"map_mtrc_pol_apmetric_int"

/* NVRAMs for Channel Scan Feature Configuration */
#define NVRAM_MAP_CHSCAN_INDEP_SCAN	"map_chscan_indep_scan"
#define NVRAM_MAP_CHSCAN_SCANTYPE_FLAGS	"map_chscan_scantype_flags"
#define NVRAM_MAP_CHSCAN_MIN_SCAN_INT	"map_chscan_min_scan_int"
#define NVRAM_MAP_CHSCAN_FORCED_ONBOOT	"map_chscan_forced_onboot"

/* NVRAMs for DPP Onboarding */
#define NVRAM_MAP_DPP_ONBOOT_START_CHIRP	"map_dpp_onboot_start_chirp"
#define NVRAM_MAP_DPP_ONBOOT_CHIRP_COUNT	"map_dpp_onboot_chirp_count"
#define NVRAM_MAP_DPP_ENR_CURR_BS_ID		"map_dpp_enr_curr_bs_id"
#define NVRAM_MAP_DPP_PRIV_KEY			"map_dpp_priv_key"
#define NVRAM_MAP_DPP_QRCODE			"map_dpp_qrcode"

/* NVRAMs for Target BSS Identification Configuration */
#define WBD_NVRAM_TBSS_WGHT_IDX		"wbd_tbss_wght_idx"
#define WBD_NVRAM_TBSS_WGHT_IDX_BH	"wbd_tbss_wght_idx_bh"
#define WBD_NVRAM_TBSS_WGHT		"wbd_tbss_wght"
#define WBD_NVRAM_TBSS_WGHT_BH		"wbd_tbss_wght_bh"
#define WBD_NVRAM_TBSS_THLD_IDX_2G	"wbd_tbss_thld_idx_2g"
#define WBD_NVRAM_TBSS_THLD_IDX_5G	"wbd_tbss_thld_idx_5g"
#define WBD_NVRAM_TBSS_THLD_IDX_6G	"wbd_tbss_thld_idx_6g"
#define WBD_NVRAM_TBSS_THLD_IDX_BH	"wbd_tbss_thld_idx_bh"
#define WBD_NVRAM_TBSS_THLD_2G		"wbd_tbss_thld_2g"
#define WBD_NVRAM_TBSS_THLD_5G		"wbd_tbss_thld_5g"
#define WBD_NVRAM_TBSS_THLD_6G		"wbd_tbss_thld_6g"
#define WBD_NVRAM_TBSS_THLD_BH		"wbd_tbss_thld_bh"
#define WBD_NVRAM_TBSS_ALGO		"wbd_tbss_algo"
#define WBD_NVRAM_TBSS_ALGO_BH		"wbd_tbss_algo_bh"
#define WBD_NVRAM_ADV_THLD		"wbd_adv_thld"
#define WBD_NVRAM_TBSS_STACNT_THLD	"wbd_tbss_stacnt_thld"
#define WBD_NVRAM_TBSS_BOUNDARIES	"wbd_tbss_boundaries"

/* NVRAMs for Weak Client Identification Configuration */
#define WBD_NVRAM_WEAK_STA_CFG		"wbd_weak_sta_cfg" /* Also, for Metric Reporting Policy */
#define WBD_NVRAM_BKT_WEAK_STA_CFG_2G	"wbd_bkt_weak_sta_cfg_2g"
#define WBD_NVRAM_BKT_WEAK_STA_CFG_5G	"wbd_bkt_weak_sta_cfg_5g"
#define WBD_NVRAM_BKT_WEAK_STA_CFG_6G	"wbd_bkt_weak_sta_cfg_6g"
#define WBD_NVRAM_WEAK_STA_CFG_BH	"wbd_weak_sta_cfg_bh"

/* NVRAMs for Strong Client Identification Configuration */
#define WBD_NVRAM_STRONG_STA_CFG	"wbd_strong_sta_cfg"
#define WBD_NVRAM_BKT_STRONG_STA_CFG_2G	"wbd_bkt_strong_sta_cfg_2g"
#define WBD_NVRAM_BKT_STRONG_STA_CFG_5G	"wbd_bkt_strong_sta_cfg_5g"

/* NVRAMs for Timeouts */
#define WBD_NVRAM_TM_BLK_STA			"wbd_tm_blk_sta"
#define WBD_NVRAM_TM_SLV_WD_WEAK_CLIENT		"wbd_tm_wd_weakclient"
#define WBD_NVRAM_TM_SLV_WD_TARGET_BSS		"wbd_tm_wd_tbss"
#define WBD_NVRAM_TM_SLV_WD_BCN_RSSI		"wbd_tm_bcn_rssi"
#define WBD_NVRAM_TM_SLV_ACT_FRAME_INTERVAL	"wbd_tm_actframe"
#define WBD_NVRAM_TM_MTR_REMOVE_CLIENT_INTERVAL	"wbd_tm_remove_client"
#define WBD_NVRAM_TM_MTR_RTRY_REMOVE_CLIENT	"wbd_tm_retry_remove_client"
#define WBD_NVRAM_TM_RC_RESTART			"wbd_tm_rc_restart"
#define WBD_NVRAM_TM_MAP_MONITOR_READ		"wbd_tm_map_monitor_read"
#define WBD_NVRAM_TM_MAP_SEND_BCN_REPORT	"wbd_tm_map_send_bcn_report"
#define WBD_NVRAM_TM_AUTOCONFIG_RENEW		"wbd_tm_autoconfig_renew"
#define WBD_NVRAM_TM_CHANNEL_SELECT		"wbd_tm_channel_select"
#define WBD_NVRAM_TM_MTR_ONBOOT_CHSCAN_REQ	"wbd_tm_onboot_chscan_req"
#define WBD_NVRAM_TM_PROCESS_AP_CONFIGURE	"wbd_tm_process_ap_configure"
#define WBD_NVRAM_TM_DO_ONBOOT_SCAN		"wbd_tm_do_onboot_scan"
#define WBD_NVRAM_TM_PROBE			"wbd_tm_probe"
#define WBD_NVRAM_TM_BH_WD_WEAK_CLIENT		"wbd_tm_wd_bh_weakclient"
#define WBD_NVRAM_TM_SLV_WD_BH_TARGET_BSS	"wbd_tm_wd_bh_tbss"
#define WBD_NVRAM_TM_SLV_WD_BH_OPT_TARGET_BSS	"wbd_tm_wd_bh_opt_tbss"
#define WBD_NVRAM_TM_SLV_WD_FBT_RESP		"wbd_tm_wd_fbt_resp"
#define WBD_NVRAM_TM_PER_CHAN_BCN_REQ		"wbd_tm_per_chan_bcn_req"
#define WBD_NVRAM_TM_DPP_CHIRP			"wbd_tm_dpp_chirp"
#define WBD_NVRAM_TM_DPP_CHIRP_IN_SEARCH	"wbd_tm_dpp_chirp_in_search"
#define WBD_NVRAM_CNT_DPP_CHIRP_IN_SEARCH	"wbd_cnt_dpp_chirp_in_search"
#define WBD_NVRAM_TM_DPP_ONBOARDING		"wbd_tm_dpp_onboarding"
#define WBD_NVRAM_TM_POLICY_CONFIG_REQ		"wbd_tm_policy_config_req"
#define WBD_NVRAM_TM_QUIT_STA			"wbd_tm_quit_sta"
#define WBD_NVRAM_TM_DISASSOC_IMMINENT		"wbd_tm_disassoc_imminent"
#define WBD_NVRAM_TM_QMD_RELOAD			"wbd_tm_qmd_reload"
#define WBD_NVRAM_TM_MTR_SEND_VNDR_NVRAM	"wbd_tm_send_vndr_nvram"
#define WBD_NVRAM_TM_ASSOCLIST_MONITOR		"wbd_tm_assoclist_monitor"

#define WBD_NVRAM_MCHAN_SLAVE			"wbd_mchan"
#define WBD_NVRAM_SMART_CONV_RCPI		"wbd_smart_conv_rcpi"
#define WBD_NVRAM_VALID_RSSI_RANGE		"wbd_valid_rssi_range"
#define WBD_NVRAM_CROSSBAND_RSSI_EST		"wbd_crossband_rssi_est"
#define WBD_NVRAM_CROSSBAND_RSSI_EST_5G6G	"wbd_crossband_rssi_est_5g6g"
#define WBD_NVRAM_STEER_RETRY_CONFIG		"wbd_steer_retry_config"
#define WBD_NVRAM_BAND_STEER			"wbd_band_steer"
#define WBD_NVRAM_ENAB_SINGLE_CHAN_BH		"wbd_enab_single_chan_bh"
#define WBD_NVRAM_CHAN_UTIL_THLD_2G		"wbd_chan_util_thld_2g"
#define WBD_NVRAM_CHAN_UTIL_THLD_5G		"wbd_chan_util_thld_5g"
#define WBD_NVRAM_CHAN_UTIL_THLD_6G		"wbd_chan_util_thld_6g"
#define WBD_NVRAM_USE_TX_IN_CHAN_UTIL		"wbd_use_tx_in_chan_util"
#define WBD_NVRAM_LOG_IN_SYSLOG			"wbd_log_in_syslogd"
#define WBD_NVRAM_BUSY_100_TXOP			"wbd_busy_100_minus_txop"
#define WBD_NVRAM_ONLY_UC_IN_TRAFFIC_STATS	"wbd_only_uc_in_traffic_stats"
#define WBD_NVRAM_HOSTAPD_DPP_TCP_PORT		"wbd_hostapd_dpp_tcp_port"
#define WBD_NVRAM_HOSTAPD_DPP_CTRL_TCP_PORT	"wbd_hostapd_ctrl_dpp_tcp_port"
#define WBD_NVRAM_SUPP_DPP_CTRL_TCP_PORT	"wbd_supp_ctrl_dpp_tcp_port"
#define WBD_NVRAM_MCHAN_BAND_FLAG		"wbd_mchan_band_flag"
#define WBD_NVRAM_APPLY_CONFIG_WITH_RESTART	"wbd_apply_config_with_restart"
#define WBD_NVRAM_MAP_BSTA_MLD_BAND		"map_bsta_mld_band"
#define WBD_NVRAM_MAP_MLO_EHT_MODE		"map_mlo_eht_mode"	/* Its bitfields.
									 * 0x00 Disable both
									 * 0x01 Enable MLO
									 * 0x02 Enable EHT
									 */

/* NVRAMs for Device Inventory TLV Information (EasyMesh R3 17.2.76) */
#define WBD_NVRAM_DEV_INVT_SN			"dev_invt_sn"	/* Serial Number */
#define WBD_NVRAM_DEV_INVT_SW			"dev_invt_sw"	/* Software Version */
#define WBD_NVRAM_DEV_INVT_OS			"dev_invt_os"	/* Execution Environment(OS) */
#define WBD_NVRAM_DEV_INVT_IFCI			"dev_invt_ifci"	/* Interface Chipset Information */

/* PLC related NVRAMs */
#define WBD_NVRAM_PLCIF		"plcif"
#define WBD_NVRAM_PLCMAC	"plcmac"

/* FBT related NVRAMs */
#define NVRAM_FBT_APS		"fbt_aps"
#define NVRAM_FBT_MDID		"fbt_mdid"
#define NVRAM_FBT_ADDR		"addr"
#define NVRAM_FBT_R1KH_ID	"r1kh_id"
#define NVRAM_FBT_R0KH_ID	"r0kh_id"
#define NVRAM_FBT_R0KH_ID_LEN	"r0kh_id_len"
#define NVRAM_FBT_R0KH_KEY	"r0kh_key"
#define NVRAM_FBT_R1KH_KEY	"r1kh_key"
#define NVRAM_FBT_BR_ADDR	"br_addr"
#define NVRAM_FBT_OVERDS	"fbtoverds"
#define NVRAM_FBT_REASSOC_TIME	"fbt_reassoc_time"
#define NVRAM_FBT_AP		"fbt_ap"
#define NVRAM_FBT_GEN_LOCAL	"fbt_generate_local"

/* BSS info NVVRAMs */
#define NVRAM_MAP_BSS_NAMES	"map_bss_names"
#define NVRAM_BAND_FLAG		"band_flag"

/* NVRAMs for DPP configuration */
#define NVRAM_DPP_CONNECTOR	"dpp_connector"
#define NVRAM_DPP_CSIGN		"dpp_csign"
#define NVRAM_DPP_NETACCESS_KEY	"dpp_netaccess_key"
#define NVRAM_DPP_PP_KEY	"dpp_pp_key"
#define NVRAM_DPP_STARTED	"dpp_started"

/* MAP BSS info config to enable/disable steering */
#define MAP_NVRAM_STEER		"steer"
#define MAP_NVRAM_MLO		"mlo"

#define WBD_IS_NVRAM_SET(nvval)	(strlen((nvval)) > 0)

/* Unsuccessful Association Policy Config */
#define MAP_NVRAM_UNSUCCESSFUL_ASSOC_POLICY     "map_unsuccessful_assoc_policy"

/* Wi-Fi Blanket Band Types */
#define	WBD_BAND_LAN_INVALID	0x00	/* 0 - auto-select */
#define	WBD_BAND_LAN_2G		0x01	/* 1 - 2.4 Ghz */
#define	WBD_BAND_LAN_5GL	0x02	/* 2 - 5 Ghz LOW */
#define	WBD_BAND_LAN_5GH	0x04	/* 4 - 5 Ghz HIGH */
#define WBD_BAND_LAN_6G		0X08	/* 8 - 6Ghz */
#define	WBD_BAND_LAN_5G		(WBD_BAND_LAN_5GL | WBD_BAND_LAN_5GH)
#define	WBD_BAND_LAN_2G5G	(WBD_BAND_LAN_2G | WBD_BAND_LAN_5GL | WBD_BAND_LAN_5GH)
#define	WBD_BAND_LAN_ALL	(WBD_BAND_LAN_2G | WBD_BAND_LAN_5GL | WBD_BAND_LAN_5GH	\
					| WBD_BAND_LAN_6G)
/* Local datetime format specifier. */
#define WBD_DATE_TIME_FORMAT	"%Y:%m:%d %X"

/* WBD steer response values. */
#define WBD_STEER_RESPONSE_ACCEPT		"Accept"
#define WBD_STEER_RESPONSE_REJECT		"Reject"
#define WBD_STEER_RESPONSE_UNKNOWN		"Unknown"

#define WBD_HAPD_STANDALONE		0x01u	/* Stanalone Hostapd Instance */
#define WBD_HAPD_IFACE			0x02u	/* Interface specific Hostapd Instance */

/* --- Wi-Fi Blanket Band Related Macros --- */

/* Print Wi-Fi Blanket Band Digit */
#define WBD_BAND_DIGIT(band) (((band) & WBD_BAND_LAN_2G) ? (2) : (5))

/* Check if Wi-Fi Blanket Band Type is LAN_2G */
#define WBD_BAND_TYPE_LAN_2G(band) (((band) & WBD_BAND_LAN_2G) ? (1) : (0))

/* Check if Wi-Fi Blanket Band Type is LAN_5G */
#define WBD_BAND_TYPE_LAN_5G(band) ((((band) & WBD_BAND_LAN_5GL) || \
					((band) & WBD_BAND_LAN_5GH)) ? (1) : (0))

/* Check if Wi-Fi Blanket Band Type is LAN_2G */
#define WBD_BAND_TYPE_LAN_6G(band) (((band) & WBD_BAND_LAN_6G) ? (1) : (0))

/* Validate Wi-Fi Blanket Band Digit */
#define WBD_BAND_VALID(band) ((band) & (WBD_BAND_LAN_ALL))

/* Print Band Name */
#define WBD_BAND_NAME(band) ((band) == (WBD_BAND_LAN_2G) ? "2G" : \
		((band) == (WBD_BAND_LAN_5GL | WBD_BAND_LAN_5GH) ? "5G" : \
		((band) == (WBD_BAND_LAN_5GL) ? "5GL" : \
		((band) == (WBD_BAND_LAN_5GH) ? "5GH" : \
		((band) == (WBD_BAND_LAN_6G)  ? "6G"  : "Invalid")))))

/* Get WBD Band from 1905 Band */
#define WBD_BAND_FROM_1905_BAND(p1905_band) (p1905_band)

/* Use for direct output of Timeval structure in printf etc */
#define TIMEVALF			"%ld sec %ld usec"
#define TIMEVAL_TO_TIMEVALF(tmval)	(long)(tmval).tv_sec, (long)(tmval).tv_usec

#define CHSPEC_LIST_5GL "0xd024 0xd028 0xd02c 0xd030 0xd034 0xd038 0xd03c 0xd040 0xd826 0xd82e "\
			"0xd836 0xd83e 0xd926 0xd92e 0xd936 0xd93e 0xe02a 0xe03a 0xe12a 0xe13a "\
			"0xe22a 0xe23a 0xe32a 0xe33a 0xe832 0xe932 0xea32 0xeb32 0xec32 0xed32 "\
			"0xee32 0xef32"

#define CHSPEC_LIST_5GH "0xd064 0xd068 0xd06c 0xd070 0xd074 0xd078 0xd07c 0xd080 0xd084 0xd088 "\
			"0xd08c 0xd090 0xd095 0xd099 0xd09d 0xd0a1 0xd0a5 0xd0a9 0xd0ad 0xd0b1 "\
			"0xd866 0xd86e 0xd876 0xd87e 0xd886 0xd88e 0xd897 0xd89f 0xd8a7 0xd8af "\
			"0xd966 0xd96e 0xd976 0xd97e 0xd986 0xd98e 0xd997 0xd99f 0xd9a7 0xd9af "\
			"0xe06a 0xe07a 0xe08a 0xe09b 0xe0ab 0xe16a 0xe17a 0xe18a 0xe19b 0xe1ab "\
			"0xe26a 0xe27a 0xe28a 0xe29b 0xe2ab 0xe36a 0xe37a 0xe38a 0xe39b 0xe3ab "\
			"0xe872 0xe972 0xea72 0xeb72 0xec72 0xed72 0xee72 0xef72 0xe8a3 0xe9a3 "\
			"0xeaa3 0xeba3 0xeca3 0xeda3 0xeea3 0xefa3"

#define MAX_CHANSPECS 512u /* 6G chanspecs with 320MHZ > 255 */

/* ---------------------------------- Constant Declarations ------------------------------------ */

/* ------------------------------- Wi-Fi Blanket Utility Macros -------------------------------- */
#ifndef ARRAYSIZE
#define ARRAYSIZE(a) (sizeof(a) / sizeof(a[0]))
#endif /* ARRAYSIZE */

#define WBDSTRNCPY(dst, src, len)	 \
	do { \
		strlcpy((dst), (src), (len)); \
	} while (0)

#define WBD_SEC_MICROSEC(x) ((unsigned long long)(x) * 1000 * 1000)
#define WBD_MSEC_USEC(x) ((x) * 1000)

enum {
	WBD_VALUE_TYPE_UNKNOWN  = 0,
	WBD_VALUE_TYPE_RSSI	= 1,
	WBD_VALUE_TYPE_RCPI	= 2
};

#define WBD_RSSI_VALID(x)	((x) < (0) && (x) > (-110))

#define WBD_RCPI_TO_RSSI(x)	(((x) / 2) - 110)
#define WBD_RSSI_TO_RCPI(x)	(2 * ((x) + 110))

/* ------------------------------- Wi-Fi Blanket Utility Macros -------------------------------- */

/* -------------------------- Wi-Fi Blanket Debug Print Macros ------------------------ */
extern unsigned int wbd_msglevel;
extern wbd_info_t *g_wbdinfo;

#define WBD_DEBUG_ERROR		0x0001
#define WBD_DEBUG_WARNING	0x0002
#define WBD_DEBUG_INFO		0x0004
#define WBD_DEBUG_DETAIL	0x0008
#define WBD_DEBUG_JSON		0x0020
#define WBD_DEBUG_TRACE		0X0080
#define WBD_DEBUG_BOUNCE	0x0200
#define WBD_DEBUG_DS		0x0800
#define WBD_DEBUG_PROBE		0x1000
#define WBD_DEBUG_DEFAULT	WBD_DEBUG_ERROR

#define WBD_PRINT(level, prefix, fmt, arg...) do { \
	printf(prefix"%s >> (%lld) %s: "fmt, g_wbd_process_name, (long long)time(NULL), \
		__FUNCTION__, ##arg); \
	if ((g_wbdinfo) && (WBD_IS_LOG_IN_SYSLOG(g_wbdinfo->flags))) { \
		syslog(level, "%s: "fmt,  __FUNCTION__, ##arg); \
	} \
} while (0)

#define WBD_PRINT_IF(msglevel, fmt, arg...) \
	if (wbd_msglevel & msglevel) \
		WBD_PRINT(LOG_DEBUG, "", fmt, ##arg)

#define WBD_ERROR(fmt, arg...) \
	if (wbd_msglevel & WBD_DEBUG_ERROR) \
		WBD_PRINT(LOG_ERR, "Err: ", fmt, ##arg)

#define WBD_WARNING(fmt, arg...) \
	if (wbd_msglevel & WBD_DEBUG_WARNING) \
		WBD_PRINT(LOG_WARNING, "Warn: ", fmt, ##arg)

#define WBD_INFO(fmt, arg...) \
	if (wbd_msglevel & WBD_DEBUG_INFO) \
		WBD_PRINT(LOG_INFO, "Info: ", fmt, ##arg)

#define WBD_DEBUG(fmt, arg...) \
	if (wbd_msglevel & WBD_DEBUG_DETAIL) \
		WBD_PRINT(LOG_DEBUG, "Dbg: ", fmt, ##arg)

#define WBD_JSON(fmt, arg...) \
	if (wbd_msglevel & WBD_DEBUG_JSON) \
		WBD_PRINT(LOG_DEBUG, "Json: ", fmt, ##arg)

#define WBD_TRACE(fmt, arg...) \
	if (wbd_msglevel & WBD_DEBUG_TRACE) \
		WBD_PRINT(LOG_DEBUG, "Trace: ", fmt, ##arg)

#define WBD_BOUNCE(fmt, arg...) \
	if (wbd_msglevel & WBD_DEBUG_BOUNCE) \
		WBD_PRINT(LOG_DEBUG, "Bounce: ", fmt, ##arg)

#define WBD_DS(fmt, arg...) \
	if (wbd_msglevel & WBD_DEBUG_DS) \
		WBD_PRINT(LOG_DEBUG, "DS: ", fmt, ##arg)

#define WBD_PROBE(fmt, arg...) \
	if (wbd_msglevel & WBD_DEBUG_PROBE) \
		WBD_PRINT(LOG_DEBUG, "Probe: ", fmt, ##arg)

#define WBD_ENTER()	WBD_TRACE("Enter...\n")
#define WBD_EXIT()	WBD_TRACE("Exit...\n")

#define WBD_WL_DUMP_ENAB	(wbd_msglevel & WBD_DEBUG_DETAIL)
#define WBD_MSGLEVL_DEBUG_ENAB	(wbd_msglevel & WBD_DEBUG_DETAIL)

#define BCM_REFERENCE(data)	((void)(data))

/* -------------------------- Wi-Fi Blanket Debug Print Macros ------------------------ */

/* -------------------------------------------------------------------------------- */
/* ------- ASSERT /CHECK Macros, to avoid frequent checks, gives try/catch type utility ------- */

#define WBD_ASSERT_NULLMAC(mac_ptr, str) \
		do { \
			if (ETHER_ISNULLADDR(mac_ptr)) { \
				ret = WBDE_NULL_MAC; \
				WBD_WARNING("%s : %s\n", str, wbderrorstr(ret)); \
				goto end; \
			} \
		} while (0)

#define WBD_GET_VALID_MAC(mac_str, mac_ptr, str, ERR) \
		do { \
			if (strlen(mac_str) > 0) { \
				if (!wbd_ether_atoe(mac_str, mac_ptr)) { \
					ret = ERR; \
					WBD_WARNING("%s : %s\n", str, wbderrorstr(ret)); \
					goto end; \
				} \
				WBD_ASSERT_NULLMAC(mac_ptr, str); \
			} else { \
				ret = ERR; \
				WBD_WARNING("%s : %s\n", str, wbderrorstr(ret)); \
				goto end; \
			} \
		} while (0)

#define WBD_ASSERT_ARG(arg, ERR) \
		do { \
			if (!arg) { \
				ret = ERR; \
				WBD_WARNING("%s\n", wbderrorstr(ret)); \
				goto end; \
			} \
		} while (0)

#define WBD_ASSERT_MSGDATA(cmd, str) \
		do { \
			if (!cmd) { \
				ret = WBDE_NULL_MSGDATA; \
				WBD_WARNING("%s : %s\n", str, wbderrorstr(ret)); \
				goto end; \
			} \
		} while (0)

#define WBD_ASSERT() \
		do { \
			if (ret != WBDE_OK) { \
				WBD_WARNING("%s,%d : WBD_ASSERT !!! ret=%d\n", \
				__FUNCTION__, __LINE__, ret); \
				goto end; \
			} \
		} while (0)

#define WBD_ASSERT_MSG(fmt, arg...) \
		do { \
			if (ret != WBDE_OK) { \
				WBD_WARNING(fmt, ##arg); \
				goto end; \
			} \
		} while (0)

#define WBD_ASSERT_ERR(error) \
		do { \
			if (ret != WBDE_OK) { \
				WBD_WARNING("%s,%d : WBD_ASSERT_ERR !!! ret=%d\n", \
				__FUNCTION__, __LINE__, ret); \
				ret = (error); \
				goto end; \
			} \
		} while (0)

#define WBD_ASSERT_ERR_MSG(error, fmt, arg...) \
		do { \
			if (ret != WBDE_OK) { \
				WBD_WARNING(fmt, ##arg); \
				ret = (error); \
				goto end; \
			} \
		} while (0)

#define WBD_CHECK_MSG(fmt, arg...) \
		do { \
			if (ret != WBDE_OK) { \
				WBD_WARNING(fmt, ##arg); \
			} \
		} while (0)

#define WBD_CHECK_ERR(error) \
		do { \
			if (ret != WBDE_OK) { \
				WBD_WARNING("%s,%d : WBD_CHECK_ERR !!! ret=%d\n", \
				__FUNCTION__, __LINE__, ret); \
				ret = (error); \
			} \
		} while (0)

#define WBD_CHECK_ERR_MSG(error, fmt, arg...) \
		do { \
			if (ret != WBDE_OK) { \
				WBD_WARNING(fmt, ##arg); \
				ret = (error); \
			} \
		} while (0)

/* ------- ASSERT /CHECK Macros, to avoid frequent checks, gives try/catch type utility -------- */
/* --------------------------------------------------------------------------------- */

/* --------------------------------- Structure Definitions ---------------------------------- */

/* Wi-Fi Blanket Common Application Configurable Timeouts */
typedef struct wbd_timeouts {
	int tm_blk_sta;			/* Timeout for Slave to Unblock a Steering STA */
	int tm_wd_weakclient;		/* Timeout for Slave to run Weak Client Watchdog */
	int tm_wd_tbss;			/* Timeout for Slave to run Target BSS Watchdog */
	int tm_bcn_rssi;		/* Timeout for RSSI received in beacon report */
	int offchan_af_period;		/* Time period to send actframe to offchannel weak STA */
	int offchan_af_interval;	/* Time interval between each offchannel actframe */
	int tm_remove_client;		/* Timeout to remove stale client from BSS */
	int tm_retry_remove_client;	/* Timeout to remove stale client if the first try failed */
	int tm_rc_restart;		/* Timeout for Both to do rc restart gracefully */
	int tm_map_monitor_read;	/* Timeout to read monitored RSSI for MAP */
	int tm_map_send_bcn_report;	/* Timeout to Send beacon report for MAP (in ms) */
	int tm_autoconfig_renew;	/* Timeout to Send AP autoconfiguration renew */
	int tm_channel_select;		/* Timeout to Send channel preference query */
	int tm_process_ap_configure;	/* Tiemout for slave process, after all AP configured */
	int tm_onboot_chscan_req;	/* Timeout for Master to Send OnBoot CH SCAN Req */
	int tm_do_onboot_scan;		/* Timeout for slave to do onboot scan */
	int tm_probe;			/* Timeout to remove probe STA entry */
	int tm_wd_bh_weakclient;	/* Timeout to run backhaul STA weak client watchdog */
	int tm_wd_bh_tbss;		/* Timeout to run Target BSS Watchdog for Backhaul STA */
	int tm_wd_bh_opt_tbss;		/* Timeout to run Target BSS Watchdog for Backhaul
					 * optimization
					 */
	int tm_wd_fbt_resp;
	int tm_per_chan_bcn_req;	/* Minimum Interval between per channel beacon requests */
	int tm_dpp_onboarding;		/* Timeout for DPP onboarding */
	int tm_policy_config_req;	/* Timeout to send policy config request */
	int tm_quit_sta;		/* Timeout for Quit STA Check */
	int tm_disassoc_imminent;	/* timeout for disassoc imminent in steering request */
	int tm_qmd_reload;		/* Timeout for Slave to do QMD Reload */
	int tm_send_vndr_nvram;		/* Timeout for Controller to Send Vendor NVRAMs */
} wbd_timeouts_t;

#ifdef PLC_WBD
/* Local PLC device information */
typedef struct wbd_plc_info {
	struct ether_addr plc_mac;	/* PLC device MAC Address */
	char ifname[IFNAMSIZ];		/* PLC interface */
	int enabled;			/* Enabled: 1; Disabled 0 */
} wbd_plc_info_t;
#endif /* PLC_WBD */

#define WBD_DPP_CHIRP_FLAGS_RECV_AUTH		0x01	/* Recieved Authentication Request from
							 * Hostapd
							 */
#define WBD_DPP_CHIRP_FLAGS_SENT_AUTH		0x02	/* Sent Authentication Request from
							 * Device
							 */
#define WBD_DPP_CHIRP_FLAGS_RECV_AUTH_RESP	0x04	/* Recieved Authentication Request from
							 * Enrollee
							 */
#define WBD_DPP_CHIRP_FLAGS_RECV_AUTH_CONF	0x08	/* Recieved Authentication Request from
							 * Hostapd
							 */
#define WBD_DPP_CHIRP_FLAGS_USE_DIRECT_ENCAP	0x10	/* Fwd Msg Via Direct Encap DPP Msg
							 * If not set use Proxied Encap DPP Msg
							 */
#define WBD_DPP_CHIRP_FLAGS_RECONFIG		0x20u	/* Chirp Item is created due to reconfig
							 * announcement
							 */
#define WBD_DPP_CHIRP_FLAGS_DPP_CAP_STA		0x40u	/* For DPP capable STA, if the proxy agent
							 * receives authentication request from
							 * enrollee, the authentication request has
							 * forwarded to controller.
							 */

/* Information of each chirp enrollees */
struct wbd_dpp_chirp_item {
	dll_t node;						/* self referencial (next,prev)
								 * pointers of type dll_t
								 */

	uint8 flags;						/* Flags of type
								 * WBD_DPP_CHIRP_FLAGS_XXX
								 */
	wbd_info_t *info;					/* Main info handler */
	int sockfd;						/* Socket through which the Hostapd
								 * sent DPP TCP Message
								 */
	struct ether_addr enrollee_mac;				/* MAC address of the enrollee */
	struct ether_addr proxy_agt_al_mac;			/* Proxy agent AL MAC address from
								 * where proxied encap message
								 * received
								 */
	uint8 hash_len;						/* Length of the chirp hash */
	uint8 *hash;						/* Chirp hash */
	uint16 auth_req_len;					/* Authentication request length */
	uint8 *auth_req;					/* Authentication request */
	bcm_usched_timerscbfn *dpp_onboard_timeout_cbfn;	/* Timer callback function pointer
								 * to remove chirp item in case of
								 * timeout
								 */
};

/* Maximum length of Bootstrap PublicKey Hash & Chirp Hash */
#define WBD_SHA256_MAC_LEN		32u

/* Information of each bootstrap enrollees */
struct wbd_dpp_bootstrap_item {
	dll_t node;						/* self referencial (next,prev)
								 * pointers of type dll_t
								 */

	char *uri;						/* DPP URI */
	int bi_id;						/* DPP Bootstrap Info ID */
	uint8 pubkey_hash[WBD_SHA256_MAC_LEN];			/* DPP Public Key Hash */
	uint8 pubkey_hash_chirp[WBD_SHA256_MAC_LEN];		/* DPP Public Key Hash Chirp */
};

/* Flags for WPA control interface structure */
#define WBD_HS_FLAGS_HAPD		0x01
#define WBD_HS_FLAGS_WAIT_CONNECTOR	0x02

#define WBD_HS_IS_WPA_CTRL_HAPD(x)	((x)->flags & WBD_HS_FLAGS_HAPD)
#define WBD_HS_IS_WAIT_CONNECTOR(x)	((x)->flags & WBD_HS_FLAGS_WAIT_CONNECTOR)
#define WBD_HS_WPA_CTRL_FROM_STR(x)	(WBD_HS_IS_WPA_CTRL_HAPD(x) ? "HAPD" : "SUPP")

/* Event types recieved from wpa_supplicant/hostapd */
typedef enum wbd_hs_cmd_type {
	WBD_HS_CMD_TYPE_UNKNOWN = 0,
	WBD_HS_CMD_TYPE_EAPOL = 1,	/* EAPOL-TX */
	WBD_HS_CMD_TYPE_PTK = 2,	/* MAP-1905-PTK */
	WBD_HS_CMD_TYPE_GTK = 3,	/* MAP-1905-GTK */
	WBD_HS_CMD_TYPE_4WAY_COMPLETE = 4,	/* EAPOL-4WAY-HS-COMPLETED */
	WBD_HS_CMD_TYPE_AP_STA_CONNECTED = 5,	/* AP-STA-CONNECTED */
	WBD_HS_CMD_TYPE_CONNECTED = 6,	/* CTRL-EVENT-CONNECTED */
	WBD_HS_CMD_TYPE_DISCONNECTED = 7,	/* MAP-DEAUTH-MAP-DEV */
	WBD_HS_CMD_TYPE_ACTION = 8,	/* WPA-ACTION-FRAME */
	WBD_HS_CMD_TYPE_DPP_INTRO = 9,	/* DPP-INTRO */
	WBD_HS_CMD_TYPE_DPP_CONFOBJ_SSID = 10, /* DPP-CONFOBJ-SSID */
	WBD_HS_CMD_TYPE_DPP_CONNECTOR = 11, /* DPP-CONNECTOR */
	WBD_HS_CMD_TYPE_DPP_C_SIGN_KEY = 12, /* DPP-C-SIGN-KEY */
	WBD_HS_CMD_TYPE_DPP_NET_ACCESS_KEY = 13, /* DPP-NET-ACCESS-KEY */
	WBD_HS_CMD_TYPE_DPP_CONFOBJ_NETROLE = 14, /* DPP-CONFOBJ-NETROLE */
	WBD_HS_CMD_TYPE_DPP_CONFOBJ_AKM = 15, /* DPP-CONFOBJ-AKM */
} wbd_hs_cmd_type_t;

typedef struct wbd_hs_ctrl wbd_hs_ctrl_t;
typedef struct wbd_hapd_ctrl wbd_hapd_ctrl_t;
typedef void wbd_hs_ctrl_events(wbd_hs_ctrl_t *hs_ctrl);

/* Netroles */
enum wbd_hs_dpp_netrole {
	WBD_HS_DPP_NETROLE_NONE = -1,
	WBD_HS_DPP_NETROLE_MAPAGENT = 3,
	WBD_HS_DPP_NETROLE_BH_STA = 4,
	WBD_HS_DPP_NETROLE_MAPCONTROLLER = 6
};

/* Structure to hold a WPA control interface data of wpa_supplicant/hostapd */
struct wbd_hs_ctrl {
	int wpa_ctrl_fd;			/* File descriptor that is used for the control
						 * interface connection
						 */
	char wpa_ctrl_dir[128];			/* WPA control dir path */
	struct wpa_ctrl *wpa_ctrl_handle;	/* WPA control interface handle for events */
	struct wpa_ctrl *cmd_wpa_ctrl_handle;	/* WPA control interface handle for sending
						 * commands
						 */
	uint8 flags;				/* Flags of type WBD_HS_FLAGS_XXX */
	uint16 auth_type;			/* AKM recieved in DPP-CONFOBJ-AKM */
	wbd_hs_cmd_type_t hs_cmd_type;		/* Last received command type */
	struct ether_addr mac;			/* Neighbor AL MAC */
	char reply_buf[WBD_HAPD_SUPP_MAX_REPLY_LEN];	/* Last received event data */
	size_t reply_len;			/* Last received event data length */
	wbd_hs_ctrl_events *hs_ctrl_events_handler;	/* WPA control interface event
							 * handler
							 */
	ieee1905_client_bssinfo_type *cur_bss_table;	/* When getting DPP connectors while self
							 * sign
							 */
	enum wbd_hs_dpp_netrole netrole;		/* Netrole recieved from hostapd */
	unsigned char pub_key_al_mac[MAC_ADDR_LEN];	/* AL MAC for which self sign is called */
	uint8 self_sign_count;				/* Number of self sign called */
	char prefix[IFNAMSIZ + 1];			/* Prefix to store DPP credentials when we
							 * recieve credentials from
							 * Hostapd/Supplicant
							 */
};

/* Structure to hold a WPA control interface data of interface specific hostapd */
struct wbd_hapd_ctrl {
	int wpa_ctrl_fd;			/* File descriptor that is used for the control
						 * interface connection
						 */
	char wpa_ctrl_dir[128];			/* WPA control dir path */
	struct wpa_ctrl *wpa_ctrl_handle;	/* WPA control interface handle for events */
	char reply_buf[WBD_HAPD_SUPP_MAX_REPLY_LEN];	/* Last received event data */
	size_t reply_len;			/* Last received event data length */
	i5_dm_bss_type *self_bss;		/* Pointer to self bss */
};

/* Main Wi-Fi Blanket Common Application structure to store module info */
struct wbd_info {
	int version;			/* version of this structure */
	int map_mode;			/* MultiAP Mode (Controller/Agent/Disabled) */

	int event_fd;			/* socket FD to receive events from Driver */
	int qmd_ipc_fd;			/* socket FD to receive IPC Data from QMD */
	int server_fd;			/* Socket FD of Server in Slave to listen data from BSD */
	int cli_server_fd;		/* Socket FD of (CLI) Command Line Interface Server */

	uint32 flags;			/* Flags of type WBD_INFO_FLAGS_XXXX */
	uint8 map_profile;		/* MultiAP Profile */

	wbd_timeouts_t max;		/* Handle to Configurable Timeouts */
	wbd_steer_retry_config_t steer_retry_config;	/* STEER Retry Config */
	uint8 crossband_rssi_est;	/* Real Free space path loss between 2G and 5G */
	uint8 crossband_rssi_est_5g6g;	/* Real Free space path loss between 5G and 6G */
	int base_txpwr;			/* keeps lowest Tx Power of all Slaves.
					 * TODO : Move it to proper place once the band condition
					 * is removed from the master_info. Dont use it from
					 * master_info for now
					 */
	int8 rssi_max;
	int8 rssi_min;
	int t_2g_bs_bsta_rssi;		/* Can look for 5G BH if the 2G RSSI is better than this */
	wbd_cmd_fbt_config_t wbd_fbt_config; /* FBT Information of all BSSes On this Device */
#ifdef PLC_WBD
	wbd_plc_info_t plc_info;	/* Local PLC information */
#endif /* PLC_WBD */
	bcm_usched_handle *hdl;		/* Handle to Micro Scheduler Module */
	wbd_com_handle *com_serv_hdl;	/* Handle to the communication Module for Server */
	wbd_com_handle *com_cli_hdl;	/* Handle to the communication Module for CLI */
	wbd_com_handle *com_eventd_hdl;	/* Handle to the communication Module for EVENT FD */
	wbd_glist_t beacon_reports;	/* List of beacon reports of type wbd_beacon_reports_t */
	wbd_prb_sta_t *prb_sta[WBD_PROBE_HASH_SIZE];	/* Probe STA hash table */
	wbd_glist_t dpp_chirp_list;	/* List of enrollee chirping of type wbd_dpp_chirp_item_t */
	wbd_glist_t dpp_bootstrap_list;	/* List of enrollee bootstrap of type
					 * wbd_dpp_bootstrap_item_t
					*/
	union {
		wbd_blanket_master_t *wbd_master; /* Master Application Specific Data Structure */
		wbd_blanket_slave_t *wbd_slave; /* Slave Application Specific Data Structure */
	};
	blanket_module_info_t wbd_bkt_info;	/* blanket module info data structure */
	int hostapd_dpp_tcp_port;	/* Hostapd port to communicate DPP TCP message */
	int hostapd_dpp_ctrl_tcp_port;	/* Hostapd/Supplicants controller port to communicate DPP
					 * TCP message. Used when DPP_CONTROLLER_START
					 */
	int supp_dpp_ctrl_tcp_port; /* Standalone Supplicant's controller port to communicate DPP
					 * TCP message. Used when DPP_CONTROLLER_START
					 */
	wbd_hs_ctrl_t hapd_ctrl_hdl;	/* WPA control data of Hostapd */
	wbd_hs_ctrl_t supp_ctrl_hdl;	/* WPA control data of WPA Supplicant */
	uint8 mchan_band;		/* multi channel band flag to support per radio control */
};

/* --------------------------------- Structure Definitions ---------------------------------- */

/* ----------------------------- wbd_utils.c function declarations ----------------------------- */

/* Get Application module info */
wbd_info_t* wbd_get_ginfo();

/* Convert Ethernet address string representation to binary data */
int wbd_ether_atoe(const char *a, struct ether_addr *n);

/* Convert binary data to Ethernet address string representation */
char * wbd_ether_etoa(const unsigned char *e, char *a);

/* Returns current local time in YYYY:MM:DD HH:MM:SS format. */
char* wbd_get_formated_local_time(char *buf, int size);

/* Returns Hexdump in ASCII formatted output */
void wbd_hexdump_ascii(const char *title, const unsigned char *buf, unsigned int len);

/* Escape space by \x20 and \ by \\ */
int wbd_escape_space(char *buf, unsigned int buf_len);

/* Unescape \x20 and \\ */
void wbd_unescape_space(char *buf);

/* Base 64 Encoding with URL and Filename Safe Alphabet */
char* wbd_base64_url_enc(const char *p, size_t in_len, size_t *out_len);

/* Base 64 Decoding with URL and Filename Safe Alphabet */
char* wbd_base64_url_dec(const char *p, size_t in_len, size_t *out_len);

/* Base 64 Decoding */
char* wbd_base64_dec(const char *p, size_t in_len, size_t *out_len);

/* ----------------------------- wbd_utils.c function declarations ----------------------------- */

#endif /* _WBD_H_ */
