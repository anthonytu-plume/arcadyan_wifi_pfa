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
#include <errno.h>
#include <sys/time.h>
#include <sys/types.h>
#include <sys/stat.h>
#include <unistd.h>
#include <time.h>

#include "wlssk.h"
#include "wlssk_ops.h"
#include "service.h"
#include "bcmnvram.h"
#include "wlsyscall.h"
#include "event.h"
#include "wlssk_common.h"

#include "wlsysutil.h"
#include "nvram_api.h"
#include "wlif_utils.h"

#ifdef BUILD_NEO_BDK
#include "debug.h"
#include "amxb_bus.h"
#include "bus_srv_common.h"
#else
#include "debug.h"
#if defined(BRCM_CMS_BUILD) || defined(BRCM_BDK_BUILD)
#include "cms.h"
#include "wlssk_cms.h"
extern void rutLan_addDynIntfToBridge(const char *intfName, const char *brIntfName);
extern void rutLan_deleteDynIntfFromBridge(const char *intfName, const char *brIntfName);
#endif
#endif /* BUILD_NEO_BDK */

extern int act_wl_cnt;

char vifslist[CMD_BUF_SIZE+1] = {0};

extern int wlssk_init_done;
extern int isBrReady;
extern void set_nvram_defaults(void);
extern void assign_wpa_psk(void);

#ifdef CONFIG_BDK_OPENWRT
#define OWA_SYNC_DONE_FILE      "/tmp/owa_sync_done"
#define WLSSK_READY_FILE        "/tmp/wlssk_ready_for_owa_sync"

/* OWA sync state - follows pattern of wlssk_init_done, wlevent_init_done */
int owa_sync_done = 0;
static int owa_sync_started = 0;

/* Flag to ignore restart requests from OWA sync - checked in cms.c.
 * Set when OWA sync starts, cleared after wlssk_init drains message queue.
 */
int owa_sync_ignore_restart = 0;

/**
 * On restore-to-default, re-sync UCI settings to nvram and re-apply to driver.
 *
 * wlconf_configure_defaults() clears and overwrites UCI-synced nvrams with
 * driver defaults. This function:
 * 1. Calls wlssk_set_restored() to set _default_restored_=1 so wlconf won't
 *    clear nvrams again on subsequent wlssk_op_reconf_interface() calls
 * 2. Triggers OWA to re-sync all UCI values to nvram
 * 3. Calls wlssk_op_reconf_interface() to apply nvram values to driver
 *
 * Must be called AFTER all initial wlconf_setup() calls complete.
 * Note: wlssk_set_restored() is called inside this function, so the caller's
 * wlssk_set_restored() becomes a no-op (already set).
 */
static void owa_full_resync_on_restore(void)
{
	char *restored = nvram_unf_get("_default_restored_");
	if (restored == NULL)
	{
		unsigned char i;

		/* Set _default_restored_ BEFORE OWA sync so if wlconf is called
		 * again, it won't run wlconf_configure_defaults() and clear nvrams.
		 */
		wlssk_set_restored();

		/* Trigger OWA to re-sync all UCI values to nvram.
		 * This overwrites wlconf's driver defaults with UCI settings.
		 */
		fprintf(stdout, "Restore-to-default: triggering OWA full re-sync...\n");
		bcmSystem("ubus call neutron.api.fse state '{\"originator\":\"wlssk\","
			"\"fsetype\":\"owa.action\",\"action\":\"full_resync\"}'");

		/* Re-configure interfaces to apply the new nvram values to driver.
		 * wlconf will read the OWA-synced nvrams and apply to driver.
		 */
		fprintf(stdout, "Re-configuring interfaces with UCI settings...\n");
		for (i = 0; i < act_wl_cnt; i++)
		{
			wlssk_op_reconf_interface(i);
		}
	}
	else
	{
		free(restored);
	}
}

/**
 * Non-blocking OWA sync initialization.
 * Called from main loop, similar to wlssk_init() and wlevent_init().
 *
 * This function:
 * 1. First call: sets up sync request (file + ubus notification)
 * 2. Subsequent calls: checks if OWA completed (sync_done file exists)
 * 3. Sets owa_sync_done=1 when complete
 *
 * Must be called AFTER set_nvram_defaults() and BEFORE wlssk_restart().
 */
