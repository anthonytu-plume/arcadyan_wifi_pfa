/***********************************************************************
 *
 *  Copyright (c) 2023 Broadcom
 *  All Rights Reserved
 *
 <:label-BRCM:2023:proprietary:standard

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
#include <ifaddrs.h>
#include <sys/time.h>
#include <sys/types.h>
#include <sys/stat.h>
#include <unistd.h>
#include <time.h>

#include "wlssk.h"
#include "service.h"
#include "debug.h"
#include "bcmnvram.h"
#include "wlsyscall.h"
#include "event.h"

#include "wlsysutil.h"
#include "nvram_api.h"
#include "wlif_utils.h"

#if defined(BRCM_CMS_BUILD) || defined(BRCM_BDK_BUILD)
#include "cms.h"
#include "cms_util.h"
#include "wlssk_cms.h"
#endif

/*
 * Defines and Macros
 */

/* DPD system modes */
#define WLDPD_MODE_OFF           0    /* DPD Off */
#define WLDPD_MODE_DPD           1    /* DPD On */
#define WLDPD_MODE_EDPD          2    /* Enhanced DPD On */
#define WLDPD_MODE_EDPD_MLO      3    /* Enhanced DPD On with MLO */
#define WLDPD_MODE_DSPS          4    /* DSPS */
#define WLDPD_MODE_MAX           5    /* Mode Delimiter */
#define WLDPD_MODE_INV           (-1) /* Invalid Mode */

/*
 * DPD radio modes:
 *  Acsd:      '0', '1', '2', '3', '4', '5', 'E'
 *  Operating: 'E', 'B'
 */
#define WLDPD_RADIO_MODE_ACS(m)  ('0'+(m))
#define WLDPD_RADIO_MODE_BIND    'B'   /* Powered up but disabled for config */
#define WLDPD_RADIO_MODE_INV     'E'   /* un-initialized */

#define WLDPD_SCRIPT_FILE        "/etc/init.d/wifi.sh"
#define GET_DPD_MODE 	0
#define GET_ACSD_MODE 	1
#define NOT_SET_ACSD 	0
#define ALSO_SET_ACSD 	1

#define WLDPD_RADIO_ACS_MODE_VALID(mode)  \
	(((mode) >= WLDPD_RADIO_MODE_ACS(0)) && ((mode) <= WLDPD_RADIO_MODE_ACS(9)))

//#define WLDPD_DBG

#ifdef WLDPD_DBG
#define WLDPD_LOG(fmt, args...)    fprintf(stderr, " WLDPD:" fmt, ##args)
#else
#define WLDPD_LOG(fmt, args...)    do {} while (0)
#endif
#ifndef RDK_BUILD
#define WLDPD_INFO(fmt, args...)   fprintf(stderr, " WLDPD:" fmt, ##args)
#else
#define WLDPD_INFO(fmt, args...)   do {} while (0)
#endif

#define WLDPD_ERROR(fmt, args...)  ERROR(" WLDPD: " fmt, ##args)

/*
 * External variables, functions from other files
 */
int act_wl_cnt = 0;

#ifdef CONFIG_HOSTAPD
/* For Radio HotPlug */
extern int start_hapd_wpasupp_per_radio(int radio_idx);
extern void stop_hapd_wpasupp_per_radio(int radio_idx);
#endif

#ifndef BCA_CPEROUTER_RDKWIFI
/* wlssk config */
extern void wlconf_setup(const unsigned char idx);
extern void adapter_setup(const unsigned char idx);
extern void wlconf_start(const unsigned char idx);
extern int adapter_up(const unsigned char idx);
#endif

/*
 * Gloabal variables
 */
int wldpdmode = -1;

static inline int wldpd_runsyscmd(char *cmd)
{
	WLDPD_LOG(" exec [%s]\n", cmd);
	return bcmSystem(cmd);
}

/*
 * Get dpd operating mode from DPD control script
 *
 * Called during wlssk_restart
 *
 * return WLDPD_MODE_XXX
 */
int wldpd_mode(void)
{
	char cmd[CMD_BUF_SIZE] = {0};
	char buf[CMD_BUF_SIZE] = {0};
	int mode = WLDPD_MODE_OFF;
	FILE *fp;

	if (wldpdmode < WLDPD_MODE_OFF) {
		snprintf(cmd, CMD_BUF_SIZE, "%s dsps mode | cut -d '|' -f1",
			WLDPD_SCRIPT_FILE);
		if ((fp = popen(cmd, "r")) != NULL) {
			if (fgets(buf, CMD_BUF_SIZE, fp) != NULL) {
				mode = atoi(buf);
			}
			pclose(fp);
		}
		wldpdmode = mode;
	}

	return wldpdmode;
}

