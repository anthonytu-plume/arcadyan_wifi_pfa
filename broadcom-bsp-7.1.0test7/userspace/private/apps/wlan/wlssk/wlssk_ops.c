/***********************************************************************
 *
 *  Copyright (c) 2024 Broadcom
 *  All Rights Reserved
 *
<:label-BRCM:2024:proprietary:standard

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
#include <unistd.h>
#include <stdlib.h>
#include <limits.h>
#include <stdio.h>
#include <stdbool.h>
#include <sys/stat.h>
#include <sys/ioctl.h>
#include <fcntl.h>
#include <shutils.h>
#include <errno.h>
#include <assert.h>

#include "wlssk.h"
#include "wlssk_ops.h"
#if defined(BRCM_CMS_BUILD) || defined(BRCM_BDK_BUILD)
#include "cms_msg_wifi.h"
#endif /* defined(BRCM_CMS_BUILD) || defined(BRCM_BDK_BUILD) */
#include "nvram_api.h"
#include "bcmnvram.h"
#include "debug.h"
#include "wlsysutil.h"
#include "genutil_validate.h"

#ifndef BUILD_NEO_BDK
/* Legacy CMS includes - not needed for NEO BDK */
#if defined(BRCM_CMS_BUILD) || defined(BRCM_BDK_BUILD)
#include "wlssk_cms.h"
#include "cms_retcodes.h"
#include "cms_lck.h"
#include "bget.h"
#define RUN_LOCK_TIMEOUT (15*1000)
#endif
#endif /* !BUILD_NEO_BDK */

#include "sysutil_fs.h"

/* Define system execution macro based on build type */
#ifdef BUILD_NEO_BDK
#define WLSSK_SYSTEM_CMD(cmd) bcmSystem(cmd)
#else
#define WLSSK_SYSTEM_CMD(cmd) WLSSK_SYSTEM_CMD(cmd)
#endif /* BUILD_NEO_BDK */

extern int act_wl_cnt;
extern void clientMode_BSS_downup();
extern int start_hapd_wpasupp();
extern void stop_hapd_wpasupp();

struct wlssk_opcode_func_mapping op_mapping_table[WLSSK_OP_MAX] = {
	[WLSSK_OP_STOP_DEBUG_MONITOR] = {
		.func = wlssk_op_stop_debug_monitor,
		.per_radio = false,
		.op_name = "stop_debug_monitor"
	},
	[WLSSK_OP_STOP_ECBD] = {
		.func = wlssk_op_stop_ecbd,
		.per_radio = false,
		.op_name = "stop_ecbd"
	},
	[WLSSK_OP_STOP_WSC] = {
		.func = wlssk_op_stop_wsc,
		.per_radio = false,
		.op_name = "stop_wsc"
	},
	[WLSSK_OP_STOP_HOSTAPD_WPASUPP] = {
		.func = wlssk_op_stop_hostapd_wpasupp,
		.per_radio = false,
		.op_name = "stop_hostapd_wpasupp"
	},
	[WLSSK_OP_STOP_NAS] = {
		.func = wlssk_op_stop_nas,
		.per_radio = false,
		.op_name = "stop_nas"
	},
	[WLSSK_OP_STOP_ACSD] = {
		.func = wlssk_op_stop_acsd,
		.per_radio = false,
		.op_name = "stop_acsd"
	},
	[WLSSK_OP_STOP_HSPOTAP] = {
		.func = wlssk_op_stop_hspotap,
		.per_radio = false,
		.op_name = "stop_hspotap"
	},
	[WLSSK_OP_STOP_BSD] = {
		.func = wlssk_op_stop_bsd,
		.per_radio = false,
		.op_name = "stop_bsd"
	},
	[WLSSK_OP_STOP_SSD] = {
		.func = wlssk_op_stop_ssd,
		.per_radio = false,
		.op_name = "stop_ssd"
	},
	[WLSSK_OP_STOP_TOAD] = {
		.func = wlssk_op_stop_toad,
		.per_radio = false,
		.op_name = "stop_toad"
	},
	[WLSSK_OP_STOP_VIS] = {
		.func = wlssk_op_stop_vis,
		.per_radio = false,
		.op_name = "stop_vis"
	},
	[WLSSK_OP_STOP_WBD_SLAVE] = {
		.func = wlssk_op_stop_wbd_slave,
		.per_radio = false,
		.op_name = "stop_wbd_slave"
	},
	[WLSSK_OP_STOP_WBD_MASTER] = {
		.func = wlssk_op_stop_wbd_master,
		.per_radio = false,
		.op_name = "stop_wbd_master"
	},
	[WLSSK_OP_STOP_AFCD] = {
		.func = wlssk_op_stop_afcd,
		.per_radio = false,
		.op_name = "stop_afcd"
	},
	[WLSSK_OP_STOP_QOSMGMTD] = {
		.func = wlssk_op_stop_qosmgmtd,
		.per_radio = false,
		.op_name = "stop_qosmgmtd"
	},
	[WLSSK_OP_STOP_APPEVENTD] = {
		.func = wlssk_op_stop_appeventd,
		.per_radio = false,
		.op_name = "stop_appeventd"
	},
	[WLSSK_OP_STOP_AIRIQ] = {
		.func = wlssk_op_stop_airiq,
		.per_radio = false,
		.op_name = "stop_airiq"
	},
	[WLSSK_OP_STOP_CEVENTD] = {
		.func = wlssk_op_stop_ceventd,
		.per_radio = false,
		.op_name = "stop_ceventd"
	},
	[WLSSK_OP_STOP_EAPD] = {
		.func = wlssk_op_stop_eapd,
		.per_radio = false,
		.op_name = "stop_eapd"
	},
	[WLSSK_OP_START_DEBUG_MONITOR] = {
		.func = wlssk_op_start_debug_monitor,
		.per_radio = false,
		.op_name = "start_debug_monitor"
	},
	[WLSSK_OP_RECONF_INTERFACE] = {
		.func = wlssk_op_reconf_interface,
		.per_radio = true,
		.op_name = "reconf_interface"
	},
	[WLSSK_OP_FORCEUP_INTERFACE] = {
		.func = wlssk_op_forceup_interface,
		.per_radio = true,
		.op_name = "forceup_interface"
	},
	[WLSSK_OP_START_EAPD] = {
		.func = wlssk_op_start_eapd,
		.per_radio = false,
		.op_name = "start_eapd"
	},
	[WLSSK_OP_START_CEVENTD] = {
		.func = wlssk_op_start_ceventd,
		.per_radio = false,
		.op_name = "start_ceventd"
	},
	[WLSSK_OP_START_NAS] = {
		.func = wlssk_op_start_nas,
		.per_radio = false,
		.op_name = "start_nas"
	},
	[WLSSK_OP_START_WSC] = {
		.func = wlssk_op_start_wsc,
		.per_radio = false,
		.op_name = "start_wsc"
	},
	[WLSSK_OP_START_BSD] = {
		.func = wlssk_op_start_bsd,
		.per_radio = false,
		.op_name = "start_bsd"
	},
	[WLSSK_OP_START_SSD] = {
		.func = wlssk_op_start_ssd,
		.per_radio = false,
		.op_name = "start_ssd"
	},
	[WLSSK_OP_START_TOAD] = {
		.func = wlssk_op_start_toad,
		.per_radio = false,
		.op_name = "start_toad"
	},
	[WLSSK_OP_START_ACSD] = {
		.func = wlssk_op_start_acsd,
		.per_radio = false,
		.op_name = "start_acsd"
	},
	[WLSSK_OP_RESTART_ACSD_PER_RADIO] = {
		.func = wlssk_op_restart_acsd2_per_radio,
		.per_radio = true,
		.op_name = "restart_acsd_per_radio"
	},
	[WLSSK_OP_START_VIS] = {
		.func = wlssk_op_start_vis,
		.per_radio = false,
		.op_name = "start_vis"
	},
	[WLSSK_OP_START_APPEVENTD] = {
		.func = wlssk_op_start_appeventd,
		.per_radio = false,
		.op_name = "start_appeventd"
	},
	[WLSSK_OP_START_AIRIQ] = {
		.func = wlssk_op_start_airiq,
		.per_radio = false,
		.op_name = "start_airiq"
	},
	[WLSSK_OP_START_WBD_SLAVE] = {
		.func = wlssk_op_start_wbd_slave,
		.per_radio = false,
		.op_name = "start_wbd_slave"
	},
	[WLSSK_OP_START_HOSTAPD_WPASUPP] = {
		.func = wlssk_op_start_hostapd_wpasupp,
		.per_radio = false,
		.op_name = "start_hostapd_wpasupp"
	},
	[WLSSK_OP_START_FIPS] = {
		.func = wlssk_op_start_fips,
		.per_radio = false,
		.op_name = "start_fips"
	},
	[WLSSK_OP_START_WBD_MASTER] = {
		.func = wlssk_op_start_wbd_master,
		.per_radio = false,
		.op_name = "start_wbd_master"
	},
	[WLSSK_OP_START_AFCD] = {
		.func = wlssk_op_start_afcd,
		.per_radio = false,
		.op_name = "start_afcd"
	},
	[WLSSK_OP_START_QOSMGMTD] = {
		.func = wlssk_op_start_qosmgmtd,
		.per_radio = false,
		.op_name = "start_qosmgmtd"
	},
	[WLSSK_OP_START_ECBD] = {
		.func = wlssk_op_start_ecbd,
		.per_radio = false,
		.op_name = "start_ecbd"
	},
	[WLSSK_OP_START_WLDATAELD] = {
		.func = wlssk_op_start_wldataeld,
		.per_radio = false,
		.op_name = "start_wldataeld"
	},
	[WLSSK_OP_START_HSPOTAP] = {
		.func = wlssk_op_start_hspotap,
		.per_radio = false,
		.op_name = "start_hspotap"
	},
};