void owa_sync_init(void)
{
	struct stat st;
	FILE *fd;

	if (owa_sync_done)
		return;

	/* Check if OWA completed sync */
	if (stat(OWA_SYNC_DONE_FILE, &st) == 0)
	{
		fprintf(stdout, "OWA sync complete\n");
		unlink(WLSSK_READY_FILE);
		owa_sync_done = 1;
		return;
	}

	/* First call - initialize sync request */
	if (!owa_sync_started)
	{
		fprintf(stdout, "Starting OWA UCI->MDM sync...\n");

		/* Clean up any stale files from previous run (e.g., if wlssk crashed) */
		unlink(OWA_SYNC_DONE_FILE);
		unlink(WLSSK_READY_FILE);

		/* Set flag so handleWlanChangedEvent knows to ignore restart from this sync */
		owa_sync_ignore_restart = 1;

		/* Create ready file so OWA can detect wlssk is waiting
		 * (even if OWA starts later)
		 */
		fd = fopen(WLSSK_READY_FILE, "w");
		if (fd) {
			fprintf(fd, "1");
			fclose(fd);
		}

		/* Send notification to OWA */
		bcmSystem("ubus call neutron.api.fse state '{\"originator\":\"wlssk\","
			"\"fsetype\":\"wlssk.status\",\"status\":\"prerestart\"}'");

		owa_sync_started = 1;
	}
}
#endif /* CONFIG_BDK_OPENWRT */

#ifdef RDK_BUILD
#define WIFI_SETUP_FEATURE_FILE "/tmp/wifi_setup_feature.txt"
int check_feature(char *feature, char *result)
{
	FILE * fp;
	char * line = NULL;
	size_t len = 0;
	ssize_t read = 0;
	int ret = 0;

	if (feature == NULL) {
		return ret;
	}

	fp = fopen(WIFI_SETUP_FEATURE_FILE, "r");
	if (fp) {
		while ((read = getline(&line, &len, fp)) != -1) {
			if (strncmp(line, feature, read-1) == 0) {
				ret = 1;
				break;
			}
		}
		fclose(fp);
		if (line)
			free(line);
	}

	if (ret == 0 && result) {
		char tmp[256] = {0};
		int length = snprintf(tmp, sizeof(tmp), "/proc/environment/%s", feature);
		if (length > 0 && length < (int)sizeof(tmp) && (fp = fopen(tmp, "r"))) {
			if ((fgets(tmp, sizeof(tmp), fp))&&(!strncmp(tmp, result, strlen(result))))
				ret = 1;
			fprintf(stderr, "%s:%d-feature:%s, tmp:%s\n", __FUNCTION__, __LINE__,
				feature, tmp);
			fclose(fp);
		}
	}
	return ret;
}
#endif /* RDK_BUILD */

