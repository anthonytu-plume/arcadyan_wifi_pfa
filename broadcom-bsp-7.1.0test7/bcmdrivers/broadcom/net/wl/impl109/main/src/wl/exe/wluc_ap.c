/*
 * wl ap command module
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
 * $Id: wluc_ap.c 864758 2025-11-28 14:50:05Z $
 */

#include <wlioctl.h>

#if	defined(DONGLEBUILD)
#include <typedefs.h>
#include <osl.h>
#endif

#include <bcmutils.h>
#include <bcmendian.h>
#include <bcmlimits.h>
#include <bcmwifi_rspec.h>
#include "wlu_common.h"
#include "wlu.h"

static cmd_func_t wl_maclist_1;
static cmd_func_t wl_management_info;
static cmd_func_t wl_bsscfg_enable;
static cmd_func_t wl_radar;
static cmd_func_t wl_map;
static cmd_func_t wl_map_profile;
static cmd_func_t wl_map_8021q_settings;
static cmd_func_t wl_force_bcn_rspec;
static cmd_func_t wl_override_clm_tpe;
static cmd_func_t wl_reg_info;
static cmd_func_t wl_afc_info;
static cmd_func_t wl_rand_ch;
static cmd_func_t wl_afc_measdg;
#ifdef WL_MF_MBSSID
static cmd_func_t wl_beacon_len;
static cmd_func_t wl_pref_transmit_bss;
#endif
static cmd_func_t wl_send_usr_probresp;
static cmd_func_t wl_set_usr_beacon;
static cmd_func_t wl_usr_bcn_probresp;

static void wl_dump_ht_op_ie(uint8 *data, uint tag_len);
static void wl_dump_vht_op_ie(uint8 *data, uint tag_len);
static void wl_dump_he_op_ie(uint8 *data, uint tag_len);
static void wl_dump_eht_op_ie(uint8 *data, uint tag_len);
static void wl_dump_csa_ie(uint8 *data, uint tag_len);
static void wl_dump_channel_switch_wrapper_ie(uint8 *data, uint tag_len);
static void wl_dump_element_id_extension(uint8 *data, uint tag_len);

static cmd_t wl_ap_cmds[] = {
	{ "ap", wl_int, WLC_GET_AP, WLC_SET_AP,
	"Set AP mode: 0 (STA) or 1 (AP)" },
	{ "tkip_countermeasures", wl_int, -1, WLC_TKIP_COUNTERMEASURES,
	"Enable or disable TKIP countermeasures (TKIP-enabled AP only)\n"
	"\t0 - disable\n"
	"\t1 - enable" },
	{ "shortslot_restrict", wl_int, WLC_GET_SHORTSLOT_RESTRICT, WLC_SET_SHORTSLOT_RESTRICT,
	"Get/Set AP Restriction on associations for 11g Short Slot Timing capable STAs.\n"
	"\t0 - Do not restrict association based on ShortSlot capability\n"
	"\t1 - Restrict association to STAs with ShortSlot capability" },
	{ "ignore_bcns", wl_int, WLC_GET_IGNORE_BCNS, WLC_SET_IGNORE_BCNS,
	"AP only (G mode): Check for beacons without NONERP element"
	"(0=Examine beacons, 1=Ignore beacons)" },
	{ "scb_timeout", wl_int, WLC_GET_SCB_TIMEOUT, WLC_SET_SCB_TIMEOUT,
	"AP only: inactivity timeout value for authenticated stas" },
	{ "assoclist", wl_maclist, WLC_GET_ASSOCLIST, -1,
	"AP only: Get the list of associated clients with option:\n"
	"\t default: all associated clients \n"
	"\t mlo : list of mlo clients\n"},
	{ "radar", wl_radar, WLC_GET_RADAR, WLC_SET_RADAR,
	"Enable/Disable radar. One-shot Radar simulation with optional sub-band"},
	{ "authe_sta_list", wl_maclist_1, WLC_GET_VAR, -1,
	"Get authenticated sta mac address list"},
	{ "autho_sta_list", wl_maclist_1, WLC_GET_VAR, -1,
	"Get authorized sta mac address list"},
	{ "beacon_info", wl_management_info, WLC_GET_VAR, -1,
	"Returns the 802.11 management frame beacon information\n"
	"Usage: wl beacon_info [-f file] [-r]\n"
	"\t-f Write beacon data to file\n"
	"\t-r Raw hex dump of beacon data" },
	{ "probe_resp_info", wl_management_info, WLC_GET_VAR, -1,
	"Returns the 802.11 management frame probe response information\n"
	"Usage: wl probe_resp_info [-f file] [-r]\n"
	"\t-f Write probe response data to file\n"
	"\t-r Raw hex dump of probe response data" },
	{ "bss", wl_bsscfg_enable, WLC_GET_VAR, WLC_SET_VAR,
	"set/get BSS enabled status: up/down"},
	{ "closednet", wl_bsscfg_int, WLC_GET_VAR, WLC_SET_VAR,
	"set/get BSS closed network attribute"},
	{ "ap_isolate", wl_bsscfg_int, WLC_GET_VAR, WLC_SET_VAR,
	"set/get AP isolation"},
	{ "mode_reqd", wl_bsscfg_int, WLC_GET_VAR, WLC_SET_VAR,
	"Set/Get operational capabilities required for STA to associate to the BSS "
	"supported by the interface.\n"
	"\tUsage: wl [-i ifname] mode_reqd [value]\n"
	"\t       wl mode_reqd [-C bss_idx ] [value]\n"
	"\t\t     <ifname> is the name of the interface corresponding to the BSS.\n"
	"\t\t\t   If the <ifname> is not given, the primary BSS is assumed.\n"
	"\t\t     <bss_idx> is the the BSS configuration index.\n"
	"\t\t\t   If the <bss_idx> is not given, configuraion #0 is assumed\n"
	"\t\t     <value> is the numeric values in the range [0..3]\n"
	"\t\t     0 - no requirements on joining devices.\n"
	"\t\t     1 - devices must advertise ERP (11g) capabilities to be allowed to associate\n"
	"\t\t\t   to a 2.4 GHz BSS.\n"
	"\t\t     2 - devices must advertise HT (11n) capabilities to be allowed to associate\n"
	"\t\t\t   to a BSS.\n"
	"\t\t     3 - devices must advertise VHT (11ac) capabilities to be allowed to associate\n"
	"\t\t\t   to a BSS.\n"
	"\t\t     4 - devices must advertise HE (11ax) capabilities to be allowed to associate\n"
	"\t\t\t   to a BSS.\n"
	"\tThe command returns an error if the BSS interface is up.\n"
	"\tThis configuration can only be changed while the BSS interface is down.\n"
	"\tNote that support for HT implies support for ERP,\n"
	"\tsupport for VHT implies support for HT,\n"
	"\tand support for HE implies support for VHT."},
	{ "map", wl_map, WLC_GET_VAR, WLC_SET_VAR,
	"Set / Get Multi-AP flag\n"},
	{ "map_profile", wl_map_profile, WLC_GET_VAR, WLC_SET_VAR,
	"Set / Get Multi-AP Profile\n"},
	{ "map_8021q_settings", wl_map_8021q_settings, WLC_GET_VAR, WLC_SET_VAR,
	"Set / Get Multi-AP Default 802.1Q Settings\n"},
	{ "ucast_disassoc_on_bss_down", wl_bsscfg_int, WLC_GET_VAR, WLC_SET_VAR,
	"set/get sending unicast disassoc to stas when bss is going down"},
	{ "force_bcn_rspec", wl_force_bcn_rspec, WLC_GET_VAR, WLC_SET_VAR, RATE_6G_USAGE},
	{ "override_clm_tpe", wl_override_clm_tpe, WLC_GET_VAR, WLC_SET_VAR,
	"Set/get override value of CLM tpe power values\n"
	"\tUsage: wl [-i ifname] override_clm_tpe <mode> ([power in dBm] | [disable])\n"
	"\t(Valid range power in dBm: -63.5 to 63dBm)\n"
	"\t(mode - 1 EIRP power in dBm: upto 5 value 20 40 80 160 320 Mhz)\n"
	"\t(mode - 2 EIRP psd  power in dBm/MHz: upto 16 value for each 20 in 320 MHz)\n"
	"\tEg: wl override_clm_tpe 1 22 24 26 28 (EIRP 20Mhz:22 40Mhz:24 80Mhz:26 160Mhz:28 \n"
	"\tEg: wl override_clm_tpe 1 22 24  (EIRP 20Mhz:22 40Mhz:24 \n"
	"\tEg: wl override_clm_tpe 2 1 2 3 4 5 6 7 8 (EIRP PSD for each 20 Mhz in 160Mhz \n"
	"\tEg: wl override_clm_tpe 1 to display the EIRP override values\n"
	"\tEg: wl override_clm_tpe 2 to display EIRP PSD override values\n"
	"\tEg: wl override_clm_tpe 1/2  disable\n" },
#ifdef WL_MF_MBSSID
	{"pref_transmit_bss", wl_pref_transmit_bss, WLC_GET_VAR, WLC_SET_VAR,
	"Set/Get preferred transmit bss (Index) for the specified beacon number\n"
	"\tAP bss index need to be set as preferred transmit bss\n"
	"\tOnce the index is set, Beaconing starts when the indexed bss is up\n"
	"\tUntil the pref_transmit bss indexed bss is up, there won't be any beacon\n"
	"\tOnly works in radio down state\n"
	"\tUsage: wl pref_transmit_bss <beacon number> [<BSS index>]\n"
	"\tEg: To choose wl0.3 as pref transmit beacon #0:  wl pref_transmit_bss 0 3\n"
	"\t(interface - index) wl0 - 0, wl0.1 - 1 .... wl0.n - n\n"
	"\tBy default the lowest BSS index for each beacon is selected as transmit bss\n"},
#else
	{"pref_transmit_bss", wl_varint, WLC_GET_VAR, WLC_SET_VAR,
	"Set/Get preferred transmit bss (Index) - \n"
	"\tAP bss index need to be set as preferred transmit bss \n"
	"\tOnce the index is set, Beaconing starts when the indexed bss is up"
	"\tUntil the pref_transmit bss indexed bss is up, there won't be any beacon\n"
	"\tOnly works in radio down state \n"
	"\tEg: To choose wl0.3 as pref transmit bss - wl pref_transmit_bss 3 \n"
	"\t(interface - index) wl0 - 0, wl0.1 - 1 .... wl0.n - n \n"
	"\tdefault index set by driver is 0xFF,\n"
	"\tWhen index is 0xFF(iovar not set) first up ap bsscfg is selected as transmit bss \n"},
#endif /* WL_MF_MBSSID */
	{ "reg_info", wl_reg_info, WLC_GET_VAR, WLC_SET_VAR,
	"Returns regulatory information details\n" },
	{ "edcrs_hi_event_mode", wl_varint, WLC_GET_VAR, WLC_SET_VAR,
	"Get or set EDCRS_HI event mode.\nUsage:\n(To get call without arguments)\n"
	"\twl edcrs_hi_event_mode [mode]\n"
	"\tmode:\n"
	"\t\t-1: auto (chooses based on band and regulatory requirements or in-driver reaction)\n"
	"\t\t0: Disable\n"
	"\t\t1: Enable event to host\n"
	"\t\t2: Enable in-driver channel change on EDCRS_HI\n"
	"\t\t3: Enable event to host and fallback to in-driver channel change on EDCRS_HI\n"
	"\t\t4: Simulate one shot EDCRS_HI event (if already enabled)\n" },
	{ "edcrs_hi_event_status", wl_varint, WLC_GET_VAR, -1,
	"Get EDCRS_HI event status. See help for edcrs_hi_event_mode for details\n" },
	{ "edcrs_hi_simulate", wl_varint, WLC_GET_VAR, WLC_SET_VAR,
	"\tSimulate one shot EDCRS_HI event (if already enabled)\n"
	"\t\tExperimental! Optionally pass duration in seconds, range:1-255, e.g.,\n"
	"\twl edcrs_hi_simulate 7\n"
	"\t\twill simulate high EDCRS for 7 seconds" },
	{ "edcrs_txbcn_inact_thresh", wl_varint, WLC_GET_VAR, WLC_SET_VAR,
	"Get/set TX beacon inactivity threshold in seconds.\n"
	"\tChannel change and/or related events will be generated as required by "
	"edcrs_hi_event_mode/status if \n"
	"\t\t- TX Beacon inactivity is observed for edcrs_txbcn_inact_thresh consecutive seconds "
	"and \n"
	"\t\t- the cumulative EDCRS duration in each second crosses edcrs_dur_thresh_us microsecs\n"
	},
	{ "edcrs_dur_thresh_us", wl_varint, WLC_GET_VAR, WLC_SET_VAR,
	"Get/set threshold in microsecs for acceptable EDCRS duration in 1s.\n"
	"\tChannel change and/or related events will be generated as required by "
	"edcrs_hi_event_mode/status if \n"
	"\t\t- the cumulative EDCRS duration in each second crosses edcrs_dur_thresh_us microsecs"
	"and \n"
	"\t\t- TX Beacon inactivity is observed for edcrs_txbcn_inact_thresh consecutive seconds\n"
	"\tUsage:wl edcrs_dur_thresh_us [val]\n"
	"\t\t'val', when passed, must be in range: 0 to 1000000.\n" },
	{ "rand_ch", wl_rand_ch, WLC_GET_VAR, -1,
	"Get valid random chanspec\n"
	"\toptional argument 1 to exclude current chanspec\n" },
#ifdef WL_MF_MBSSID
	{ "beacon_len", wl_beacon_len, WLC_GET_VAR, -1,
	"Returns estimated MBSSID beacon length for specified beacon number when driver is down\n"
	"Default is beacon number 0\n"
	"Usage: wl beacon_len <beacon number>\n" },
#else
	{ "beacon_len", wl_varint, WLC_GET_VAR, -1,
	"Returns estimated MBSSID beacon length when driver is down\n"
	"Usage: wl beacon_len\n" },
#endif
	{ "afc_info", wl_afc_info, WLC_GET_VAR, WLC_SET_VAR,
	"Get/set AFC information\n"
	"To get, either pass no parameters or one chanspec. E.g.,\n"
	"\t\twl -i wl0 afc_info\n\t\twl -i wl0 afc_info 6g77/160\n"
	"\tBy default displays in dB units with offset applied. \n"
	"Append parameter 'r' to get raw values in qdBm units without applying offset. E.g.,\n"
	"\t\twl -i wl0 afc_info r\n\t\twl -i wl0 afc_info 6g77/160 r\n"
	"To delete/disable previously stored content, pass -1. E.g.,\n"
	"\t\twl -i wl0 afc_info -1\n"
	"To update expiry of previously stored content, pass +[hours]. eg., for 12 hours from now\n"
	"\t\twl -i wl0 afc_info +12\n"
	"To set, pass as many of these as available:\n"
	"\t[-t type]                : Reserved\n"
	"\t[-f flags]               : Reserved\n"
	"\t[-e exipry-in]           : Time to expiry in seconds\n"
	"\t[-o qdBm offset]         : Offset to be added to qdBm values (range: -128 to 127)\n"
	"\t<-c center-channel-list> : Comma or space separated list of center channels\n"
	"\t[-ce EIRP-c] : EIRP (in qdBm) inquired by channels (listed in -c)\n"
	"\t[-fp PSD-f]  : EIRP PSD (in qdBm) inquired by frequency (for the 20MHz channels in -c)\n"
	"\t\tChannel list (-c) and at least one of -ce/-cp/-fe/-fp must be present when setting\n"
	"\t\twl -i wl0 afc_info \n"
	},
	{ "afc_measdg", wl_afc_measdg, WLC_GET_VAR, WLC_SET_VAR,
	"Set/Get directional gain (DG) for AFC ppr in qdb format\n"
	"usage: (set) afc_measdg, SS1_CDD SS2_SPEXP SS3_SPEXP SS4_SPEXP0 "
	"SS1_TXBF SS2_TXBF SS3_TXBF SS4_TXBF0\n"
	"\t(get) afc_measdg, SS1_CDD SS2_SPEXP SS3_SPEXP SS4_SPEXP0 "
	"SS1_TXBF SS2_TXBF SS3_TXBF SS4_TXBF0\n"
	"\t(remove values to go back to calc. DG) afc_measdg -1\n"
	},
	{ "fwd_gas_rqst_to_app", wl_bsscfg_int, WLC_GET_VAR, WLC_SET_VAR,
	"enable/disable forwarding GAS Request to Application Layer for this AP BSS\n"},
	{ "send_usr_probresp", wl_send_usr_probresp, -1, WLC_SET_VAR,
	"send external user-prepared probe response\n"
	"Usage: wl send_usr_probresp <probe response filename>\n" },
	{ "set_usr_beacon", wl_set_usr_beacon, -1, WLC_SET_VAR,
	"set external user-prepared beacon body to driver\n"
	"Usage: wl set_usr_beacon <bcn body filename>\n" },
	{ "usr_probresp", wl_usr_bcn_probresp, WLC_GET_VAR, WLC_SET_VAR,
	"enable/disable user-prepared probresp feature\n"
	"Default is disabled (use driver created probresp)\n"
	"Usage: wl usr_probresp [0|1]\n" },
	{ "set_usr_probresp_bcast", wl_send_usr_probresp, -1, WLC_SET_VAR,
	"set user-prepared probe response template for broadcast\n"
	"Usage: wl set_usr_probresp_bcast <probe response filename>\n" },
	{ "usr_beacon", wl_usr_bcn_probresp, WLC_GET_VAR, WLC_SET_VAR,
	"enable/disable user-prepared beacon feature\n"
	"Default is disabled (use driver beacon)\n"
	"Usage: wl usr_beacon [0|1]\n" },
	{ "usr_auth", wl_usr_bcn_probresp, WLC_GET_VAR, WLC_SET_VAR,
	"enable/disable user-prepared auth feature\n"
	"Default is disabled (use driver created auth)\n"
	"Usage: wl usr_auth [0|1]\n" },
	{ "ess_report", wl_bsscfg_int, WLC_GET_VAR, WLC_SET_VAR,
	"set/get ess report element on AP"},
	/* set beacon/probresp buffer2 with new channel for csa */
	{ "set_usr_beacon2", wl_set_usr_beacon, -1, WLC_SET_VAR,
	"set external user-prepared beacon body to driver\n"
	"Usage: wl set_usr_beacon2 <bcn body filename>\n" },
	{ "set_usr_probresp_bcast2", wl_send_usr_probresp, -1, WLC_SET_VAR,
	"set user-prepared probe response template for broadcast\n"
	"Usage: wl set_usr_probresp_bcast2 <probe response filename>\n" },

	{ NULL, NULL, 0, 0, NULL }
};