static void intf_up(const char* ifname)
{
	char cmd[CMD_BUF_SIZE];
	char nvname[NVNAME_SIZE];
	char *radio = NULL;

	if (!ifname)
		return;

	/* give wlx.y_radio=1 for JIRA-32693 tr69 configure wifi issue
	 * EAPD and WBD would care about this nvram
	 */
	snprintf(nvname, NVNAME_SIZE, "%s_radio", ifname);
	if ((radio = nvram_unf_get(nvname)) == NULL)
		nvram_set(nvname, "1");
	else
		free(radio);

	snprintf(cmd, sizeof(cmd), "ifconfig %s up 2>/dev/null", ifname);
	bcmSystem(cmd);
}

static void intf_down(const char* ifname)
{
	char cmd[CMD_BUF_SIZE];
	char nvname[NVNAME_SIZE];

	if (!ifname)
		return;

	snprintf(cmd, sizeof(cmd), "ifconfig %s down 2>/dev/null", ifname);
	bcmSystem(cmd);

	snprintf(nvname, sizeof(nvname), "%s_ifname", ifname);

	if (strstr(ifname, ".")) //for virtual interfaces
	{
		/* if wlx.y is enabled, set wlx.y_ifname */
		if (isInterfaceEnabled(ifname))
		{
			nvram_set(nvname, ifname);
		}
		else /* if wlx.y is not enabled, unset wlx.y_ifname */
		{
			nvram_unset(nvname);
		}
	}
	else // always set for primary interface
	{
		nvram_set(nvname, ifname);
	}
}

int adapter_up(const unsigned char idx)
{
	char ifname[IFNAME_LENGTH] = {0};
	unsigned char NumOfVifs = wlgetVirtIntfNo(idx);
	unsigned char i, ret = FALSE;
	char cmd[CMD_BUF_SIZE];

	if (WLDPD_RADIO_DISABLED(idx))
		return ret;

	snprintf(ifname, sizeof(ifname), "wl%d", idx);
	if (!isAdapterEnabled(ifname)) // check radio is enabled
		return ret;

	for (i = 1; i < NumOfVifs; i++)
	{
		snprintf(ifname, sizeof(ifname), "wl%d.%d", idx, i);
		if (isInterfaceEnabled(ifname))
		{
			ret = TRUE;
			intf_up(ifname);
		}
	}

	snprintf(ifname, sizeof(ifname), "wl%d", idx);
	if (ret || isInterfaceEnabled(ifname)) // check ssid is enabled
	{
		ret = TRUE;
		intf_up(ifname);
	}

	snprintf(cmd, sizeof(cmd), "wlconf wl%d auxup", idx);
	bcmSystem(cmd);

	return ret;
}