void wlssk_init(void)
{
	char *restore = NULL;
	static int nvram_defaults_set = 0;

	/* return if default bridge doesn't exists (and up) */
	if (isBrReady == 0)
	{
		return;
	}

	/* Set nvram defaults if not already restored (factory reset or first-ever boot).
	 * Use static flag to prevent multiple calls while waiting for OWA sync.
	 * When _default_restored_ IS set we are booting with existing config
	 * (image upgrade path).  Run nvram_migrate() to move any NVRAM entries
	 * that were previously unmapped but now have mapped MDM parameters --
	 * this must happen before any nvram_get reads stale mapped defaults.
	 */
	if (!nvram_defaults_set)
	{
		restore = nvram_unf_get("_default_restored_");
		if (restore == NULL)
		{
			set_nvram_defaults();
#ifndef RDKB_ONE_WIFI
			assign_wpa_psk();
#endif
		}
		else
		{
			free(restore);
			nvram_migrate();
		}
		nvram_defaults_set = 1;
	}

#ifdef CONFIG_BDK_OPENWRT
	/*
	 * On OpenWrt, wait for OWA to sync UCI->MDM before restart.
	 * owa_sync_init() is non-blocking - returns immediately.
	 * We check owa_sync_done in main loop and call wlssk_init() again.
	 */
	if (!owa_sync_done)
	{
		owa_sync_init();
		return;  /* Wait for OWA sync, main loop will call us again */
	}
	fprintf(stdout, "OWA sync done, proceeding with wlssk_restart...\n");
#endif /* CONFIG_BDK_OPENWRT */

	setup_mbss_Mac_addr();

	crash_log_backup_init();

#if defined(BUILD_BCMSMESH) && defined(CONFIG_WLSSK_UBUS) && !defined(BUILD_SMARTMESH_FOR_PRPL)
	/*
	 * For BCMSMESH with netifd integration:
	 * Do NOT apply WiFi config on startup. Instead, wait for netifd to
	 * trigger configuration via bcmsmesh.sh -> ubus call wlssk.service restart.
	 * This avoids double configuration at boot (once by wlssk_init, once by netifd).
	 */
	DEBUG("BCMSMESH: skipping initial wlssk_restart, waiting for netifd trigger\n");
#else
	wlssk_restart(RESTART_ALL);
#endif
#ifdef BUILD_RDKWIFI
	/* Need to create /tmp/.brcm_wifi_ready file
	 * indicate to CcspWiFiAgent that wifi init is done.
	 */
#ifdef RDK_BUILD
	if (check_feature("halt_CcspWifiAgent", "1")) {
		fprintf(stderr, "%s:%d-halt_CcspWifiAgent is set, don't start wifi_agent\n",
			__FUNCTION__, __LINE__);
	} else
#endif
	{
		FILE *fd;
		if ((fd = fopen("/tmp/.brcm_wifi_ready", "w+")) != NULL) {
			fprintf(fd, "1");
			fclose(fd);
		}
	}
#endif /* BUILD_RDKWIFI */

	{
		FILE *fd;

		if ((fd = fopen("/tmp/wlssk_init_done", "w+")) != NULL)
		{
			fprintf(fd, "1");
			fclose(fd);
		}

#ifdef CONFIG_BDK_OPENWRT
		bcmSystem("ubus call neutron.api.fse state '{\"originator\":\"wlssk\","
				"\"fsetype\":\"wlssk.status\",\"status\":\"initdone\"}'");
#endif /* CONFIG_BDK_OPENWRT */
	}

	wlssk_init_done = 1;

#if defined(BUILD_NEO_BDK)
	/* Discard any restart requests queued during initial boot bringup */
	wlssk_bus_srv_cancel_pending_restart();
#endif

#ifdef CONFIG_BDK_OPENWRT
	/* Drain any queued restart requests from OWA sync while flag is still set.
	 * This consumes CMS_MSG_WLAN_CHANGED "Restart" messages which will be ignored
	 * because owa_sync_ignore_restart is still 1.
	 */
	if (owa_sync_ignore_restart)
	{
		wlssk_run_once(0);
		owa_sync_ignore_restart = 0;
	}
#endif /* CONFIG_BDK_OPENWRT */
}

void wlssk_cleanup(void)
{
	wlssk_stop_services();
	crash_log_backup_uninit();
}

#if ((defined(RDK_BUILD) || defined(CONFIG_BRCM_OPENWRT)) && \
	!defined(BUILD_BRCM_BASE_SHELL)) || defined(SUPPORT_DM_LEGACY98)
static void insert_into_ifnames(char *ifname, unsigned int index)
{
	char *current_ifnames;
	char nvname[NVNAME_SIZE];
	char ifnames[MAX_BUF_SIZE] = {0};

	if (index == 0)
		snprintf(nvname, NVNAME_SIZE, "lan_ifnames");
	else
		snprintf(nvname, NVNAME_SIZE, "lan%d_ifnames", index);

	current_ifnames = nvram_unf_get(nvname);
	if (current_ifnames)
	{
		snprintf(ifnames, MAX_BUF_SIZE, "%s %s ", current_ifnames, ifname);
		free(current_ifnames);
	}
	else
		snprintf(ifnames, MAX_BUF_SIZE, "%s ", ifname);

	nvram_set(nvname, ifnames);
}
#endif /* (RDK_BUILD && !BASESHELL) || SUPPORT_DM_LEGACY98 */

