/***********************************************************************
 *
 *  Copyright (c) 2018  Broadcom
 *  All Rights Reserved
 *
<:label-BRCM:2018:proprietary:standard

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
#include <string.h>
#include <stdio.h>
#include <time.h>

#include "wlssk.h"
#include "bcmnvram.h"
#include "wlsysutil.h"
#include "nvram_api.h"
#include "debug.h"

#define NVFLAG_APPLY_TO_VIF     0x00000001
#define MAX_DEF_TUPLES          8192
extern struct nvram_quadruple router_defaults[];

extern int act_wl_cnt;

static const struct nvrams defaults[] = {
#ifdef RDK_BUILD
	{ "ifname",     "", NVRAM_FLAG_PER_RADIO },
#endif
	{ "ure_disable",     "1", NVRAM_FLAG_NORMAL },
	{ "router_disable",  "0", NVRAM_FLAG_NORMAL },
	{ "hide_hnd_header", "y", NVRAM_FLAG_NORMAL },
#ifdef __CONFIG_VISUALIZATION__
	{ "wlVisualization", "1", NVRAM_FLAG_NORMAL }, /* enable wifi insight page */
#endif
	{ "bw",       "0xff", NVRAM_FLAG_PER_RADIO },
	{ "bw_cap",     "-1", NVRAM_FLAG_PER_RADIO },
#ifdef BUILD_HND_EAP
	{ "dtim",       "3",  NVRAM_FLAG_PER_RADIO },
#endif /* BUILD_HND_EAP */
#ifdef WLTEST
	{ "chanspec", "11",   NVRAM_FLAG_PER_RADIO },
#else
	{ "chanspec", "0",    NVRAM_FLAG_PER_RADIO },
#endif
	{ 0, 0, 0}
 };