static char *buf;

/* module initialization */
void
wluc_ap_module_init(void)
{
	/* get the global buf */
	buf = wl_get_buf();

	/* register ap commands */
	wl_module_cmds_register(wl_ap_cmds);
}

/*
 * Get Radar Enable/Disable status
 * Set one-shot radar simulation with optional subband
 */
int
wl_radar(void *wl, cmd_t *cmd, char **argv)
{
	int ret;
	int val;
	char *endptr = NULL;
	UNUSED_PARAMETER(cmd);

	if (!*++argv) {
		if ((ret = wlu_get(wl, WLC_GET_RADAR, &val, sizeof(int))) < 0) {
			return ret;
		}

		val = dtoh32(val);
		wl_printint(val);
	} else {
		struct {
			int val;
			uint sub;
		} radar;
		radar.val = strtol(*argv, &endptr, 0);
		if (*endptr != '\0') {
			/* not all the value string was parsed by strtol */
			return BCME_USAGE_ERROR;
		}

		radar.val = htod32(radar.val);
		radar.sub = 0;
		if (!*++argv) {
			ret = wlu_set(wl, WLC_SET_RADAR, &radar.val, sizeof(radar.val));
		} else {
			radar.sub = strtol(*argv, &endptr, 0);
			if (*endptr != '\0') {
				/* not all the value string was parsed by strtol */
				return BCME_USAGE_ERROR;
			}
			radar.sub = htod32(radar.sub);
			ret = wlu_set(wl, WLC_SET_RADAR, &radar, sizeof(radar));
		}
	}

	return ret;
}

static int
wl_bsscfg_enable(void *wl, cmd_t *cmd, char **argv)
{
	char *endptr;
	const char *val_name = "bss";
	int bsscfg_idx = 0;
	int val;
	int consumed;
	int ret;

	UNUSED_PARAMETER(cmd);

	/* skip the command name */
	argv++;

	/* parse a bsscfg_idx option if present */
	if ((ret = wl_cfg_option(argv, val_name, &bsscfg_idx, &consumed)) != 0)
		return ret;

	argv += consumed;
	if (consumed == 0) { /* Use the -i parameter if that was present */
		bsscfg_idx = -1;
	}

	if (!*argv) {
		bsscfg_idx = htod32(bsscfg_idx);
		ret = wlu_iovar_getbuf(wl, val_name, &bsscfg_idx, sizeof(bsscfg_idx),
		                      buf, WLC_IOCTL_MAXLEN);
		if (ret < 0)
			return ret;
		val = *(int*)buf;
		val = dtoh32(val);
		if (val)
			printf("up\n");
		else
			printf("down\n");
		return 0;
	} else {
		struct {
			int cfg;
			int val;
		} bss_setbuf;
		if (!stricmp(*argv, "move"))
			val = WLC_AP_IOV_OP_MOVE;
		else if (!stricmp(*argv, "ap"))
			val = WLC_AP_IOV_OP_MANUAL_AP_BSSCFG_CREATE;
		else if (!stricmp(*argv, "sta"))
			val = WLC_AP_IOV_OP_MANUAL_STA_BSSCFG_CREATE;
		else if (!stricmp(*argv, "up"))
			val = WLC_AP_IOV_OP_ENABLE;
		else if (!stricmp(*argv, "down"))
			val = WLC_AP_IOV_OP_DISABLE;
		else if (!stricmp(*argv, "del"))
			val = WLC_AP_IOV_OP_DELETE;
		else {
			val = strtol(*argv, &endptr, 0);
			if (*endptr != '\0') {
				/* not all the value string was parsed by strtol */
				return BCME_USAGE_ERROR;
			}
		}
		bss_setbuf.cfg = htod32(bsscfg_idx);
		bss_setbuf.val = htod32(val);

		return wlu_iovar_set(wl, val_name, &bss_setbuf, sizeof(bss_setbuf));
	}
}