#ifdef BUILD_NEO_BDK
/*
 * In NEO BDK, wlssk's main event loop is the only place where UBUS/amxp
 * events get processed. When bridge_setup() blocks in checkIfnamesWithTimeout(),
 * the event loop is stalled. This helper drains pending bus events so that
 * queued notifications (e.g. SSID Status changes from tr181-wifi) still get
 * dispatched and can trigger sendWifiLayer2InterfaceEventMsg() to sysdir.
 */
static void process_pending_bus_events(void)
{
	amxb_bus_read();
}
#endif /* BUILD_NEO_BDK */

#ifdef BRCM_BDK_BUILD
// check all enabled virtual interfaces are updated to lan_ifnames.
static int checkIfnamesWithTimeout(int timeout)
{
	int index, i, match = 0;
	time_t enter_time = time(NULL);
	char target[MAX_BUF_SIZE] = {0};

	while (!match)
	{
		char *current_ifnames;
		char nvname[NVNAME_SIZE];
		char ifnames[MAX_BUF_SIZE] = {0};
		char *str, *token, *saveptr;
		time_t current_time = time(0);

		if (current_time - enter_time > timeout)
		{
			break;
		}

#ifdef BUILD_NEO_BDK
		process_pending_bus_events();
#endif /* BUILD_NEO_BDK */

		// refill target string.
		strncpy(target, vifslist, sizeof(target)-1);
		target[sizeof(target)-1] = '\0';

		// compose current interfaces in all bridges.
		for (index = 0; index < MAX_BR_NUM; index++)
		{
			if (index == 0)
				snprintf(nvname, NVNAME_SIZE, "lan_ifnames");
			else
				snprintf(nvname, NVNAME_SIZE, "lan%d_ifnames", index);

			current_ifnames = nvram_unf_get(nvname);
			if (current_ifnames)
			{
				size_t len = strlen(ifnames);

				if (len < MAX_BUF_SIZE)
					snprintf(ifnames + len, MAX_BUF_SIZE - len,
						"%s ", current_ifnames);
				free(current_ifnames);
			}
		}

		for (i = 0, str = target; ; i++, str = NULL)
		{
			token = strtok_r(str, " ", &saveptr);
			if (token == NULL)
			{
				DEBUG("Checking bridge ports takes %ld seconds.\n",
					current_time - enter_time);
				match = 1;
				break;
			}
			if (strstr(ifnames, token) == NULL)
			{
				break;
			}
		}
		if (!match)
			usleep(100000);
	}
	return match;
}
#endif /* BRCM_BDK_BUILD */

static void bridge_setup()
{
	char *temp = NULL;
	unsigned char idx;

	if ((temp = nvram_unf_get("lan_ifname")) == NULL)
	{
		/* default to br0 or br-lan */
		nvram_set("lan_ifname", DFT_LAN_BRNAME);
	}
	else
		free(temp);

	if ((temp = nvram_unf_get("lan_wps_oob")) == NULL)
	{
		nvram_set("lan_wps_oob", "disabled");
	}
	else
		free(temp);
#if ((defined(RDK_BUILD) || defined(CONFIG_BRCM_OPENWRT)) && \
	!defined(BUILD_BRCM_BASE_SHELL)) || defined(SUPPORT_DM_LEGACY98)
	for (idx = 0; idx < act_wl_cnt; idx++)
	{
		unsigned char subIdx = 0;
		char ifname[IFNAME_LENGTH] = {0};
		unsigned char NumOfVifs = wlgetVirtIntfNo(idx);
		for (subIdx = 0; subIdx < NumOfVifs; subIdx++)
		{
			if (subIdx == 0)
				snprintf(ifname, sizeof(ifname), "wl%d", idx);
			else
				snprintf(ifname, sizeof(ifname), "wl%d.%d", idx, subIdx);


			if (isInterfaceEnabled(ifname) &&
#if defined(CONFIG_BRCM_OPENWRT)
				isStaInterface(ifname) &&
#endif
				(TRUE))
			{
				char *bridgeName = NULL;

				get_bridge_by_ifname(ifname, &bridgeName);
				if (!bridgeName)  // assign to default bridge
				{
					bridgeName = DFT_LAN_BRNAME;
					insert_into_ifnames(ifname, 0);
				}
#if !defined(CONFIG_BRCM_OPENWRT) && !defined(BCA_CPEROUTER_RDK)
				rutLan_addDynIntfToBridge(ifname, bridgeName);
#endif
			}
		}
	}
