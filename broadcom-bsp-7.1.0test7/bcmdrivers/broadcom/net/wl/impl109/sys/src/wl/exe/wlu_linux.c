/*
 * Linux port of wl command line utility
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
 * $Id: wlu_linux.c 865150 2025-12-08 21:42:38Z $
 */
#include <stdio.h>
#include <stdlib.h>
#include <unistd.h>
#include <ctype.h>
#include <string.h>
#include <errno.h>
#include <sys/types.h>
#include <sys/socket.h>
#include <sys/stat.h>
#include <arpa/inet.h>
#include <sys/ioctl.h>
#include <net/if.h>
#include <ethernet.h>
#include <bcmip.h>

#ifndef TARGETENV_android
#include <linux/types.h>
#endif /* TARGETENV_android */

#include <linux/sockios.h>
#include <linux/ethtool.h>
#include <signal.h>
#include <typedefs.h>
#include <wlioctl.h>
#include <bcmutils.h>
#include <sys/wait.h>
#include <netdb.h>
#include <netinet/in.h>
#include "wlu.h"
#include "wlu_common.h"
#include <bcmcdc.h>
#include "wlu_remote.h"
#include "wlu_client_shared.h"
#include "wlu_pipe.h"
#ifdef NL80211
#include "wlu_nl80211.h"
#endif /* NL80211 */
#include <miniopt.h>
#include <dirent.h>

#define INTERACTIVE_NUM_ARGS		150
#define INTERACTIVE_MAX_INPUT_LENGTH	8192
#define NO_ERROR			0
#define RWL_WIFI_JOIN_DELAY		5
#ifdef BCA_CPEROUTER
#define WL_FIND_NUM_OF_PASS		1
#else
#define WL_FIND_NUM_OF_PASS		2
#endif

/* Function prototypes */
static bool wl_interface_is_main(struct ifreq *ifr);
static bool wl_interface_is_matching_band(struct ifreq *ifr, uint target_band);
static void wl_display_interface_separation(char *ifname);
static const char*wl_interface_band_string(char *ifname);
static int wl_per_interface(int argc, char **argv, char *ifname);
static int wl_all_interfaces(int argc, char **argv, bool only_primary);
static cmd_t *wl_find_cmd(char* name);
static int do_interactive(struct ifreq *ifr);
static int wl_do_cmd(struct ifreq *ifr, char **argv);
int process_args(struct ifreq* ifr, char **argv, char *ifname);
int wl_get(void *wl, int cmd, void *buf, int len);

extern int g_child_pid;
extern bool find_main;
extern uint find_band;

/* RemoteWL declarations */
int remote_type = NO_REMOTE;
int rwl_os_type = LINUX_OS;
static bool rwl_dut_autodetect = TRUE;
static bool debug = FALSE;
static bool standalone = FALSE;
extern char *g_rwl_buf_mac;
extern char* g_rwl_device_name_serial;
extern int g_rwl_device_baud;
unsigned short g_rwl_servport;
char *g_rwl_servIP = NULL;
unsigned short defined_debug = DEBUG_ERR | DEBUG_INFO;
static uint interactive_flag = 0;
extern char g_rem_ifname[IFNAMSIZ];
extern int rwl_check_port_number(char *s, int len);

#ifdef NL80211
static void
syserr(char *s)
{
	UNUSED_PARAMETER(s);
}

static int wl_driver_nl80211(void *wl, wl_ioctl_t *ioc)
{
	struct wl_netlink_info wl_nli;
	struct ifreq *ifr = (struct ifreq *)wl;
	int ret = 0;

	wl_nli.ifidx = if_nametoindex(ifr->ifr_name);
	if (!wl_nli.ifidx) {
		fprintf(stderr, "invalid device %s\n", ifr->ifr_name);
		return BCME_IOCTL_ERROR;
	}

	if (wlnl_sock_connect(&wl_nli) < 0) {
		fprintf(stderr, "%s: ", wlu_av0);
		perror("socket");
		exit(errno);
	}

	ret = wlnl_do_vndr_cmd(&wl_nli, ioc);
	wlnl_sock_disconnect(&wl_nli);
	return ret;
}
#else
static void
syserr(char *s)
{
	fprintf(stderr, "%s: ", wlu_av0);
	perror(s);
	exit(errno);
}

static int wl_driver_nl80211(void *wl, wl_ioctl_t *ioc)
{
	UNUSED_PARAMETER(wl);
	UNUSED_PARAMETER(ioc);
	return BCME_IOCTL_ERROR;
}
#endif /* NL80211 */

static int wl_driver_ioctl(void *wl, wl_ioctl_t *ioc)
{
	struct ifreq *ifr = (struct ifreq *) wl;
	int ret;
	int s;

	/* open socket to kernel */
	if ((s = socket(AF_INET, SOCK_DGRAM, 0)) < 0)
		syserr("socket");

	/* do it */
	ifr->ifr_data = (caddr_t)ioc;
	ret = ioctl(s, SIOCDEVPRIVATE, ifr);

	/* cleanup */
	close(s);
	return ret;
}