static void adapter_down(const unsigned char idx)
{
	char ifname[IFNAME_LENGTH] = {0};
	char cmd[CMD_BUF_SIZE] = {0};
	unsigned char NumOfVifs = wlgetVirtIntfNo(idx);
	unsigned char i;

	/* before reset, aux driver down first */
	snprintf(cmd, CMD_BUF_SIZE, "wlconf wl%d auxdown", idx);
	bcmSystem(cmd);

	/* reset dongle */
	snprintf(cmd, CMD_BUF_SIZE, "wl -i wl%d reboot 2>/dev/null", idx);
	bcmSystem(cmd);

	for (i = 0; i < NumOfVifs; i++)
	{
		if (i)
			snprintf(ifname, sizeof(ifname), "wl%d.%d", idx, i);
		else
			snprintf(ifname, sizeof(ifname), "wl%d", idx);

		intf_down(ifname);
	}

#if !defined(BUILD_NEO_BDK) && (defined(BRCM_CMS_BUILD) || defined(BRCM_BDK_BUILD))
	cms_remove_all_associated_devices(idx);
#endif /* !BUILD_NEO_BDK */
}

void adapter_setup(const unsigned char idx)
{
	char cmd[CMD_BUF_SIZE] = {0};
	char ifname[IFNAME_LENGTH] = {0};
	char nvname[NVNAME_SIZE] = {0};
	unsigned char i, NumOfVifs = wlgetVirtIntfNo(idx);
	char *mac = NULL;

	for (i = 0; i < NumOfVifs; i++)
	{
		if (i)
			snprintf(ifname, IFNAME_LENGTH, "wl%d.%d", idx, i);
		else
			snprintf(ifname, IFNAME_LENGTH, "wl%d", idx);

		sprintf(nvname, "%s_hwaddr", ifname);
		mac = nvram_unf_get(nvname);
		if (mac && genutil_validateMacAddress(mac))
		{
			snprintf(cmd, sizeof(cmd), "ifconfig %s hw ether %s 2>/dev/null",
				ifname, mac);
			bcmSystem(cmd);
		}
		free(mac);
		mac = NULL;
	}
}

static void adapter_set_vifs(const unsigned char idx)
{
	char ifname[IFNAME_LENGTH] = {0};
	char nvname[NVNAME_SIZE] = {0};
	char vifs[CMD_BUF_SIZE] = {0};
	char *p = vifs;
	unsigned char i, NumOfVifs = wlgetVirtIntfNo(idx);

	// unset wl(i)_vifs
	snprintf(nvname, sizeof(nvname), "wl%d_vifs", idx);
	nvram_unset(nvname);

	for (i = 1; i < NumOfVifs; i++)
	{
		snprintf(ifname, IFNAME_LENGTH, "wl%d.%d", idx, i);

		// check vitual interface
		if (isInterfaceEnabled(ifname))
		{
			if (p == vifs)  // first added item
				p += sprintf(p, "%s", ifname);
			else
				p += sprintf(p, " %s", ifname);
		}
	}

	// set wl(idx)_vifs
	snprintf(nvname, sizeof(nvname), "wl%d_vifs", idx);
	nvram_set(nvname, vifs);
}

void wlconf_setup(const unsigned char idx)
{
	char cmd[CMD_BUF_SIZE];
	int ret = 0;
	struct stat file_stat;

	snprintf(cmd, sizeof(cmd), "wlconf wl%d down", idx);
	DEBUG("[WLCONF]%s\n", cmd);
	bcmSystem(cmd);

	/* wlconf operation needs wlX_vifs nvram to be set properly. */
	adapter_set_vifs(idx);

	snprintf(cmd, sizeof(cmd), "wlconf wl%d up", idx);
	DEBUG("[WLCONF]%s\n", cmd);
	ret = bcmSystem(cmd);
	if (ret != 0 && (stat("/tmp/system_reboot_requested", &file_stat) == 0)) {
		ERROR("wlconf requested system_reboot,quit wlssk!!!!! (%d)", errno);
		exit(0);
	}
}

void wlconf_fips()
{
	int index;
	char cmd[CMD_BUF_SIZE];
	struct stat file_stat;

	/* Cleanup any file created during previous runs */
	bcmSystem("rm -f /tmp/fips_test_ran");

	for (index = 0; index < act_wl_cnt; index++) {
		snprintf(cmd, sizeof(cmd), "wlconf wl%d fips", index);
		DEBUG("[WLCONF]%s\n", cmd);
		bcmSystem(cmd);
	}
	/* Presence of temp file indicates FIPS was setup */
	if (stat("/tmp/fips_test_ran", &file_stat) == 0) {
		/* Cleanup the fips setup */
		for (index = 0; index < act_wl_cnt; index++) {
			snprintf(cmd, sizeof(cmd), "wlconf wl%d fips_cleanup", index);
			DEBUG("[WLCONF]%s\n", cmd);
			bcmSystem(cmd);
		}
	}
}

void wlconf_start(const unsigned char idx)
{
	char cmd[CMD_BUF_SIZE];
	snprintf(cmd, sizeof(cmd), "wlconf wl%d start", idx);
	DEBUG("[WLCONF]%s\n", cmd);
	bcmSystem(cmd);
}

void wlconf_forceup(const unsigned char idx)
{
	char cmd[CMD_BUF_SIZE];
	snprintf(cmd, sizeof(cmd), "wlconf wl%d forceup", idx);
	DEBUG("[WLCONF]%s\n", cmd);
	bcmSystem(cmd);
}

#ifndef BUILD_NEO_BDK
/*
 * As reported in [JIRA BCAWLAN-237249], if a process receives a signal kill
 * or an unhandled signal and would exit while holding the semaphore for shared memory
 * mangement in bget.c, the internal data structure of bpool may be inconsistent.
 * Ideally, we want graceful restart of all processes. But to address this issue as a
 * partial fix, here we send out SIGKILL and SIGTERM to wifi apps after
 * acquried MDM clocks to make sure no other wifi processes is in the critical section
 * of bget operations. This is because wifi apps always grabs MDM clocks before proceeding
 * to acquire the bget semaphore via the nvram API.
 */