#endif /* ((RDK_BUILD || CONFIG_BRCM_OPENWRT) && !BASESHELL) || SUPPORT_DM_LEGACY98 */

#ifdef BRCM_BDK_BUILD
	// check all enabled interfaces are updated to lan_ifnames.
	if (!checkIfnamesWithTimeout(WLSSK_CHECK_TIMEOUT))
		ERROR("check lan_ifnames timeout!");
#endif

	// set br_ifnames and lan_hwaddr
	for (idx = 0; idx < MAX_BR_NUM; idx++)
	{
		char lanifname[NVNAME_SIZE] = {0};
		char lanifnames[NVNAME_SIZE] = {0};
		char lanhwaddr[NVNAME_SIZE] = {0};
		char brifnames[NVNAME_SIZE] = {0};
		char hwaddr[NVNAME_SIZE] = {0};
		char *brName = NULL;
		char *ifnames = NULL;

		if (idx == 0)
		{
			snprintf(lanifname, NVNAME_SIZE, "lan_ifname");
			snprintf(lanifnames, NVNAME_SIZE, "lan_ifnames");
			snprintf(lanhwaddr, NVNAME_SIZE, "lan_hwaddr");
		}
		else
		{
			snprintf(lanifname, NVNAME_SIZE, "lan%d_ifname", idx);
			snprintf(lanifnames, NVNAME_SIZE, "lan%d_ifnames", idx);
			snprintf(lanhwaddr, NVNAME_SIZE, "lan%d_hwaddr", idx);
		}

		if ((brName = nvram_unf_get(lanifname)) != NULL)
		{
			if ((ifnames = nvram_unf_get(lanifnames)) != NULL)
			{
				if (strcmp(brName, DFT_SDN_BRNAME) == 0)
					snprintf(brifnames, NVNAME_SIZE, "br%d_ifnames", idx);
				else
					snprintf(brifnames, NVNAME_SIZE, "%s_ifnames", brName);

				nvram_set(brifnames, ifnames);
				free(ifnames);
			}

			if (*brName != 0)
			{
				if (getHwAddress(brName, hwaddr) == 0)
				{
					nvram_set(lanhwaddr, hwaddr);
				}
				else
				{
					ERROR("couldn't get hwaddr for %s!!", brName);
				}
			}

			free(brName);
		}
	}
}

#ifndef BUILD_BRCM_BASE_SHELL