/* data is the substring of buf. The base address should be buf */
static void dump_management_fields(uint8 *data, int len)
{
	uint tag_len;
	uint8 tag;
	uint8 *p;
	bcm_tlv_t *ie_tlvp;

	if (len < 2) {
		/* Management packet invalid */
		printf("data size %d is too small\n", len);
		return;
	}

	if ((data - (uint8*)buf + len) > WLC_IOCTL_MAXLEN) {
		/* data packet is out of range */
		printf("data size %d is out of range\n", len);
		return;
	}

	while (len > 0) {
		ie_tlvp = (bcm_tlv_t *)data;

		/* Get the tag */
		tag = *data;
		data++; len--;

		/* Get the tag length */
		tag_len = *data;
		data++; len--;

		if (tag_len > (uint)len) {
			/* Packet size is out of range */
			printf("tag size %d is larger than total field length %d\n", tag_len, len);
			return;
		}
		printf("Tag:%3d Len:%3d - ", tag, tag_len);

		switch (tag) {
		case DOT11_MNG_SSID_ID:
			{
				char temp[DOT11_MAX_SSID_LEN+1];
				int ssid_len = MIN(tag_len, DOT11_MAX_SSID_LEN);
				(void)memcpy_s(temp, sizeof(temp), data, ssid_len);
				temp[ssid_len] = '\0';
				printf("SSID: '%s'\n", temp);
				break;
			}
		case DOT11_MNG_FH_PARMS_ID:
			printf("FH Parameter Set\n");
			break;
		case DOT11_MNG_DS_PARMS_ID:
			printf("DS Parameter Set\n");
			break;
		case DOT11_MNG_CF_PARMS_ID:
			printf("CF Parameter Set\n");
			break;
		case DOT11_MNG_RATES_ID:
			printf("Supported Rates\n");
			break;
		case DOT11_MNG_TIM_ID:
			printf("Traffic Indication Map (TIM)\n");
			break;
		case DOT11_MNG_IBSS_PARMS_ID:
			printf("IBSS Parameter Set\n");
			break;
		case DOT11_MNG_COUNTRY_ID:
			p = data;
			printf("Country '%c%c%c'\n",
			       data[0], data[1], data[2]);
			p += DOT11_CNTRY_STRING_LEN;
			/* Country IE, Subband and Operating Triplets have the same size  */
			STATIC_ASSERT(DOT11_CNTRY_SUBBAND_LEN == DOT11_CNTRY_OPERATING_LEN);
			while (((data+tag_len) - p) >= DOT11_CNTRY_SUBBAND_LEN) {
				if (p[0] < DOT11_CNTRY_OPERATING_EXT_ID) {
					printf("Start Channel: %d, Channels: %d, "
					       "Max TX Power: %d dBm\n",
					       p[0], p[1], p[2]);
					p += DOT11_CNTRY_SUBBAND_LEN;
				} else {
					printf("Operating Extension ID: %d, Operating Class: %d, "
					       "Coverage Class: %d\n",
					       p[0], p[1], p[2]);
					p += DOT11_CNTRY_OPERATING_LEN;
				}
			}
			break;
		case DOT11_MNG_HOPPING_PARMS_ID:
			printf("Hopping Pattern Parameters\n");
			break;
		case DOT11_MNG_HOPPING_TABLE_ID:
			printf("Hopping Pattern Table\n");
			break;
		case DOT11_MNG_REQUEST_ID:
			printf("Request\n");
			break;
		case DOT11_MNG_QBSS_LOAD_ID:
			printf("QBSS Load\n");
			break;
		case DOT11_MNG_EDCA_PARAM_ID:
			printf("EDCA Parameter\n");
			break;
		case DOT11_MNG_CHALLENGE_ID:
			printf("Challenge text\n");
			break;
		case DOT11_MNG_PWR_CONSTRAINT_ID:
			printf("Power Constraint\n");
			break;
		case DOT11_MNG_PWR_CAP_ID:
			printf("Power Capability\n");
			break;
		case DOT11_MNG_TPC_REQUEST_ID:
			printf("Transmit Power Control (TPC) Request\n");
			break;
		case DOT11_MNG_TPC_REPORT_ID:
			printf("Transmit Power Control (TPC) Report\n");
			break;
		case DOT11_MNG_SUPP_CHANNELS_ID:
			printf("Supported Channels\n");
			break;
		case DOT11_MNG_CHANNEL_SWITCH_ID:
			wl_dump_csa_ie(data, tag_len);
			break;
		case DOT11_MNG_MEASURE_REQUEST_ID:
			printf("Measurement Request\n");
			break;
		case DOT11_MNG_MEASURE_REPORT_ID:
			printf("Measurement Report\n");
			break;
		case DOT11_MNG_QUIET_ID:
			printf("Quiet\n");
			break;
		case DOT11_MNG_IBSS_DFS_ID:
			printf("IBSS DFS\n");
			break;
		case DOT11_MNG_ERP_ID:
			printf("ERP Information\n");
			break;
		case DOT11_MNG_TS_DELAY_ID:
			printf("TS Delay\n");
			break;
		case DOT11_MNG_HT_CAP:
			printf("HT Capabilities\n");
			break;
		case DOT11_MNG_QOS_CAP_ID:
			printf("QoS Capability\n");
			break;
		case DOT11_MNG_NONERP_ID:
			printf("NON-ERP\n");
			break;
		case DOT11_MNG_RSN_ID:
			printf("RSN\n");
			break;
		case DOT11_MNG_EXT_RATES_ID:
			printf("Extended Supported Rates\n");
			break;
		case DOT11_MNG_AP_CHREP_ID:
			printf("AP Channel Report\n");
			break;
		case DOT11_MNG_NEIGHBOR_REP_ID:
			printf("Neighbor Report\n");
			break;
		case DOT11_MNG_MDIE_ID:
			printf("Mobility Domain\n");
			break;
		case DOT11_MNG_FTIE_ID:
			printf("Fast BSS Transition\n");
			break;
		case DOT11_MNG_FT_TI_ID:
			printf("802.11R Timeout Interval\n");
			break;
		case DOT11_MNG_REGCLASS_ID:
			printf("Regulatory Class\n");
			printf("Current Operating Class: %d\n", *data);
			data++; tag_len--; len--;
			break;
		case DOT11_MNG_EXT_CSA_ID:
			printf("Extended CSA\n");
			break;
		case DOT11_MNG_HT_ADD:
			wl_dump_ht_op_ie(data, tag_len);
			break;
		case DOT11_MNG_SEC_CHANNEL_OFFSET:
			printf("Secondary Channel Offset\n");
			break;
		case DOT11_MNG_RRM_CAP_ID:
			printf("Radio Measurement\n");
			break;
		case DOT11_MNG_HT_BSS_COEXINFO_ID:
			printf("OBSS Coexistence INFO\n");
			break;
		case DOT11_MNG_HT_BSS_CHANNEL_REPORT_ID:
			printf("OBSS Intolerant Channel List\n");
			break;
		case DOT11_MNG_HT_OBSS_ID:
			printf("OBSS HT Info\n");
			break;
#ifdef DOT11_MNG_CHANNEL_USAGE
		case DOT11_MNG_CHANNEL_USAGE:
			printf("Channel Usage\n");
			break;
#endif
		case DOT11_MNG_INTERWORKING_ID:
			printf("11u interworking: ");
			printf("[UESA-ESR-ASRA-Internet Type0..F VenueGrp VenueType HESSID]\n");
			break;
		case DOT11_MNG_ADVERTISEMENT_ID:
			printf("11u advertisement protocol\n");
			break;
		case DOT11_MNG_EXP_BW_REQ_ID:
			printf("11u expedited bandwith request\n");
			break;
		case DOT11_MNG_QOS_MAP_ID:
			printf("11u QoS map set\n");
			break;
		case DOT11_MNG_ROAM_CONSORT_ID:
			printf("11u roaming consortium: ");
			printf("[numANQP-OIs len2-len1 OI-1 OI-2 OptOI-3]\n");
			break;
		case DOT11_MNG_EMERGCY_ALERT_ID:
			printf("11u emergency alert identifier\n");
			break;
		case DOT11_MNG_EXT_CAP_ID:
			wl_ext_cap_ie_dump(ie_tlvp);
			break;
		case DOT11_MNG_PROPR_ID:
			{
				uint8 oui_type;
				uint8 oui_hdr_len = DOT11_OUI_LEN + 1;

				printf("Proprietary\n");

				if (tag_len < oui_hdr_len) {
					break;
				}
				oui_type = data[DOT11_OUI_LEN];

				if (!bcmp(data, BRCM_PROP_OUI, DOT11_OUI_LEN)) {
					printf("Broadcom prop, ");

					switch (oui_type) {
					case RWL_WIFI_DEFAULT:
						printf("RWL_WIFI_DEFAULT\n");
					break;
					case VHT_FEATURES_IE_TYPE:
						printf("VHT_FEATURES_IE_TYPE\n");
					break;
					case RWL_WIFI_FIND_MY_PEER:
						printf("RWL_WIFI_FIND_MY_PEER\n");
					break;
					case RWL_WIFI_FOUND_PEER:
						printf("RWL_WIFI_FOUND_PEER\n");
					break;
					case BRCM_FTM_IE_TYPE:
						printf("BRCM_FTM_IE_TYPE\n");
					break;
					case HT_CAP_IE_TYPE:
						printf("HT_CAP_IE_TYPE\n");
					break;
					case HT_ADD_IE_TYPE:
						printf("HT_ADD_IE_TYPE\n");
					break;
					case BRCM_EXTCH_IE_TYPE:
						printf("BRCM_EXTCH_IE_TYPE\n");
					break;
					case MEMBER_OF_BRCM_PROP_IE_TYPE:
						printf("MEMBER_OF_BRCM_PROP_IE_TYPE\n");
					break;
					case BRCM_EVT_WL_BSS_INFO:
						printf("BRCM_EVT_WL_BSS_INFO\n");
					break;
					case RWL_ACTION_WIFI_FRAG_TYPE:
						printf("RWL_ACTION_WIFI_FRAG_TYPE\n");
					break;
					case BTC_INFO_BRCM_PROP_IE_TYPE:
						printf("BTC_INFO_BRCM_PROP_IE_TYPE\n");
					break;
					default:
						printf("Unknown Type\n");
					break;
					}
				}

				if (!bcmp(data, BRCM_OUI, DOT11_OUI_LEN)) {
					printf("Broadcom");
					if (tag_len >= sizeof(brcm_ie_t)-3) {
						brcm_ie_t *brcm_ie = (brcm_ie_t *)(data - 2);
						printf(", ver:%d assoc:%d, flags:0x%02X,"
							"flags1:0x%02X, amsdu mtu pref:%d\n",
							brcm_ie->ver, brcm_ie->assoc,
							brcm_ie->flags, brcm_ie->flags1,
							brcm_ie->amsdu_mtu_pref);
					} else {
						printf("\n");
					}
				}

				if (!bcmp(data, WPA_OUI, DOT11_OUI_LEN) && oui_type == 1) {
					printf("WPA\n");
				}

				if (!bcmp(data, WME_OUI, DOT11_OUI_LEN) && oui_type == 2) {
					printf("WME");
					if (tag_len >= sizeof(wme_param_ie_t)) {
						uint8 i;
						wme_param_ie_t* wme_ie = (wme_param_ie_t*)data;
						printf(", type:%d, subtype:%d, version:%d, "
							"qos_info:0x%2X\n", wme_ie->type,
							wme_ie->subtype, wme_ie->version,
							wme_ie->qosinfo);
						for (i = 0; i < 4; i++) {
							edcf_acparam_t *ac = &wme_ie->acparam[i];
							printf("edcf_acparam[%d]: ACI:0x%02X, "
								"ECW:0x%02X, TXOP:0x%04X\n", i,
								ac->ACI, ac->ECW, ac->TXOP);
						}
					} else {
						printf("\n");
					}
				}

				if (!bcmp(data, WPS_OUI, DOT11_OUI_LEN) && oui_type == 4) {
					printf("WPS\n");
				}

				if (!bcmp(data, WPA2_OUI, DOT11_OUI_LEN)) {
					printf("WPA2, type:%d\n", oui_type);
				}

				if (!bcmp(data, WFA_OUI, DOT11_OUI_LEN)) {
					switch (oui_type) {
					case RSN_AKM_DPP:
						printf("WPA3\n");
					break;
					case WFA_OUI_TYPE_HS20:
						printf("WFA HS20\n");
					break;
					case WFA_OUI_TYPE_OSEN:
						printf("WFA OSEN\n");
					break;
					case WFA_OUI_TYPE_MBO_OCE:
						printf("WFA MBO OCE\n");
					break;
					case WFA_OUI_TYPE_OWE:
						printf("WFA OWE\n");
					break;
					case WFA_OUI_TYPE_SAE_PK:
						printf("WFA SAE PK\n");
					break;
					case WFA_OUI_TYPE_TD_INDICATION:
						printf("WFA TD IND\n");
					break;
					default:
						printf("unknown OUI type\n");
					break;
					}
				}

				if (!bcmp(data, APPLE_OUI, DOT11_OUI_LEN)) {
					printf("APPLE\n");
				}
			}
			break;
		case DOT11_MNG_VHT_CAP_ID:
			printf("VHT Capabilities\n");
			break;
		case DOT11_MNG_VHT_OPERATION_ID:
			wl_dump_vht_op_ie(data, tag_len);
			break;
		case DOT11_MNG_TRANSMIT_POWER_ENVELOPE_ID:
			printf("Transmit Power Envelope\n");
			break;
		case DOT11_MNG_CHANNEL_SWITCH_WRAPPER_ID:
			wl_dump_channel_switch_wrapper_ie(data, tag_len);
			break;
		case DOT11_MNG_RNR_ID:
			printf("Reduced Neighbor Report\n");
			break;
		case DOT11_MNG_MULTIPLE_BSSID_ID:
			{
				uint16 tot_subie_len = tag_len - 1;
				uint8 per_bss_subie_tag;
				uint8 per_bss_subie_len;
				uint16 data_idx = 1;
				printf("Multiple BSSID\n");
				printf("\tmaxbssid_indicator %d\n", 1 << data[0]);
				while (tot_subie_len) {
					per_bss_subie_tag = data[data_idx];
					per_bss_subie_len = data[data_idx+1];
					if (per_bss_subie_len+2 <= tot_subie_len) {
						tot_subie_len -= per_bss_subie_len+2;
					} else {
						tot_subie_len = 0;
					}
					data_idx += 2; // Skip Tag and length fields

					if (per_bss_subie_tag == 0) {
						printf("********\n"
							"\tBSS sub ie tag %d, len %d\n",
							per_bss_subie_tag, per_bss_subie_len);

						/* Recursive call to parse sub IEs */
						dump_management_fields(&data[data_idx],
							per_bss_subie_len);
						printf("********\n");
					} else {
						printf("Unknown per bss subie tag %d, aborting\n",
							per_bss_subie_tag);
						break;
					}
					data_idx += per_bss_subie_len;
				}
			}
			break;
		case DOT11_MNG_NONTRANS_BSSID_CAP_ID:
			printf("NONTRANS_BSSID_CAP\n");
			break;
		case DOT11_MNG_MULTIPLE_BSSID_IDX_ID:
			printf("BSSID_IDX\n");
			break;
		case DOT11_MNG_RSNXE_ID:
			printf("RSNXE\n");
			break;
		case DOT11_MNG_OPER_MODE_NOTIF_ID:
			{
				uint8 oper_mode = *data;
				uint8 bw, rx_nss;

				bw = DOT11_OPER_MODE_CHANNEL_WIDTH(oper_mode);
				rx_nss = DOT11_OPER_MODE_RXNSS(oper_mode);

				printf("Operating Mode Notification\n");
				printf("bw = %dMhz, rx_nss = %d\n", 20 * (1 << bw), rx_nss);
			}
			break;
		case DOT11_MNG_ID_EXT_ID:
			{
				printf("ID Extension - ");
				switch (*data) {
				case EXT_MNG_HE_CAP_ID:
					printf("HE Capabilities\n");
					break;
				case EXT_MNG_HE_OP_ID:
					wl_dump_he_op_ie(data, tag_len);
					break;
				case EXT_MNG_MU_EDCA_ID:
					printf("MU EDCA Parameter\n");
					break;
				case EXT_MNG_EHT_OP_ID:
					wl_dump_eht_op_ie(data, tag_len);
					break;
				case EXT_MNG_EHT_CAP_ID:
					printf("EHT Capabilities\n");
					break;
				case EXT_MNG_EHT_ML_ID:
					printf("Multi-Link\n");
					break;
				case EXT_MNG_ML_TRAFFIC_ID:
					printf("Multi-Link Traffic\n");
					break;
				case EXT_MNG_MAX_CHANNEL_SWITCH_TIME_ID:
					printf("Max Channel Switch Time\n");
					break;
				case EXT_MNG_MBSSID_CONFIG_ID:
					printf("MBSSID Config\n");
					break;
				case EXT_MNG_HE_6G_BAND_CAPS_ID:
					printf("6G Band Caps\n");
					break;
				case OCE_EXTID_MNG_ESP_ID:
					printf("OCE MNG ESP\n");
					break;
				default:
					printf("%d\n", *data);
					break;
				}
			}
			break;
		default:
			if ((int)tag_len <= len) {
				printf("Unsupported tag\n");
			} else {
				/* Just dump the remaining data */
				printf("Unsupported tag error/malformed\n");
				tag_len = len;
			}
			break;
		} /* switch */

		/* dump raw data of management field */
		wl_hexdump(data, tag_len);

		data += tag_len;
		len -= tag_len;
	} /* while */
}