static const struct nvrams unset_defaults[] = {
	{ "txbf_bfe_cap",           NULL,  NVRAM_FLAG_PER_RADIO},
	{ "txbf_bfr_cap",           NULL,  NVRAM_FLAG_PER_RADIO},
	{ "txbf_imp",               NULL,  NVRAM_FLAG_PER_RADIO},
	{ "mu_features",            NULL,  NVRAM_FLAG_PER_RADIO},
	{ "bw_switch_160",          NULL,  NVRAM_FLAG_PER_RADIO},

	/* These nvram are from router_defaults but not used during the first boot */
	{ "timer_interval",         NULL,  NVRAM_FLAG_NORMAL},
	{ "ntp_server",             NULL,  NVRAM_FLAG_NORMAL},
	{ "time_zone",              NULL,  NVRAM_FLAG_NORMAL},
	{ "log_level",              NULL,  NVRAM_FLAG_NORMAL},
	{ "upnp_enable",            NULL,  NVRAM_FLAG_NORMAL},
	{ "ezc_enable",             NULL,  NVRAM_FLAG_NORMAL},
	{ "ezc_version",            NULL,  NVRAM_FLAG_NORMAL},
	{ "is_default",             NULL,  NVRAM_FLAG_NORMAL},
	{ "is_modified",            NULL,  NVRAM_FLAG_NORMAL},
	{ "os_server",              NULL,  NVRAM_FLAG_NORMAL},
	{ "stats_server",           NULL,  NVRAM_FLAG_NORMAL},
	{ "console_loglevel",       NULL,  NVRAM_FLAG_NORMAL},
	{ "fw_disable",             NULL,  NVRAM_FLAG_NORMAL},
	{ "log_ipaddr",             NULL,  NVRAM_FLAG_NORMAL},
	{ "lan_hwnames",            NULL,  NVRAM_FLAG_NORMAL},
	{ "lan_hwaddr",             NULL,  NVRAM_FLAG_NORMAL},
	{ "lan_dhcp",               NULL,  NVRAM_FLAG_NORMAL},
	{ "lan_ipaddr",             NULL,  NVRAM_FLAG_NORMAL},
	{ "lan_netmask",            NULL,  NVRAM_FLAG_NORMAL},
	{ "lan_gateway",            NULL,  NVRAM_FLAG_NORMAL},
	{ "lan_proto",              NULL,  NVRAM_FLAG_NORMAL},
	{ "lan_wins",               NULL,  NVRAM_FLAG_NORMAL},
	{ "lan_domain",             NULL,  NVRAM_FLAG_NORMAL},
	{ "lan_lease",              NULL,  NVRAM_FLAG_NORMAL},
	{ "lan_stp",                NULL,  NVRAM_FLAG_NORMAL},
	{ "lan_route",              NULL,  NVRAM_FLAG_NORMAL},
	{ "lan1_hwnames",           NULL,  NVRAM_FLAG_NORMAL},
	{ "lan1_hwaddr",            NULL,  NVRAM_FLAG_NORMAL},
	{ "lan1_dhcp",              NULL,  NVRAM_FLAG_NORMAL},
	{ "lan1_ipaddr",            NULL,  NVRAM_FLAG_NORMAL},
	{ "lan1_netmask",           NULL,  NVRAM_FLAG_NORMAL},
	{ "lan1_gateway",           NULL,  NVRAM_FLAG_NORMAL},
	{ "lan1_proto",             NULL,  NVRAM_FLAG_NORMAL},
	{ "lan1_wins",              NULL,  NVRAM_FLAG_NORMAL},
	{ "lan1_domain",            NULL,  NVRAM_FLAG_NORMAL},
	{ "lan1_lease",             NULL,  NVRAM_FLAG_NORMAL},
	{ "lan1_stp",               NULL,  NVRAM_FLAG_NORMAL},
	{ "lan1_route",             NULL,  NVRAM_FLAG_NORMAL},
	{ "bond_lan",               NULL,  NVRAM_FLAG_NORMAL},
	{ "bond_lan_ifnames",       NULL,  NVRAM_FLAG_NORMAL},
	{ "wan_ifname",             NULL,  NVRAM_FLAG_NORMAL},
	{ "wan_ifnames",            NULL,  NVRAM_FLAG_NORMAL},
	{ "wan_hwname",             NULL,  NVRAM_FLAG_NORMAL},
	{ "wan_hwaddr",             NULL,  NVRAM_FLAG_NORMAL},
	{ "wan_proto",              NULL,  NVRAM_FLAG_NORMAL},
	{ "wan_ipaddr",             NULL,  NVRAM_FLAG_NORMAL},
	{ "wan_netmask",            NULL,  NVRAM_FLAG_NORMAL},
	{ "wan_gateway",            NULL,  NVRAM_FLAG_NORMAL},
	{ "wan_dns",                NULL,  NVRAM_FLAG_NORMAL},
	{ "wan_wins",               NULL,  NVRAM_FLAG_NORMAL},
	{ "wan_hostname",           NULL,  NVRAM_FLAG_NORMAL},
	{ "wan_domain",             NULL,  NVRAM_FLAG_NORMAL},
	{ "wan_lease",              NULL,  NVRAM_FLAG_NORMAL},
	{ "wan_pppoe_ifname",       NULL,  NVRAM_FLAG_NORMAL},
	{ "wan_pppoe_username",     NULL,  NVRAM_FLAG_NORMAL},
	{ "wan_pppoe_passwd",       NULL,  NVRAM_FLAG_NORMAL},
	{ "wan_pppoe_idletime",     NULL,  NVRAM_FLAG_NORMAL},
	{ "wan_pppoe_keepalive",    NULL,  NVRAM_FLAG_NORMAL},
	{ "wan_pppoe_demand",       NULL,  NVRAM_FLAG_NORMAL},
	{ "wan_pppoe_mru",          NULL,  NVRAM_FLAG_NORMAL},
	{ "wan_pppoe_mtu",          NULL,  NVRAM_FLAG_NORMAL},
	{ "wan_pppoe_service",      NULL,  NVRAM_FLAG_NORMAL},
	{ "wan_pppoe_ac",           NULL,  NVRAM_FLAG_NORMAL},
	{ "wan_desc",               NULL,  NVRAM_FLAG_NORMAL},
	{ "wan_route",              NULL,  NVRAM_FLAG_NORMAL},
	{ "wan_primary",            NULL,  NVRAM_FLAG_NORMAL},
	{ "wan_unit",               NULL,  NVRAM_FLAG_NORMAL},
	{ "wan_ifnames_bk",         NULL,  NVRAM_FLAG_NORMAL},
	{ "bond_wan",               NULL,  NVRAM_FLAG_NORMAL},
	{ "bond_wan_ifnames",       NULL,  NVRAM_FLAG_NORMAL},
	{ "filter_maclist",         NULL,  NVRAM_FLAG_NORMAL},
	{ "filter_macmode",         NULL,  NVRAM_FLAG_NORMAL},
	{ "filter_client0",         NULL,  NVRAM_FLAG_NORMAL},
	{ "nat_type",               NULL,  NVRAM_FLAG_NORMAL},
	{ "dmz_ipaddr",             NULL,  NVRAM_FLAG_NORMAL},
	{ "forward_port0",          NULL,  NVRAM_FLAG_NORMAL},
	{ "autofw_port0",           NULL,  NVRAM_FLAG_NORMAL},
	{ "dhcp_start",             NULL,  NVRAM_FLAG_NORMAL},
	{ "dhcp_end",               NULL,  NVRAM_FLAG_NORMAL},
	{ "dhcp1_start",            NULL,  NVRAM_FLAG_NORMAL},
	{ "dhcp1_end",              NULL,  NVRAM_FLAG_NORMAL},
	{ "dhcp_domain",            NULL,  NVRAM_FLAG_NORMAL},
	{ "dhcp_wins",              NULL,  NVRAM_FLAG_NORMAL},
	{ "http_username",          NULL,  NVRAM_FLAG_NORMAL},
	{ "http_passwd",            NULL,  NVRAM_FLAG_NORMAL},
	{ "http_wanport",           NULL,  NVRAM_FLAG_NORMAL},
	{ "http_lanport",           NULL,  NVRAM_FLAG_NORMAL},
	{ "hs2_debug_level",        NULL,  NVRAM_FLAG_NORMAL},
	{ "acsd_disable",           NULL,  NVRAM_FLAG_NORMAL},
	{ "lan1_wps_oob",           NULL,  NVRAM_FLAG_NORMAL},
	{ "lan1_wps_reg",           NULL,  NVRAM_FLAG_NORMAL},
	{ "emf_entry",              NULL,  NVRAM_FLAG_NORMAL},
	{ "emf_uffp_entry",         NULL,  NVRAM_FLAG_NORMAL},
	{ "emf_rtport_entry",       NULL,  NVRAM_FLAG_NORMAL},
	{ "emf_enable",             NULL,  NVRAM_FLAG_NORMAL},
	{ "lan_ipv6_mode",          NULL,  NVRAM_FLAG_NORMAL},
	{ "lan_ipv6_dns",           NULL,  NVRAM_FLAG_NORMAL},
	{ "lan_ipv6_6to4id",        NULL,  NVRAM_FLAG_NORMAL},
	{ "lan_ipv6_prefix",        NULL,  NVRAM_FLAG_NORMAL},
	{ "wan_ipv6_prefix",        NULL,  NVRAM_FLAG_NORMAL},
	{ "restore_defaults",       NULL,  NVRAM_FLAG_NORMAL},
	{ "igmp_enable",            NULL,  NVRAM_FLAG_NORMAL},
	{ "dpsta_ifnames",          NULL,  NVRAM_FLAG_NORMAL},
	{ "dpsta_policy",           NULL,  NVRAM_FLAG_NORMAL},
	{ "dpsta_lan_uif",          NULL,  NVRAM_FLAG_NORMAL},
	{ "iqos_debug_level",       NULL,  NVRAM_FLAG_NORMAL},
	{ "iqos_refresh_interval",  NULL,  NVRAM_FLAG_NORMAL},
	{ 0, 0, 0}
};