static int (*g_driver_io)(void *wl, wl_ioctl_t *ioc) = wl_driver_ioctl;
int
wl_ioctl(void *wl, int cmd, void *buf, int len, bool set)
{
	wl_ioctl_t ioc;
	int ret;

	/* do it */
	ioc.cmd = cmd;
	ioc.buf = buf;
	ioc.len = len;
	ioc.set = set;

	ret = g_driver_io(wl, &ioc);
	if ((cmd == WLC_GET_MAGIC) && (ret < 0)) {
		if (g_driver_io == wl_driver_ioctl) {
			/* try using nl80211 testmode interface */
			ret = wl_driver_nl80211(wl, &ioc);
			if (ret >= 0) {
				g_driver_io = wl_driver_nl80211;
				goto exit;
			}
		}
	} else if (ret < 0) {
		ret = BCME_IOCTL_ERROR;
	}

exit:
	return ret;
}

static int
wl_get_dev_type(struct ifreq *ifr)
{
	int s;
	int ret;
	struct ethtool_drvinfo info;

	/* open socket to kernel */
	if ((s = socket(AF_INET, SOCK_DGRAM, 0)) < 0) {
		syserr("socket");
	}

	/* get device type */
	memset(&info, 0, sizeof(info));
	info.cmd = ETHTOOL_GDRVINFO;
	ifr->ifr_data = (caddr_t)&info;

	if ((ret = ioctl(s, SIOCETHTOOL, ifr)) < 0) {
		/* print a good diagnostic if not superuser */
		if (errno == EPERM) {
			syserr("wl_get_dev_type");
		}
	}

	close(s);
	ifr->ifr_data = NULL;
	return ret;
}

static int
wl_find(struct ifreq *ifr_final)
{
	int ret = BCME_OK;
	struct ifreq ifr;
	struct dirent **namelist;
	int n, i, pass;
	char file[64];

	ifr_final->ifr_name[0] = '\0';

	/* Using two passes : for first pass, we check that found interface has
	 * file /sys/class/net/%s/wireless that exists, so to exclude quickly
	 * non-wireless interfaces
	 * If first pass find no results, then query each interfaces,
	 * for systems that might not set this file.
	 * For BCA router, we only rely on the first pass.
	 */
	for (pass = 0; (pass < WL_FIND_NUM_OF_PASS) && (ifr_final->ifr_name[0] == '\0'); pass++) {
		n = scandir("/sys/class/net", &namelist, NULL, alphasort);
		if (n >= 0) {
			for (i = 0; i < n; i++) {
				strlcpy(ifr.ifr_name, namelist[i]->d_name, sizeof(ifr.ifr_name));
				snprintf(file, sizeof(file), "/sys/class/net/%s/wireless",
					ifr.ifr_name);

				if ((!pass && access(file, F_OK)) ||
					!strncmp(ifr.ifr_name, "wds", strlen("wds"))) {
					/* ignore non wireless interface during first pass
					* or wds interface
					*/
					free(namelist[i]);
					continue;
				}

				if ((ifr_final->ifr_name[0] == '\0') &&
					(wl_get_dev_type(&ifr) >= 0) &&
					!wl_check((void *)&ifr) &&
					(!find_main || wl_interface_is_main(&ifr)) &&
					wl_interface_is_matching_band(&ifr, find_band)) {
					strlcpy(ifr_final->ifr_name, namelist[i]->d_name,
						sizeof(ifr_final->ifr_name));
				}
				free(namelist[i]);
			}
			free(namelist);
		}
	}

	return ret;
}

static int
ioctl_queryinformation_fe(void *wl, int cmd, void* input_buf, uint32 *input_len)
{
	int error = NO_ERROR;

	if (remote_type == NO_REMOTE) {
		error = wl_ioctl(wl, cmd, input_buf, *input_len, FALSE);
	} else {
		error = rwl_queryinformation_fe(wl, cmd, input_buf,
		              input_len, 0, REMOTE_GET_IOCTL);

	}
	return error;
}

static int
ioctl_setinformation_fe(void *wl, int cmd, void* buf, uint32 *input_len)
{
	int error = 0;

	if (remote_type == NO_REMOTE) {
		error = wl_ioctl(wl,  cmd, buf, *input_len, TRUE);
	} else {
		error = rwl_setinformation_fe(wl, cmd, buf,
			input_len, 0, REMOTE_SET_IOCTL);
	}

	return error;
}

int
wl_get(void *wl, int cmd, void *buf, int len)
{
	int error = 0;
	uint32 input_len = len;

	error = (int)ioctl_queryinformation_fe(wl, cmd, buf, &input_len);

	if (error == BCME_SERIAL_PORT_ERR)
		return BCME_SERIAL_PORT_ERR;
	else if (error == BCME_NODEVICE)
		return BCME_NODEVICE;
	else if (error != 0)
		return BCME_IOCTL_ERROR;

	return 0;
}