/* Figure 9-438 HT Operation element format IEEE P802.11-REVme/D3.0 */
static void
wl_dump_ht_op_ie(uint8 *data, uint tag_len)
{
	printf("HT Operation element\n");
	if (tag_len < HT_ADD_IE_LEN) {
		printf("Tag length: %d too small\n", tag_len);
		return;
	}

	printf("\tPrimary Channel: %d\n", data[0]);
	printf("\tHT Operation Information\n");
	printf("\t\tSecondary Channel Offset: 0x%x, ", (data[1] & DOT11_SEC_CH_MASK));
	switch (data[1] & DOT11_SEC_CH_MASK) {
		case DOT11_SEC_CH_NONE:
			printf("no secondary 20MHz channel\n");
			break;
		case DOT11_SEC_CH_ABOVE:
			printf("secondary 20MHz on upper sideband\n");
			break;
		case DOT11_SEC_CH_BELOW:
			printf("secondary 20MHz on lower sideband\n");
			break;
		default:
			printf("unknown\n");
			break;
	}

	printf("\t\tSTA Channel Width: %d, ", (data[1] & HT_BW_ANY) >> 2);
	if (data[1] & HT_BW_ANY) {
		printf("allows 20MHz or 40MH channel width\n");
	} else {
		printf("20MHz channel width\n");
	}
}

/* Figure 9-682 VHT Operation element format IEEE P802.11-REVme/D3.0 */
static void
wl_dump_vht_op_ie(uint8 *data, uint tag_len)
{
	printf("VHT Operation element\n");
	if (tag_len < VHT_OP_IE_LEN) {
		printf("Tag length: %d too small\n", tag_len);
		return;
	}

	/* Table 9-314 VHT Operation Information subfields IEEE P802.11-REVme/D3.0 */
	printf("\tVHT Operation Information\n");
	printf("\t\tChannel Width: %d, ", data[0]);
	if (data[0] == VHT_OP_CHAN_WIDTH_20_40) {
		printf("20MHz or 40MHz BSS bandwidth\n");
	} else {
		printf("80MHz or 160MHz BSS bandwidth\n");
	}

	/* Channel Center Frequency Segment 0 and 1 */
	printf("\t\tCCFS0: %d\n", data[1]);
	printf("\t\tCCFS1: %d\n", data[2]);
}

/* Figure 9-873 HE Operation element format IEEE P802.11-REVme/D3.0 */
static void
wl_dump_he_op_ie(uint8 *data, uint tag_len)
{
	uint8 cw_6ghz_op_inf;
	uint8 i = HE_OP_IE_MIN_LEN;

	printf("HE Operation element\n");
	if (tag_len < i) {
		printf("Tag length: %d too small\n", tag_len);
		return;
	}

	/* VHT Operation Information present */
	if (isset(&data[1], HE_OP_VHT_OP_INFO_PRESENT_IDX)) {
		printf("\tVHT Operation Information\n");
		if (tag_len < (i + HE_OP_VHT_OP_INFO_SIZE)) {
			printf("Tag length: %d too small\n", tag_len);
			return;
		}

		/* Table 9-314 VHT Operation Information subfields IEEE P802.11-REVme/D3.0 */
		printf("\t\tChannel Width: %d, ", data[i]);
		if (data[i] == VHT_OP_CHAN_WIDTH_20_40) {
			printf("20MHz or 40MHz BSS bandwidth\n");
		} else {
			printf("80MHz or 160MHz BSS bandwidth\n");
		}
		printf("\t\tCCFS0: %d\n", data[i+1]);
		printf("\t\tCCFS1: %d\n", data[i+2]);
	}
	/* 6GHz Operation Information present */
	if (isset(&data[1], HE_OP_6G_OP_IE_PRESENT_IDX)) {
		/* VHT Operation Information present B14 */
		if (isset(&data[1], HE_OP_VHT_OP_INFO_PRESENT_IDX)) {
			/* traverse beyond VHT OP Inf. */
			i += HE_OP_VHT_OP_INFO_SIZE;
		}
		/* Max Co-Hosted BSS present B15 */
		if (isset(&data[1], HE_OP_CO_LOCATED_BSS_IDX)) {
			/* traverse beyond Max Co-Hosted BSS */
			i += HE_OP_COHOST_BSS_SIZE;
		}
		printf("\t6GHz Operation Information\n");
		if (tag_len < (i + HE_OP_6GHZ_OP_INFO_SIZE)) {
			printf("Tag length: %d too small\n", tag_len);
			return;
		}

		printf("\t\tPrimary Channel: %d\n", data[i]);
		printf("\t\tControl\n");
		/* Channel Width B0-B1 of the Control field */
		cw_6ghz_op_inf = getbits(&data[i+1], 1, HE_6GHZ_OP_CTRL_CHANN_WIDTH_IDX,
				HE_6GHZ_OP_CTRL_CHANN_WIDTH_FSZ);
		printf("\t\t\tChannel Width: %d, ", cw_6ghz_op_inf);
		switch (cw_6ghz_op_inf) {
			case HE_6GHZ_OP_CTRL_BW20:
				printf("20MHz\n");
				break;
			case HE_6GHZ_OP_CTRL_BW40:
				printf("40MHz\n");
				break;
			case HE_6GHZ_OP_CTRL_BW80:
				printf("80MHz\n");
				break;
			case HE_6GHZ_OP_CTRL_BW8080_160:
				printf("160MHz\n");
				break;
			default:
				printf("unknown\n");
				break;
		}
		/* Channel Center Frequency Segment 0 and 1 */
		printf("\t\tCCFS0: %d\n", data[i+2]);
		printf("\t\tCCFS1: %d\n", data[i+3]);
	}
}

/* Figure 9-1002a EHT Operation element format IEEE P802.11be/D3.0 */
static void
wl_dump_eht_op_ie(uint8 *data, uint tag_len)
{
	uint8 cw_eht_op_inf;
	uint8 i = 1 + 1 + EHT_MCS_MAP_BASIC_LEN;

	printf("EHT Operation element\n");
	if (tag_len < i) {
		printf("Tag length: %d too small\n", tag_len);
		return;
	}

	/* EHT Operation Information present */
	if (isset(&data[1], EHT_OP_PARMS_OP_INFO_PST_IDX)) {
		printf("\tEHT Operation Information\n");
		if (tag_len < (i + EHT_OP_INFO_MIN_LEN)) {
			printf("Tag length: %d too small\n", tag_len);
			return;
		}

		/* Figure 9-1001c EHT Operation Information field format IEEE P802.11be/D4.1 */
		printf("\t\tControl\n");
		cw_eht_op_inf = getbits(&data[i], EHT_OP_INFO_MIN_LEN, EHT_OP_INFO_CW_POS,
			EHT_OP_INFO_CW_SZ);
		printf("\t\t\tChannel Width: %d, ", (cw_eht_op_inf));
		switch (cw_eht_op_inf) {
			case EHT_OP_INFO_CW_20MHZ:
				printf("20MHz\n");
				break;
			case EHT_OP_INFO_CW_40MHZ:
				printf("40MHz\n");
				break;
			case EHT_OP_INFO_CW_80MHZ:
				printf("80MHz\n");
				break;
			case EHT_OP_INFO_CW_160MHZ:
				printf("160MHz\n");
				break;
			case EHT_OP_INFO_CW_320MHZ:
				printf("320MHz\n");
				break;
			default:
				printf("unknown\n");
				break;
		}
		/* Channel Center Frequency Segment 0 and 1 */
		printf("\t\tCCFS0: %d\n", data[i+1]);
		printf("\t\tCCFS1: %d\n", data[i+2]);

		/* Disabled Subchannel Bitmap present */
		if (isset(&data[1], EHT_OP_PARMS_DISA_CH_BMP_PST_IDX)) {
			/* locate and parse Disabled Subchannel Bitmap */
			i += EHT_OP_INFO_MIN_LEN;
			if (tag_len < (i + EHT_OP_INFO_DIS_CH_BMP_LEN)) {
				printf("Tag length: %d too small\n", tag_len);
				return;
			}
			printf("\t\tDisabled Subchannel Bitmap 0x%x\n", getbits(&data[i],
				EHT_OP_INFO_DIS_CH_BMP_LEN, 0,
				EHT_OP_INFO_DIS_CH_BMP_LEN * NBBY));
		}
	}
}

/* Figure 9-221 Channel Switch Announcement element format IEEE P802.11-REVme/D3.0
 *
 * @param[in]	uint8 *data	points to the Channel Switch Mode field of the CSA element
 * @param[in]	uint tag_len	fixed length of the CSA element excl. the headers
 */