void set_nvram_defaults(void)
{
	unsigned char x, y;
	struct nvram_quadruple *t;
	const struct nvrams *n;
	const struct nvrams *unset;

	nvram_tuple_t *tuples = malloc(MAX_DEF_TUPLES * sizeof(nvram_tuple_t));
	char *str_pool = malloc(MAX_DEF_TUPLES * 64);
	int tuple_cnt = 0;
	int pool_offset = 0;

	if (!tuples || !str_pool) {
		ERROR("Failed to allocate memory for multi nvram set!");
		if (tuples) free(tuples);
		if (str_pool) free(str_pool);
		return;
	}

#define ADD_TUPLE(n, v) do { \
		if (tuple_cnt < MAX_DEF_TUPLES) { \
			tuples[tuple_cnt].name = (n); \
			tuples[tuple_cnt].value = (v); \
			tuple_cnt++; \
		} else { \
			ERROR("MAX_DEF_TUPLES (%d) exceeded in ADD_TUPLE!", MAX_DEF_TUPLES); \
		} \
	} while (0)

#define ADD_FMT_TUPLE(fmt, ifname, arg_name, v) do { \
		if (tuple_cnt < MAX_DEF_TUPLES && pool_offset + 64 <= MAX_DEF_TUPLES * 64) { \
			char *buf = str_pool + pool_offset; \
			snprintf(buf, 64, (fmt), (ifname), (arg_name)); \
			pool_offset += 64; \
			tuples[tuple_cnt].name = buf; \
			tuples[tuple_cnt].value = (v); \
			tuple_cnt++; \
		} else { \
			ERROR("MAX_DEF_TUPLES (%d) exceeded in ADD_FMT_TUPLE!", MAX_DEF_TUPLES); \
		} \
	} while (0)

	// assign default value for generic nvrams
	for (n = defaults; n->name != NULL; n++)
	{
		if (n->flag == NVRAM_FLAG_NORMAL)
		{
			ADD_TUPLE(n->name, n->value);
		}
	}
	for (t = router_defaults; t->name; t++)
	{
		if ((strstr(t->name, "wl_") == NULL))
		{
			/* Do not load "lan_ifname*", and "lan1_ifname*"
			 * These nvram(s) should be handled by special handler
			 */
			if ((strncmp(t->name, "lan_ifname", strlen("lan_ifname")) == 0) ||
			    (strncmp(t->name, "lan1_ifname", strlen("lan1_ifname")) == 0))
				continue;

			ADD_TUPLE(t->name, t->value);
		}
	}

	for (x = 0; x < act_wl_cnt; x++)
	{
		if (WLDPD_RADIO_PWRDN(x))
			continue;

		unsigned char numSSID = wlgetVirtIntfNo(x);
		for (y = 0; y < numSSID; y++)
		{
			// assigned default value for each interface's nvrams
			char ifname[IFNAME_LENGTH] = {0};
			int ssidSkiped = 0;
			int bssenabledSkiped = 0;
			if (y == 0)
				snprintf(ifname, sizeof(ifname), "wl%d", x);
			else
				snprintf(ifname, sizeof(ifname), "wl%d.%d", x, y);

			/* router_defaults are defined in the driver package
			 * (router/shared/defaults.c)
			 */
			for (t = router_defaults; t->name; t++)
			{
				//skip ssid
				if (!ssidSkiped && (strcmp(t->name, "wl_ssid") == 0))
				{
					ssidSkiped = 1;
					continue;
				}
				if (!bssenabledSkiped && (strcmp(t->name, "wl_bss_enabled") == 0))
				{
					bssenabledSkiped = 1;
					continue;
				}

				// Any nvram name has prefix "wl_" should be applied
				// to primary interfaces.
				if (y == 0 && (strstr(t->name, "wl_") != NULL))
				{
					ADD_FMT_TUPLE("%s_%s", ifname, &t->name[3], t->value);
				}
				// For virtual interfaces, only items has APPLY_TO_VIF flag
				// would be applied.
				else if (y != 0 && (t->flags & NVFLAG_APPLY_TO_VIF))
				{
					ADD_FMT_TUPLE("%s_%s", ifname, &t->name[3], t->value);
				}
			}

			/* Default values specifically defined in this file
			 * It may overwrite the defaults defined in driver package.
			 */
			for (n = defaults; n->name != NULL; n++)
			{
				int flag = n->flag;
				if (y == 0 && ((flag & NVRAM_FLAG_PER_RADIO) ||
					(flag & NVRAM_FLAG_PER_SSID)))
				{
					ADD_FMT_TUPLE("%s_%s", ifname, n->name, n->value);
				}
				if (y != 0 && (flag & NVRAM_FLAG_PER_SSID))
				{
					ADD_FMT_TUPLE("%s_%s", ifname, n->name, n->value);
				}
			}

			/* Remove old default values unused */
			for (unset = unset_defaults; unset->name != NULL; unset++)
			{
				// unset some historical nvrams no more needed
				int flag = unset->flag;
				if (y == 0 && ((flag & NVRAM_FLAG_PER_RADIO) ||
					(flag & NVRAM_FLAG_PER_SSID)))
				{
					ADD_FMT_TUPLE("%s_%s", ifname, unset->name, NULL);
				}
				if (y != 0 && (flag & NVRAM_FLAG_PER_SSID))
				{
					ADD_FMT_TUPLE("%s_%s", ifname, unset->name, NULL);
				}
			}
		}
	}

	/* Unset deprecated nvrams not belonging to radio or ssid */
	for (unset = unset_defaults; unset->name != NULL; unset++)
	{
		if (unset->flag == NVRAM_FLAG_NORMAL)
		{
			ADD_TUPLE(unset->name, NULL);
		}
	}

	if (tuple_cnt > 0) {
		int ret = nvram_set_multi(tuples, tuple_cnt);
		if (ret != 0) {
			ERROR("nvram_set_multi returned error (%d) for %d tuples",
					ret, tuple_cnt);
		}
	}

	free(tuples);
	free(str_pool);

	// commit all set/unset into configuration system.
	nvram_commit();