/* Get DPD radio interface mode from nvram if exists */
static inline char wldpd_radio_mode(unsigned char idx, bool acsd)
{
	char nvname[NVNAME_SIZE];
	char *val;
	char mode = WLDPD_RADIO_MODE_INV;

	if (acsd) {
		snprintf(nvname, sizeof(nvname), "wl%d_dpd_acsd_mode", idx);
	} else {
		snprintf(nvname, sizeof(nvname), "wl%d_dpd_mode", idx);
	}
	val = nvram_get(nvname);
	if (val) {
		mode = val[0];
	}

	return mode;
}

/* Set DPD radio interface mode into nvram */
static inline void wldpd_radio_mode_set(unsigned char idx, char mode, bool acsd)
{
	char nvname[NVNAME_SIZE];
	char nvval[NVNAME_SIZE];

	snprintf(nvname, sizeof(nvname), "wl%d_dpd_mode", idx);
	snprintf(nvval, sizeof(nvval), "%c", mode);
	nvram_set(nvname, nvval);
	/* No need to be persistent, so no commit */
	if (acsd) {
		snprintf(nvname, sizeof(nvname), "wl%d_dpd_acsd_mode", idx);
		snprintf(nvval, sizeof(nvval), "%c", mode);
		nvram_set(nvname, nvval);
	}
	return;
}

/*
 * Function definitions
 */
/*
 * DPD read radio interface power configuration
 *
 * return 0: radio enabled for configuration
 *        1: radio disabled for configuration
 */
unsigned char wldpd_read_dpd(unsigned char idx)
{
	unsigned char dpd = 0;
	char nvname[NVNAME_SIZE];
	char *val;

	/* Either radio is powered down or powered up for bind only */
	/* Get power down configuration */
	snprintf(nvname, sizeof(nvname), "wl%d_dpd", idx);
	val = nvram_kget(nvname);
	if (val && (atoi(val) == 1)) {
		dpd = 1;
	}

	return dpd;
}

/*
 * DPD radio interface power configuration
 *
 * Called during wlssk_restart and hotplug handler
 *
 * return 0: radio enabled for configuration
 *        1: radio disabled for configuration
 */
unsigned char wldpd_radio_disabled(unsigned char idx)
{
	unsigned char disabled = 0;

	if (wldpd_mode() != WLDPD_MODE_DSPS) {
		disabled = wldpd_read_dpd(idx);
	}

	return disabled;
}

/*
 * DPD radio interface power down status
 *
 * Called during wlssk_restart and hotplug handler
 *
 * return 0: powered up
 *        1: powered down
 */
unsigned char wldpd_radio_pwrdn(unsigned char idx)
{
	unsigned char pwrdn = 0;

	if (wldpd_radio_disabled(idx) &&
		(wldpd_radio_mode(idx, GET_DPD_MODE) != WLDPD_RADIO_MODE_BIND)) {
		/* Configured to be power down and not in bind mode */
		pwrdn = 1;
	}

	return pwrdn;
}

/*
 * Check and wait for services to be ready
 * - currently check for acsd and hostapd
 *
 * Called during wlssk_restart
 *
 * return 1: services are up
 *        0: services are not up and wait timedout
 */