static void
wl_dump_csa_ie(uint8 *data, uint tag_len)
{
	printf("Channel Switch Announcement element\n");
	if (tag_len != DOT11_SWITCH_IE_LEN) {
		printf("Tag length: %d mismatch\n", tag_len);
		return;
	}

	printf("\tChannel Switch Mode: %d\n", data[0]);
	/* New Channel Nubmer field indicates the primary channel */
	printf("\tNew Channel Number: %d\n", data[1]);
	printf("\tChannel Switch Count: %d\n", data[2]);
}

/* Figure 9-690 Channel Switch Wrapper element format IEEE P802.11be/D4.1
 *
 * @param[in]	uint8 *data	points to the first subelement of the Channel Switch Wrapper
 * @param[in]	uint tag_len	total length of all subelements incl. their headers
 */
static void
wl_dump_channel_switch_wrapper_ie(uint8 *data, uint tag_len)
{
	uint8 sub_len;

	printf("Channel Switch Wrapper element\n");
	if (tag_len < (TLV_HDR_LEN + 1)) {
		printf("Tag length: %d too small\n", tag_len);
		return;
	}

	while (tag_len > 0) {
		/* parse Channel Switch Wrapper optional subelements */
		switch (data[0]) {
			case DOT11_MNG_COUNTRY_ID:
				printf("\tNew Country subelement\n");
				break;
			case DOT11_MNG_WIDE_BW_CHANNEL_SWITCH_ID:
				printf("\tWide Bandwidth Channel Switch subelement\n");
				sub_len = data[TLV_LEN_OFF];
				if (sub_len != DOT11_WIDE_BW_SWITCH_IE_LEN) {
					printf("Tag length: %d mismatch\n", sub_len);
					return;
				}

				/* Table 9-314 VHT Operation Information subfields
				 * IEEE P802.11-REVme/D3.0
				 */
				printf("\t\tNew Channel Width: %d, ", data[TLV_HDR_LEN]);
				if (data[TLV_HDR_LEN] == VHT_OP_CHAN_WIDTH_20_40) {
					printf("20MHz or 40MHz BSS bandwidth\n");
				} else {
					printf("80MHz or 160MHz BSS bandwidth\n");
				}

				/* Channel Center Frequency Segment 0 and 1 */
				printf("\t\tNew CCFS0: %d\n", data[TLV_HDR_LEN + 1]);
				printf("\t\tNew CCFS1: %d\n", data[TLV_HDR_LEN + 2]);
				break;
			case DOT11_MNG_TRANSMIT_POWER_ENVELOPE_ID:
				printf("\tNew Transmit Power Envelope subelement\n");
				break;
			case DOT11_MNG_ID_EXT_ID:
				wl_dump_element_id_extension(data, data[TLV_LEN_OFF]);
				break;
			default:
				printf("unknown subelement tag %d len %d\n", data[0],
					data[TLV_LEN_OFF]);
				break;
		}
		/* traverse to next subelement */
		sub_len = TLV_HDR_LEN + data[TLV_LEN_OFF];
		tag_len -= sub_len;
		data += sub_len;
	}
}

/* Figure 9-190 Element format Table 9-128 Element IDs IEEE P802.11-REVme/D3.0
 *
 * @param[in]	uint8 *data	points to the Element ID
 * @param[in]	uint tag_len	length of the extended element excl. Element ID and Length field
 */
static void
wl_dump_element_id_extension(uint8 *data, uint tag_len)
{
	uint8 bw_ind;

	printf("\tTag:%3d Len:%3d - Element ID Extension present\n", data[0], tag_len);
	switch (data[TLV_HDR_LEN]) {
		case EXT_MNG_BW_IND_ID:
			printf("\t\tBandwidth Indication subelement\n");
			if ((tag_len != (1 + 1 + EHT_OP_INFO_MIN_LEN)) &&
					(tag_len !=  (1 + 1 + EHT_OP_INFO_MIN_LEN +
					EHT_OP_INFO_DIS_CH_BMP_LEN))) {
				printf("Tag length: %d mismatch\n", tag_len);
				return;
			}

			/* Figure 9-1001c EHT Operation Information field format
			 * Table 9-404a Channel width, CCFS0, and CCFS1 subfields
			 * IEEE P802.11be/D4.1
			 */
			printf("\t\t\tControl\n");
			/* Control field B0-B2, first byte of Bandwidth Indication Information */
			bw_ind = getbits(&data[TLV_HDR_LEN + 1 + 1], EHT_OP_INFO_MIN_LEN,
				EHT_OP_INFO_CW_POS, EHT_OP_INFO_CW_SZ);
			printf("\t\t\t\tNew Channel Width: %d, ", bw_ind);
			switch (bw_ind) {
				case EHT_OP_INFO_CW_20MHZ:
					printf("20MHz\n");
					break;
				case EHT_OP_INFO_CW_40MHZ:
					printf("40MHz\n");
					break;
				case EHT_OP_INFO_CW_80MHZ:
					printf("80MHz\n");
					break;
				case EHT_OP_INFO_CW_160MHZ:
					printf("160MHz\n");
					break;
				case EHT_OP_INFO_CW_320MHZ:
					printf("320MHz\n");
					break;
				default:
					printf("unknown\n");
					break;
			}
			/* Channel Center Frequency Segment 0 and 1 */
			printf("\t\t\t\tNew CCFS0: %d\n", data[TLV_HDR_LEN + 3]);
			printf("\t\t\t\tNew CCFS1: %d\n", data[TLV_HDR_LEN + 4]);

			/* Disabled Subchannel Bitmap Present in Bandwidth Indication Parameters */
			if (isset(&data[TLV_HDR_LEN + 1], EHT_OP_PARMS_DISA_CH_BMP_PST_IDX)) {
				if (tag_len != (1 + 1 + EHT_OP_INFO_MIN_LEN +
						EHT_OP_INFO_DIS_CH_BMP_LEN)) {
					printf("Tag length: %d mismatch\n", tag_len);
					return;
				}
				printf("\t\t\tDisabled Subchannel Bitmap 0x%x\n",
					getbits(&data[TLV_HDR_LEN + 1 + 1 + EHT_OP_INFO_MIN_LEN],
					EHT_OP_INFO_DIS_CH_BMP_LEN, 0,
					EHT_OP_INFO_DIS_CH_BMP_LEN * NBBY));
			}
			break;
		default:
			printf("unknown Element ID Extension tag %d len %d\n",
				data[TLV_HDR_LEN], tag_len);
			break;
	}
}

static void dump_management_info(uint8 *data, int len)
{
	struct dot11_management_header hdr;
	struct dot11_bcn_prb parms;

	if (len <= (int) (sizeof(hdr)+sizeof(parms))) {
		/* Management packet invalid */
		return;
	}

	memcpy(&hdr, data, sizeof(hdr));
	data += sizeof(hdr);
	len -= sizeof(hdr);

	memcpy(&parms, data, sizeof(parms));
	data += sizeof(parms);
	len -= sizeof(parms);

	/* 802.11 MAC header */
	printf("Frame Ctl: 0x%04x\n", ltoh16(hdr.fc));
	printf("Duration : 0x%04x\n", ltoh16(hdr.durid));
	printf("Dest addr: %02x:%02x:%02x:%02x:%02x:%02x\n",
	       hdr.da.octet[0],
	       hdr.da.octet[1],
	       hdr.da.octet[2],
	       hdr.da.octet[3],
	       hdr.da.octet[4],
	       hdr.da.octet[5]);
	printf("Src addr : %02x:%02x:%02x:%02x:%02x:%02x\n",
	       hdr.sa.octet[0],
	       hdr.sa.octet[1],
	       hdr.sa.octet[2],
	       hdr.sa.octet[3],
	       hdr.sa.octet[4],
	       hdr.sa.octet[5]);
	printf("BSSID    : %02x:%02x:%02x:%02x:%02x:%02x\n",
	       hdr.bssid.octet[0],
	       hdr.bssid.octet[1],
	       hdr.bssid.octet[2],
	       hdr.bssid.octet[3],
	       hdr.bssid.octet[4],
	       hdr.bssid.octet[5]);
	printf("Seq ctl  : 0x%04x\n", hdr.seq);

	/* 802.11 management frame */
	printf("Timestamp: 0x%08x%08x\n",
	       ltoh32(parms.timestamp[0]), ltoh32(parms.timestamp[1]));
	printf("Beacon Interval: 0x%04x\n", ltoh16(parms.beacon_interval));
	printf("Capabilities: 0x%04x\n", ltoh32(parms.capability));

	dump_management_fields(data, len);
}

static int
wl_management_info(void *wl, cmd_t *cmd, char**argv)
{
	int ret = 0;
	int len;
	uint8 *data;
	FILE *fp = NULL;
	char *fname = NULL;
	int raw = 0;

	/* Skip the command name */
	argv++;

	while (*argv) {
		char *s = *argv;

		if (!strcmp(s, "-f") && argv[1] != NULL) {
			/* Write packet to a file */
			fname = argv[1];
			argv += 2;
		} else if (!strcmp(s, "-r")) {
			/* Do a hex dump to console */
			raw = 1;
			argv++;
		} else
			return BCME_USAGE_ERROR;
	}

	/* Get the beacon information */
	strcpy(buf, cmd->name);
	/* coverity[overrun-call] */
	if ((ret = wlu_get(wl, cmd->get, buf, WLC_IOCTL_MAXLEN)) < 0)
		return ret;

	/*
	 * Dump out the beacon data. The first word (4 bytes) is the
	 * length of the management packet followed by the data itself.
	 */
	len = dtoh32(*(int *)buf);

	if (len <= 0 || len > (int)(WLC_IOCTL_MAXLEN - sizeof(int))) {
		/* Nothing to do */
		return ret;
	}

	data = (uint8 *) (buf + sizeof(int));
	printf("Data: %p Len: %d bytes\n", data, len);

	if (fname != NULL) {
		/* Write the packet to a file */
		if ((fp = fopen(fname, "wb")) == NULL) {
			fprintf(stderr, "Failed to open file %s\n",
			        fname);
			ret = BCME_BADARG;
		} else {
			ret = fwrite(data, 1, len, fp);

			if (ret != len) {
				fprintf(stderr,
				        "Error write %d bytes to file %s, rc %d!\n",
				        len, fname, ret);
				ret = -1;
			}
		}
	} else if (raw) {
		/* Hex dump */
		wl_hexdump(data, (uint)len);
	} else {
		/* Print management (w/some decode) */
		dump_management_info(data, len);
	}

	if (fp)
		fclose(fp);

	return ret;
}

static int
wl_force_bcn_rspec(void *wl, cmd_t *cmd, char**argv)
{
	int ret = 0;
	int value;
	bool value_is_ratespec = FALSE; /**< ratespec instead of [500Kbps] units */
	bool set;
	char *endptr = NULL;
	char **tmp = argv;
	int n_args = 1;

	argv++; /* Skip the command name */

	while (*argv != NULL) {
		char *s = *argv;

		if (s[0] == '-') {
			value_is_ratespec = TRUE; /* means: user specified non-legacy format */
		}
		argv++;
		n_args++;
	}

	argv = tmp;

	if (value_is_ratespec) {
		return wl_rate(wl, cmd, argv); /* offers user a rich syntax to express a ratespec */
	}

	argv++; /* Skip the command name */
	set = (n_args == 1 ? FALSE : TRUE);

	if (set) {
		value = strtol(*argv, &endptr, 0);
		if (*endptr != '\0') {
			/* not all the value string was parsed by strtol */
			return BCME_USAGE_ERROR;
		}
		value &= WL_RSPEC_RATE_MASK; /* for backward compatibility with e.g. UTF */
		return wlu_iovar_setint(wl, cmd->name, value);
	}

	if ((ret = wlu_iovar_getint(wl, cmd->name, &value)) != BCME_OK) {
		return ret;
	}

	value &= WL_RSPEC_RATE_MASK; /* for backward compatibility with e.g. UTF */

	if (value < 10)
		printf("%d\n", value);
	else
		printf("%d (0x%x)\n", value, value);

	return ret;
}