void wlssk_hotplug_handler(char *ifname, char *action)
{
	char cmd[CMD_BUF_SIZE] = {0};
	char wdsap_ifname[IFNAME_LENGTH] = {0};
	char *br_ifname = NULL;
	bool psta_if, monitor_if, wds_if, dyn_if, add_event, remove_event;

	if ((ifname == NULL) || (action == NULL))
		return;

	if (!validate_ifname(ifname))
		return;

	psta_if = wl_wlif_is_psta(ifname);
	monitor_if = !strncmp(ifname, "radiotap", 8);
	wds_if = !strncmp(ifname, "wds", 3);
	dyn_if = wds_if || psta_if || monitor_if;
	add_event = !strcasecmp(action, "add");
	remove_event = !strcasecmp(action, "remove");

	if (!dyn_if) {
		wldpd_hotplug_handler(ifname, action);
		return;
	}

	/** Notice.
	 *  since get_bridge_by_ifname will calling nvram_get,
	 *  we should not use nvram_unf_get here
	 */
	if (wds_if) {
		if (!wl_wlif_wds_ap_ifname(ifname, wdsap_ifname)) {
			get_bridge_by_ifname(wdsap_ifname, &br_ifname);
		} else {
			/* Since wl_wlif_wds_ap_ifname() hasn't returned the
			 * parent interface this might be vlan interface crated on a
			 * dwds interface, don't add it to default bridge br0.
			 */
			return;
		}
	}

	if (!br_ifname) {
		br_ifname = nvram_get("lan_ifname");
		if (!br_ifname) {
			br_ifname = DFT_LAN_BRNAME;
		}
	}

	/* Validate br_ifname to prevent command injection */
	if (!validate_ifname(br_ifname))
		return;

	if (add_event)
	{
		snprintf(cmd, CMD_BUF_SIZE, "ifconfig %s up", ifname);
		bcmSystem(cmd);
		if (wds_if)
		{
#if defined(CONFIG_BRCM_OPENWRT) || defined(BCA_CPEROUTER_RDK) || defined(BUILD_NEO_BDK)
			snprintf(cmd, CMD_BUF_SIZE, "brctl addif %s %s", br_ifname, ifname);
			bcmSystem(cmd);
#else
			rutLan_addDynIntfToBridge(ifname, br_ifname);
#endif /* BUILD_NEO_BDK */
		}
#ifndef BUILD_NEO_BDK
		if (psta_if)
		{
			wlevent_send_dif_event(ifname, 0);
		}
#endif /* !BUILD_NEO_BDK */
	}

	if (remove_event)
	{
#if defined(CONFIG_BRCM_OPENWRT) || defined(BCA_CPEROUTER_RDK) || defined(BUILD_NEO_BDK)
		snprintf(cmd, CMD_BUF_SIZE, "brctl delif %s %s", br_ifname, ifname);
		bcmSystem(cmd);
#else
		rutLan_deleteDynIntfFromBridge(ifname, br_ifname);
#endif /* BUILD_NEO_BDK */
		snprintf(cmd, CMD_BUF_SIZE, "ifconfig %s down", ifname);
		bcmSystem(cmd);
#ifndef BUILD_NEO_BDK
		if (psta_if)
		{
			wlevent_send_dif_event(ifname, 1);
		}
#endif /* !BUILD_NEO_BDK */
	}
}
#endif  /* !BUILD_BRCM_BASE_SHELL */