int wldpd_services_ready(unsigned char idx)
{
	char cmd[CMD_BUF_SIZE] = {0};
	char buf[CMD_BUF_SIZE] = {0};
	char *val;
	FILE *fp;
	int up = 0;
	unsigned char timeout = 0;
#define WLDPD_SERVICE_UP_TIMEOUT     100        /* 10 sec (100 x 100 msec) */

	/* Check if ACSD is ready for this interface */
	do {
		snprintf(cmd, CMD_BUF_SIZE, "acs_cli2 -i wl%d mode", idx);
		if ((fp = popen(cmd, "r")) != NULL) {
			if (fgets(buf, CMD_BUF_SIZE, fp) != NULL) {
				if (strstr(buf, "ERR") == NULL) {
					up = 1;
				}
			}
			pclose(fp);
		}

		if (up == 0) {
			usleep(100000);  /* 100 msec */
			timeout++;
		}
	} while ((up == 0) && (timeout < WLDPD_SERVICE_UP_TIMEOUT));

#if defined(CONFIG_HOSTAPD) && !defined(BCA_CPEROUTER_RDK)
	/* Check if hapd is enabled */
	/* for RDK BUILD, hostap has been killled as radio was bringdown */
	val = nvram_unf_get("hapd_enable");
	if (val != NULL) {
		if (strcmp(val, "0") != 0) {
			up = 0;
		}
		free(val);
	}

	/* If hapd is enabled, check if interface is up */
	while ((up == 0) && (timeout < WLDPD_SERVICE_UP_TIMEOUT)) {

		snprintf(cmd, sizeof(cmd), "hostapd_cli -i wl%d status | grep state",
				idx);
		if ((fp = popen(cmd, "r")) != NULL) {
			if (fgets(buf, CMD_BUF_SIZE, fp) != NULL) {
				if ((strstr(buf, "ENABLED") != NULL) ||
					strstr(buf, "DFS") != NULL) {
					up = 1;
				}
			}
			pclose(fp);
		}

		if (up == 0) {
			usleep(100000);  /* 100 msec */
			timeout++;
		}
	}
#endif  /* CONFIG_HOSTAPD */

	return up;
}

/*
 * DPD pre initialization
 * Initialize DPD variables dn_mask, dis_mask, acs_mode
 *
 * return None
 */
void wldpd_preinit(char* ifname)
{
#if defined(BUILD_BCM_WLAN_DPDCTL)
	char cmd[CMD_BUF_SIZE] = {0};
	int  dpd_mode;
	int  radio_nums = act_wl_cnt;
	int  rc, idx = WLDPD_ALL_RADIOS;

	dpd_mode = wldpd_mode();

	if (dpd_mode == WLDPD_MODE_DSPS) {
		/* Nothing todo in pre-init */
		return;
	}

#if defined(BRCM_WLAN_AUTODPD)
	/* If not set, enable dpdctl by default */
	if (!nvram_kget("wl_dpdctl_enable")) {
		snprintf(cmd, sizeof(cmd), "sh %s edpden 1", WLDPD_SCRIPT_FILE);
		if ((rc = wldpd_runsyscmd(cmd)) < 0) {
			WLDPD_ERROR("cmd<%s> failed with rc=%d", cmd, rc);
		}
	}
#endif /* BRCM_WLAN_AUTODPD */

	dpd_mode = wldpd_mode();

	if (ifname) {
		rc = sscanf(ifname, "wl%d", &idx);
		if (rc < 0) {
			WLDPD_ERROR("%s:%d- input Expect wlx, but failed to get idx\n",
				__FUNCTION__, __LINE__);
			return;
		}
	}

	if (idx == WLDPD_ALL_RADIOS) {
		/* handle all radio */
		idx = 0;
	} else  {
		/* only need to handle one radio */
		radio_nums = idx + 1;
	}

	WLDPD_LOG(" %s: dpd_mode = %d\n", __FUNCTION__, dpd_mode);

	/*
	 * Go through all interfaces and temporarily power up the interfaces that
	 * were configured to be powered down. They will be set in disabled mode
	 * and will be powered down during postinit
	 */
	for (; idx < radio_nums; idx++) {
		/* Initialize to invalid mode */
		wldpd_radio_mode_set(idx, WLDPD_RADIO_MODE_INV, NOT_SET_ACSD);

		if ((dpd_mode >= WLDPD_MODE_EDPD) && (wldpd_radio_pwrdn(idx) == 1)) {

			/* Power up and keep it in disabled mode */
			snprintf(cmd, sizeof(cmd), "sh %s edpdbind wl%d",
					WLDPD_SCRIPT_FILE, idx);
			if ((rc = wldpd_runsyscmd(cmd)) < 0) {
				WLDPD_ERROR("cmd<%s> failed with rc=%d", cmd, rc);
			}

			/* Power down and disabled for configuration (bind mode) */
			wldpd_radio_mode_set(idx, WLDPD_RADIO_MODE_BIND, NOT_SET_ACSD);
		}
	}
#endif /* BUILD_BCM_WLAN_DPDCTL */

	return;
}

/*
 * DPD post initialization
 * Power down all interfaces that were down in previous boot
 *
 * return None
 */