/* common function, read packet from file to buffer */
static int
wl_read_file_to_buf(char *filename, unsigned char *buf1, unsigned int *buf_len)
{
	FILE *fp = NULL;
	char *token, line[128];
	unsigned int cnt = 0;

	/* input *buf_len is the limit */
	if (buf1 == NULL)
		return -1;

	if ((fp = fopen(filename, "r")) == NULL) {
		printf("Fail to open: %s\n", filename);
		return -1;
	}

	while (fgets(line, sizeof(line), fp)) {
		token = strtok(line, " ");
		while (token) {
			if (cnt >= *buf_len) {
				printf("Input array too big > %d\n", *buf_len);
				fclose(fp);
				return -1;
			}

			buf1[cnt] = strtoul(token, NULL, 16);
			cnt++;
			token = strtok(NULL, " ");
			if (!token || *token == '\n')
				break;
		}
	}
	*buf_len = cnt; /* actual frame data length read from file */
	fclose(fp);
	return 0;
}

/* For test, send user-prepared probe response directly
wl cli sample:
wl -i wlx.y send_usr_probresp <probe response hex-ascii file>

The probe response file format: starting from mgmt header
sample:
50 00 3c 00 0c 8b fd 3d fc 93 a8 bd 27 de 9d 92
a8 bd 27 de 9d 92 50 34 92 83 e2 dd dc 04 00 00
64 00 11 04 00 0a 41 42 43 44 45 2d 57 69 66 69
...
*/

static int
wl_send_usr_probresp(void *wl, cmd_t *cmd, char **argv)
{
	int ret = 0;
	unsigned int buf_len, n_args = 1;
	unsigned char *probresp_buf = NULL;
	char *filename = NULL, **tmp = argv;

	argv++; /* Skip the command name */

	while (*argv != NULL) {
		argv++;
		n_args++;
	}

	if (n_args > 2) {
		printf("Wrong args number %d\n", n_args);
		return BCME_USAGE_ERROR;
	}

	argv = tmp;
	argv++; /* Skip the command name */

	buf_len = WLC_IOCTL_MEDLEN;
	if (n_args == 2)
		filename = *argv;
	else {
		printf("Please specify probe response hex-ascii filename\n");
		return BCME_USAGE_ERROR;
	}

	printf("probe response file is %s\n", filename);

	if (!(probresp_buf = (unsigned char *) CALLOC(buf_len))) {
		printf("fail to allocate buffer\n");
		return BCME_BUFTOOLONG;
	}

	if (wl_read_file_to_buf(filename, probresp_buf, &buf_len) != 0) {
		ret = BCME_USAGE_ERROR;
		goto exit;
	}

	printf("Call iovar %s probresp_buf=%p buf_len=%d\n",
		cmd->name, probresp_buf, buf_len);
	ret = wlu_var_setbuf(wl, cmd->name, probresp_buf, buf_len);

exit:
	free(probresp_buf);

	return ret;
}

static int
wl_usr_bcn_probresp(void *wl, cmd_t *cmd, char **argv)
{
	int ret, value;

	if (!*++argv) {
		ret = wlu_iovar_getint(wl, cmd->name, &value);
		if (ret < 0)
			return ret;
		printf("%s\n", value ? "enable" : "disable");
		return 0;
	}

	value = strtoul(*argv, NULL, 0);
	return wlu_iovar_setint(wl, cmd->name, value);
}

/* For test, set user-prepared beacon body to driver
The wl cli format:
wl -i wlx.y set_usr_beacon <on|off> <bcn-body hex-ascii file path>
off: send "disable" to iovar (unset a bit in flags2, restore to regular beacon)
on:  read beacon body from the specified file to array, then call iovar "set_usr_beacon"

The beacon body file format: starting from beacon body
sample:
40 00 28 0a 00 00 00 00 64 00 11 01 00 0e 41 42
43 2d 48 6f 74 73 70 6f 74 2d 36 47 01 08 8c 12
18 24 b0 48 60 6c 05 04 00 01 00 00 07 16 55 53
04 fe 83 00 fe 84 00 fe 85 00 fe 86 00 fe 88 00
...

new cli format (remove on|off):
wl -i wlx.y set_usr_beacon <bcn-body hex-ascii file path>
*/

static int
wl_set_usr_beacon(void *wl, cmd_t *cmd, char **argv)
{
	int ret = 0;
	unsigned int buf_len, n_args = 1;
	unsigned char *bcn_body = NULL;
	char *filename = NULL, **tmp = argv;

	argv++; /* Skip the command name */

	while (*argv != NULL) {
		argv++;
		n_args++;
	}

	if (n_args > 2) {
		printf("Wrong args number %d\n", n_args);
		return BCME_USAGE_ERROR;
	}

	argv = tmp;
	argv++; /* Skip the command name */

	if (n_args == 1) {
		/* beacon hex file is not specified */
		printf("inform driver to free buffer\n");
		bcn_body = NULL;
		buf_len = 0;
	} else {
		buf_len = WLC_IOCTL_MEDLEN;
		if (!(bcn_body = (unsigned char *) CALLOC(buf_len))) {
			printf("fail to allocate buffer\n");
			return BCME_BUFTOOLONG;
		}

		filename = *argv;
		if (wl_read_file_to_buf(filename, bcn_body, &buf_len) != 0 ||
			buf_len < (DOT11_MGMT_HDR_LEN + DOT11_BCN_PRB_FIXED_LEN)) {
			printf("fail to read beacon body file len=%d\n", buf_len);
			ret = BCME_USAGE_ERROR;
			goto exit;
		} else {
			printf("Call iovar %s buf_len=%d\n", cmd->name, buf_len);
		}
	}

	ret = wlu_var_setbuf(wl, cmd->name, bcn_body, buf_len);

exit:
	if (bcn_body)
		free(bcn_body);

	return ret;
}

static void wl_print_half_dbm(int val)
{
	int dbm = val/2;

	if (val == BCM_INT32_MAX) {
		printf("Disabled (0x%08x)\n", val);
	} else if ((dbm < -63 || dbm > 63) || (dbm == 63 && (val & 1))) {
		printf("Out of range [-63.5dBm, 63dBm] (0x%08X)\n", val);
	} else {
		printf("%s%d.%cdBm (0x%02X)\n", (val == -1 ? "-" : ""), dbm,
				((val & 1) ? '5':'0'), val);
	}
}

static int
wl_override_clm_tpe(void *wl, cmd_t *cmd, char **argv)
{
	int ret = BCME_OK;
	wlc_ioctl_tx_pwr_t tx_pwr;
	wlc_ioctl_tx_pwr_t *get_tx_pwr;
	int val, dbm, i;
	char *endp;
	int pwr_len = 0;
	int mode;

	if (!*++argv) {
		return BCME_USAGE_ERROR;
	}

	memset(&tx_pwr, 0, sizeof(tx_pwr));

	mode  = (int) strtoul(*argv, &endp, 10);
	if (mode != WL_OVERRIDE_EIRP && mode != WL_OVERRIDE_EIRP_PSD) {
		return BCME_USAGE_ERROR;
	}
	/* GET */
	if (!*++argv) {
		if ((ret = wlu_iovar_getbuf(wl, cmd->name, &mode,
				sizeof(mode), buf, WLC_IOCTL_MAXLEN)) != BCME_OK) {
			return ret;
		}
		get_tx_pwr = (wlc_ioctl_tx_pwr_t *)buf;
		get_tx_pwr->len = dtoh32(get_tx_pwr->len);
		if (get_tx_pwr->len >= TPE_PSD_COUNT) {
			printf("Unexpected length: %d\n", get_tx_pwr->len);
			return BCME_BADLEN;
		}
		for (i = 0; i < get_tx_pwr->len; i++) {
			get_tx_pwr->pwr[i] = dtoh32(get_tx_pwr->pwr[i]);
		}
		if (mode == WL_OVERRIDE_EIRP) {
			if (get_tx_pwr->len >= 1) {
				wl_print_half_dbm(get_tx_pwr->pwr[0]);
			}
			if (get_tx_pwr->len >= 2) {
				wl_print_half_dbm(get_tx_pwr->pwr[1]);
			}
			if (get_tx_pwr->len >= 3) {
				wl_print_half_dbm(get_tx_pwr->pwr[2]);
			}
			if (get_tx_pwr->len >= 4) {
				wl_print_half_dbm(get_tx_pwr->pwr[3]);
			}
			if (get_tx_pwr->len == 5) {
				wl_print_half_dbm(get_tx_pwr->pwr[4]);
			}
		}
		if (mode == WL_OVERRIDE_EIRP_PSD) {
			for (i = 0; i < get_tx_pwr->len; i++) {
				wl_print_half_dbm(get_tx_pwr->pwr[i]);
			}
		}
		return ret;
	}

	/* SET */
	if (!strcmp(*argv, "disable")) {
		tx_pwr.mode = mode;
		if (mode == WL_OVERRIDE_EIRP) {
			tx_pwr.len = 5;
			for (i = 0; i < 5; i++) {
				tx_pwr.pwr[i] = BCM_INT32_MAX;
			}
		}
		if (mode == WL_OVERRIDE_EIRP_PSD) {
			tx_pwr.len = TPE_PSD_COUNT;
			for (i = 0; i < TPE_PSD_COUNT; i++) {
				tx_pwr.pwr[i] = BCM_INT32_MAX;
			}
		}
	} else {
		tx_pwr.mode = mode;
		while (*argv) {
			int len = strlen(*argv);
			dbm = (int) strtoul(*argv, &endp, 10);
			if (dbm < -63 || dbm > 63) {
				printf("Out of range [-63.5dBm, 63dBm]\n");
				return BCME_RANGE;
			}
			val = dbm << 1;
			if (endp < (*argv + len - 1) && endp[0] == '.' && endp[1] == '5') {
				if (dbm >= 63) {
					printf("Out of range [-63.5dBm, 63dBm]\n");
					return BCME_RANGE;
				}
				val += (dbm < 0 || (*argv)[0] == '-') ? -1 : 1;
			}
			val = htod32(val);
			tx_pwr.pwr[pwr_len] = val;
			pwr_len++;
			argv++;
		}
		tx_pwr.len = pwr_len;
	}

	return wlu_iovar_set(wl, cmd->name, &tx_pwr, sizeof(wlc_ioctl_tx_pwr_t));
}

/* Convenience function to print hdBm with decimal point (used in the following function only) */
#define PRINT_HDBM(H) do { \
	if ((H) > WL_RATE_DISABLED) printf("%3d.%d\t", ((H)/2), (((H) & 1) ? 5 : 0)); \
	else printf("  -.-\t"); \
} while (0)