static void WLSSK_SYSTEM_CMD(const char *str)
{
#if defined(BRCM_CMS_BUILD) || defined(BRCM_BDK_BUILD)
	CmsRet ret;
	if ((ret = cmsLck_acquireAllZoneLocksWithBackoff(0, RUN_LOCK_TIMEOUT)) != CMSRET_SUCCESS)
	{
		cmsLog_error("could not get lock, ret=%d", ret);
		cmsLck_dumpInfo();
		return;
	}
	if (bget_lockSem() == -1)
	{
		perror("lock_and_kill: bget_lockSem failed!");
		cmsLck_releaseAllZoneLocks();
		return;
	}
#endif

	bcmSystem(str);

#if defined(BRCM_CMS_BUILD) || defined(BRCM_BDK_BUILD)
	if (bget_unlockSem() == -1)
	{
		perror("lock_and_kill: bget_unlockSem failed!");
	}
	cmsLck_releaseAllZoneLocks();
#endif
}
#endif /* !BUILD_NEO_BDK */

static bool detectApp(char *app)
{
	FILE *fp;
	char *bin_folder[] = {"/bin", "/usr/sbin", NULL};
	char temp[128];
	int index = -1;

	if (app == NULL) {
		return FALSE;
	}

	while (bin_folder[++index])
	{
		if (snprintf(temp, sizeof(temp), "%s/%s", bin_folder[index], app) >=
			(int)sizeof(temp)) {
			continue;  /* Path too long, skip */
		}
		fp = fopen(temp, "r");
		if (fp != NULL) {
			fclose(fp);
			return TRUE;
		}
	}
	return FALSE;
}

#ifdef BUILD_WLDATAELD
static int
stop_wldataeld(void)
{
	if (sysUtil_isFilePresent("/var/wldataeld_notify"))
	{
		WLSSK_SYSTEM_CMD("killall -q -9 wldataeld 2>/dev/null");
	}
	return 0;
}

static void start_wldataeld(void)
{
	char *wldataeldEnable = NULL;

	if (!detectApp("wldataeld"))
		return;

	wldataeldEnable = nvram_unf_get("wldataeld_enable");
	if (wldataeldEnable)
	{
		if (strcmp(wldataeldEnable, "1") == 0)
		{
			/* only launch wldataeld when no wldataeld process
			   by check wldataeld_notify.
			 */
			if (!sysUtil_isFilePresent("/var/wldataeld_notify"))
			{
				NOTICE("starting wldataeld...");
				bcmSystem("wldataeld -n &");
			}
		}
		else
		{
#ifdef BUILD_BAS2
			if (bcmSystem("pidof bas_wldataelm > /dev/null") != 0)
#endif /* BUILD_BAS2 */
			stop_wldataeld();
		}
		free(wldataeldEnable);
	}
	else
	{
	    //wldataeld_enable not set, set 0 for disable by default
		nvram_set("wldataeld_enable", "0");
#ifdef BUILD_BAS2
		if (bcmSystem("pidof bas_wldataelm > /dev/null") != 0)
#endif /* BUILD_BAS2 */
		stop_wldataeld();
	}
}
#endif /* BUILD_WLDATAELD */

#ifdef __CONFIG_AFCD__
#ifdef __CONFIG_GPSD__
static int start_gpsd(void)
{
	struct stat statbuf;
	int rc;
	int ret = 0;

	rc = stat("/sys/class/bcmgps", &statbuf);
	if (rc == 0 && S_ISDIR(statbuf.st_mode))
	{
		bcmSystem("gpsd.sh &");
		NOTICE("starting gpsd.sh...");
		ret = 0;
	}
	else
	{
		NOTICE("Not starting gpsd.sh because bcmgps driver is not initialized!");
		ret = -1;
	}
	return ret;
}

static int stop_gpsd(void)
{
	WLSSK_SYSTEM_CMD("killall -q -15 gpsd.sh 2>/dev/null ");
	return 0;
}

#endif /* __CONFIG_GPSD__ */
#endif /* __CONFIG_AFCD__ */

#define DEFAULT_CRASH_LOG_DIR  "/data"

void wlssk_op_start_debug_monitor()
{
	char monitor[16] = "debug_monitor";
	char cmd[CMD_BUF_SIZE];
	char *dir;
	char *nv_debug_monitor = NULL;
	bool is_dm_sig_inprogress = FALSE;
	int start = 1;
	bool dir_allocated = false;

	NOTICE("starting debug monitor...");
	nv_debug_monitor = nvram_unf_get("debug_monitor_proc_status");
	if (nv_debug_monitor)
	{
		if ((nv_debug_monitor[0] == '1') && (nv_debug_monitor[1] == '\0')) {
			is_dm_sig_inprogress = TRUE;
		}
		free(nv_debug_monitor);
		nv_debug_monitor = NULL;
	}

	if (is_dm_sig_inprogress)
	{
		bcmSystem("mkdir -p /tmp/dm");
		return;
	}

	crash_log_backup_reinit();

	/* Kill previous instance of monitor before invoking new one */
	snprintf(cmd, sizeof(cmd), "killall -q -9 %s 2>/dev/null", monitor);
	WLSSK_SYSTEM_CMD(cmd);

	bcmSystem("mkdir -p /tmp/dm");
	nv_debug_monitor = nvram_unf_get("debug_monitor_enable");
	if (nv_debug_monitor)
	{
		if ((nv_debug_monitor[0] == '0') && (nv_debug_monitor[1] == '\0'))
		{
			bcmSystem("rm -rf /tmp/dm");
			start = 0;
		}
		free(nv_debug_monitor);
	}

	/* all interface is disabled or debug_monitor is disabled */
	if (!start) return;

	dir = nvram_unf_get("crash_log_backup_dir");
	if (dir)
	{
		if (!genutil_validateFilePath(dir)) {
			NOTICE("invalid crash_log_backup_dir, using default");
			free(dir);
			dir = NULL;
		} else {
			dir_allocated = true;
		}
	}

	/* Use validated custom path or default path */
	if (!dir) {
		/* Use default path (either dir was NULL originally or validation failed) */
		nvram_set("crash_log_backup_dir", DEFAULT_CRASH_LOG_DIR);
		dir = DEFAULT_CRASH_LOG_DIR;
	}

	/* Create directory if it doesn't exist and run debug monitor */
	if (!is_crash_log_dir_exist(dir)) {
		snprintf(cmd, sizeof(cmd), "mkdir -p %s", dir);
		bcmSystem(cmd);
	}
	snprintf(cmd, sizeof(cmd), "%s %s", monitor, dir);

	/* Free allocated memory only if it came from nvram_unf_get */
	if (dir_allocated) {
		free(dir);
	}

	bcmSystem(cmd);
}