#ifdef RDK_BUILD
	{
	/* RDK_BUILD assume wl0 is on band 2G and wl1 on 5G
	 * it is assumed already so, thus no band support check
	 * here. If indeed wl0 is single band on 5G, need to use
	 * kernel nvram or environment variable "wl_unitlist" to
	 * switch radios to right order and meet the 2G/5G requirment.
	 */
#ifndef CMWIFI_DEFAULT_SETUP
	nvram_populate("/etc/wlan/nvram_default_radio.txt");
	nvram_populate("/etc/wlan/nvram_default_ap.txt");
	nvram_populate("/etc/wlan/apps_defaults.txt");
	nvram_populate("/etc/wlan/nvram_default_misc.txt");
#else
	bcmSystem("wifi_setup.sh restore_defaults");
#endif
	}
#endif /* RDK_BUILD */

#undef ADD_TUPLE
#undef ADD_FMT_TUPLE
}

void assign_wpa_psk(void)
{
	unsigned char x, y;
	char psk[64] = {0};

	for (x = 0; x < act_wl_cnt; x++)
	{
		if (WLDPD_RADIO_PWRDN(x))
			continue;

		unsigned char numSSID = wlgetVirtIntfNo(x);
		for (y = 0; y < numSSID; y++)
		{
			char nvName[64] = {0};

			if (y == 0)
				snprintf(nvName, sizeof(nvName), "wl%d_wpa_psk", x);
			else
				snprintf(nvName, sizeof(nvName), "wl%d.%d_wpa_psk", x, y);

			if (generate_random_psk(psk, sizeof(psk), DEFAULT_PSK_LENGTH) == 0)
			{
				nvram_set(nvName,  psk);
			}
			else
			{
				nvram_set(nvName, "1234567890");
			}
			memset(psk, 0, sizeof(psk));
		}
	}
	nvram_commit();
}