static int
wl_reg_info(void *wl, cmd_t *cmd, char **argv)
{
	int ret = BCME_OK;
	uint i, ch, num20 = 0, last_ch, cat_all;
	chanspec_t chspec;
	char chstr[CHANSPEC_STR_LEN];
	wl_reg_info_t *reg_info = (wl_reg_info_t *)buf;
	bool cat_lp, cat_vlp, cat_sp, cbp_hit, afc_sp;
	wl_country_t cspec = {{0}, 0, {0}};
	char *reg_str[] = {
		"Indoor AP (LPI)", 	"SP AP", 	"VLP AP", 	"Indoor Enabled AP",
		"Reserved/Deprecated", 	"Unknown", 	"Unknown", 	"AP role not relevant",
		"Indoor AP (LPI)", 	"SP AP", 	"VLP AP", 	"Indoor enabled AP",
		"Indoor SP AP", 	"Unknown", 	"Unknown", 	"AP role not relevant"
	};

	cat_lp = cat_vlp = cat_sp = cbp_hit = afc_sp = FALSE;

	if (argv[1]) {
		int val = atoi(argv[1]);
		strcpy(buf, argv[0]);
		if ((ret = wlu_iovar_setint(wl, cmd->name, val)) < BCME_OK) {
			printf("Error (%d) while setting %s (%s) to %s (%d or 0x%04x)\n", ret,
					argv[0], cmd->name, argv[1], val, val);
			return ret;
		}
		/* on success fall-through and read back */
	}

	/* read current reg_info */
	strcpy(buf, argv[0]);
	if ((ret = wlu_get(wl, cmd->get, buf, WLC_IOCTL_MEDLEN)) < BCME_OK) {
		printf("Error fetching: %d\n", ret);
		return ret;
	}
	/* in-place dtoh */
	reg_info->ver = dtoh16(reg_info->ver);
	if (reg_info->ver != WL_REG_INFO_VER) {
		printf("Error: version check failed (%d, %d)\n", reg_info->ver, WL_REG_INFO_VER);
		return BCME_VERSION;
	}
	reg_info->len = dtoh16(reg_info->len);
	if (reg_info->len < sizeof(*reg_info)) {
		printf("Unexpected length: %d\n", reg_info->len);
		return BCME_BADLEN;
	}

	reg_info->type = dtoh16(reg_info->type);
	reg_info->flags = dtoh16(reg_info->flags);
	cat_all = (reg_info->flags & WL_REG_INFO_FLAG_CAT_MASK);
	cat_lp  = ((cat_all & WL_REG_INFO_FLAG_CAT_LP)  != 0);
	cat_vlp = ((cat_all & WL_REG_INFO_FLAG_CAT_VLP)  != 0);
	cat_sp  = ((cat_all & WL_REG_INFO_FLAG_CAT_SP)  != 0);
	cbp_hit = ((reg_info->flags & WL_REG_INFO_FLAG_CBP_HIT) != 0);
	afc_sp  = ((reg_info->flags & WL_REG_INFO_FLAG_AFC_SP) != 0);
	reg_info->chspec = dtoh16(reg_info->chspec);
	reg_info->afc_bmp = dtoh16(reg_info->afc_bmp);
	reg_info->sp_bmp = dtoh16(reg_info->sp_bmp);
	reg_info->lpi_bmp = dtoh16(reg_info->lpi_bmp);

	printf("Regulatory information details:\n");

	printf("reg_info_field: %d '%s' \t\t(override: %d '%s')\n\n",
			reg_info->reg_info_field,
			(reg_info->reg_info_field < 16 ? reg_str[reg_info->reg_info_field] :
			 "Error"),
			reg_info->reg_info_override,
			(reg_info->reg_info_override < 16 ? reg_str[reg_info->reg_info_override] :
			(reg_info->reg_info_override == 255 ? "Not set" : "Error")));

	printf("Type: 0x%04x/%u, Flags:0x%04x/%u%s%s\n",
			reg_info->type, reg_info->type,
			reg_info->flags, reg_info->flags,
			(cbp_hit ? "(CBP_HIT)" : (afc_sp ? "" : (cat_lp ? "(CBP_FREE)" : ""))),
			(afc_sp ? "(AFC_SP)" : (cat_lp ? "(LPI_CBP)" : "")));
	if ((ret = wlu_iovar_get(wl, "country", &cspec, sizeof(cspec))) == BCME_OK) {
		cntry_name_t *cntry = wlc_cntry_abbrev_to_country(cspec.country_abbrev);
		cspec.rev = dtoh32(cspec.rev);
		printf("Country: %s (%s/%d) %s    ",
				cspec.country_abbrev, cspec.ccode, cspec.rev,
				((cntry && cntry->name) ? cntry->name : "Unknown"));
	}
	printf("Category: %s%s%s\n",
			(cat_lp  ? (cat_all >= WL_REG_INFO_FLAG_CAT_VLP ? "LPI + "  : "LPI") : ""),
			(cat_vlp ? (cat_all >= WL_REG_INFO_FLAG_CAT_SP  ? "VLP + "  : "VLP") : ""),
			(cat_sp  ? "SP " : ""));
	printf("Ch:%s (0x%04x)\n", wf_chspec_ntoa(reg_info->chspec, chstr), reg_info->chspec);

	printf("AFC_BMP: 0x%04x, SP_BMP: 0x%04x, LPI_BMP: 0x%04x\n",
			reg_info->afc_bmp, reg_info->sp_bmp, reg_info->lpi_bmp);

	printf("EIRP (in dBm) and PSD (in dBm/MHz) for clients from AP: \n     Ch# :\t");
	chspec = reg_info->chspec;
	FOREACH_20_SB_EFF(chspec, ch, last_ch) {
		printf("%5d\t", ch);
		num20++;
	}
	printf("\n");

	// EIRP
	printf("AFC_EIRP :\t");
	for (i = 0; i < num20; ++i) {
		PRINT_HDBM(reg_info->afc_eirp[i]);
	}
	printf("\n SP_EIRP :\t");
	for (i = 0; i < num20; ++i) {
		PRINT_HDBM(reg_info->sp_eirp[i]);
	}
	printf("\nLPI_EIRP :\t");
	for (i = 0; i < num20; ++i) {
		PRINT_HDBM(reg_info->lpi_eirp[i]);
	}

	// PSD
	printf("\nAFC_PSD  :\t");
	for (i = 0; i < num20; ++i) {
		PRINT_HDBM(reg_info->afc_psd[i]);
	}
	printf("\n SP_PSD  :\t");
	for (i = 0; i < num20; ++i) {
		PRINT_HDBM(reg_info->sp_psd[i]);
	}
	printf("\nLPI_PSD  :\t");
	for (i = 0; i < num20; ++i) {
		PRINT_HDBM(reg_info->lpi_psd[i]);
	}
	printf("\n");

	return ret;
}

/* check if a 6GHz channel number is the center of a 20MHz channel */
#define IS_CENTER_CH_20MHZ(cc) (((cc) == 2) || ((cc) % 4) == 1)

/* get bandwidth given a 6GHz center-channel; works upto 320MHz (scheme 1 and 2) */
#define CENTER_6G_CH_TO_BW(cc) ((cc) == 2u ? WL_CHANSPEC_BW_20 : \
		(uint16)(MIN(6, (__builtin_ctz((cc)+1)+1)) << WL_CHANSPEC_BW_SHIFT))

/* given qdbm number, print into the string (str) up to length (len) */
#define QDBM_TO_DBM_STR(qdbm, str, len) \
	({if ((qdbm) > WL_AFC_INVALID_QDB3) \
		snprintf((str), (len), "%+7.2f", qdbm/4.0f); \
	 else \
		snprintf((str), (len), "ERR%d", qdbm); \
	 (str);})

static int
wl_afc_info(void *wl, cmd_t *cmd, char **argv)
{
	int ret = BCME_OK;
	uint full_sz, i;
	wl_afc_info_t *ai;
	uint16 num_qdb_ce, num_qdb_fp;
	int8 qdb_ce[sizeof(ai->center_ch)];
	int8 qdb_fp[sizeof(ai->center_ch)];
	chanspec_t chsp, bw;
	bool is_20mhz;
	char *opt, chstr[CHANSPEC_STR_LEN];

	strcpy(buf, *argv++);

	opt = *argv;
	/* GET */
	if (!opt || opt[0] != '-' || ((opt[0] == '+' || opt[0] == '-') &&
			opt[1] >= '0' && opt[1] <= '9')) {
		bool skip_output = FALSE, raw = FALSE;
		int16 qOff = 0, qdbm;
		char qStr[8] = "";
		if (opt) {
			int32 *ibuf = (int32*)&buf[strlen(buf)+1];
			if (opt[0] == '-' && opt[1] >= '0' && opt[1] <= '9') {
				/* negative number eg., "-1" to delete */
				*ibuf = (int32) strtoul(opt, NULL, 0);
				skip_output = TRUE;
			} else if (opt[0] == '+' && opt[1] >= '0' && opt[1] <= '9') {
				i = strtoul(opt, NULL, 0);
				if (i > 0 && i < 256) {
					/* +number eg., "+12" to update expiry time to 12 hours */
					*ibuf = ((uint8)(0xFF & i)) << 16;
					skip_output = TRUE;
				} else {
					printf("%s: expected in range +1 : +255\n", opt);
					return BCME_RANGE;
				}
			} else {
				/* attempt parsing the argument string as a chanspec */
				*ibuf = (int32) wf_chspec_aton(opt);
				if (argv[0][0] == 'r' || (argv[1] && argv[1][0] == 'r')) {
					raw = TRUE;
				}
			}
		}
		if ((ret = wlu_get(wl, cmd->get, buf, WLC_IOCTL_MEDLEN)) < 0) {
			printf("Error fetching: %d\n", ret);
			return ret;
		}
		if (skip_output) {
			printf("Request %s '%s': Done\n", cmd->name, opt);
			return ret;
		}
		ai = (wl_afc_info_t *)buf;
		/* in-place dtoh */
		ai->ver = dtoh16(ai->ver);
		ai->len = dtoh16(ai->len);
		if (ai->len < WL_AFC_INFO_MIN_SZ) {
			printf("Unexpected length: %u\n", ai->len);
			return BCME_BADLEN;
		}

		ai->flags = dtoh16(ai->flags);
		ai->req_info = dtoh32(ai->req_info);
		ai->expiry = dtoh32(ai->expiry);
		ai->num_qdb_total   = dtoh16(ai->num_qdb_total);
		ai->num_qdb_ic_eirp = dtoh16(ai->num_qdb_ic_eirp);
		ai->num_qdb_if_psd  = dtoh16(ai->num_qdb_if_psd);

		if (ai->num_ch > WL_NUM_CENTER_CH_6G ||
				ai->num_qdb_total > (WL_NUM_CENTER_CH_6G * 2) ||
				ai->num_qdb_ic_eirp > WL_NUM_CENTER_CH_6G ||
				ai->num_qdb_if_psd > WL_NUM_CENTER_CH_6G || ai->num_qdb_total <
					(ai->num_qdb_ic_eirp + ai->num_qdb_if_psd)) {
			printf("Unexpected num_ch:%d, num_qdb_total:%d, num_qdb_ic_eirp:%d or "
					"num_qdb_if_psd:%d\n", ai->num_ch, ai->num_qdb_total,
					ai->num_qdb_ic_eirp, ai->num_qdb_if_psd);
			return BCME_BADLEN;
		}

		printf("AFC information\n");
		printf("Ver: %u, Type: 0x%02x/%u,  Reg_info_field: 0x%02x/%u,  Flags:0x%04x/%u, \n"
				"Req_info:0x%08X (%uu, %d, \"%s\"), \n"
				"Expiry-in:%usec,  Num-ch:%u,  qdBm-offset:%d, "
				"Num-entries:%u (%u+%u)\n\n",
				ai->ver, ai->type, ai->type, ai->reg_info_type, ai->reg_info_type,
				ai->flags, ai->flags, ai->req_info, ai->req_info, ai->req_info,
				(ai->req_info && ai->req_info <= UINT16_MAX && wf_chspec_ntoa(
				ai->req_info, chstr) ? chstr : ""),
				ai->expiry, ai->num_ch, ai->qdb_offset,
				ai->num_qdb_total, ai->num_qdb_ic_eirp, ai->num_qdb_if_psd);
		if (raw) {
			printf("                                 qdBm\n");
		} else {
			qOff = ai->qdb_offset;
			printf("           dBm + offset (%+.2f dBm)\n", (qOff/4.0f));
		}
		printf("              -------------------\n");
		printf("  Center-ch  |  EIRPc  |   PSDf  | Example chanspec\n");
		for (i = 0; i < ai->num_ch && i < sizeof(ai->center_ch); ++i) {
			is_20mhz = IS_CENTER_CH_20MHZ(ai->center_ch[i]);
			/* center channel and EIRP inquired by center channel */
			qdbm = (i < ai->num_qdb_ic_eirp ? ai->qdb[i] : WL_AFC_INVALID_QDB);
			qdbm += (qdbm > WL_AFC_INVALID_QDB3 && qOff) ? qOff : 0;
			printf(" %3u / 0x%02x  ", ai->center_ch[i], ai->center_ch[i]);
			if (raw) {
				printf("|  %+5d  ", qdbm);
			} else {
				printf("| %7s ", QDBM_TO_DBM_STR(qdbm, qStr, sizeof(qStr)));
			}
			/* EIRP-PSD inquired by center frequency */
			if (is_20mhz) {
				qdbm = (i < ai->num_qdb_if_psd ? ai->qdb[ai->num_qdb_ic_eirp + i] :
						WL_AFC_INVALID_QDB);
				qdbm += (qdbm > WL_AFC_INVALID_QDB3 && qOff) ? qOff : 0;
				if (raw) {
					printf("|  %+5d  ", qdbm);
				} else {
					printf("| %7s ", QDBM_TO_DBM_STR(qdbm, qStr, sizeof(qStr)));
				}
			} else {
				printf("|         ");
			}
			/* example chanspec */
			bw = CENTER_6G_CH_TO_BW(ai->center_ch[i]);
			if (bw < WL_CHANSPEC_BW_320) {
				chsp = CHBW_CHSPEC(bw, ai->center_ch[i], WL_CHANSPEC_BAND_6G);
			} else {
				chsp = CHBW_CHSPEC(bw, (ai->center_ch[i] >> 5),
						WL_CHANSPEC_BAND_6G);
			}
			/* Note: 320MHz channel indices are in 160MHz units */
			chsp = CHBW_CHSPEC(bw,
					(ai->center_ch[i] >> (5 * (bw >= WL_CHANSPEC_BW_320))),
					WL_CHANSPEC_BAND_6G);
			if (bw > WL_CHANSPEC_BW_20) {
				/* Mark 6GHz PSC side-band */
				if (bw < WL_CHANSPEC_BW_320) {
					chsp |= WL_CHANSPEC_CTL_SB_LLU;
				} else {
					chsp |= WL_CHANSPEC_CTL_SB_LLLLU;
				}
			}

			wf_chspec_ntoa(chsp, chstr);
			printf("|  0x%04X : %s\n", chsp, chstr);
		}
		ai = NULL;
		return ret;
	}

	/* SET */
	if (!(ai = (wl_afc_info_t *) CALLOC(WL_AFC_INFO_MAX_SZ))) {
		printf(" ERROR: Insufficient memory\n");
		return BCME_NOMEM;
	}
	ai->ver = WL_AFC_INFO_VER;

	num_qdb_ce = num_qdb_fp = 0;
	do {
		opt = *argv++;
		if (!strncmp(opt, "-ce", 3) && *argv) {
			ret = wl_parse_int8_list(*argv++, qdb_ce, sizeof(qdb_ce), &num_qdb_ce);
			if (ret != BCME_OK || num_qdb_ce < 1 || num_qdb_ce > sizeof(qdb_ce)) {
				fprintf(stderr, "error parsing EIRP list arg\n");
				goto done;
			}
		} else if (!strncmp(opt, "-fp", 3) && *argv) {
			ret = wl_parse_int8_list(*argv++, qdb_fp, sizeof(qdb_fp), &num_qdb_fp);
			if (ret != BCME_OK || num_qdb_fp < 1 || num_qdb_fp > sizeof(qdb_fp)) {
				fprintf(stderr, "error parsing EIRP PSD list arg\n");
				goto done;
			}
		} else if (!strncmp(opt, "-c", 2) && *argv) {
			uint16 num_ch = 0;
			STATIC_ASSERT(sizeof(ai->center_ch) <= UINT8_MAX);
			ret = wl_parse_uint8_list(*argv++, ai->center_ch, sizeof(ai->center_ch),
					&num_ch);
			if (ret != BCME_OK || num_ch < 1 || num_ch > sizeof(ai->center_ch)) {
				fprintf(stderr, "error parsing channel list arg\n");
				goto done;
			}
			ai->num_ch = num_ch;
		} else if (!strncmp(opt, "-t", 2) && *argv) {
			ai->type = (uint8)strtoul(*argv++, NULL, 0);
		} else if (!strncmp(opt, "-f", 2) && *argv) {
			ai->flags = (uint16)(0xffff & strtoul(*argv++, NULL, 0));
		} else if (!strncmp(opt, "-e", 2) && *argv) {
			ai->expiry = (int32)strtol(*argv++, NULL, 0);
		} else if (!strncmp(opt, "-o", 2) && *argv) {
			ai->qdb_offset = (int8)strtol(*argv++, NULL, 0);
		} else if (!strcmp(opt, "-h")) {
			ret = BCME_USAGE_ERROR;
			goto done;
		}
	} while (*argv);

	if ((WL_AFC_INFO_MIN_SZ + num_qdb_ce + num_qdb_fp) > WL_AFC_INFO_MAX_SZ) {
		ret = BCME_BUFTOOLONG;
		goto done;
	}
	if (num_qdb_ce) {
		ai->num_qdb_ic_eirp = num_qdb_ce;
		memcpy(&ai->qdb[ai->num_qdb_total], qdb_ce, ai->num_qdb_ic_eirp);
		ai->num_qdb_total += ai->num_qdb_ic_eirp;
	}
	if (num_qdb_fp) {
		ai->num_qdb_if_psd = num_qdb_fp;
		memcpy(&ai->qdb[ai->num_qdb_total], qdb_fp, ai->num_qdb_if_psd);
		ai->num_qdb_total += ai->num_qdb_if_psd;
	}

	full_sz = ai->len = WL_AFC_INFO_FULL_SZ(ai); // backup full size before htod conversions

	ai->ver = htod16(ai->ver);
	ai->len = htod16(ai->len);
	ai->flags = htod16(ai->flags);
	ai->expiry = htod32(ai->expiry);
	ai->num_qdb_total   = htod16(ai->num_qdb_total);
	ai->num_qdb_ic_eirp = htod16(ai->num_qdb_ic_eirp);
	ai->num_qdb_if_psd  = htod16(ai->num_qdb_if_psd);

	ret = wlu_var_setbuf(wl, cmd->name, ai, full_sz);

done:
	if (ai) {
		free(ai);
		ai = NULL;
	}
	printf("\n");

	return ret;
}