int
wl_set(void *wl, int cmd, void *buf, int len)
{
	int error = 0;
	uint32 input_len = len;

	error = (int)ioctl_setinformation_fe(wl, cmd, buf, &input_len);

	if (error == BCME_SERIAL_PORT_ERR)
		return BCME_SERIAL_PORT_ERR;
	else if (error == BCME_NODEVICE)
		return BCME_NODEVICE;
	else if (error != 0)
		return BCME_IOCTL_ERROR;

	return 0;
}

#if defined(WLMSO)
int wl_os_type_get_rwl()
{
	return rwl_os_type;
}

void wl_os_type_set_rwl(int os_type)
{
	rwl_os_type = os_type;
}

int wl_ir_init_rwl(void **irh)
{
	switch (rwl_get_remote_type()) {
	case NO_REMOTE:
	case REMOTE_WIFI: {
		struct ifreq *ifr;
		ifr = (struct ifreq *)CALLOC(sizeof(*ifr));
		if (ifr != NULL) {
			wl_find(ifr);
		}
		*irh = ifr;
	}
		break;
	default:
		break;
	}

	return 0;
}

void wl_close_rwl(int remote_type, void *irh)
{
	switch (remote_type) {
	case NO_REMOTE:
	case REMOTE_WIFI:
		free(irh);
		break;
	default:
		break;
	}
}

#define LINUX_NUM_ARGS  16

static int
buf_to_args(char *tmp, char *new_args[])
{
	char line[INTERACTIVE_MAX_INPUT_LENGTH];
	char *token;
	int argc = 0;

	if (strlen(tmp) >= INTERACTIVE_MAX_INPUT_LENGTH) {
		printf("wl:error: Input string too long; must be < %d bytes\n",
		       INTERACTIVE_MAX_INPUT_LENGTH);
		return 0;
	}

	strcpy(line, tmp);
	while  (argc < (LINUX_NUM_ARGS - 1) &&
		(token = strtok(argc ? NULL : line, " \t")) != NULL) {
		new_args[argc] = malloc(strlen(token)+1);
		strlcpy(new_args[argc], token, strlen(token)+1);
		argc++;
	}
	new_args[argc] = NULL;
	if (argc == (LINUX_NUM_ARGS - 1) && (token = strtok(NULL, " \t")) != NULL) {
		printf("wl:error: too many args; argc must be < %d\n",
		       (LINUX_NUM_ARGS - 1));
		argc = LINUX_NUM_ARGS;
	}
	return argc;
}