int wlssk_op_stop_debug_monitor(void)
{
	/* remove debug_monitor directory */
	bcmSystem("rm -rf /tmp/dm/*");
	/* Don't kill debug_monitor here */
	return 0;
}


/* For now reconf interfaces are for all available wlan radios. */
void wlssk_op_reconf_interface(unsigned int radio_index)
{
	wlssk_op_setup_interface(radio_index);
	wlssk_op_start_interface(radio_index);
}

void wlssk_op_setup_interface(unsigned int radio_index)
{
	adapter_down(radio_index);
	wlconf_setup(radio_index);
	adapter_setup(radio_index);
}
void wlssk_op_start_interface(unsigned int radio_index)
{
	wlconf_start(radio_index);
	adapter_up(radio_index);
}

void wlssk_op_forceup_interface(unsigned int radio_index)
{
	wlconf_forceup(radio_index);
}

void wlssk_op_start_fips()
{
	wlconf_fips();
}

void wlssk_op_stop_hostapd_wpasupp()
{
#ifdef CONFIG_HOSTAPD
	WLSSK_SYSTEM_CMD("killall wps_pbcd");
	stop_hapd_wpasupp();
#endif  /* CONFIG_HOSTAPD */
}

void wlssk_op_start_hostapd_wpasupp()
{
#ifdef CONFIG_HOSTAPD
	char *hapd = NULL;
	hapd = nvram_unf_get("hapd_enable");
	if (hapd != NULL)
	{
		if (strcmp(hapd, "0") != 0)
		{
			NOTICE("starting hostapd and wpa_supplicant...");
			start_hapd_wpasupp();
			bcmSystem("wps_pbcd");
		}
		free(hapd);
	}
#endif  /* CONFIG_HOSTAPD */
}

void wlssk_op_stop_eapd()
{
	WLSSK_SYSTEM_CMD("killall eapd 2>/dev/null");
}

void wlssk_op_start_eapd()
{
	NOTICE("starting eapd...");
	bcmSystem("eapd");
}

void wlssk_op_stop_ceventd()
{
	WLSSK_SYSTEM_CMD("killall ceventd 2>/dev/null");
}

void wlssk_op_start_ceventd()
{
	char *ceventdEnable = NULL;

	if (!detectApp("ceventd"))
		return;

	ceventdEnable = nvram_unf_get("ceventd_enable");
	if (ceventdEnable)
	{
		if (strcmp(ceventdEnable, "1") == 0)
		{
			NOTICE("starting ceventd...");
			bcmSystem("ceventd");
		}
		free(ceventdEnable);
	}
}

void wlssk_op_stop_nas()
{
	WLSSK_SYSTEM_CMD("killall -q -9 nas 2>/dev/null");
}

void wlssk_op_start_nas()
{
	char *nv_value;
#if defined(CONFIG_HOSTAPD)
	nv_value = nvram_unf_get("hapd_enable");
	if (nv_value)
	{
		if (strcmp(nv_value, "0") == 0) // hapd is disabled
		{
			NOTICE("starting nas...");
			bcmSystem("nas");
			clientMode_BSS_downup(); // Make nas client perform authorize correctly
		}
		free(nv_value);
	}
	else // hapd_enable is not defined
	{
		nvram_set("hapd_enable", "1");
	}
#else
	NOTICE("starting nas...");
	bcmSystem("nas");
	clientMode_BSS_downup(); // Make nas client perform authorize correctly
#endif /* CONFIG_HOSTAPD */
}

void wlssk_op_stop_wsc()
{
#ifdef SUPPORT_WSC
	WLSSK_SYSTEM_CMD("killall -q -9 wps_ap 2>/dev/null");
	WLSSK_SYSTEM_CMD("killall -q -9 wps_enr 2>/dev/null");
	WLSSK_SYSTEM_CMD("killall -q wps_monitor 2>/dev/null");
	clearSesLed();
#endif
}

void wlssk_op_start_wsc()
{
#ifdef SUPPORT_WSC
	NOTICE("starting wsc...");
	char *unit = NULL;
	long int num_unit;
	char nvname[NVNAME_SIZE] = {0};
	char ifnames[128] = {0};
	char *buf = NULL;
	int br;

	unit = nvram_unf_get("wl_unit");

	if (unit)
	{
		errno = 0;
		num_unit = strtol(unit, NULL, 10);
		if ((errno == ERANGE && (num_unit == LONG_MIN || num_unit == LONG_MAX)) ||
			(errno != 0 && num_unit == 0))
		{
			ERROR("Failed to convert %s to proper long int value!", unit);
			num_unit = 0;
		}

		if (num_unit < 0 || num_unit >= act_wl_cnt)
		{
			ERROR("num_unit is %ld which is illegal, reset it to 0", num_unit);
			num_unit = 0;
		}

		free(unit);
	}
	else
	{
		num_unit = 0;
	}
	snprintf(nvname, sizeof(nvname), "wl%d_wps_mode", (int)num_unit);
	buf = nvram_unf_get(nvname);
	if (buf)
	{
		nvram_set("wps_mode", buf);
		free(buf);
		buf = NULL;
	}

	memset(nvname, 0x0, sizeof(nvname));
	snprintf(nvname, sizeof(nvname), "wl%d_wps_config_state", (int)num_unit);
	buf = nvram_unf_get(nvname);
	if (buf)
	{
		nvram_set("wps_config_state", buf);
		free(buf);
		buf = NULL;
	}

	nvram_set("wl_wps_reg", "enabled");

	/* Since 5.22.76 release, WPS IR is changed to per Bridge. Previous IR enabled/disabled is
	 * Per Wlan Intf
	 */
	for (br = 0; br < MAX_BR_NUM; br++) {
		if (br == 0)
			snprintf(nvname, sizeof(nvname), "lan_ifnames");
		else
			snprintf(nvname, sizeof(nvname), "lan%d_ifnames", br);

		buf = nvram_unf_get(nvname);
		if (buf)
		{
			strncpy(ifnames, buf, sizeof(ifnames)-1);
			free(buf);
		}
		else
			continue;

		if (ifnames[0] == '\0')
			continue;
		if (br == 0)
			snprintf(nvname, sizeof(nvname), "lan_wps_reg");
		else
			snprintf(nvname, sizeof(nvname), "lan%d_wps_reg", br);

		nvram_set(nvname, "enabled");
	}

	buf = nvram_unf_get("wps_version2");
	if (buf == NULL)
		nvram_set("wps_version2", "enabled");
	else
		free(buf);

	buf = nvram_unf_get("wps_device_pin");
	if (buf)
	{
		if (strlen(buf) != 8)
			genWscPin();
		free(buf);
	}
	else
		genWscPin();

	buf = nvram_unf_get("wps_restart");
	if (buf)
	{
		if (strcmp(buf, "1") != 0)
			nvram_set("wps_proc_status", "0");
		free(buf);
	}
	else
		nvram_set("wps_proc_status", "0");

	nvram_set("wps_restart", "0");

#if defined(CONFIG_HOSTAPD) // run wps_monitor if no hostapd or it is disabled
	buf = nvram_unf_get("hapd_enable");
	if (buf)
	{
		if (strcmp(buf, "0") == 0)
			bcmSystem("wps_monitor&");
		free(buf);
	}
	else
		bcmSystem("wps_monitor&");
#else
	bcmSystem("wps_monitor&");
#endif

#endif /* SUPPORT_WSC */
}