static int
wl_afc_measdg(void *wl, cmd_t *cmd, char **argv)
{
	int ret = BCME_OK;
	char smbuf[WLC_IOCTL_SMLEN];
	int8 i, input[8] = {0}, *output;
	strncpy(smbuf, *argv++, sizeof(smbuf) - 1); /* Copy the command */
	smbuf[sizeof(smbuf) - 1] = '\0';

	/* GET case */
	if (!*argv) {
		goto get_measdg;
	}

	/* SET case */
	if (atoi(*argv) == -1) {
		int del = -1;
		if ((ret = wlu_var_setbuf(wl, cmd->name, &del, sizeof(del))) != BCME_OK) {
			return ret;
		}
		goto get_measdg;
	}
	for (i = 0; i < 8; ++i) {
		int val;
		if (!argv[i] || (val = atoi(argv[i])) < -128 || val > 127) {
			printf("Provide 8 args in range [-128 to 127] to set (or none to get)\n");
			return BCME_BADARG;
		}
		input[i] = (int8) val;
	}
	if ((ret = wlu_var_setbuf(wl, cmd->name, input, sizeof(input))) != BCME_OK) {
		return ret;
	}
	printf("Set successfully\n");
	/* fall through to get after setting successfully (just for visual verification) */

get_measdg:
	/* GET */
	if ((ret = wlu_get(wl, cmd->get, smbuf, sizeof(smbuf))) < 0) {
		printf("Error fetching: %d\n", ret);
		return ret;
	}
	output = (int8*) smbuf;

	printf("Directional gains are: ");
	for (i = 0; i < 8; ++i) {
		printf("%d ", output[i]);
	}
	printf("\n");

	return ret;
}

static int
wl_rand_ch(void *wl, cmd_t *cmd, char **argv)
{
	int ret = BCME_OK, val;
	char chstr[CHANSPEC_STR_LEN];
	char smbuf[WLC_IOCTL_SMLEN];
	chanspec_t chspec;
	int param = 0, param_len = 0;

	/* toss the command name */
	argv++;

	if (*argv) {
		param = atoi(*argv); /* optional parameter */
		param_len = sizeof(param);
	}
	if ((ret = wlu_iovar_getbuf(wl, cmd->name, &param, param_len,
			smbuf, sizeof(smbuf)))) {
		printf("err=%d \n", ret);
		return ret;
	}

	val = dtoh32(*((int*)smbuf));
	chspec = wl_chspec32_from_driver(val);
	wf_chspec_ntoa(chspec, chstr);
	printf("%s (0x%x)\n", chstr, chspec);

	return ret;
}

static int
wl_maclist_1(void *wl, cmd_t *cmd, char **argv)
{
	struct maclist *maclist;
	struct ether_addr *ea;
	uint i;
	int ret;

	strcpy(buf, argv[0]);

	if ((ret = wlu_get(wl, cmd->get, buf, WLC_IOCTL_MAXLEN)) < 0)
		return ret;

	maclist = (struct maclist *)buf;
	maclist->count = dtoh32(maclist->count);
	if (maclist->count > ((WLC_IOCTL_MAXLEN - sizeof(maclist->count)) / ETHER_ADDR_LEN)) {
		printf("%s: limiting count from %u to %u!\n", __FUNCTION__, maclist->count,
			(uint32)((WLC_IOCTL_MAXLEN - sizeof(maclist->count)) / ETHER_ADDR_LEN));
		maclist->count = (WLC_IOCTL_MAXLEN - sizeof(maclist->count)) / ETHER_ADDR_LEN;
	}

	for (i = 0, ea = maclist->ea; i < maclist->count; i++, ea++)
		printf("%s %s\n", cmd->name, wl_ether_etoa(ea));
	return 0;
}

static dbg_msg_t wl_map_msgs[] = {
	{1,	"Fronthaul-BSS"},
	{2,	"Backhaul-BSS"},
	{4,	"Backhaul-STA"},
	{32,	"Profile 1 Backhaul-STA Assoc Disallowed"},
	{64,	"Profile 2 Backhaul-STA Assoc Disallowed"},
	{128,	"Block Non-MAP STAs"},
	{0, ""}
};

static void
wl_map_print(uint32 map)
{
	int i;
	printf("0x%x:", map);
	for (i = 0; wl_map_msgs[i].value; i++)
		if (map & wl_map_msgs[i].value)
			printf("  %s", wl_map_msgs[i].string);
	printf("\n");
	return;

}

static int
wl_map(void *wl, cmd_t *cmd, char **argv)
{
	int ret;
	int map;

	if (!*++argv) {
		ret = wlu_iovar_getint(wl, cmd->name, &map);
		if (ret < 0)
			return ret;
		wl_map_print(map);
		return 0;
	}

	map = strtoul(*argv, NULL, 0);
	return wlu_iovar_setint(wl, cmd->name, map);
}

static int
wl_map_profile(void *wl, cmd_t *cmd, char **argv)
{
	int ret;
	int map_profile;

	if (!*++argv) {
		ret = wlu_iovar_getint(wl, cmd->name, &map_profile);
		if (ret < 0)
			return ret;
		printf("map profile %d\n", map_profile);
		return 0;
	}

	map_profile = strtoul(*argv, NULL, 0);
	return wlu_iovar_setint(wl, cmd->name, map_profile);
}

static int
wl_map_8021q_settings(void *wl, cmd_t *cmd, char **argv)
{
	int ret;
	int prim_vlan_id;

	if (!*++argv) {
		ret = wlu_iovar_getint(wl, cmd->name, &prim_vlan_id);
		if (ret < 0)
			return ret;
		printf("Primary VLAN ID %d\n", dtoh16(prim_vlan_id));
		return 0;
	}

	prim_vlan_id = htod16(strtoul(*argv, NULL, 0));
	return wlu_iovar_setint(wl, cmd->name, prim_vlan_id);
}

#ifdef WL_MF_MBSSID
static int
wl_beacon_len(void *wl, cmd_t *cmd, char **argv)
{
	int bcn_idx = 0, bcn_len, ret;
	void *ptr;

	if (*++argv != NULL) {
		bcn_idx = strtoul(*argv, NULL, 0);
	}

	ret = wlu_var_getbuf(wl, cmd->name, &bcn_idx, sizeof(int), &ptr);
	if (ret < 0) {
		return ret;
	}

	bcn_len = *((int *)ptr);
	printf("Length of beacon #%d: %d\n", bcn_idx, bcn_len);

	return 0;
}

static int
wl_pref_transmit_bss(void *wl, cmd_t *cmd, char **argv)
{
	int bcn_idx, bss_idx, ret, params[2];
	void *ptr = NULL;

	if (*++argv == NULL) {
		return BCME_USAGE_ERROR;
	}

	bcn_idx = strtoul(*argv, NULL, 0);

	if (*++argv == NULL) {
		ret = wlu_var_getbuf(wl, cmd->name, &bcn_idx, sizeof(int), &ptr);
		if (ret < 0) {
			return ret;
		}

		bss_idx = *((int *)ptr);
		printf("Pref transmit BSS for beacon #%d: %d\n", bcn_idx, bss_idx);
		return 0;
	}

	bss_idx = strtoul(*argv, NULL, 0);
	params[0] = bcn_idx;
	params[1] = bss_idx;
	ret = wlu_var_setbuf(wl, cmd->name, &params[0], 2*sizeof(int));
	if (ret < 0) {
		return ret;
	}

	return 0;
}
#endif /* WL_MF_MBSSID */