int
wl_lib(char *input_str)
{
	char *ifname = NULL;
	char *tmp_argv[LINUX_NUM_ARGS];
	char **argv = tmp_argv;
	int argc;
	int ret = BCME_OK;
	char **p = argv;
	bool draw_line = FALSE;
	unsigned int count = 0;

	/* buf_to_args return 0 if no args or string too long
	 * or return NDIS_NUM_ARGS if too many args
	 */
	if (((argc = buf_to_args(input_str, argv)) == 0) || (argc == LINUX_NUM_ARGS)) {
		printf("wl:error: can't convert input string\n");
		return -1;
	}
#else /* WLMSO */
/* Main client function */
int
main(int argc, char **argv)
{
	char *ifname = NULL;
	int ret = BCME_OK;
	char **p = argv;
	bool draw_line = FALSE;
	unsigned int count = 0;
#endif /* WLMSO */

	wlu_init();
#ifdef WLU_ALIAS
	wlu_alias = wl_alias_init(wlu_alias);
#endif /* WLU_ALIAS */
	wlu_av0 = argv[0];

	(void)*argv++;

	p = argv;
	while (*p) {
		if (!strncmp(*argv, "-p", 3) || !strncmp(*argv, "--all", sizeof("--all")) ||
			!strncmp(*argv, "-e", 3) || !strncmp(*argv, "--each", sizeof("--each")) ||
			!strncmp(*argv, "--primary", sizeof("--primary"))) {
			p++;
			count++;
		} else if (!strncmp(*p, "-a", 3) || !strncmp(*p, "-i", 3)) {
			p += 2;
			count++;
		} else if (!strncmp(*p, "-d", 3) || !strncmp(*p, "-u", 3) ||
			!strncmp(*p, "-x", 3)) {
			p++;
		} else if (!strncmp(*argv, "-m", 3) ||
			!strncmp(*argv, "--main", sizeof("--main"))) {
			p++;
			find_main = TRUE;
		} else if (!strncmp(*argv, "-2", 3)) {
			p++;
			find_band = WLC_BAND_2G;
		} else if (!strncmp(*argv, "-5", 3)) {
			p++;
			find_band = WLC_BAND_5G;
		} else if (!strncmp(*argv, "-6", 3)) {
			p++;
			find_band = WLC_BAND_6G;
		} else {
			break;
		}
	}

	if (count > 1) {
		draw_line = TRUE;
	}

	p = argv;
	while (*p) {
		if (!strncmp(*p, "-p", 3) || !strncmp(*p, "--primary", sizeof("--primary"))) {
			p++;
			/* loop over primary interfaces found */
			ret |= wl_all_interfaces(argc, argv, TRUE);
			count--;
		} else if (!strncmp(*p, "-e", 3) || !strncmp(*p, "--all", 6) ||
			!strncmp(*p, "--each", sizeof("--each"))) {
			p++;
			/* loop over all wl interfaces found */
			ret |= wl_all_interfaces(argc, argv, FALSE);
			count--;
		} else if (!strncmp(*p, "-a", 3) || !strncmp(*p, "-i", 3)) {
			p++;
			ifname = *p;
			if (draw_line) {
				wl_display_interface_separation(ifname);
			}
			ret |= wl_per_interface(argc, argv, ifname);
			p++;
			count--;
		} else if (!strncmp(*p, "-d", 3) || !strncmp(*p, "-u", 3) ||
			!strncmp(*argv, "-m", 3) ||
			!strncmp(*argv, "-2", 3) ||
			!strncmp(*argv, "-5", 3) ||
			!strncmp(*argv, "-6", 3) ||
			!strncmp(*argv, "--main", sizeof("--main")) ||
			!strncmp(*p, "-x", 3)) {
			/* ignore those param here */
			p++;
		} else {
			break;
		}
	}

	if (!ifname && !count) {
		/* no interface was provided, so just use auto via wl_find() */
		ret = wl_per_interface(argc, argv, ifname);
	}

#ifdef WLU_ALIAS
	wlu_alias = wl_alias_deinit(wlu_alias);
#endif /* WLU_ALIAS */
	return ret;
}

static void
wl_display_interface_separation(char *ifname)
{
	fprintf(stdout, "--- %s %s\n", ifname,
		wl_interface_band_string(ifname));
	fflush(stdout);
}

static bool
wl_interface_is_main(struct ifreq *ifr)
{
	int32 mlo_unit, err;
	char *var_argv[2] = { "mlo_unit", NULL };
	char *buf = wl_get_buf();

	if ((err = wl_var_get(ifr, NULL, var_argv)))
		return FALSE;

	mlo_unit = *(int32*)buf;

	if (!mlo_unit) {
		return TRUE;
	} else {
		return FALSE;
	}
}

static bool
wl_interface_is_matching_band(struct ifreq *ifr, uint target_band)
{
	uint band;

	if (target_band == WLC_BAND_AUTO) {
		/* Any band is accepted */
		return TRUE;
	}
	if (!wlu_get(ifr, WLC_GET_BAND, &band, sizeof(uint))) {
		if (band == target_band) {
			return TRUE;
		} else {
			return FALSE;
		}
	}
	return FALSE;
}

static const char*
wl_interface_band_string(char *ifname)
{
	uint band;
	struct ifreq ifr;
	memset(&ifr, 0, sizeof(ifr));
	strlcpy(ifr.ifr_name, ifname, sizeof(ifr.ifr_name));
	if (!wlu_get(&ifr, WLC_GET_BAND, &band, sizeof(uint))) {
		if (band == WLC_BAND_6G) {
			return "6G";
		} else if (band == WLC_BAND_5G) {
			return "5G";
		} else if (band == WLC_BAND_2G) {
			return "2G";
		}
	}
	return "";
}

static int
wl_all_interfaces(int argc, char **argv, bool only_primary)
{
	int ret = BCME_OK;
	struct ifreq ifr;
	struct dirent **namelist;
	int n, i, pass;
	char file[64];
	bool found = FALSE;

	/* Using two passes : for first pass, we check that found interface has
	 * file /sys/class/net/%s/wireless that exists, so to exclude quickly
	 * non-wireless interfaces
	 * If first pass find no results, then query each interfaces,
	 * for systems that might not set this file.
	 * For BCA router, we only rely on the first pass.
	 */
	for (pass = 0; (pass < WL_FIND_NUM_OF_PASS) && !found; pass++) {
		n = scandir("/sys/class/net", &namelist, NULL, alphasort);
		if (n >= 0) {
			for (i = 0; i < n; i++) {
				strlcpy(ifr.ifr_name, namelist[i]->d_name, sizeof(ifr.ifr_name));
				snprintf(file, sizeof(file), "/sys/class/net/%s/wireless",
					ifr.ifr_name);

				if ((access(file, F_OK) && !pass) ||
					(only_primary && strchr(ifr.ifr_name, '.')) ||
					!strncmp(ifr.ifr_name, "wds", strlen("wds"))) {
					/* ignore non wireless interfaces during first pass
					 * or non-primary if required
					 * or wds interfaces
					 */
					free(namelist[i]);
					continue;
				}

				if ((wl_get_dev_type(&ifr) >= 0) &&
					(wl_check((void *)&ifr) == 0) &&
					(!find_main || wl_interface_is_main(&ifr)) &&
					wl_interface_is_matching_band(&ifr, find_band)) {
					wl_display_interface_separation(ifr.ifr_name);
					ret |= wl_per_interface(argc, argv, ifr.ifr_name);
					found = TRUE;
				}
				free(namelist[i]);
			}
			free(namelist);
		}
	}

	return ret;
}

static int
wl_per_interface(int argc, char **argv, char *ifname)
{
	struct ifreq ifr;
	int err = 0;
	int help = 0;
	int status = CMD_WL;

	UNUSED_PARAMETER(argc);
	memset(&ifr, 0, sizeof(ifr));

	if ((status = wl_option(&argv, NULL, &help)) == CMD_OPT) {
		if (ifname) {
			strlcpy(ifr.ifr_name, ifname, sizeof(ifr.ifr_name));
		}
		/* Bug fix: If -h is used as an option, the above function call
		 * will notice it and raise the flag but it won't be processed
		 * in this function so we undo the argv increment so that the -h
		 * can be spotted by the next call of wl_option. This will ensure
		 * that wl -h [cmd] will function as desired.
		 */
		else if (help)
			(void)*argv--;
	}

	/* Linux client looking for a indongle reflector */
	if (*argv && !strncmp(*argv, "--indongle", sizeof("--indongle"))) {
		rwl_dut_autodetect = FALSE;
		(void)*argv++;
	}

	/* Provide option for disabling remote DUT autodetect */
	if (*argv && !strncmp(*argv, "--nodetect", sizeof("--nodetect"))) {
		rwl_dut_autodetect = FALSE;
		argv++;
	}

	if (*argv && !strncmp(*argv, "--debug", sizeof("--debug"))) {
		debug = TRUE;
		argv++;
	}

	/* run wl command in standalone mode: no interaction with hw */
	if (*argv && !strncmp(*argv, "--standalone", sizeof("--standalone"))) {
		standalone = TRUE;
		argv++;
	}

#if defined(RWL_SOCKET)
	/* RWL socket transport Usage: --socket ipaddr/hostname [port num] */
	if (*argv && !strncmp(*argv, "--socket", sizeof("--socket"))) {
		(void)*argv++;

		remote_type = REMOTE_SOCKET;

		if (!(*argv)) {
			rwl_usage(remote_type);
			return err;
		}
		/* IP address validation is done in client_shared file */
		g_rwl_servIP = *argv;
		(void)*argv++;

		/* Port number validation is done in client_shared file */
		g_rwl_servport = DEFAULT_SERVER_PORT;
		if ((*argv) && (rwl_check_port_number(*argv, strlen(*argv)) == SUCCESS)) {
			g_rwl_servport = atoi(*argv);
			(void)*argv++;
		}
	}
#endif /* RWL_SOCKET */

#if defined(RWL_SERIAL)
	/* RWL from system serial port on client to uart serial port on server */
	/* Usage: --serial /dev/ttyS0 [--baud 115200] */
	if (*argv && !strncmp(*argv, "--serial", sizeof("--serial"))) {
		(void)*argv++;
		remote_type = REMOTE_SERIAL;
	}
#endif /* RWL_SERIAL */

#if defined(RWL_DONGLE)
	/* RWL from system serial port on client to uart dongle port on server */
	/* Usage: --dongle /dev/ttyS0 [--baud 115200] */
	if (*argv && !strncmp(*argv, "--dongle", sizeof("--dongle"))) {
		(void)*argv++;
		remote_type = REMOTE_DONGLE;
	}
#endif /* RWL_DONGLE */

#if defined(RWL_SERIAL) || defined(RWL_DONGLE)
	if (remote_type == REMOTE_SERIAL || remote_type == REMOTE_DONGLE) {
		void* serialHandle = NULL;

		if (!(*argv)) {
			rwl_usage(remote_type);
			return err;
		}
		g_rwl_device_name_serial = *argv;
		(void)*argv++;
		if (*argv && !strncmp(*argv, "--baud", sizeof("--baud"))) {
			(void)*argv++;
			if ((*argv) && (rwl_check_port_number(*argv, strlen(*argv)) == SUCCESS)) {
				g_rwl_device_baud = atoi(*argv);
				(void)*argv++;
			}
		}
		if ((serialHandle = rwl_open_pipe(remote_type, g_rwl_device_name_serial, 0, 0))
			 == NULL) {
			DPRINT_ERR(ERR, "serial device open error\r\n");
			return -1;
		}
		ifr = (*(struct ifreq *)serialHandle);
	}
#endif /*  RWL_SERIAL */

#if defined(RWL_WIFI)
	/* RWL over wifi.  Usage: --wifi mac_address */
	if (*argv && !strncmp(*argv, "--wifi", sizeof("--wifi"))) {
		(void)*argv++;
		/* use default interface */
		if (!*ifr.ifr_name)
			wl_find(&ifr);

		/* validate the interface */
		if (!*ifr.ifr_name || (err = wl_check((void *)&ifr)) < 0) {
			fprintf(stderr, "%s: wl driver adapter not found\n", wlu_av0);
			return BCME_BADARG;
		}

		remote_type = REMOTE_WIFI;

		if (argc < 4) {
			rwl_usage(remote_type);
			return err;
		}
		/* copy server mac address to local buffer for later use by findserver cmd */
		if (!wl_ether_atoe(*argv, (struct ether_addr *)g_rwl_buf_mac)) {
			fprintf(stderr,
			"could not parse as an ethternet MAC address\n");
			return FAIL;
		}
		(void)*argv++;
	}
#endif /* RWL_WIFI */

	if ((*argv) && (strlen(*argv) > 2) &&
		(strncmp(*argv, "--interactive", sizeof("--interactive")) == 0)) {
		interactive_flag = 1;
	}

	/* Process for local wl */
	if (remote_type == NO_REMOTE) {
		if (interactive_flag == 1)
			(void)*argv--;
		err = process_args(&ifr, argv, ifname);
		return err;
	} else {
		/* Autodetect remote DUT */
		if (rwl_dut_autodetect == TRUE)
			rwl_detect((void*)&ifr, debug, &rwl_os_type);
	}

	/* RWL client needs to initialize ioctl_version */
	if (wl_check((void *)&ifr) != 0) {
		fprintf(stderr, "%s: wl driver adapter not found\n", wlu_av0);
			return BCME_BADARG;
	}

	if (interactive_flag == 1) {
		err = do_interactive(&ifr);
		return err;
	}

	if ((*argv) && (interactive_flag == 0)) {
		err = process_args(&ifr, argv, ifname);
		if ((err == BCME_SERIAL_PORT_ERR) && (remote_type == REMOTE_DONGLE)) {
			DPRINT_ERR(ERR, "\n Retry again\n");
			err = process_args((struct ifreq*)&ifr, argv, ifname);
		}
		return err;
	}
	rwl_usage(remote_type);
#if defined(RWL_DONGLE) || RWL_SERIAL
	if (remote_type == REMOTE_DONGLE || remote_type == REMOTE_SERIAL)
		rwl_close_pipe(remote_type, (void*)&ifr);
#endif /* RWL_DONGLE || RWL_SERIAL */
	return err;
}

/*
 * Function called for  'local' execution and for 'remote' non-interactive session
 * (shell cmd, wl cmd)
 */
int
process_args(struct ifreq* ifr, char **argv, char *ifname)
{
	int help = 0;
	int status = 0;
	int err = 0;
	cmd_t *cmd = NULL;
#ifdef RWL_WIFI
	int retry;
#endif

	while (*argv) {
		if (!strncmp(*argv, "sh", sizeof("sh")) && (remote_type != NO_REMOTE)) {
			(void)*argv++; /* Get the shell command */
			if (*argv) {
				/* Register handler in case of shell command only */
				err = rwl_shell_cmd_proc((void*)ifr, argv, SHELL_CMD);
			} else {
				DPRINT_ERR(ERR, "Enter the shell "
				           "command, e.g. ls(Linux) or dir(Win CE)\n");
				err = -1;
			}
			return err;
		}

#ifdef RWLASD
		if (!strncmp(*argv, "asd", sizeof("asd")) && (remote_type != NO_REMOTE)) {
			(void)*argv++; /* Get the asd command */
			if (*argv) {
				err = rwl_shell_cmd_proc((void*)ifr, argv, ASD_CMD);
			} else {
				DPRINT_ERR(ERR, "Enter the ASD command, e.g. ca_get_version\n");
				err = -1;
			}
			return err;
		}
#endif

		if ((status = wl_option(&argv, NULL, &help)) == CMD_OPT) {
			if (help)
				break;
			if (ifname) {
				if (remote_type == NO_REMOTE) {
					strlcpy((*ifr).ifr_name, ifname, sizeof((*ifr).ifr_name));
				}
				else {
					strlcpy(g_rem_ifname, ifname, sizeof(g_rem_ifname));
				}
			}
			continue;
		}
		/* parse error */
		else if (status == CMD_ERR)
			break;

		if (!standalone && (remote_type == NO_REMOTE)) {
			/* use default interface */
			if (!*(*ifr).ifr_name)
				wl_find(ifr);

			/* validate the interface */
			if (!*(*ifr).ifr_name || (err = wl_check((void *)ifr)) < 0) {
				fprintf(stderr, "%s: wl driver adapter not found\n", wlu_av0);
				return BCME_BADARG;
			}

			if (!strncmp(*argv, "--interactive", sizeof("--interactive")) ||
				(interactive_flag == 1)) {
				err = do_interactive(ifr);
				return err;
			}
		 }
		/* search for command */
		cmd = wl_find_cmd(*argv);
		/* if not found, use default set_var and get_var commands */
		if (!cmd) {
			cmd = &wl_varcmd;
		}
#ifdef RWL_WIFI
		if (!strncmp(cmd->name, "findserver", sizeof("findserver"))) {
			remote_wifi_ser_init_cmds((void *) ifr);
		}
#endif /* RWL_WIFI */

		/* RWL over Wifi supports 'lchannel' command which lets client
		 * (ie *this* machine) change channels since normal 'channel' command
		 * applies to the server (ie target machine)
		 */
		if (remote_type == REMOTE_WIFI)	{
#ifdef RWL_WIFI
			if (!strncmp(argv[0], "lchannel", sizeof("lchannel"))) {
				strlcpy(argv[0], "channel", sizeof("channel"));
				rwl_wifi_swap_remote_type(remote_type);
				err = (*cmd->func)((void *) ifr, cmd, argv);
				rwl_wifi_swap_remote_type(remote_type);
			} else {
				err = (*cmd->func)((void *) ifr, cmd, argv);
			}
			/* After join cmd's gets exeuted on the server side , client needs to know
			* the channel on which the server is associated with AP , after delay of
			* few seconds client will intiate the scan on diffrent channels by calling
			* rwl_find_remote_wifi_server fucntion
			*/
			if ((!strncmp(cmd->name, "join", sizeof("join")) ||
				((!strncmp(cmd->name, "ssid", sizeof("ssid")) &&
				(*(++argv) != NULL))))) {
				DPRINT_INFO(OUTPUT, "\n Findserver is called to synchronize the"
				"channel\n\n");
				sleep(RWL_WIFI_JOIN_DELAY);
				for (retry = 0; retry < RWL_WIFI_RETRY; retry++) {
					if ((rwl_find_remote_wifi_server(ifr,
					&g_rwl_buf_mac[0]) == 0)) {
						break;
					}
				}
			}
#endif /* RWL_WIFI */
		} else {
			/* do command */
			err = (*cmd->func)((void *) ifr, cmd, argv);
		}
		break;
	} /* while loop end */

	/* provide for help on a particular command */
	if (help) {
		if (*argv) {
			cmd = wl_find_cmd(*argv);
			if (cmd) {
				wl_cmd_usage(stdout, cmd);
			} else {
				DPRINT_ERR(ERR, "%s: Unrecognized command \"%s\", "
				           "type -h for help\n", wlu_av0, *argv);
			}
		} else {
			wl_usage(stdout, NULL); /* outputs multiple screens of help information */
		}
	} else if (!cmd) {
		fprintf(stderr, "type -h <optional command> for help\n");
		err = BCME_USAGE_ERROR;
	} else if (err == BCME_USAGE_ERROR) {
		wl_cmd_usage(stderr, cmd);
	} else if (err == BCME_IOCTL_ERROR) {
		wl_printlasterror((void *) ifr);
	} else if (err == BCME_BADARG) {
		DPRINT_ERR(ERR, "One or more parameters have invalid values\n");
	} else if (err == BCME_NODEVICE) {
		DPRINT_ERR(ERR, "%s : wl driver adapter not found\n", g_rem_ifname);
	} else if (err) {
		DPRINT_ERR(ERR, "error\n");
	}

	return err;
}

/* Function called for 'local' interactive session and for 'remote' interactive session */
static int
do_interactive(struct ifreq *ifr)
{
	int err = 0;
	char *ifname = NULL;

#ifdef RWL_WIFI
	int retry;
#endif

	while (1) {
		char *fgsret;
		char line[INTERACTIVE_MAX_INPUT_LENGTH];
		fprintf(stdout, "> ");
		fgsret = fgets(line, sizeof(line), stdin);

		/* end of file */
		if (fgsret == NULL)
			break;
		if (line[0] == '\n')
			continue;

		if (strlen (line) > 0) {
			/* skip past first arg if it's "wl" and parse up arguments */
			char *argv[INTERACTIVE_NUM_ARGS];
			int argc;
			char *token;
			argc = 0;

			while (argc < (INTERACTIVE_NUM_ARGS - 1) &&
			       (token = strtok(argc ? NULL : line, " \t\n")) != NULL) {

				/* Specifically make sure empty arguments (like SSID) are empty */
				if (token[0] == '"' && token[1] == '"') {
				    token[0] = '\0';
				}

				argv[argc++] = token;
			}
			argv[argc] = NULL;
			if (argc == (INTERACTIVE_NUM_ARGS - 1) &&
			    (token = strtok(NULL, " \t")) != NULL) {
				printf("wl:error: too many args; argc must be < %d\n",
				       (INTERACTIVE_NUM_ARGS - 1));
				continue;
			}
#ifdef RWL_WIFI
		if (!strncmp(argv[0], "findserver", sizeof("findserver"))) {
			remote_wifi_ser_init_cmds((void *) ifr);
		}
#endif /* RWL_WIFI */

			if (!strncmp(argv[0], "q", sizeof("q")) ||
				!strncmp(argv[0], "exit", sizeof("exit"))) {
				break;
			}

			if ((strncmp(argv[0], "sh", sizeof("sh")) == 0) &&
				(remote_type != NO_REMOTE)) {
				if (argv[1]) {
					process_args(ifr, argv, ifname);
				} else {
					DPRINT_ERR(ERR, "Give shell command");
					continue;
				}
			} else { /* end shell */
				/* check for lchannel support,applicable only for wifi transport.
				* when lchannel is called remote type is swapped by calling swap_
				* remote_type.This is done to change, the remote type to local,
				* so that local machine's channel can be executed and
				* returned to the user.
				* To get back the original remote type, swap is recalled.
				*/
				if (remote_type == REMOTE_WIFI) {
#ifdef RWL_WIFI
					if (!strncmp(argv[0], "lchannel", sizeof("lchannel"))) {
						strlcpy(argv[0], "channel", sizeof("channel"));
						rwl_wifi_swap_remote_type(remote_type);
						err = wl_do_cmd(ifr, argv);
						rwl_wifi_swap_remote_type(remote_type);
					} else {
						err = wl_do_cmd(ifr, argv);
					}
				/* After join cmd's gets exeuted on the server side, client
				 * needs to know the channel on which the server is associated
				 * with AP , after delay of few seconds client will intiate the
				 * scan on diffrent channels by calling
				 * rwl_find_remote_wifi_server function
				 */
					if ((!strncmp(argv[0], "join", sizeof("join"))) ||
						(!strncmp(argv[0], "ssid", sizeof("ssid")))) {
						DPRINT_INFO(OUTPUT, "\n Findserver is called"
						"after the join issued to remote \n \n");
						sleep(RWL_WIFI_JOIN_DELAY);
						for (retry = 0; retry < RWL_WIFI_RETRY; retry++) {
							if ((rwl_find_remote_wifi_server(ifr,
							&g_rwl_buf_mac[0]) == 0)) {
								break;
							}
						}
					}
#endif /* RWL_WIFI */
				} else {
					err = wl_do_cmd(ifr, argv);
				}
			} /* end of wl */
		} /* end of strlen (line) > 0 */
	} /* while (1) */

	return err;
}

/*
 * find command in argv and execute it
 * Won't handle changing ifname yet, expects that to happen with the --interactive
 * Return an error if unable to find/execute command
 */
static int
wl_do_cmd(struct ifreq *ifr, char **argv)
{
	cmd_t *cmd = NULL;
	int err = 0;
	int help = 0;
	char *ifname = NULL;
	int status = CMD_WL;

	/* skip over 'wl' if it's there */
	if (*argv && strncmp(*argv, "wl", sizeof("wl")) == 0) {
		argv++;
	}

	/* handle help or interface name changes */
	if (*argv && (status = wl_option(&argv, NULL, &help)) == CMD_OPT) {
		if (ifname) {
			fprintf(stderr,
			        "Interface name change not allowed within --interactive\n");
		}
	}

	/* in case wl_option eats all the args */
	if (!*argv) {
		return err;
	}

	if (status != CMD_ERR) {
		/* search for command */
		cmd = wl_find_cmd(*argv);

		/* defaults to using the set_var and get_var commands */
		if (!cmd) {
			cmd = &wl_varcmd;
		}
		/* do command */
		err = (*cmd->func)((void *)ifr, cmd, argv);
	}

	if (help) {
		if (*argv) {
			/* provide for help on a particular command */
			cmd = wl_find_cmd(*argv);
			if (cmd) {
				wl_cmd_usage(stdout, cmd);
			} else {
				DPRINT_ERR(ERR, "%s: Unrecognized command \"%s\", "
						"type -h for help\n", wlu_av0, *argv);
			}
		} else {
			wl_usage(stdout, NULL); /* outputs multiple screens of help information */
		}
	} else if (err == BCME_USAGE_ERROR)
		wl_cmd_usage(stderr, cmd);
	else if (err == BCME_IOCTL_ERROR)
		wl_printlasterror((void *)ifr);
	else if (err == BCME_NODEVICE)
		DPRINT_ERR(ERR, "%s : wl driver adapter not found\n", g_rem_ifname);

	return err;
}

/* Search the wl_cmds table for a matching command name.
 * Return the matching command or NULL if no match found.
 */
static cmd_t *
wl_find_cmd(char* name)
{
	return wlu_find_cmd(name);
}

void def_handler(int signum)
{
	UNUSED_PARAMETER(signum);
	kill(g_child_pid, SIGINT);
	kill(getpid(), SIGINT);
	exit(0);
}

/* Create a child that waits for Ctrl-C at the client side
 */
int rwl_shell_createproc(void *wl)
{
	UNUSED_PARAMETER(wl);
	signal(SIGINT, ctrlc_handler);
	signal(SIGTERM, def_handler);
	signal(SIGABRT, def_handler);
	return fork();
}

/* In case if the server shell command exits normally
 * then kill the thread that was waiting for Ctr-C to happen
 * at the client side
 */
void rwl_shell_killproc(int pid)
{
	kill(pid, SIGKILL);
	signal(SIGINT, SIG_DFL);
	wait(NULL);
}

#ifdef RWL_SOCKET
/* to validate hostname/ip given by the client */
int validate_server_address()
{
	struct hostent *he;
	struct ipv4_addr temp;
	if (!wl_atoip(g_rwl_servIP, &temp)) {
	/* Wrong IP address format check for hostname */
		if ((he = gethostbyname(g_rwl_servIP)) != NULL) {
			if (!wl_atoip(*he->h_addr_list, &temp)) {
				g_rwl_servIP =
				inet_ntoa(*(struct in_addr *)*he->h_addr_list);
				if (g_rwl_servIP == NULL) {
					DPRINT_ERR(ERR, "Error at inet_ntoa \n");
					return FAIL;
				}
			} else {
				DPRINT_ERR(ERR, "Error in IP address \n");
				return FAIL;
			}
		} else {
			DPRINT_ERR(ERR, "Enter correct IP address/hostname format\n");
			return FAIL;
		}
	}
	return SUCCESS;
}
#endif /* RWL_SOCKET */