void wlssk_restart(unsigned long targets)
{
	unsigned char i;
	char *dm_nvstr = NULL;
	int is_dm_sig_proc = FALSE;
	char *vifs = NULL;
	char nvname[NVNAME_SIZE] = {0};
#ifdef BCA_CPEROUTER_RDK
	char *restored = NULL;
#endif

	fprintf(stdout, "wlssk_restart entered...\n");
	nvram_set("_wlrestart_", "1");
	if (wlssk_init_done) {
		wldpd_pwrup();
	}
	wlssk_stop_services();
	log_reinit();

	/* let acs_ifnames list get rebuilt considering any mode or virtual interface changes */
	nvram_unset("acs_ifnames");
	// pre-setup
#ifndef BCA_CPEROUTER_RDK
	wldpd_preinit(NULL);
#endif

	memset(vifslist, 0, sizeof(vifslist));

	/*
	 * in case that debug_monitor handles a trap signal,
	 * don't configure wlan interfaces until tgz creation done during wlssk restart.
	 *
	 * bcm-wlan-driver.sh starts debug_monitor before load_modules to catch a trap signal.
	 *
	 * If debug_monitor is handling a trap signal,
	 * skip wlan interface configuration and debug_monitor restart.
	 *
	 */
	if (is_dm_process("debug_monitor")) {
		dm_nvstr = (char *)nvram_unf_get("debug_monitor_proc_status");
		if (dm_nvstr)
		{
			/*
			* debug_monitor_proc_status is set if debug_monitor handles a signal
			* with this, we can skip wlan configuration and debug_monitor restart.
			*/
			if ((dm_nvstr[0] == '1') && (dm_nvstr[1] == '\0'))
			{
				is_dm_sig_proc = TRUE;
				fprintf(stdout, "debug_monitor restart skip : "
					"it is handling dumps now.\n");
			}
			free(dm_nvstr);
			dm_nvstr = NULL;
		}
	} else {
		nvram_unset("debug_monitor_proc_status");
	}

	/* start before wlan configuration to catch dumps during the configuration */
	wlssk_op_start_debug_monitor();

#ifdef BCA_CPEROUTER_RDK
	restored = nvram_unf_get("_default_restored_");
	if (restored == NULL) {
		for (i = 0; !is_dm_sig_proc && i < act_wl_cnt; i++) {
			// first to setup all interfaces
			wlssk_op_setup_interface(i);
		}
	} else {
		free(restored);
		restored = NULL;
	}
#endif

	for (i = 0; !is_dm_sig_proc && i < act_wl_cnt; i++)
	{
#ifndef BCA_CPEROUTER_RDK
		/* this should not be needed when preinit run, this will be always true,
		 * acs_ifnames will be not populated right if preinit is not run
		 */
		if (WLDPD_RADIO_PWRDN(i))
		{
			fprintf(stdout, "DPD: Skip wl%d radio interface\n", i);
			continue;
		}
#endif
		/* wlssk_op_reconf_interface will call adapter_set_vifs, which will
		 * set nvram wlX_vifs based on MDM's enabled SSID list.
		 */
		wlssk_op_reconf_interface(i);

#ifdef BCA_CPEROUTER_RDK
		{
			struct stat file_stat;
			if ((stat("/tmp/system_reboot_requested", &file_stat) == 0)) {
				ERROR("wlconf requested reboot,quit && reboot!!!!! (%d)", errno);
				wlssk_set_restored();
				system("reboot");
				exit(0);
			}
		}
#endif
		/* Append enabled primary interfaces (e.g. wl0, wl1) to vifslist
		 * so checkIfnamesWithTimeout loops and waits for bridging to complete.
		 */
		char primary_ifname[IFNAME_LENGTH];
		snprintf(primary_ifname, sizeof(primary_ifname), "wl%d", i);
		if (isInterfaceEnabled(primary_ifname))
		{
			char *p;
			p = vifslist + strlen(vifslist);
			snprintf(p, sizeof(vifslist) - strlen(vifslist), "%s ", primary_ifname);
		}

		/* Update the global vifslist with this radio's vifs. */
		snprintf(nvname, sizeof(nvname), "wl%d_vifs", i);
		vifs = nvram_unf_get(nvname);
		if (vifs != NULL)
		{
			char *p;
			p = vifslist + strlen(vifslist);
			snprintf(p, sizeof(vifslist) - strlen(vifslist), "%s ", vifs);
			free(vifs);
			vifs = NULL;
		}
	}

#ifdef CONFIG_BDK_OPENWRT
	/* On restore-to-default, re-sync UCI settings and re-apply to driver.
	 * Must be called before wlssk_set_restored() to detect restore-to-default.
	 */
	owa_full_resync_on_restore();
#endif /* CONFIG_BDK_OPENWRT */

#ifndef RDK_BUILD
	/* The forceup operation has to be separated from wlssk_op_reconf_interface, because
	 * if one interfae is brought down, other interface which has been brought up
	 * may also be brought down, this is especially true for MLO links.
	 */
	for (i = 0; !is_dm_sig_proc && i < act_wl_cnt; i++)
	{
		wlssk_op_forceup_interface(i);
	}
#endif

	bridge_setup();
	wlssk_set_restored();

#ifdef RDK_BUILD
	bcmSystem("wifi_setup.sh");
	i = check_feature("launch_permanent_apps", NULL);
	fprintf(stderr, "%s:%d-wifi_setup.sh return:%d \n", __FUNCTION__, __LINE__, i);
	if (i == 1) {
#ifndef RDKB_ONE_WIFI
		if (check_feature("start_services", NULL) == 1) {
			fprintf(stderr, "run services after wifi_agent's configuration \n");
		} else {
			bcmSystem("wifi_setup.sh launch_permanent_apps");
		}
#else
	// for one wifi, always lanuch_permanents_apps first.
	bcmSystem("wifi_setup.sh launch_permanent_apps");
#endif
	} else
#endif /* RDK_BUILD */
	wlssk_start_services();

#ifndef BCA_CPEROUTER_RDK
	wldpd_postinit(NULL);
	nvram_unset("map_reonboard");
	nvram_unset("_wlrestart_");
#endif
	nvram_commit();
	{
		struct stat file_stat;
		if ((stat("/tmp/reboot_reason", &file_stat) == 0)) {
			fprintf(stdout, "REBOOT in progress due to:");
			bcmSystem("cat /tmp/reboot_reason");
		} else {
			fprintf(stdout, "--WLSSK RESTART DONE--\n");
		}
	}
#ifdef BCA_CPEROUTER_RDK
	fflush(stdout);
#endif
	fprintf(stdout, "wlssk_restart exited...\n");
}