void wldpd_postinit(char* if_name)
{
#if defined(BUILD_BCM_WLAN_DPDCTL)
	char cmd[CMD_BUF_SIZE] = {0};
	char ifname[IFNAME_LENGTH] = {0};
	int  radio_nums = act_wl_cnt;
	int  rc, idx = WLDPD_ALL_RADIOS;
	int  dpd_mode = wldpd_mode();

	if (if_name) {
		rc = sscanf(if_name, "wl%d", &idx);
		if (rc < 0) {
			WLDPD_ERROR("%s:%d- input Expect wlx, but failed to get idx\n",
					__FUNCTION__, __LINE__);
			return;
		}
	}

	if (idx == WLDPD_ALL_RADIOS) {
		/* handle all radio */
		idx = 0;
	} else  {
		/* only need to handle one radio */
		radio_nums = idx + 1;
	}

	WLDPD_LOG(" %s\n", __FUNCTION__);

	if (dpd_mode == WLDPD_MODE_DSPS) {
		for (; idx < radio_nums; idx++) {
			if (wldpd_read_dpd(idx) == 1) {
				/* Make sure acsd and hsapd are ready before powering down */
				wldpd_services_ready(idx);

				snprintf(cmd, sizeof(cmd), "%s dsps power_down wl%d",
					WLDPD_SCRIPT_FILE, idx);
				if ((rc = wldpd_runsyscmd(cmd)) < 0) {
					WLDPD_ERROR("cmd<%s> failed with rc=%d", cmd, rc);
				}
			}
		}

		return;
	}

	if (dpd_mode == WLDPD_MODE_EDPD_MLO) {
		/* Bring up MLO (if not done before) */
		snprintf(cmd, sizeof(cmd), "sh %s edpdmloup wl%d", WLDPD_SCRIPT_FILE,
			idx);
		if ((rc = wldpd_runsyscmd(cmd)) < 0) {
			WLDPD_ERROR("cmd<%s> failed with rc=%d", cmd, rc);
		}
	}

	/*
	 * Go through all interfaces and power down the interfaces that were
	 * kept in disabled mode during pre-init
	 */
	for (; idx < radio_nums; idx++) {
		snprintf(ifname, sizeof(ifname), "wl%d", idx);
		if (wldpd_radio_mode(idx, GET_DPD_MODE) ==  WLDPD_RADIO_MODE_BIND) {
			/* Lets make sure acsd and hsapd are ready before powering down */
			wldpd_services_ready(idx);

			/* remove interface and set radio mode to operative mode */
			wldpd_hotplug_handler(ifname, "pwrdn");

			/* Power down the interface */
			snprintf(cmd, sizeof(cmd), "sh %s edpdunbind %s",
					WLDPD_SCRIPT_FILE, ifname);
			if ((rc = wldpd_runsyscmd(cmd)) < 0) {
				WLDPD_ERROR("cmd<%s> failed with rc=%d", cmd, rc);
			}
		}
#ifdef RDK_BUILD
		else {
			wldpd_hotplug_handler(ifname, "pwrup");
	}
#endif
	}
#endif /* BUILD_BCM_WLAN_DPDCTL */

	return;
}

/*
 * Process WLDPD hotplug event handler
 *
 * return 0: wldpd event and processed
 *       -1: error, not wldpd event
 */