void wlssk_op_stop_bsd()
{
	WLSSK_SYSTEM_CMD("killall -q -9 bsd");
}

void wlssk_op_start_bsd()
{
	NOTICE("starting bsd...");
	/* First to kill all bsd process if already start */
	/* workaround for impl51 bsd primary mode issue */
	WLSSK_SYSTEM_CMD("killall -q -9 bsd 2>/dev/null");
	bcmSystem("bsd&");
}

void wlssk_op_stop_ssd()
{
	/* Keep SIGTERM: ssd installs its own SIGTERM handler before its first nvram_get(),
	 * so it isn't affected by the NEOBDK uloop SIGTERM hijack below (JIRA SWBCACPE-76092)
	 */
	WLSSK_SYSTEM_CMD("killall -q -15 ssd");
}

void wlssk_op_start_ssd()
{
	char nvname[NVNAME_SIZE];
	char *ssd_enable;

	NOTICE("starting ssd...");
	/* First to kill all ssd process if already start */
	WLSSK_SYSTEM_CMD("killall -q -15 ssd 2>/dev/null");

	sprintf(nvname, "ssd_enable");
	ssd_enable = nvram_unf_get(nvname);
	if (ssd_enable)
	{
		if (!strcmp(ssd_enable, "1"))
		{
			bcmSystem("ssd&");
		}
		free(ssd_enable);
	}
}

void wlssk_op_stop_toad()
{
#ifdef __CONFIG_TOAD__
	/* SIGKILL: toad has no SIGTERM handler of its own, so on NEOBDK the first nvram_get()
	 * lets uloop claim SIGTERM and never service it, leaving SIGTERM a silent no-op
	 * (same defect as afcmd, JIRA SWBCACPE-76092)
	 */
	WLSSK_SYSTEM_CMD("killall -q -9 toad");
#endif
}

void wlssk_op_start_toad()
{
#ifdef __CONFIG_TOAD__
	char cmd[CMD_BUF_SIZE] = {0};
	char *nv_value = NULL;
	char toad_ifname[16];
	char *next;

	NOTICE("starting toad...");
	nv_value = nvram_unf_get("toad_ifnames");
	if (nv_value)
	{
		foreach(toad_ifname, nv_value, next) {
			if (!genutil_validateIfname(toad_ifname)) {
				ERROR("Invalid characters in toad_ifname: %s", toad_ifname);
				continue;
			}
			snprintf(cmd, CMD_BUF_SIZE, "toad -i %s", toad_ifname);
			bcmSystem(cmd);
		}
		free(nv_value);
	}
#endif /* __CONFIG_TOAD__ */
}

void wlssk_op_stop_acsd()
{
	WLSSK_SYSTEM_CMD("killall -q acsd2 2>/dev/null");
	WLSSK_SYSTEM_CMD("killall -q escand 2>/dev/null");
}

void wlssk_op_start_acsd()
{
	char ifname[IFNAME_LENGTH] = {0};
	unsigned char i = 0, enabled = 0;

	NOTICE("starting acsd...");
	for (i = 0; i < act_wl_cnt; i++)
	{
		unsigned char NumOfVifs, j = 0;

		if (WLDPD_RADIO_PWRDN(i))
			continue;

		NumOfVifs = wlgetVirtIntfNo(i);

		snprintf(ifname, IFNAME_LENGTH, "wl%d", i);
		if (isAdapterEnabled(ifname)) {
			if (isInterfaceEnabled(ifname)) {
				enabled = 1;
			} else {
				for (j = 1; j < NumOfVifs; j++)
				{
					snprintf(ifname, sizeof(ifname), "wl%d.%d", i, j);
					if (isInterfaceEnabled(ifname)) {
						enabled = 1;
						break;
					}
				}
			}
		}

		if (enabled)
			break;
	}

	if (!enabled)
		return;

#ifdef BUILD_HND_EAP
	// if escand exists, run it rather than acsd2
	if (detectApp("escand"))
		bcmSystem("escand");
#else
	if (detectApp("acsd2"))
		bcmSystem("acsd2");
#endif
}

void wlssk_op_restart_acsd2_per_radio(unsigned int radio_index)
{
	if (detectApp("acsd2"))
	{
		char cmdString[256] = {0};
		snprintf(cmdString, sizeof(cmdString), "acs_cli2 -i wl%d acs_restart", radio_index);
		bcmSystem(cmdString);
	}
}

void wlssk_op_stop_vis()
{
#ifdef __CONFIG_VISUALIZATION__
	WLSSK_SYSTEM_CMD("killall -q -9 vis-datacollector");
	WLSSK_SYSTEM_CMD("killall -q -9 vis-dcon");
#endif
}

void wlssk_op_start_vis()
{
#ifdef __CONFIG_VISUALIZATION__
	NOTICE("starting visualization apps...");
	bcmSystem("vis-dcon");
	bcmSystem("vis-datacollector");
#endif
}

void wlssk_op_stop_appeventd()
{
#ifdef __CONFIG_BCM_APPEVENTD__
	WLSSK_SYSTEM_CMD("killall -q -9 appeventd 2>/dev/null");
#endif
}

void wlssk_op_start_appeventd()
{
#ifdef __CONFIG_BCM_APPEVENTD__
	NOTICE("starting appeventd...");
	char *disable = NULL;

	disable = nvram_unf_get("appeventd_enable");

	/* Dont start appeventd, if nvram is explicitly set = 0 */
	if (disable)
	{
		if (strcmp(disable, "0") == 0)
		{
			free(disable);
			return;
		}
		free(disable);
	}

	bcmSystem("appeventd&");
#endif /* __CONFIG_BCM_APPEVENTD__ */
}

void wlssk_op_stop_airiq()
{
#ifdef WL_AIR_IQ
	char *nv_value = NULL;
	bool stop_fft_capture = FALSE;
	int index = 0;
	char temp[128];

	for (index = 0; index < act_wl_cnt; ++index) {
		snprintf(temp, 128, "wl%d_fft_capture", index);
		if ((nv_value = nvram_unf_get(temp)) != NULL) {
			if (!strcmp(nv_value, "1") || !strcmp(nv_value, "y")) {
				stop_fft_capture = TRUE;
			}
			free(nv_value);
		}
	}

	if (stop_fft_capture) {
		if (!detectApp("fft_capture")) {
			WLSSK_SYSTEM_CMD("killall -q fft_capture");
		}
	}
#endif /* WL_AIR_IQ */
}

void wlssk_op_start_airiq()
{
#ifdef WL_AIR_IQ
	NOTICE("starting fft_capture...");
	int index = 0;
	char temp[128];
	char *nv_value = NULL;

	// start fft_capture if enabled in nvram
	for (index = 0; index < act_wl_cnt; ++index) {
		snprintf(temp, 128, "wl%d_fft_capture", index);
		if ((nv_value = nvram_unf_get(temp)) != NULL) {
			if (!strcmp(nv_value, "1") || !strcmp(nv_value, "y")) {
				free(nv_value);
				snprintf(temp, 128, "wl%d_fft_capture_args", index);
				if ((nv_value = nvram_unf_get(temp)) != NULL) {
					char *p;
					for (p = nv_value; *p; p++) {
						if (!((*p >= 'a' && *p <= 'z') ||
						    (*p >= 'A' && *p <= 'Z') ||
						    (*p >= '0' && *p <= '9') ||
						    *p == ' ' || *p == '.' ||
						    *p == '-' || *p == '_'))
							break;
					}
					if (*p != '\0') {
						NOTICE("rejecting unsafe fft_capture_args");
					} else {
						snprintf(temp, 128,
							"fft_capture -i wl%d %s >/dev/null &",
							index, nv_value);
						bcmSystem(temp);
					}
					free(nv_value);
				}
			} else {
				free(nv_value);
			}
		}
	}
#endif /* WL_AIR_IQ */
}


void wlssk_op_stop_wbd_slave()
{
#ifdef __CONFIG_WBD__
	WLSSK_SYSTEM_CMD("killall wbd_slave 2>/dev/null");
#endif /* __CONFIG_WBD__ */
}

void wlssk_op_start_wbd_slave()
{
#ifdef __CONFIG_WBD__
	NOTICE("starting wbd_slave...");
	bcmSystem("wbd_slave");
#endif /* __CONFIG_WBD__ */
}

void wlssk_op_stop_wbd_master()
{
#ifdef __CONFIG_WBD__
	WLSSK_SYSTEM_CMD("killall wbd_master 2>/dev/null");
#endif /* __CONFIG_WBD__ */
}

void wlssk_op_start_wbd_master()
{
#ifdef __CONFIG_WBD__
	NOTICE("starting wbd_master...");
	bcmSystem("wbd_master");
#endif /* __CONFIG_WBD__ */
}

void wlssk_op_stop_afcd()
{
#ifdef __CONFIG_AFCD__
	WLSSK_SYSTEM_CMD("killall -q -15 locpold");
#ifdef __CONFIG_GPSD__
	stop_gpsd();
#endif
	/* SIGKILL: on NEOBDK, afcmd/afcd never call uloop_run(), so the SIGTERM/SIGCHLD handlers
	 * uloop installs on their first NVRAM/ubus call are never serviced and SIGTERM becomes
	 * a silent no-op. SIGKILL can't be caught/blocked, so it terminates them regardless
	 * (JIRA SWBCACPE-76092; afcd's case not yet confirmed live on a 6GHz-active unit)
	 */
	WLSSK_SYSTEM_CMD("killall -q -9 afcmd");
	WLSSK_SYSTEM_CMD("killall -q -9 afcd");
#endif /* __CONFIG_AFCD__ */
}

void wlssk_op_start_afcd()
{
#ifdef __CONFIG_AFCD__
	NOTICE("starting afc related daemons...");
	bcmSystem("afcd");
	bcmSystem("afcmd");
#ifdef __CONFIG_GPSD__
	start_gpsd();
#endif
	bcmSystem("locpold");
#endif /* __CONFIG_AFCD__ */
}

void wlssk_op_stop_qosmgmtd()
{
#ifdef __CONFIG_QOSMGMT__
	WLSSK_SYSTEM_CMD("killall -q -15 qosmgmtd");
#endif
}

void wlssk_op_start_qosmgmtd()
{
#ifdef __CONFIG_QOSMGMT__
	NOTICE("starting qosmgmtd...");
	bcmSystem("qosmgmtd");
#endif
}

void wlssk_op_stop_wldataeld()
{
#if BUILD_WLDATAELD
	stop_wldataeld();
#endif
}