int wldpd_hotplug_handler(char *ifname, char *action)
{
#if defined(BUILD_BCM_WLAN_DPDCTL)
	char cmd[CMD_BUF_SIZE] = {0};
	char buf[CMD_BUF_SIZE] = {0};
	bool pwrup_event;
	bool pwrdn_event;
	unsigned char radio_idx;
	int rc;
	int  dpd_mode = wldpd_mode();

	sscanf(ifname, "wl%d", &rc);
	radio_idx = rc;
	if (radio_idx >= act_wl_cnt) {
		WLDPD_ERROR("radio index %d >= active radio count %d\n",
				radio_idx, act_wl_cnt);
		return -1;
	}

	pwrdn_event = !strncasecmp(action, "pwrdn", strlen("pwrdn"));

	pwrup_event = !strncasecmp(action, "pwrup", strlen("pwrup"));
	WLDPD_LOG(" %s: %s %s\n", __FUNCTION__, ifname, action);
	if (pwrup_event) {
		char acs_mode;

		WLDPD_LOG(" %s: %s %s\n", __FUNCTION__, ifname, action);
#ifndef BCA_CPEROUTER_RDKWIFI

		wlconf_setup(radio_idx);

		adapter_setup(radio_idx);

		wlconf_start(radio_idx);

		adapter_up(radio_idx);
#endif /* BCA_CPEROUTER_RDKWIFI */
		/* Restore back acs mode for the interface */
		acs_mode = wldpd_radio_mode(radio_idx, GET_ACSD_MODE);
		if (WLDPD_RADIO_ACS_MODE_VALID(acs_mode)) {
			snprintf(cmd, sizeof(cmd), "acs_cli2 -i %s mode %c 2>/dev/null",
					ifname, acs_mode);
			if ((rc = wldpd_runsyscmd(cmd)) < 0) {
				WLDPD_ERROR("cmd<%s> failed with rc=%d", cmd, rc);
			}
			snprintf(cmd, sizeof(cmd), "acs_cli2 -i %s acs_restart 2>/dev/null",
					ifname);
			if ((rc = wldpd_runsyscmd(cmd)) < 0) {
				WLDPD_ERROR("cmd<%s> failed with rc=%d", cmd, rc);
			}
		} else {
			/* else need support from acsd to initialize an interface */
			WLDPD_ERROR("%s: invalid acs_mode %c", ifname, acs_mode);
		}

		/* Add radio interface from hostapd */
		if (dpd_mode == WLDPD_MODE_EDPD_MLO) {

			snprintf(cmd, sizeof(cmd), "hostapd_cli -i %s enable 2>/dev/null",
				ifname);
			if ((rc = wldpd_runsyscmd(cmd)) < 0) {
				WLDPD_ERROR("cmd<%s> failed with rc=%d", cmd, rc);
			}
#ifdef BCA_CPEROUTER_RDK
			/* if mlo is already up, hostapd_cli -i wlx enable will bringdown
			 * mlo for unknown reason, so need to forceup to bring it up.
			 */
			for (int i = 0; i < act_wl_cnt; i++) {
				snprintf(cmd, sizeof(cmd), "wlconf  wl%d forceup", i);
				wldpd_runsyscmd(cmd);
			}
#endif /* BCA_CPEROUTER_RDK */
			wldpd_services_ready(radio_idx);
		}

#if  defined(CONFIG_HOSTAPD) && !defined(BCA_CPEROUTER_RDKWIFI)
		else {
			if ((rc = start_hapd_wpasupp_per_radio(radio_idx)) != 0) {
				WLDPD_ERROR("start_hapd_radio<%d> failed with rc=%d",
					radio_idx, rc);
			}
		}
#endif /* !BCA_CPEROUTER_RDKWIFI && CONFIG_HOSTAPD */

		if (dpd_mode == WLDPD_MODE_EDPD_MLO) {
			snprintf(cmd, sizeof(cmd), "sh %s edpdmloup wl%d",
				WLDPD_SCRIPT_FILE, radio_idx);
			if ((rc = wldpd_runsyscmd(cmd)) < 0) {
				WLDPD_ERROR("cmd<%s> failed with rc=%d", cmd, rc);
			}
		}

		return 0;
	}

	if (pwrdn_event) {
		FILE *fp;

		WLDPD_LOG(" %s: %s %s\n", __FUNCTION__, ifname, action);

		if (dpd_mode == WLDPD_MODE_EDPD_MLO) {
			/* First down MLO if applicable */
			snprintf(cmd, sizeof(cmd), "sh %s edpdmlodn wl%d",
				WLDPD_SCRIPT_FILE, radio_idx);
			if ((rc = wldpd_runsyscmd(cmd)) < 0) {
				WLDPD_ERROR("cmd<%s> failed with rc=%d", cmd, rc);
			}
		}

		/*
		 * Store ACS mode, so it can be used later during power up
		 *
		 * Output of acs_cli2 mode
		 *   <mode#>: mode string or ERR: error reason
		 *   0: disabled
		 *   1: monitor
		 *   2: select
		 *   3: coex
		 *   4: 11h
		 *   5: fixchspec
		 *   ERR: xxxxx
		 */
		snprintf(cmd, CMD_BUF_SIZE, "acs_cli2 -i %s mode", ifname);
		if ((fp = popen(cmd, "r")) != NULL) {
			if (fgets(buf, CMD_BUF_SIZE, fp) != NULL) {
				wldpd_radio_mode_set(radio_idx, buf[0], ALSO_SET_ACSD);
			}
			pclose(fp);
		}

		/* Remove radio interface from ACS, network */
		snprintf(cmd, sizeof(cmd), "acs_cli2 -i %s mode 0 2>/dev/null", ifname);
		if ((rc = wldpd_runsyscmd(cmd)) < 0) {
			WLDPD_ERROR("cmd<%s> failed with rc=%d", cmd, rc);
		}

		/* down wlconf */
		snprintf(cmd, sizeof(cmd), "wlconf %s down 2>/dev/null", ifname);
		if ((rc = wldpd_runsyscmd(cmd)) < 0) {
			WLDPD_ERROR("cmd<%s> failed with rc=%d", cmd, rc);
		}

		{
			struct ifaddrs *ifaddr, *ifa;
			char *ifa_name;
			char wdsifname[IFNAME_LENGTH] = {0};

			if (getifaddrs(&ifaddr) == 0) {

				snprintf(wdsifname, sizeof(wdsifname), "wds%d", radio_idx);
				for (ifa = ifaddr; ifa != NULL; ifa = ifa->ifa_next) {
					if ((ifa->ifa_addr == NULL) ||
						(ifa->ifa_addr->sa_family != AF_PACKET)) {
						continue;
					}

					ifa_name = ifa->ifa_name;
					if ((strstr(ifa_name, ifname) != ifa_name) &&
						(strstr(ifa_name, wdsifname) != ifa_name)) {
						continue;
					}
					snprintf(cmd, sizeof(cmd),
						"wl -i %s hwa_rxpost_reclaim_en 1 2>/dev/null",
						ifa_name);
					if ((rc = wldpd_runsyscmd(cmd)) < 0) {
						WLDPD_ERROR("cmd<%s> failed with rc=%d", cmd, rc);
					}

					snprintf(cmd, sizeof(cmd), "ifconfig %s down 2>/dev/null",
						ifa_name);
					if ((rc = wldpd_runsyscmd(cmd)) < 0) {
						WLDPD_ERROR("cmd<%s> failed with rc=%d", cmd, rc);
					}

				}
				freeifaddrs(ifaddr);
			}
		}

#ifdef CONFIG_HOSTAPD
		/* Remove radio interface from hostapd */
		if (dpd_mode == WLDPD_MODE_EDPD_MLO) {
			snprintf(cmd, sizeof(cmd), "hostapd_cli -i %s disable 2>/dev/null",
				ifname);
			if ((rc = wldpd_runsyscmd(cmd)) < 0) {
				WLDPD_ERROR("cmd<%s> failed with rc=%d", cmd, rc);
			}
		}
#if !defined(BCA_CPEROUTER_RDKWIFI)
		else {
			stop_hapd_wpasupp_per_radio(radio_idx);
		}
#endif /* BCA_CPEROUTER_RDKWIFI */
#endif /* CONFIG_HOSTAPD */
		return 0;
	}
#endif /* BUILD_BCM_WLAN_DPDCTL */

	return -1;
}

/*
 * Check and wait for wlan driver to be ready
 *
 * return 0: ready
 *        other: not ready and wait timedout
 */
int wldpd_wldrv_ready(void)
{
#define INTERVAL     100000          /* 100 msec */
#define TIME_OUT     (300 * 1000000) /* 300 sec */

	int timeout = 0;

	/* always print this info to avoid making the caller look like hang in silent */
	WLDPD_INFO("%s: start\n", __FUNCTION__);
	while (timeout < TIME_OUT)
	{
		if (access("/tmp/.brcm_bcacpe_wifi", F_OK) == 0) /* exist */
		{
			WLDPD_INFO("%s: done\n", __FUNCTION__);
			return 0;
		}
		usleep(INTERVAL);
		timeout += INTERVAL;
	}

	WLDPD_ERROR("%s: time out!\n", __FUNCTION__);
	return -1;
}

void wldpd_pwrup(void)
{
#if defined(BUILD_BCM_WLAN_DPDCTL)
	char cmd[CMD_BUF_SIZE] = {0};
	int  radio_nums = act_wl_cnt;
	int  idx;
	int  dpd_mode = wldpd_mode();
	int  rc;

	if (dpd_mode == WLDPD_MODE_DSPS) {
		for (idx = 0; idx < radio_nums; idx++) {
			if (wldpd_read_dpd(idx) == 1) {
				snprintf(cmd, sizeof(cmd), "wlconf wl%d power_up", idx);
				if ((rc = wldpd_runsyscmd(cmd)) < 0) {
					WLDPD_ERROR("cmd<%s> failed with rc=%d", cmd, rc);
				}
				wldpd_services_ready(idx);
			}
		}
	}
#endif /* BUILD_BCM_WLAN_DPDCTL */
}

__attribute__ ((constructor)) void
_libwldpd_init(void)
{
	if (wldpd_wldrv_ready() != 0)
		return;

	act_wl_cnt = wlgetintfNo();
	act_wl_cnt += wlgetdummyintfNo();
}