void wlssk_op_start_wldataeld()
{
#if BUILD_WLDATAELD
	NOTICE("starting wldataeld...");
	start_wldataeld();
#endif
}

void wlssk_op_stop_hspotap()
{
#if defined(HSPOT_SUPPORT)
	WLSSK_SYSTEM_CMD("killall -q -15 hspotap");
#endif
}

void wlssk_op_start_hspotap()
{
#if defined(HSPOT_SUPPORT)
	NOTICE("starting hspotap...");
	bcmSystem("hspotap&");
#endif
}

void wlssk_op_stop_ecbd()
{
	WLSSK_SYSTEM_CMD("killall ecbd 2>/dev/null");
}

void wlssk_op_start_ecbd()
{
	NOTICE("starting ecbd...");
	nvram_set("ecbd_enable", "1");
	bcmSystem("ecbd&");
}

const char *wlssk_op_to_string(WLSSK_OP_CODE opcode)
{
	if (opcode <= 0 || opcode >= WLSSK_OP_MAX || op_mapping_table[opcode].op_name == NULL)
	{
		return "invalid_op";
	}
	return op_mapping_table[opcode].op_name;
}

#if defined(BRCM_CMS_BUILD) || defined(BRCM_BDK_BUILD)
/**
 * Operation execution engine - executes operations from an operation list
 */
void wlssk_op_list_execute(const struct wlssk_op_list *oplist)
{
	unsigned int i;
	const struct wlssk_opcode_func_mapping *m;
	unsigned int limit;

	if (oplist == NULL)
	{
		return;
	}

	limit = (oplist->len > WLSSK_OP_LIST_MAX) ? WLSSK_OP_LIST_MAX : oplist->len;

	for (i = 0; i < limit; i++)
	{
		if (oplist->oplist[i].opcode == 0 || oplist->oplist[i].opcode >= WLSSK_OP_MAX)
		{
			NOTICE("%s: invalid opcode %d, skipping", __FUNCTION__,
				oplist->oplist[i].opcode);
			continue;
		}
		m = &op_mapping_table[oplist->oplist[i].opcode];
		if (m->func == NULL)
		{
			NOTICE("%s: NULL func for opcode %s (%d), skipping", __FUNCTION__,
				wlssk_op_to_string(oplist->oplist[i].opcode),
				oplist->oplist[i].opcode);
			continue;
		}
		if (m->per_radio == true)
		{
			unsigned int radio_index;
			void (*func_ptr)(unsigned int) = m->func;
			for (radio_index = 0; radio_index < act_wl_cnt; radio_index++)
			{
				if (oplist->oplist[i].bitmap_radios & (1 << radio_index))
				{
					NOTICE("%s: %s for radio %d", __FUNCTION__,
						wlssk_op_to_string(oplist->oplist[i].opcode),
						radio_index);
					func_ptr(radio_index);
				}
			}
		}
		else
		{
			NOTICE("%s: %s", __FUNCTION__,
					wlssk_op_to_string(oplist->oplist[i].opcode));
			void (*func_ptr)() = m->func;
			func_ptr();
		}
	}
}

void wlssk_op_list_merge(struct wlssk_op_list *context, const struct wlssk_op_list *oplist)
{
	/* We need to merge the ExeOps since they are for the same radio index. */
	unsigned int i, j, k;
	struct wlssk_op_list target = {0};
	unsigned int context_len, oplist_len;

	if (context == NULL || oplist == NULL)
	{
		return;
	}

	context_len = (context->len > WLSSK_OP_LIST_MAX) ? WLSSK_OP_LIST_MAX : context->len;
	oplist_len = (oplist->len > WLSSK_OP_LIST_MAX) ? WLSSK_OP_LIST_MAX : oplist->len;

	i = j = k = 0;
	while (i < context_len && j < oplist_len && k < WLSSK_OP_LIST_MAX)
	{
		if (context->oplist[i].opcode < oplist->oplist[j].opcode)
		{
			target.oplist[k++] = context->oplist[i++];
		}
		else if (context->oplist[i].opcode == oplist->oplist[j].opcode)
		{
			target.oplist[k].opcode = oplist->oplist[j].opcode;
			target.oplist[k].bitmap_radios = oplist->oplist[j].bitmap_radios |
				context->oplist[i].bitmap_radios;
			k++;
			i++;
			j++;
		}
		else
		{
			target.oplist[k++] = oplist->oplist[j++];
		}
	}

	/* Either of the below while will be executed, if one oplist is longer than the other. */
	while (i < context_len && k < WLSSK_OP_LIST_MAX)
	{
		target.oplist[k++] = context->oplist[i++];
	}

	while (j < oplist_len && k < WLSSK_OP_LIST_MAX)
	{
		target.oplist[k++] = oplist->oplist[j++];
	}

	/* Update the context data with target. */
	target.len = k;
	*context = target;
}

void wlssk_op_list_dump(const struct wlssk_op_list *oplist)
{
	int i;
	unsigned int limit;

	if (oplist == NULL)
	{
		return;
	}

	limit = (oplist->len > WLSSK_OP_LIST_MAX) ? WLSSK_OP_LIST_MAX : oplist->len;

	for (i = 0; i < limit; i++)
	{
		printf("\toplist[%d]=%s, bitmap_radios=0x%x\n", i,
				wlssk_op_to_string(oplist->oplist[i].opcode),
				oplist->oplist[i].bitmap_radios);
	}
}

UBOOL8 wlssk_op_list_validate(const struct wlssk_op_list *oplist)
{
	unsigned int idx;

	if (oplist == NULL)
	{
		return FALSE;
	}

	if (oplist->len > WLSSK_OP_LIST_MAX)
	{
		cmsLog_error("Invalid oplist len %u (max %d)", oplist->len, WLSSK_OP_LIST_MAX);
		return FALSE;
	}

	for (idx = 0; idx < oplist->len; idx++)
	{
		if (oplist->oplist[idx].opcode == 0 || oplist->oplist[idx].opcode >= WLSSK_OP_MAX)
		{
			cmsLog_error("Invalid opcode %d at index %u, rejecting message",
				oplist->oplist[idx].opcode, idx);
			return FALSE;
		}
	}

	return TRUE;
}
#endif /* defined(BRCM_CMS_BUILD) || defined(BRCM_BDK_BUILD) */
