/*
 * Wlcsm library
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
 * <<Broadcom-WL-IPTag/Proprietary:>>
 *
 * $Id: wlcsm_lib_wl.c 878588 2026-09-04 23:51:32Z $
 */
#include <stdio.h>
#include <stdarg.h>
#include <stdlib.h>
#include <signal.h>
#include <unistd.h>
#include <ctype.h>
#include <string.h>
#include <errno.h>
#include <sys/file.h>   /* For flock() */
#include <sys/types.h>
#include <sys/socket.h>
#include <arpa/inet.h>
#include <sys/ioctl.h>
#include <net/if.h>
#include <linux/sockios.h>
#include <linux/ethtool.h>
#include <sys/time.h>
#include <sys/wait.h>
#include <netinet/in.h>
#include <linux/netlink.h>
#include <pthread.h>
#include <wlioctl.h>
#include <bcmutils.h>
#include <bcmendian.h>
#include <bcmwifi_channels.h>
#include "wlcsm_linux.h"
#include "wlcsm_lib_api.h"
#include "wlcsm_lib_netlink.h"
#include "wlcsm_lib_nvram.h"
#include "wlcsm_lib_wl.h"
#include "wlioctl_utils.h"

static int sock_fd[MAX_WLAN_ADAPTER] = { -1 };		/* socket for netlink */
static pthread_t csi_thread = (pthread_t)NULL;		/* csi thread */
static int csi_chip_type[MAX_WLAN_ADAPTER] = { 0 };	/* AX/BE chip type */

/* csi_engine_needed[idx] == 1: wlan-idx is collecting CSI data
 * when all csi_engine_needed[idx] == 0, stop csi_thread
 */
static char csi_engine_needed[MAX_WLAN_ADAPTER] = { 0 };
static char csi_thread_started = 0;
static unsigned char csi_loop = 0;
static csi_cb_t csi_cb = NULL;

unsigned int csi_msglevel = CSI_LOG_ERROR;
static unsigned int csi_sent = 0, csi_skipped = 0;

void
wlcsi_log(const char *fmt, ...)
{
	va_list args;
	FILE *log_fd = NULL;
	struct tm *tm_info;
	struct timeval tv_now;
	char tmp[128], time[128];

	log_fd = fopen(WLCSI_LOG_FILE, "a");
	if (log_fd) {
		gettimeofday(&tv_now, NULL);
		tm_info = localtime(&tv_now.tv_sec);
		strftime(tmp, sizeof(tmp), "%y%m%d-%T", tm_info);
		snprintf(time, sizeof(time), "%s.%06d", tmp, (int)tv_now.tv_usec);

		va_start(args, fmt);
		fprintf(log_fd, "%s : ", time);

		vfprintf(log_fd, fmt, args);
		va_end(args);
		fflush(log_fd);
		fclose(log_fd);
	}
	return;
}

static void
syserr(const char *s)
{
	perror(s);
	exit(errno);
}

/* for RDK-B DCS implement */
int
wl_ioctl(char *name, int cmd, void *buf, int len)
{
	struct ifreq ifr;
	wl_ioctl_t ioc;
	int ret = 0;
	int s;
	char buffer[100] = {0};
	char iovar_name[32] = {0};

	/* open socket to kernel */
	if ((s = socket(AF_INET, SOCK_DGRAM, 0)) < 0) {
		perror("socket");
		return -errno;
	}

	/* do it */
	ioc.cmd = cmd;
	ioc.buf = buf;
	ioc.len = len;

	/* initializing the remaining fields */
	ioc.set = FALSE;
	ioc.used = 0;
	ioc.needed = 0;

	strncpy(ifr.ifr_name, name, sizeof(ifr.ifr_name) - 1);
	ifr.ifr_name[sizeof(ifr.ifr_name) - 1] = '\0';
	ifr.ifr_data = (caddr_t) &ioc;
	if ((cmd == WLC_GET_VAR) || (cmd == WLC_SET_VAR)) {
		strncpy(iovar_name, buf, sizeof(iovar_name)-1);
	}

	errno = 0;
	if ((ret = ioctl(s, SIOCDEVPRIVATE, &ifr)) < 0)
#ifdef CMWIFI_RDKB /* Suppress error message of listed IOCTLs/iovars */
	if (cmd != WLC_GET_ASSOCLIST && (buf == NULL || strcmp(buf, "bss")))
#endif /* CMWIFI_RDKB */
		if (cmd != WLC_GET_MAGIC && cmd != WLC_GET_BSSID) {
			if ((cmd == WLC_GET_VAR) || (cmd == WLC_SET_VAR)) {
				snprintf(buffer, sizeof(buffer), "%s: WLC_%s_VAR(%s)", name,
				cmd == WLC_GET_VAR ? "GET" : "SET", iovar_name);
			} else {
				snprintf(buffer, sizeof(buffer), "%s: cmd=%d", name, cmd);
			}
			perror(buffer);
		}

	/* cleanup */
	close(s);
	return ret;
}

int
wl_iovar_getbuf(char *ifname, char *iovar, void *param, int paramlen, void *bufptr, int buflen)
{
	int err;
	uint namelen;
	uint iolen;

	namelen = strlen(iovar) + 1;	 /* length of iovar name plus null */
	iolen = namelen + paramlen;

	/* check for overflow */
	if (iolen > buflen)
		return (BCME_BUFTOOSHORT);

	memcpy(bufptr, iovar, namelen);	/* copy iovar name including null */
	memcpy((int8*)bufptr + namelen, param, paramlen);

	err = wl_ioctl(ifname, WLC_GET_VAR, bufptr, buflen);

	return (err);
}

int
wl_iovar_setbuf(char *ifname, char *iovar, void *param, int paramlen, void *bufptr, int buflen)
{
	uint namelen;
	uint iolen;

	namelen = strlen(iovar) + 1;	 /* length of iovar name plus null */
	iolen = namelen + paramlen;

	/* check for overflow */
	if (iolen > buflen)
		return (BCME_BUFTOOSHORT);

	memcpy(bufptr, iovar, namelen);    /* copy iovar name including null */
	memcpy((int8*)bufptr + namelen, param, paramlen);

	return wl_ioctl(ifname, WLC_SET_VAR, bufptr, iolen);
}

int
wl_iovar_set(char *ifname, char *iovar, void *param, int paramlen)
{
	char smbuf[WLC_IOCTL_SMLEN];

	return wl_iovar_setbuf(ifname, iovar, param, paramlen, smbuf, sizeof(smbuf));
}

int
wl_iovar_get(char *ifname, char *iovar, void *bufptr, int buflen)
{
	char smbuf[WLC_IOCTL_MEDLEN];
	int ret;

	/* use the return buffer if it is bigger than what we have on the stack */
	if (buflen > sizeof(smbuf)) {
		ret = wl_iovar_getbuf(ifname, iovar, NULL, 0, bufptr, buflen);
	} else {
		ret = wl_iovar_getbuf(ifname, iovar, NULL, 0, smbuf, sizeof(smbuf));
		if (ret == 0)
			memcpy(bufptr, smbuf, buflen);
	}

	if (ret < 0) {
		printf("%s ERROR: Fail to get iovar <%s> (buflen=%d)\r\n", __FUNCTION__, iovar, buflen);
	}

	return ret;
}

int
wl_iovar_getint(char *ifname, char *iovar, int *val)
{
return wl_iovar_get(ifname, iovar, val, sizeof(int));
}

static int
_wl_get_dev_type(char *name, void *buf, int len)
{
	int s;
	int ret;
	struct ifreq ifr;
	struct ethtool_drvinfo info;

	/* open socket to kernel */
	if ((s = socket(AF_INET, SOCK_DGRAM, 0)) < 0)
		syserr("socket");

	/* get device type */
	memset(&info, 0, sizeof(info));
	info.cmd = ETHTOOL_GDRVINFO;
	ifr.ifr_data = (caddr_t)&info;
	strncpy(ifr.ifr_name, name, IFNAMESIZE);

	if ((ret = ioctl(s, SIOCETHTOOL, &ifr)) < 0) {
		/* print a good diagnostic if not superuser */
		if (errno == EPERM)
			syserr("_wl_get_dev_type");

		*(char *)buf = '\0';
	} else {
		strncpy(buf, info.driver, len);
	}

	close(s);
	return ret;
}

static int
_wl_get_intf_no(char b_adapter)
{
	char proc_net_dev[] = "/proc/net/dev";
	FILE *fp;
	char buf[1000], *c, *name;
	char dev_type[DEV_TYPE_LEN];
	int wlif_num = 0;

	if (!(fp = fopen(proc_net_dev, "r")))
		return WLCSM_GEN_ERR;

	/* eat first two lines */
	if (!fgets(buf, sizeof(buf), fp) ||
		!fgets(buf, sizeof(buf), fp)) {
		if (fp) {
			fclose(fp);
			fp = NULL;
		}
		return WLCSM_GEN_ERR;
	}

	while (fgets(buf, sizeof(buf), fp)) {
		c = buf;
		while (isspace(*c))
			c++;
		if (!(name = strsep(&c, ":")))
			continue;
		WLCSM_TRACE(WLCSM_TRACE_LOG, "JXUJXU:%s:%d  name:%s \r\n", __FUNCTION__, __LINE__, name);
		if (_wl_get_dev_type(name, dev_type, DEV_TYPE_LEN) >= 0 &&
			!strncmp(dev_type, "wl", 2)) {
			WLCSM_TRACE(WLCSM_TRACE_LOG, "JXUJXU:%s:%d  it is wireless interface and devtype:%s \r\n", __FUNCTION__, __LINE__, dev_type);
			if (!b_adapter || (b_adapter && !strstr(name, ".")))
				wlif_num++;
			if (wlif_num >= MAX_WLIF_NUM)
				break;
		}
	}
	if (fp) {
		fclose(fp);
		fp = NULL;
	}
	return wlif_num;
}

int
wlcsm_wl_get_adapter_no(void)
{
	return _wl_get_intf_no(1);
}

int
wlcsm_wl_get_intf_no(int idx)
{
	char buf[128];
	FILE *fp;
	char cmd[128];
	int no = 1;

	sprintf(cmd, "wlctl -i wl%d cap > /var/wl%dcap", idx, idx);
	system(cmd);

	sprintf(cmd, "/var/wl%dcap", idx);

	fp = fopen(cmd, "r");
	if (fp != NULL) {
		for (; fgets(buf, sizeof(buf), fp);) {
			if (strstr(buf, "1ssid")) {
				no = 1;
				break;
			}
			if (strstr(buf, "mbss4")) {
				no = 4;
				break;
			} else if (strstr(buf, "mbss16") || strstr(buf, "mbss8")) {
				no = WL_MAX_NUM_SSID;
				break;
			}
		}
		if (fp) {
			fclose(fp);
			fp = NULL;
		}
	}

	return no;
}

int
wl_get_br_names(char *brnames)
{
	WLCSM_TRACE(WLCSM_TRACE_DBG, "TODO....\n");
	strcpy(brnames, "br0");
	return 0;
}

int
wl_get_br_ifnames(char *br, char *ifnames)
{
	WLCSM_TRACE(WLCSM_TRACE_DBG, "TODO....\n");
	strcpy(ifnames, "eth0 eth1 eth2 eth3 wl0 usb0");
	return 0;
}

int
wlcsm_wl_getRadioAbsoluteTransmitPower(char *ifname, int *power)
{
	int ret = -1, qtxpower;

	ret = wl_iovar_getint(ifname, "qtxpower", &qtxpower);

	if (ret < 0) {
		printf("%s wl_iovar_getint call for qtxpower fail\r\n", __FUNCTION__);
		return -1;
	}

	qtxpower &= ~WL_TXPWR_OVERRIDE;
	qtxpower /= 4;

	*power = qtxpower;
	return 0;
}

/* Dummy start values to see easily in packet */
static unsigned char wifi_api_rm_DialogToken = 0x89;
static unsigned char wifi_api_mm_token = 0x99;

#define ETHER_ADDR_STR_LEN     18

char OPERATINGBANDWIDTH[MAX_OPERATING_BANDWIDTH][5] = {"20", "40", "80", "160", "Auto"};

static wifi_scan_params_t scan_params[MAX_WLAN_ADAPTER];
static char escanresults_fname[MAX_WLAN_ADAPTER][WLCSM_PATHNAME_LEN] = {""};

static char *wlcsm_driver_lock[MAX_WLAN_ADAPTER] = {
	"/tmp/wl0_wlcsm_drvlock",
#if (MAX_WLAN_ADAPTER >= 2)
	"/tmp/wl1_wlcsm_drvlock",
#endif /* MAX_WLAN_ADAPTER >= 2 */
#if (MAX_WLAN_ADAPTER >= 3)
	"/tmp/wl2_wlcsm_drvlock",
#endif /* MAX_WLAN_ADAPTER >= 3 */
};

static const wifi_nodeIdx_wlKeyword_mapping_t wifi_scanParams_mapTable[] = {
	{0,                                                             ""},
	{WIFISCANPARAMS_SCANMODE,                                       "Scan Mode:"},
	{WIFISCANPARAMS_DWELLTIME,                                      "Dwell Time:"},
	{WIFISCANPARAMS_NUMBEROFCHANNELS,                               "Number Of Channels:"},
	{WIFISCANPARAMS_CHANNELLIST,                                    "Channel List:[ "}
};

static const wifi_nodeIdx_wlKeyword_mapping_t wifi_neighborDiagsRes_mapTable[] = {
	{0,                                                             ""},
	{WIFINEIGHBORDIAGSRES_RADIO,                        ""},
	{WIFINEIGHBORDIAGSRES_SSID,                         "SSID: "},
	{WIFINEIGHBORDIAGSRES_BSSID,                        "BSSID: "},
	{WIFINEIGHBORDIAGSRES_MODE,                         "Mode: "},
	{WIFINEIGHBORDIAGSRES_CHANNEL,                      "Channel: "},
	{WIFINEIGHBORDIAGSRES_SIGNALSTRENGTH,               "RSSI: "},
	{WIFINEIGHBORDIAGSRES_SECURITYMODEENABLED,          "AKM Suites"},
	{WIFINEIGHBORDIAGSRES_ENCRYPTIONMODE,               "unicast ciphers"},
	{WIFINEIGHBORDIAGSRES_OPERATINGFREQUENCYBAND,       ""},
	{WIFINEIGHBORDIAGSRES_SUPPORTEDSTANDARDS,           ""},
	{WIFINEIGHBORDIAGSRES_OPERATINGSTANDARDS,           ""},
	{WIFINEIGHBORDIAGSRES_OPERATINGCHANNELBANDWIDTH,    ""},
	{WIFINEIGHBORDIAGSRES_BEACONPERIOD,                 ""},
	{WIFINEIGHBORDIAGSRES_NOISE,                        "noise: "},
	{WIFINEIGHBORDIAGSRES_BASICRATES,       ""},
	{WIFINEIGHBORDIAGSRES_SUPPORTEDRATES,   "Supported Rates: "},
	{WIFINEIGHBORDIAGSRES_DTIMPERIOD,                   ""},
	{WIFINEIGHBORDIAGSRES_QBSSUTILIZATION,              "QBSS Channel Utilization: "}
};

static const wifi_nodeIdx_wlKeyword_mapping_t wifi_escanErrors_mapTable[] = {
	{0,                                                             ""},
	{WIFIESCANFAILS_SCANREJECTED,                         "Scan Rejected"},
	{WIFINESCANFAILS_MISCERROR,                           ", misc. error/abort"},
	{WIFINESCANFAILS_STATUS,                              ", status:"}
};

static char neighborSecurityMode[NEIGHBOR_SECURITY_MODE_MAX][64]=
	{"None","WEP","WPA","WPA2","WPA-WPA2","WPA-Enterprise","WPA2-Enterprise","WPA-WPA2-Enterprise"};

#define ESCANRESULTS_CMD          "wl -i wl%d escanresults "
#define SCAN_TYPE_OPTION          "-t %s "
#define SCAN_TYPE_OFFCHAN         "offchan "
#define SCAN_TYPE_PASSIVE         "passive "
#define DWELL_TIME_ACTIVE_OPTION  "-a %d "
#define DWELL_TIME_PASSIVE_OPTION "-p %d "
#define CHANNEL_LIST_OPTION       "-c %s "
#define CHANNEL_LIST_OPTION_UI32  "-c %d "

#define NUMCHANS 64

extern int wl_iovar_set(char *ifname, char *iovar, void *param, int paramlen);
extern int wl_iovar_get(char *ifname, char *iovar, void *bufptr, int buflen);
extern int wl_iovar_setint(char *ifname, char *iovar, int val);
extern int wl_iovar_getint(char *ifname, char *iovar, int *val);
extern int wl_iovar_setbuf(char *ifname, char *iovar, void *param, int paramlen, void *bufptr, int buflen);

static int wlcsm_mngr_ci_scanresults_impl(unsigned int radio_idx, wifi_channelMetrics_t *p_cms, int *rssi);

char g_log_file_full_name[WL_SIZE_132_MAX] = {0};

void
wlcsm_apps_log(char *origin, char *str)
{
    FILE *log_fd = NULL;
    time_t ltime;

    if (*g_log_file_full_name == '\0') {
        log_fd = fopen(WLAN_APPS_LOG_FILE, "a");
    } else {
        log_fd = fopen(g_log_file_full_name, "a");
    }
    if (!log_fd) {
        printf("%s %s>> %s\n", asctime(localtime(&ltime)), origin, str);
        return;
    }

    ltime = time(NULL);
    fprintf(log_fd, "%s %s>> %s\n", asctime(localtime(&ltime)), origin, str);
    fclose(log_fd);
    return;
}

/* Used for Beacon Request, Report tokens such as wl1_wlcsm_mm_token
 * Using (static) vars locally does not work since it is not shared across threads
 */
static
int wlcsm_get_token(char *nv_name)
{
    char  *valp = NULL;
    unsigned int ival;

    if (nv_name != NULL)
       valp = wlcsm_nvram_get(nv_name);
    if (valp != NULL) {
        ival = atoi(valp);
    }
    else {
        // dummy val
        ival = 0x99;
    }
    return(ival);
}

static
int wlcsm_update_token(char *ifname, char *tokenname)
{
    char nv_name[64];
    unsigned char tval=0;
    char aval[4];

    snprintf(nv_name, sizeof(nv_name), "%s_%s", ifname, tokenname);
    tval = wlcsm_get_token(nv_name);
    ++tval;
    if (tval == 0) ++tval;
    memset(aval, 0, 4);
    snprintf(aval, 4, "%3d", tval);
    wlcsm_nvram_set(nv_name, aval);
    return (tval);
}

char *convert500KbpsRateToMbpsString(int rate_500k, char *rate_mbps)
{
    if (rate_500k == 11) {
        strcpy(rate_mbps, "5.5");
    } else {
        sprintf(rate_mbps, "%d", rate_500k / 2);
    }

   return rate_mbps;
}

static int parseRate(wl_rateset_t *rs, char *request, char *output, int len)
{
    uint32 i, count;
    char rate[8];

    /* maximum rateset length i s 12 */
    count = dtoh32(rs->count);
    if (count > 12)
        count = 12;

    memset(output, 0, len);

    if (!request) {
        WLCSM_TRACE(WLCSM_TRACE_ERR, "%s, request is null\n", __FUNCTION__);
        return WLCSM_GEN_ERR;
    }

    if (!rs) {
        WLCSM_TRACE(WLCSM_TRACE_ERR, "%s, rs is null\n", __FUNCTION__);
        return WLCSM_GEN_ERR;
    }

    int firstOne = 1;
    for (i = 0; i < count; i++) {
        memset(rate, 0, sizeof(rate));
        if (!strcmp(request, "basic")) {
            if (rs->rates[i] & 0x80) {
                if (firstOne) {
                    firstOne = 0;
                } else {
                    strcat(output, ",");
                }
                convert500KbpsRateToMbpsString((int)(rs->rates[i] & 0x7f) , rate);
                strcat(output, rate);
            }
        } else if (!strcmp(request, "supported")) {
            if (firstOne) {
                firstOne = 0;
            } else {
                strcat(output, ",");
            }
            convert500KbpsRateToMbpsString((int)(rs->rates[i] & 0x7f), rate);
            strcat(output, rate);
        } else {
            WLCSM_TRACE(WLCSM_TRACE_ERR, "%s, input %s unrecognized. Must be either \"supported\" or \"basic\"\r\n", __FUNCTION__);
            return WLCSM_GEN_ERR;
        }
    }

    WLCSM_TRACE(WLCSM_TRACE_ERR, "%s output %s\r\n", __FUNCTION__, output);
    return WLCSM_SUCCESS;
}

int wlcsm_get_current_rateset(char *interface, char* request, char *output);

int wlcsm_get_current_rateset(char *interface, char* request, char *output) {
    int ret = WLCSM_GEN_ERR;
    wl_rateset_t rs;
    char requestedRates[64];

    if (!request) {
        printf("%s request is null\r\n", __FUNCTION__);
        return WLCSM_GEN_ERR;
    }

    if (!output) {
        printf("%s, output is null\n", __FUNCTION__);
        return WLCSM_GEN_ERR;
    }

    ret = wl_ioctl(interface, WLC_GET_CURR_RATESET, &rs, sizeof(wl_rateset_t));
    if (ret < 0) {
        printf("%s wl_iovar_get call for rateset fail\r\n", __FUNCTION__);
        ret = WLCSM_GEN_ERR;
    } else {
        ret = parseRate(&rs, request, requestedRates, sizeof(requestedRates));
        if (ret == WLCSM_SUCCESS) {
            strcpy(output, requestedRates);
            ret = WLCSM_SUCCESS;
        }
    }

    return ret;
}

/* Following are used by wifi_hal to get uptime of wifi interfaces */
unsigned int wlcsm_get_systemUpSecs();
unsigned int wlcsm_get_wlUpSecs(int idx);
unsigned int wlcsm_init_wl_boot_time(int idx);

/* Get the system uptime in secs.
 * cat /proc/uptime gives (e.g) 1559.22 2919.44
 *   - the uptime of the system (1559.22 seconds), and
 *   - the amount of time spent in idle process (2919.44 seconds)
 * we only use to the granularity of secs (1559) now - ignoring the rest
 */
unsigned int wlcsm_get_systemUpSecs()
{
	char cmd[80] = {0};
	FILE *fp = NULL;
	unsigned int upSecs;

	snprintf(cmd, sizeof(cmd), "/bin/cat /proc/uptime > /var/systemUptime.txt");
	// BCMWL_WLCTL_CMD(cmd);
	system(cmd);

	upSecs = 0;
	snprintf(cmd, sizeof(cmd), "/var/systemUptime.txt");
	fp = fopen(cmd, "r");
	if (fp != NULL) {
		fscanf(fp, "%d", &upSecs);
		WLCSM_TRACE(WLCSM_TRACE_LOG, "%s upSecs=%d ......\n", __FUNCTION__, upSecs);
		fclose(fp);
	}
	return upSecs;
}

unsigned int wlcsm_get_wlUpSecs(int idx)
{
	unsigned int startTime, stopTime;
	unsigned int upTime = 0;
	char *nvVal = NULL;
	char nvParam[WL_SM_SIZE_MAX];

	memset(nvParam, 0, sizeof(nvParam));
	snprintf(nvParam, sizeof(nvParam), "wl%d_radio", idx);
	nvVal = wlcsm_nvram_get(nvParam);
	if ((!nvVal) || (atoi(nvVal) == 0)) {
		WLCSM_TRACE(WLCSM_TRACE_LOG, "%s idx=%d radio is disabled \n", __FUNCTION__, idx);
		return 0;
	}

	startTime = stopTime = 0;
	memset(nvParam, 0, sizeof(nvParam));
	snprintf(nvParam, sizeof(nvParam), "wl%d_boot_time", idx);
	nvVal = wlcsm_nvram_get(nvParam);
	if (nvVal != NULL) {
		startTime = atoi(nvVal);
		stopTime = wlcsm_get_systemUpSecs();
		upTime = stopTime - startTime;
	}
	WLCSM_TRACE(WLCSM_TRACE_LOG, "%s idx=%d startTime=%d stopTime=%d upTime=%d \n",
		__FUNCTION__, idx,  startTime, stopTime, upTime);
	return upTime;
}

unsigned int wlcsm_init_wl_boot_time(int idx)
{
	char boot_time[WL_SM_SIZE_MAX] = {0};
	char value[WL_LG_SIZE_MAX] = {0};
	unsigned int upSecs = wlcsm_get_systemUpSecs();

	snprintf(value, sizeof(value), "%d", upSecs);
	snprintf(boot_time, sizeof(boot_time), "wl%d_boot_time", idx);
	WLCSM_TRACE(WLCSM_TRACE_ERR, "%s %s=%s idx=%d ...\n", __FUNCTION__, boot_time, value, idx);
	wlcsm_nvram_set(boot_time, value);
	// wlcsm_nvram_update_runtime_mngr(boot_time, value);

	return(upSecs);
}

/* get current chanspec from  "chanspec" ioctl */
int wlcsm_get_current_chanspec(char *interface, uint32 *u32_chanspec) {
    int ret = WLCSM_GEN_ERR;
    char buf[16];

    strcpy(buf, "chanspec");
    ret = wl_ioctl(interface, WLC_GET_VAR, buf, sizeof(buf));
    if (ret < 0) {
        WLCSM_TRACE(WLCSM_TRACE_ERR," %s ioctl WLC_GET_VAR chanspec fail\r\n", __FUNCTION__);
        ret = WLCSM_GEN_ERR;
    } else {
        *u32_chanspec = (*(uint32 *)buf);
    }

    return ret;
}

/* get current bandwidth from "chanspec" ioctl bw mask */
int wlcsm_get_current_bw(char *interface, uint32 *current_bw) {
    int ret = WLCSM_GEN_ERR;
    uint32 u32_chanspec;

    ret = wlcsm_get_current_chanspec(interface, &u32_chanspec);
    if (ret < 0) {
        WLCSM_TRACE(WLCSM_TRACE_ERR," %s wlcsm_get_current_chanspec fail\r\n", __FUNCTION__);
        ret = WLCSM_GEN_ERR;
    } else {
        *current_bw = (u32_chanspec & WL_CHANSPEC_BW_MASK) >> WL_CHANSPEC_BW_SHIFT;
    }

    return ret;
}

int wlcsm_mngr_macmode(char *ifname, int *macmode)
{
    int ret;

    ret = wl_ioctl(ifname, WLC_GET_MACMODE, macmode, sizeof(int));
    if (ret < 0) {
        WLCSM_TRACE(WLCSM_TRACE_ERR, "%s fail to get macmode\r\n", __FUNCTION__);
        ret = WLCSM_GEN_ERR;
    } else {
        ret = WLCSM_SUCCESS;
    }

    return ret;
}

/* Get file lock
 */
static int
_wlcsm_get_drvlock(int radio_index)
{
    int lfd;
    char *lfname;

    //WLCSM_TRACE(WLCSM_TRACE_DBG,"START \r\n");
    /* Aquire the temp file lock */
    lfname = wlcsm_driver_lock[radio_index];
    lfd = open(lfname, O_CREAT | O_CLOEXEC);
    if (lfd < 0) {
        WLCSM_TRACE(WLCSM_TRACE_ERR,"open %s failed (-1), pid=%d lfd=%d errno=%d \r\n",
                lfname, getpid(), lfd, errno);
        return -1;
    }
    /* Apply exclusive nonblocking lock */
    if (flock(lfd, LOCK_EX | LOCK_NB) < 0) {
        WLCSM_TRACE(WLCSM_TRACE_ERR,"flock %s failed (-2), pid=%d lfd=%d errno=%d \r\n",
                lfname, getpid(), lfd, errno);
        close(lfd);
        return -2;
    }

    WLCSM_TRACE(WLCSM_TRACE_DBG,"%s locked, pid=%d \r\n", lfname, getpid());
    //WLCSM_TRACE(WLCSM_TRACE_DBG,"END \r\n");
    return lfd;
}

/* Free file lock
 */
static int
_wlcsm_free_drvlock(int radio_index, int lfd)
{
    //WLCSM_TRACE(WLCSM_TRACE_DBG,"START \r\n");
    /* Release the temp file lock */
    WLCSM_TRACE(WLCSM_TRACE_DBG,"%s unlocked, pid=%d \r\n",
            wlcsm_driver_lock[radio_index], getpid());
    flock(lfd, LOCK_UN);
    close(lfd);
    //WLCSM_TRACE(WLCSM_TRACE_DBG,"END \r\n");
    return 0;
}

/* Determine encryption/security mode of current AP entry
 */
static int
_wlcsm_get_security_mode(
        bool found_RSN,
        bool found_WPA,
        bool found_TKIP,
        bool found_AES,
        bool found_PSK,
        bool found_WEP,
        unsigned int index,
        wifi_neighbor_ap2_t **neighbor_ap_array)
{
    /* Get encryption mode of current entry */
    int ret = 0, i = index;
    wifi_neighbor_ap2_t *neighbor = *neighbor_ap_array;
    unsigned int securityModeEnabled = 0, encryptionMode = 0;

    if(found_RSN && found_WPA) {
        if(found_PSK)
            securityModeEnabled = WIFINEIGHBORDIAGSRES_SECURITYMODEENABLED_WPA_WPA2;
        else
            securityModeEnabled =
                    WIFINEIGHBORDIAGSRES_SECURITYMODEENABLED_WPA_WPA2_ENTERPRISE;
        if(found_TKIP && found_AES)
            encryptionMode = WIFINEIGHBORDIAGSRES_ENCRYPTIONMODE_TKIPandAES;
        else if(found_TKIP)
            encryptionMode = WIFINEIGHBORDIAGSRES_ENCRYPTIONMODE_TKIP;
        else
            encryptionMode = WIFINEIGHBORDIAGSRES_ENCRYPTIONMODE_AES;
    } else if(found_RSN) {
        if(found_PSK)
            securityModeEnabled = WIFINEIGHBORDIAGSRES_SECURITYMODEENABLED_WPA2;
        else
            securityModeEnabled =
                    WIFINEIGHBORDIAGSRES_SECURITYMODEENABLED_WPA2_ENTERPRISE;
        encryptionMode = WIFINEIGHBORDIAGSRES_ENCRYPTIONMODE_AES;
    } else if(found_WPA) {
        WLCSM_TRACE(WLCSM_TRACE_ERR,"Security mode: WPA invalid \r\n");
    } else if(found_WEP) {
        securityModeEnabled = WIFINEIGHBORDIAGSRES_SECURITYMODEENABLED_WEP;
    } else
        securityModeEnabled = WIFINEIGHBORDIAGSRES_SECURITYMODEENABLED_NONE;

    if(securityModeEnabled >= 1 && securityModeEnabled <= NEIGHBOR_SECURITY_MODE_MAX)
        strncpy(neighbor[i].ap_SecurityModeEnabled, neighborSecurityMode[securityModeEnabled-1],
                sizeof(neighbor[i].ap_SecurityModeEnabled));

    switch(encryptionMode) {
        case 1:
            strncpy(neighbor[i].ap_EncryptionMode, "TKIP", sizeof(neighbor[i].ap_EncryptionMode));
            break;
        case 2:
            strncpy(neighbor[i].ap_EncryptionMode, "AES", sizeof(neighbor[i].ap_EncryptionMode));
            break;
        case 3:
            strncpy(neighbor[i].ap_EncryptionMode, "TKIPandAES",
                    sizeof(neighbor[i].ap_EncryptionMode));
            break;
        default :
            strncpy(neighbor[i].ap_EncryptionMode, "", sizeof(neighbor[i].ap_EncryptionMode));
    }
    return ret;
}

/* Determine operating standars of current AP entry
 */
static int
_wlcsm_get_standards(
        bool found_HT,
        bool found_VHT,
        unsigned int index,
        wifi_neighbor_ap2_t **neighbor_ap_array)
{
    /* Get operating standards of current entry */
    int ret = 0, i = index;
    wifi_neighbor_ap2_t *neighbor = *neighbor_ap_array;
    unsigned int channel = neighbor[i].ap_Channel;
    char *pRates = neighbor[i].ap_SupportedDataTransferRates;
    unsigned int len = 0;

    memset(neighbor[i].ap_SupportedStandards, 0, sizeof(neighbor[i].ap_SupportedStandards));
    memset(neighbor[i].ap_OperatingStandards, 0, sizeof(neighbor[i].ap_OperatingStandards));

    if(channel >= WIFI_LOWEST_5G_CHANNEL_NUMBER)
        strncat(neighbor[i].ap_SupportedStandards, "a,", sizeof(neighbor[i].ap_SupportedStandards));
    else if(channel <= WIFI_HIGHEST_2_4_G_CHANNEL_NUMBER) {
        if((strstr(pRates, "1") != NULL) ||
                (strstr(pRates, "2") != NULL) ||
                (strstr(pRates, "5.5") != NULL) ||
                (strstr(pRates, "11") != NULL))
            strncat(neighbor[i].ap_SupportedStandards, "b,",
                    sizeof(neighbor[i].ap_SupportedStandards));
        if((strstr(pRates, "6") != NULL) ||
                (strstr(pRates, "9") != NULL) ||
                (strstr(pRates, "12") != NULL) ||
                (strstr(pRates, "18") != NULL) ||
                (strstr(pRates, "24") != NULL) ||
                (strstr(pRates, "36") != NULL) ||
                (strstr(pRates, "48") != NULL) ||
                (strstr(pRates, "54") != NULL))
            strncat(neighbor[i].ap_SupportedStandards, "g,",
                    sizeof(neighbor[i].ap_SupportedStandards));
        }
    if(found_HT)
        strncat(neighbor[i].ap_SupportedStandards, "n,", sizeof(neighbor[i].ap_SupportedStandards));
    else if(found_VHT)
        strncat(neighbor[i].ap_SupportedStandards, "ac,",
                sizeof(neighbor[i].ap_SupportedStandards));

    /* Remove the last ',' */
    len = strlen(neighbor[i].ap_SupportedStandards);
    neighbor[i].ap_SupportedStandards[len-1] = '\0';
    /* Set OperatingStandards same as SupportedStandards */
    strncpy(neighbor[i].ap_OperatingStandards, neighbor[i].ap_SupportedStandards,
            sizeof(neighbor[i].ap_OperatingStandards));

    return ret;
}

/* Prepare input options to "wl escanresults" command
 * Assumes radio_index is already validated.
 * Assumes scan_params[radio_index].chan_list is already validated.
 */
static int
_wlcsm_prep_escanresults_input(int radio_index, char *buf, int buf_size)
{
    int ret = 0, i;
    char localbuf[WLCSM_MISC_BUF_LEN] = "";

    //WLCSM_TRACE(WLCSM_TRACE_DBG,"START \r\n");
    memset(buf, 0, buf_size);
    snprintf(buf, buf_size, ESCANRESULTS_CMD, radio_index);

    /* Scan type */
    switch (scan_params[radio_index].scan_mode) {
        case WIFI_RADIO_SCAN_MODE_OFFCHAN:
            snprintf(localbuf, sizeof(localbuf), SCAN_TYPE_OPTION, SCAN_TYPE_OFFCHAN);
            strncat(buf, localbuf, sizeof(localbuf));
            break;
        case WIFI_RADIO_SCAN_MODE_SURVEY:
            snprintf(localbuf, sizeof(localbuf), SCAN_TYPE_OPTION, SCAN_TYPE_PASSIVE);
            strncat(buf, localbuf, sizeof(localbuf));
            break;
        default:
            break;
    }

    /* Dwell time */
    snprintf(localbuf, sizeof(localbuf), DWELL_TIME_ACTIVE_OPTION,
            scan_params[radio_index].dwell_time);
    strncat(buf, localbuf, sizeof(localbuf));
    snprintf(localbuf, sizeof(localbuf), DWELL_TIME_PASSIVE_OPTION,
            scan_params[radio_index].dwell_time);
    strncat(buf, localbuf, sizeof(localbuf));

    /* Channel list */
    if (scan_params[radio_index].scan_mode == WIFI_RADIO_SCAN_MODE_ONCHAN) {
        char ifname[IFNAMESIZE] = "";
        channel_info_t ci;
        snprintf(ifname, sizeof(ifname) - 1, "%s%d", WLAN_PREFIX, radio_index);
        ifname[sizeof(ifname) - 1] = '\0';
        memset(&ci, 0, sizeof(ci));
        ret = wl_ioctl(ifname, WLC_GET_CHANNEL, &ci, sizeof(ci));
        if (ret < 0) {
            WLCSM_TRACE(WLCSM_TRACE_ERR,"ioctl WLC_GET_CHANNEL failed \r\n");
            return WLCSM_GEN_ERR;
        }
        snprintf(localbuf, sizeof(localbuf), CHANNEL_LIST_OPTION_UI32, ci.target_channel);
        strncat(buf, localbuf, sizeof(localbuf));
    } else if (scan_params[radio_index].num_channels) {
        char chan[WLCSM_MISC_BUF2_LEN] = "";
        char chanlist[WLCSM_MISC_BUF_LEN] = "";
        uint len = 0;
        for (i = 0; i < scan_params[radio_index].num_channels; i++) {
            snprintf(chan, sizeof(chan), "%u,", scan_params[radio_index].chan_list[i]);
            strncat(chanlist, chan, sizeof(chanlist));
        }
        len = strlen(chanlist);
        chanlist[len-1] = '\0';
        snprintf(localbuf, sizeof(localbuf), CHANNEL_LIST_OPTION, chanlist);
        strncat(buf, localbuf, sizeof(localbuf));
    }

    /* In commandline, write escanresults to file */
    snprintf(escanresults_fname[radio_index], sizeof(escanresults_fname[radio_index]),
            "wl%d_escanresults", radio_index);
    snprintf(localbuf, sizeof(localbuf), "> /var/%s 2>&1", escanresults_fname[radio_index]);
    strncat(buf, localbuf, sizeof(localbuf));
    //WLCSM_TRACE(WLCSM_TRACE_DBG,"cmd=%s \r\n", buf);

    //WLCSM_TRACE(WLCSM_TRACE_DBG,"END \r\n");
    return ret;
}

/* Get scan params from file and write to global scan_params
 * Allocates scan_params[radio_index].chan_list that  subsequent calls must free()
 * Assumes radio_index is already validated.
 */
static int
_wlcsm_get_scan_params_from_file(int radio_index)
{
    int ret = 0;
    char buf[WLCSM_LINE_LEN];
    FILE *fp_scanparams;
    char *wl_keyword, *substring;
    char buf2[WLCSM_PATHNAME_LEN];
    int channel_count = 0;
    bool found_scanMode = FALSE;
    bool found_dwellTime = FALSE;
    bool found_numChannels = FALSE;
    bool found_channelList = FALSE;

    //WLCSM_TRACE(WLCSM_TRACE_DBG,"START \r\n");

    /* Read scan_params from file */
    memset(buf, 0, sizeof(buf));
    snprintf(buf, sizeof(buf), "/tmp/wl%d_scan_params", radio_index);
    if ((fp_scanparams = fopen(buf, "r")) == NULL) {
        WLCSM_TRACE(WLCSM_TRACE_ERR,"fopen %s failed \r\n", buf);
        return WLCSM_GEN_ERR;
    }
    memset(buf, 0, sizeof(buf));
    while(!feof(fp_scanparams)) {
        memset(buf, 0, sizeof(buf));
        fgets(buf, sizeof(buf), fp_scanparams);

        /* WIFISCANPARAMS_SCANMODE */
        wl_keyword = wifi_scanParams_mapTable[WIFISCANPARAMS_SCANMODE].wl_keyword;
        if((substring = strstr(buf, wl_keyword)) != NULL) {
            sscanf(substring+strlen(wl_keyword), "%d", (int *) &scan_params[radio_index].scan_mode);
            found_scanMode = TRUE;
            continue;
        }

        /* WIFISCANPARAMS_DWELLTIME */
        wl_keyword = wifi_scanParams_mapTable[WIFISCANPARAMS_DWELLTIME].wl_keyword;
        if((substring = strstr(buf, wl_keyword)) != NULL) {
            sscanf(substring+strlen(wl_keyword), "%d", &scan_params[radio_index].dwell_time);
            found_dwellTime = TRUE;
            continue;
        }

        /* WIFISCANPARAMS_NUMBEROFCHANNELS */
        wl_keyword = wifi_scanParams_mapTable[WIFISCANPARAMS_NUMBEROFCHANNELS].wl_keyword;
        if((substring = strstr(buf, wl_keyword)) != NULL) {
            sscanf(substring+strlen(wl_keyword), "%u", &scan_params[radio_index].num_channels);
            found_numChannels = TRUE;
            continue;
        }

        /* WIFISCANPARAMS_CHANNELLIST */
        wl_keyword = wifi_scanParams_mapTable[WIFISCANPARAMS_CHANNELLIST].wl_keyword;
        if((substring = strstr(buf, wl_keyword)) != NULL) {
            /* Free chan_list from previous call if not already freed */
            if (scan_params[radio_index].chan_list) {
                free(scan_params[radio_index].chan_list);
                scan_params[radio_index].chan_list = NULL;
            }
            /* Assumes found_Channels == TRUE, so malloc(chan_list) with valid num_channels */
            if ((scan_params[radio_index].chan_list =
                (unsigned int *)malloc(scan_params[radio_index].num_channels*sizeof(UINT))) == NULL) {
                WLCSM_TRACE(WLCSM_TRACE_ERR,"scan_params[%d].chan_list malloc  failed \r\n",
                        radio_index);
                scan_params[radio_index].chan_list = NULL;
                fclose(fp_scanparams);
                return WLCSM_GEN_ERR;
            }

            substring = buf+strlen(wl_keyword);
            memset(buf2, 0, sizeof(buf2));
            while((sscanf(substring, "%31s", buf2)) != -1) {
                if(!strcmp(buf2, "]")) {
                    if (scan_params[radio_index].num_channels != channel_count) {
                        WLCSM_TRACE(WLCSM_TRACE_ERR,
                                "scan_params[%d].num_channels=%d != channel_count=%d \r\n",
                                radio_index,
                                scan_params[radio_index].num_channels,
                                channel_count);
                        free(scan_params[radio_index].chan_list);
                        scan_params[radio_index].chan_list = NULL;
                        if (fp_scanparams)
                            fclose(fp_scanparams);
                        return WLCSM_GEN_ERR;
                    }
                    found_channelList = TRUE;
                    break;
                }
		if (channel_count >= scan_params[radio_index].num_channels) {
			WLCSM_TRACE(WLCSM_TRACE_ERR,
				"scan_params[%d] channel_count=%d exceeds num_channels=%u \r\n",
				radio_index, channel_count,
				scan_params[radio_index].num_channels);
			free(scan_params[radio_index].chan_list);
			scan_params[radio_index].chan_list = NULL;
			fclose(fp_scanparams);
			return WLCSM_GEN_ERR;
		}
                sscanf(buf2, "%u", &scan_params[radio_index].chan_list[channel_count++]);
                substring += strlen(buf2)+1;
		bzero(buf2, sizeof(buf2));
            }
            continue;
        }
    }

    if (!found_scanMode || !found_dwellTime ||
        !found_numChannels || !found_channelList) {
        WLCSM_TRACE(WLCSM_TRACE_ERR,
                "Missing scan param, found_scanMode=%d found_dwellTime=%d found_numChannels=%d \
                found_channelList=%d \r\n",
                found_scanMode, found_dwellTime,
                found_numChannels, found_channelList);
        if (scan_params[radio_index].chan_list) {
            free(scan_params[radio_index].chan_list);
            scan_params[radio_index].chan_list = NULL;
        }
        if (fp_scanparams) {
            fflush(fp_scanparams);
            fclose(fp_scanparams);
        }
        return WLCSM_GEN_ERR;
    }
    if (fp_scanparams) {
        fflush(fp_scanparams);
        fclose(fp_scanparams);
    }

    //WLCSM_TRACE(WLCSM_TRACE_DBG,"END \r\n");
    return ret;
}

/* Check escanresults file for failures and return number of AP entries
 * Assumes radio_index is already validated.
 * Assumes scan_params[radio_index].chan_list is already validated.
 */
static int
_wlcsm_check_escanresults_file(int radio_index, unsigned int *num_entries)
{
    int ret = 0;
    char buf[WLCSM_LINE_LEN];
    FILE *fp_scanresults;
    char *wl_keyword, *substring;
    unsigned int ap_entries = 0;
    unsigned int scan_rejected = 0, misc_error = 0, event_status = 0;

    //WLCSM_TRACE(WLCSM_TRACE_DBG,"START \r\n");
    snprintf(escanresults_fname[radio_index], sizeof(escanresults_fname[radio_index]),
            "wl%d_escanresults", radio_index);
    memset(buf, 0, sizeof(buf));
    snprintf(buf, sizeof(buf), "/var/%s", escanresults_fname[radio_index]);
    if((fp_scanresults = fopen(buf, "r")) == NULL) {
        WLCSM_TRACE(WLCSM_TRACE_ERR,"fopen %s failed \r\n", buf);
        return WLCSM_GEN_ERR;
    }

    while(!feof(fp_scanresults)) {
        memset(buf, 0, sizeof(buf));
        fgets(buf, sizeof(buf), fp_scanresults);

        if((!strlen(buf)) || (buf[0] == '\n'))
            continue;

        wl_keyword = wifi_neighborDiagsRes_mapTable[WIFINEIGHBORDIAGSRES_SSID].wl_keyword;
        if(!strncmp(buf, wl_keyword, strlen(wl_keyword))) {
            ap_entries++;
        }

        wl_keyword = wifi_escanErrors_mapTable[WIFIESCANFAILS_SCANREJECTED].wl_keyword;
        if (strstr(buf, wl_keyword) != NULL) {
            scan_rejected++;
            WLCSM_TRACE(WLCSM_TRACE_ERR,"scan_rejected=%d, in DFS channel \r\n",
                scan_rejected);
            ret = WLCSM_GEN_ERR;
        }

        wl_keyword = wifi_escanErrors_mapTable[WIFINESCANFAILS_MISCERROR].wl_keyword;
        if (strstr(buf, wl_keyword) != NULL) {
            misc_error++;
            WLCSM_TRACE(WLCSM_TRACE_ERR,"misc_error=%d \r\n", misc_error);
            ret = WLCSM_GEN_ERR;
            wl_keyword = wifi_escanErrors_mapTable[WIFINESCANFAILS_STATUS].wl_keyword;
            if((substring = strstr(buf, wl_keyword)) != NULL) {
                sscanf(substring+strlen(wl_keyword), "%d", &event_status);
                WLCSM_TRACE(WLCSM_TRACE_ERR,"event_status=%d %s \r\n",
                    event_status,
                    event_status == WLC_E_STATUS_NEWSCAN ? "scan aborted by another scan" : "");
            }
        }
    }
    *num_entries = ap_entries;

    /* If ap_entries is zero, no AP's detected or scan is rejected */
    if(!ap_entries) {
        WLCSM_TRACE(WLCSM_TRACE_ERR,"No AP num_entries \r\n");
    }

    if (fp_scanresults) {
        fclose(fp_scanresults);
    }

    //WLCSM_TRACE(WLCSM_TRACE_DBG,"END \r\n");
    return ret;
}

/* Call "wl escanresults" command and write scanresults to wlX_escanresults file
 * Assumes radio_index is already validated.
 */
static int
_wlcsm_run_wl_escanresults(int radio_index)
{
    int ret = 0;
    char buf[WLCSM_CMD_LEN];
    unsigned int num_entries = 0;

    //WLCSM_TRACE(WLCSM_TRACE_DBG,"START \r\n");

    /* Get scan params from file to global scan_params, malloc(chan_list) */
    if (_wlcsm_get_scan_params_from_file(radio_index)) {
        WLCSM_TRACE(WLCSM_TRACE_ERR,"get scan params failed, radio_index %d \r\n",
                radio_index);
        if (scan_params[radio_index].chan_list) {
            free(scan_params[radio_index].chan_list);
            scan_params[radio_index].chan_list = NULL;
        }
        return WLCSM_GEN_ERR;
    }

    if (scan_params[radio_index].chan_list) {
        memset(buf, 0, sizeof(buf));
        /* Use values from wifi_startNeighborScan api as input options to
         * "wl escanresults" command and write results to file.
         */
        if (!_wlcsm_prep_escanresults_input(radio_index, buf, sizeof(buf))) {
            /* Check if wi_hal escanresults is already in progress */
                errno = 0;
                system(buf);
                if (errno) {
                    WLCSM_TRACE(WLCSM_TRACE_ERR,"system(%s) failed, errno=%d \r\n",
                            buf, errno);
                    errno = 0;
                } else {
                    /* Check escanresults file for failures */
                    if (_wlcsm_check_escanresults_file(radio_index, &num_entries)) {
                        WLCSM_TRACE(WLCSM_TRACE_ERR,
                                "check escanresults found failure, radio_index %d num_entries %d \r\n",
                                radio_index, num_entries);
                        ret = WLCSM_GEN_ERR;
                    }
                }
        }
    } else {
        WLCSM_TRACE(WLCSM_TRACE_ERR,"scan params %d not initialized \r\n",
                radio_index);
        return WLCSM_GEN_ERR;
    }

    /* Free global chan_list */
    if (scan_params[radio_index].chan_list) {
        free(scan_params[radio_index].chan_list);
        scan_params[radio_index].chan_list = NULL;
    }

    //WLCSM_TRACE(WLCSM_TRACE_DBG,"END \r\n");
    return ret;
}

/* Move AP entries from wlX_escanresults file to structure
 * Mallocs neighbor_ap_array
 * Assumes radio_index is already validated.
 * Assumes scan_params[radio_index].chan_list is already validated.
 */
int
_wlcsm_escanresults_get_aps(int radio_index, wifi_neighbor_ap2_t **neighbor_ap_array,
        unsigned int output_array_size)
{
    int ret = 0;
    char buf[WLCSM_LINE_LEN];
    FILE *fp_scanresults;
    char *wl_keyword, *substring, *subchar;
    bool found_RSN = FALSE;
    bool found_WPA = FALSE;
    bool found_TKIP = FALSE;
    bool found_AES = FALSE;
    bool found_PSK = FALSE;
    bool found_WEP = FALSE;
    bool found_HT = FALSE;
    bool found_VHT = FALSE;
    wifi_neighbor_ap2_t *neighbor = NULL;
    unsigned int len = 0, i = 0;
    char channel[WLCSM_MISC_BUF2_LEN];
    int channelBandwidth = 0;

    //WLCSM_TRACE(WLCSM_TRACE_DBG,"START \r\n");

    /* Open escanresults file */
    memset(buf, 0, sizeof(buf));
    snprintf(buf, sizeof(buf), "/var/wl%d_escanresults", radio_index);
    if((fp_scanresults = fopen(buf, "r")) == NULL) {
        WLCSM_TRACE(WLCSM_TRACE_ERR,"fopen %s failed \r\n", buf);
        return WLCSM_GEN_ERR;
    }

    /* Allocate neighboring AP array */
    *neighbor_ap_array =
            (wifi_neighbor_ap2_t *) malloc(output_array_size * sizeof(wifi_neighbor_ap2_t));
    neighbor = *neighbor_ap_array;

    /* Parse detailed information for each neighboring AP */
    while((!feof(fp_scanresults)) && (i < output_array_size)) {
        memset(buf, 0, sizeof(buf));
        fgets(buf, sizeof(buf), fp_scanresults);

        /* Found a new entry */
        if((!strlen(buf)) || (buf[0] == '\n')) {
            _wlcsm_get_security_mode(found_RSN, found_WPA, found_TKIP,
                    found_AES, found_PSK, found_WEP, i, neighbor_ap_array);
            _wlcsm_get_standards(found_HT, found_VHT, i, neighbor_ap_array);

            i++;
            found_RSN = found_WPA = found_TKIP = found_AES = found_PSK = found_WEP = found_HT =
                    found_VHT = FALSE;
            continue;
        }

        /* WIFINEIGHBORDIAGSRES_RADIO */

        /* WIFINEIGHBORDIAGSRES_SSID */
        wl_keyword = wifi_neighborDiagsRes_mapTable[WIFINEIGHBORDIAGSRES_SSID].wl_keyword;
        if(!strncmp(buf, wl_keyword, strlen(wl_keyword))) {
            sscanf(buf+strlen(wl_keyword)+1, "%63s", (neighbor[i].ap_SSID));
            len = strlen(neighbor[i].ap_SSID);
            neighbor[i].ap_SSID[len-1] = '\0';
        }
        /* WIFINEIGHBORDIAGSRES_BSSID */
        wl_keyword = wifi_neighborDiagsRes_mapTable[WIFINEIGHBORDIAGSRES_BSSID].wl_keyword;
        if(!strncmp(buf, wl_keyword, strlen(wl_keyword))) {
            sscanf(buf+strlen(wl_keyword), "%63s", neighbor[i].ap_BSSID);
        }
        /* WIFINEIGHBORDIAGSRES_MODE */
        wl_keyword = wifi_neighborDiagsRes_mapTable[WIFINEIGHBORDIAGSRES_MODE].wl_keyword;
        if(!strncmp(buf, wl_keyword, strlen(wl_keyword))) {
            char mode[WLCSM_MISC_BUF2_LEN];
            memset(mode, 0, sizeof(mode));

            sscanf(buf+strlen(wl_keyword), "%31s", mode);
            if(!strncmp(mode, WIFINEIGHBORDIAGSRES_MODE_MANAGED, strlen(mode))) {
                strncpy(neighbor[i].ap_Mode, "Infrastructure", sizeof(neighbor[i].ap_Mode));
            } else {
                strncpy(neighbor[i].ap_Mode, "AdHoc", sizeof(neighbor[i].ap_Mode));
            }
        }
        /* WIFINEIGHBORDIAGSRES_CHANNEL */
        /* WIFINEIGHBORDIAGSRES_OPERATINGCHANNELBANDWIDTH */
        /* WIFINEIGHBORDIAGSRES_OPERATINGFREQUENCYBAND */
        wl_keyword = wifi_neighborDiagsRes_mapTable[WIFINEIGHBORDIAGSRES_CHANNEL].wl_keyword;
        if((substring = strstr(buf, wl_keyword)) != NULL) {
            memset(channel, 0, sizeof(channel));

            sscanf(substring+strlen(wl_keyword), "%31s", channel);
            if((subchar = strchr(channel, '/')) != NULL) {
                *subchar = '\0';
                subchar++;
                if(!strcmp(subchar, WIFINEIGHBORDIAGSRES_OPERATINGCHANNELBANDWIDTH_160)) {
                    channelBandwidth = WIFINEIGHBORDIAGSRES_OPERATINGCHANNELBANDWIDTH_160MHZ;
                } else if (!strcmp(subchar,
                        WIFINEIGHBORDIAGSRES_OPERATINGCHANNELBANDWIDTH_80)) {
                    channelBandwidth = WIFINEIGHBORDIAGSRES_OPERATINGCHANNELBANDWIDTH_80MHZ;
                } else {
                    WLCSM_TRACE(WLCSM_TRACE_ERR,"Channel bandwidth invalid i=%d bw=%s \r\n",
                        i, subchar+1);
                }
            } else if((strstr(channel, WIFINEIGHBORDIAGSRES_OPERATINGCHANNELBANDWIDTH_U)) ||
                    (strstr(channel, WIFINEIGHBORDIAGSRES_OPERATINGCHANNELBANDWIDTH_L))) {
                channelBandwidth = WIFINEIGHBORDIAGSRES_OPERATINGCHANNELBANDWIDTH_40MHZ;
            } else {
                channelBandwidth = WIFINEIGHBORDIAGSRES_OPERATINGCHANNELBANDWIDTH_20MHZ;
            }

            sscanf(channel, "%u", &neighbor[i].ap_Channel);
            if(neighbor[i].ap_Channel < WIFI_LOWEST_5G_CHANNEL_NUMBER)
                strncpy(neighbor[i].ap_OperatingFrequencyBand, "2.4GHz",
                        sizeof(neighbor[i].ap_OperatingFrequencyBand));
            else
                strncpy(neighbor[i].ap_OperatingFrequencyBand, "5GHz",
                        sizeof(neighbor[i].ap_OperatingFrequencyBand));
            if(channelBandwidth >= 1 && channelBandwidth <= MAX_OPERATING_BANDWIDTH)
                strncpy(neighbor[i].ap_OperatingChannelBandwidth,
                        OPERATINGBANDWIDTH[channelBandwidth-1],
                        sizeof(neighbor[i].ap_OperatingChannelBandwidth));
        }
        /* WIFINEIGHBORDIAGSRES_SIGNALSTRENGTH */
        wl_keyword =
                wifi_neighborDiagsRes_mapTable[WIFINEIGHBORDIAGSRES_SIGNALSTRENGTH].wl_keyword;
        if((substring = strstr(buf, wl_keyword)) != NULL) {
            sscanf(substring+strlen(wl_keyword), "%d", &neighbor[i].ap_SignalStrength);
        }
        /* WIFINEIGHBORDIAGSRES_SECURITYMODEENABLED */
        /* WIFINEIGHBORDIAGSRES_ENCRYPTIONMODE */
        if(!strncmp(buf, WIFINEIGHBORDIAGSRES_RSN, strlen(WIFINEIGHBORDIAGSRES_RSN))) {
            found_RSN = TRUE;
        } else if(!strncmp(buf, WIFINEIGHBORDIAGSRES_WPA, strlen(WIFINEIGHBORDIAGSRES_WPA))) {
            found_WPA = TRUE;
        } else if((substring = strstr(buf, WIFINEIGHBORDIAGSRES_CAPABILITY)) != NULL) {
            if(strstr(substring+strlen(WIFINEIGHBORDIAGSRES_CAPABILITY),
                    WIFINEIGHBORDIAGSRES_WEP) != NULL)
                found_WEP = TRUE;
        } else if((substring = strstr(buf, WIFINEIGHBORDIAGSRES_UNICAST_CIPHERS)) != NULL) {
            if(strstr(substring+strlen(WIFINEIGHBORDIAGSRES_UNICAST_CIPHERS),
                    WIFINEIGHBORDIAGSRES_TKIP) != NULL)
                found_TKIP = TRUE;
            if(strstr(substring+strlen(WIFINEIGHBORDIAGSRES_UNICAST_CIPHERS),
                    WIFINEIGHBORDIAGSRES_AES) != NULL)
                found_AES = TRUE;
        } else if((substring = strstr(buf, WIFINEIGHBORDIAGSRES_AKM_SUITES)) != NULL) {
            if((strstr(substring+strlen(WIFINEIGHBORDIAGSRES_AKM_SUITES),
                    WIFINEIGHBORDIAGSRES_WPA_PSK) != NULL) ||
                    (strstr(substring+strlen(WIFINEIGHBORDIAGSRES_AKM_SUITES),
                    WIFINEIGHBORDIAGSRES_WPA2_PSK) != NULL))
                found_PSK = TRUE;
        }

        /* WIFINEIGHBORDIAGSRES_SUPPORTEDSTANDARDS */
        /* WIFINEIGHBORDIAGSRES_OPERATINGSTANDARDS */
        if(!strncmp(buf, WIFINEIGHBORDIAGSRES_HT_CAPABLE,
                strlen(WIFINEIGHBORDIAGSRES_HT_CAPABLE)))
            found_HT = TRUE;
        else if(!strncmp(buf, WIFINEIGHBORDIAGSRES_VHT_CAPABLE,
                strlen(WIFINEIGHBORDIAGSRES_VHT_CAPABLE)))
            found_VHT = TRUE;

        /* WIFINEIGHBORDIAGSRES_BEACONPERIOD */
        neighbor[i].ap_BeaconPeriod = WIFINEIGHBORDIAGSRES_BEACONPERIOD_DEFAULTS;
        /* WIFINEIGHBORDIAGSRES_NOISE */
        wl_keyword = wifi_neighborDiagsRes_mapTable[WIFINEIGHBORDIAGSRES_NOISE].wl_keyword;
        if((substring = strstr(buf, wl_keyword)) != NULL) {
            sscanf(substring+strlen(wl_keyword), "%d", &neighbor[i].ap_Noise);
        }
        /* WIFINEIGHBORDIAGSRES_SUPPORTEDRATES */
        /* WIFINEIGHBORDIAGSRES_BASICRATES */
        char rates[WLCSM_MISC_BUF2_LEN];
        bool is_basic_rate = FALSE;
        unsigned int len = 0;
        memset(rates, 0, sizeof(rates));

        wl_keyword =
                wifi_neighborDiagsRes_mapTable[WIFINEIGHBORDIAGSRES_SUPPORTEDRATES].wl_keyword;
        if(!strncmp(buf, wl_keyword, strlen(wl_keyword))) {
            memset(neighbor[i].ap_SupportedDataTransferRates, 0,
                    sizeof(neighbor[i].ap_SupportedDataTransferRates));
            memset(neighbor[i].ap_BasicDataTransferRates, 0,
                    sizeof(neighbor[i].ap_BasicDataTransferRates));
            substring = buf+strlen(wl_keyword)+2;
            while((sscanf(substring, "%31s", rates)) != -1) {
                if(!strcmp(rates, "]"))
                    break;
                substring += strlen(rates)+1;
                if((subchar = strchr(rates, '(')) != NULL) {
                    *subchar = '\0';
                    is_basic_rate = TRUE;
                } else
                    is_basic_rate = FALSE;
                strncat(neighbor[i].ap_SupportedDataTransferRates, rates,
                        sizeof(neighbor[i].ap_SupportedDataTransferRates));
                strncat(neighbor[i].ap_SupportedDataTransferRates, ",",
                        sizeof(neighbor[i].ap_SupportedDataTransferRates));
                if(is_basic_rate) {
                    strncat(neighbor[i].ap_BasicDataTransferRates, rates,
                            sizeof(neighbor[i].ap_BasicDataTransferRates));
                    strncat(neighbor[i].ap_BasicDataTransferRates, ",",
                            sizeof(neighbor[i].ap_BasicDataTransferRates));
                }
                memset(rates, 0, sizeof(rates));
            }
            /* Remove the last ',' */
            len = strlen(neighbor[i].ap_SupportedDataTransferRates);
            neighbor[i].ap_SupportedDataTransferRates[len-1] = '\0';
            len = strlen(neighbor[i].ap_BasicDataTransferRates);
            neighbor[i].ap_BasicDataTransferRates[len-1] = '\0';
        }
        /* WIFINEIGHBORDIAGSRES_DTIMPERIOD */
        neighbor[i].ap_DTIMPeriod = WIFINEIGHBORDIAGSRES_DTIMPERIOD_DEFAULTS;

        /* WIFINEIGHBORDIAGSRES_QBSSUTILIZATION */
        wl_keyword =
                wifi_neighborDiagsRes_mapTable[WIFINEIGHBORDIAGSRES_QBSSUTILIZATION].wl_keyword;
        if(!strncmp(buf, wl_keyword, strlen(wl_keyword))) {
            char *s;
            s = strstr(buf, "(");
            sscanf(s+1, "%d", &neighbor[i].ap_ChannelUtilization);
        }
    }

    if (fp_scanresults) {
        fclose(fp_scanresults);
    }

    //WLCSM_TRACE(WLCSM_TRACE_DBG,"END \r\n");
    return ret;
}

/* Extract AP entries from wlX_escanresults file
 * Assumes radio_index is already validated.
 */
int
wlcsm_escanresults_get(int radio_index, wifi_neighbor_ap2_t **neighbor_ap_array,
        unsigned int *output_array_size)
{
    int ret = 0;

    //WLCSM_TRACE(WLCSM_TRACE_DBG,"START \r\n");

    /* Get scan params from file to global scan_params, malloc(chan_list) */
    if (_wlcsm_get_scan_params_from_file(radio_index)) {
        WLCSM_TRACE(WLCSM_TRACE_ERR,"get scan params failed, radio_index %d \r\n",
                radio_index);
        if (scan_params[radio_index].chan_list) {
            free(scan_params[radio_index].chan_list);
            scan_params[radio_index].chan_list = NULL;
        }
        return WLCSM_GEN_ERR;
    }

    if (scan_params[radio_index].chan_list) {
        /* Check escanresults file for failures */
        if (_wlcsm_check_escanresults_file(radio_index, output_array_size)) {
            WLCSM_TRACE(WLCSM_TRACE_ERR,
                    "check escanresults found failure, radio_index %d num_entries %d \r\n",
                    radio_index, *output_array_size);
                ret = WLCSM_GEN_ERR;
        }

        /* Get list of AP's */
        if (_wlcsm_escanresults_get_aps(radio_index, neighbor_ap_array, *output_array_size)) {
            WLCSM_TRACE(WLCSM_TRACE_ERR,
                    "get escanresults ap's failed, radio_index %d num_entries %d \r\n",
                    radio_index, *output_array_size);
        }
    } else {
        WLCSM_TRACE(WLCSM_TRACE_ERR,"scan params %d not initialized \r\n",
                radio_index);
        return WLCSM_GEN_ERR;
    }

    /* Free global chan_list */
    if (scan_params[radio_index].chan_list) {
        free(scan_params[radio_index].chan_list);
        scan_params[radio_index].chan_list = NULL;
    }

    //WLCSM_TRACE(WLCSM_TRACE_DBG,"END \r\n");
    return ret;
}

int
wlcsm_escan_start(int radio_idx, wifi_neighborScanMode_t scan_mode, int dwell_time,
        unsigned int chan_num, unsigned int *chan_list)
{
    int ret = 0;
    FILE *fp_scanparams;
    char buf[WLCSM_MISC_BUF_LEN];
    char buf2[WLCSM_MISC_BUF2_LEN];
    uint32 i = 0;
    int lfd = -1;

    //WLCSM_TRACE(WLCSM_TRACE_DBG,"START \r\n");

    if ((lfd = _wlcsm_get_drvlock(radio_idx)) < 0){
        WLCSM_TRACE(WLCSM_TRACE_ERR,"get lock failed, lfd=%d %s, radio_index %d \r\n",
                lfd,"escan already in progress", radio_idx);
        return WLCSM_GEN_ERR;
    }

    snprintf(buf, sizeof(buf), "/tmp/wl%d_scan_params", radio_idx);
    unlink(buf);
    {
        int sfd = open(buf, O_WRONLY | O_CREAT | O_EXCL | O_NOFOLLOW, 0600);
        fp_scanparams = (sfd >= 0) ? fdopen(sfd, "w") : NULL;
        if (!fp_scanparams && sfd >= 0)
            close(sfd);
     }
     if (!fp_scanparams) {
        WLCSM_TRACE(WLCSM_TRACE_ERR,"fopen %s failed \r\n", buf);
        _wlcsm_free_drvlock(radio_idx, lfd);
        return WLCSM_GEN_ERR;
    }

    fprintf(fp_scanparams, "%s%d\n",
            wifi_scanParams_mapTable[WIFISCANPARAMS_SCANMODE].wl_keyword,
            scan_mode);
    fprintf(fp_scanparams, "%s%d\n",
            wifi_scanParams_mapTable[WIFISCANPARAMS_DWELLTIME].wl_keyword,
            dwell_time);
    fprintf(fp_scanparams, "%s%d\n",
            wifi_scanParams_mapTable[WIFISCANPARAMS_NUMBEROFCHANNELS].wl_keyword,
            chan_num);

    snprintf(buf, sizeof(buf), "%s",
            wifi_scanParams_mapTable[WIFISCANPARAMS_CHANNELLIST].wl_keyword);
    for (i = 0; i < chan_num; i++) {
        snprintf(buf2, sizeof(buf2), "%d ", chan_list[i]);
        strncat(buf, buf2, sizeof(buf2));
    }
    /* Indicate end of list with "]" */
    fprintf(fp_scanparams, "%s]\n", buf);
    fflush(fp_scanparams);
    fclose(fp_scanparams);

    ret = _wlcsm_run_wl_escanresults(radio_idx);
    _wlcsm_free_drvlock(radio_idx, lfd);

    //WLCSM_TRACE(WLCSM_TRACE_DBG,"END \r\n");
    return ret;
}

/* Comcast changed wifi_hal.h
 old: calculate the 4 parameters based on measure rate/interval
 new: just return real-time value
 */
int
wlcsm_getRadioStats2(char *ifname, wlcsm_radio_stats_t *pstats)
{
    char ioctl_buf[WLC_IOCTL_MAXLEN], *ptr;
    wl_chanim_stats_t param, *list;
    chanim_stats_t *stats;
    int tlen, txop;
    wl_cnt_wlc_t *wlc_cnt;
    wl_cnt_info_t *cntinfo;

    /* first 3 parametrs from chanim_stats */
    list = (wl_chanim_stats_t *) ioctl_buf;

    memset(&param, 0, sizeof(param));
    param.buflen = WLC_IOCTL_MAXLEN;
    param.count = 1;
    param.version = WL_CHANIM_STATS_VERSION;

    memset(ioctl_buf, 0, sizeof(ioctl_buf));
    strcpy(ioctl_buf, "chanim_stats");
    tlen = strlen(ioctl_buf) + 1;
    ptr = (char *)(ioctl_buf + tlen);
    memcpy(ptr, &param, sizeof(wl_chanim_stats_t));

    if (wl_ioctl(ifname, WLC_GET_VAR, ioctl_buf, sizeof(ioctl_buf)) < 0) {
        WLCSM_TRACE(WLCSM_TRACE_ERR, "Err: intf:%s chanim_stats for noise\n", ifname);
        return -1;
    }

    stats = list->stats;
    if (stats == NULL) {
        WLCSM_TRACE(WLCSM_TRACE_ERR, "Err: intf:%s stats for chanim_stats is NULL\n", ifname);
        return -1;
    }

    txop = stats->ccastats[CCASTATS_TXOP];
    txop = (txop > 100) ? 100 : txop;
    pstats->ch_util = 100 - txop;
    pstats->act_factor = stats->ccastats[CCASTATS_TXDUR] +
        stats->ccastats[CCASTATS_INBSS];
    pstats->cst_exc = stats->ccastats[CCASTATS_OBSS];

    /* for radio_RetransmissionMetirc */
    if (wl_iovar_get(ifname, "counters", ioctl_buf, WLC_IOCTL_MAXLEN) < 0) {
        WLCSM_TRACE(WLCSM_TRACE_ERR, "Err: intf:%s get counters failed\n", ifname);
        return -1;
    }

    cntinfo = (wl_cnt_info_t *)ioctl_buf;
    cntinfo->version = dtoh16(cntinfo->version);
    cntinfo->datalen = dtoh16(cntinfo->datalen);

    /* Counter buffer is expected to be in xtlv format (version >= 30) */
    if (cntinfo->version != WL_CNT_T_VERSION) {
        WLCSM_TRACE(WLCSM_TRACE_ERR, "\tIncorrect version of counters struct: "
            "expected %d; got %d\n", WL_CNT_T_VERSION, cntinfo->version);
        return -1;
    }

    if (!(wlc_cnt = (wl_cnt_wlc_t *)GET_WLCCNT_FROM_CNTBUF(ioctl_buf))) {
        WLCSM_TRACE(WLCSM_TRACE_ERR, "Err: counter information extraction failed\n");
        return -1;
    }

    pstats->retx_metric = wlc_cnt->txframe ? (wlc_cnt->txretrie * 100 / wlc_cnt->txframe):
        (wlc_cnt->txretrie ? 100 : 0);

    return 0;
}

/* setup CSI Engine */
int
wl_set_csimon(unsigned int radioIndex, unsigned char *sta, unsigned char enable, unsigned int delay)
{
	int err = -1;
	char ifname[IFNAMSIZ];
	wlc_csimon_sta_config_t csimon_cfg;

	if (radioIndex >= MAX_WLAN_ADAPTER) {
		WL_CSI_ERR("%s: radioIndex[%d] out of range\n", __FUNCTION__, radioIndex);
		return err;
	}
	if (!sta || ETHER_ISNULLADDR(sta)) {
		WL_CSI_ERR("%s: NULL STA or No STA addr\n", __FUNCTION__);
		return err;
	}

	if (enable && ETHER_ISBCAST(sta)) {
		WL_CSI_ERR("%s: CSI Enable failure with BCAST\n", __FUNCTION__);
		return err;
	}

	WL_CSI_INFO("%s wl%d enable:%d delay:%d\n", __FUNCTION__, radioIndex, enable, delay);

	snprintf(ifname, sizeof(ifname) - 1, "%s%d", WLAN_PREFIX, radioIndex);
	ifname[sizeof(ifname) - 1] = '\0';

	memset(&csimon_cfg, 0, sizeof(wlc_csimon_sta_config_t));
	csimon_cfg.version = htod16(CSIMON_STACONFIG_VER);
	csimon_cfg.length = htod16(CSIMON_STACONFIG_LENGTH);

	if (enable) {
		/* Enable CSI */
		csimon_cfg.cmd = htodenum(CSIMON_CFG_CMD_ENB);
		WL_CSI_DBG("CSI enable\n");
		err = wl_iovar_set(ifname, "csimon", &csimon_cfg, sizeof(wlc_csimon_sta_config_t));
		if (err) {
			WL_CSI_ERR("%s CSI Enable failure. ret :%d\n", __FUNCTION__, err);
			return err;
		}

		/* Add STA Mac to CSI */
		csimon_cfg.cmd = htodenum(CSIMON_CFG_CMD_ADD);
		csimon_cfg.monitor_interval = htod32(delay);
		memcpy(&csimon_cfg.ea, sta, ETHER_ADDR_LEN);
		WL_CSI_DBG("CSI Add Mac:"MACF"\n", ETHER_TO_MACF(csimon_cfg.ea));
		err = wl_iovar_set(ifname, "csimon", &csimon_cfg, sizeof(wlc_csimon_sta_config_t));
		if (err)
			WL_CSI_ERR("%s wl:%d CSI Add failure, ret:%d\n",
				__FUNCTION__, radioIndex, err);
	} else {
		/* Del Mac from CSI */
		csimon_cfg.cmd = htodenum(CSIMON_CFG_CMD_DEL);
		memcpy(&csimon_cfg.ea, sta, ETHER_ADDR_LEN);
		WL_CSI_DBG("CSI Del Mac:"MACF"\n", ETHER_TO_MACF(csimon_cfg.ea));
		err = wl_iovar_set(ifname, "csimon", &csimon_cfg, sizeof(wlc_csimon_sta_config_t));

		/* for Bcast MAC, continue to disable CSI even "del" fail, to stop csi */
		if (ETHER_ISBCAST(sta)) {
			/* disbale CSI w/ Bcast */
			csimon_cfg.cmd = htodenum(CSIMON_CFG_CMD_DSB);
			err = wl_iovar_set(ifname, "csimon", &csimon_cfg,
				sizeof(wlc_csimon_sta_config_t));

			WL_CSI_DBG("CSI disable\n");
			if (err)
				WL_CSI_ERR("%s CSI Disable failure[err:%d]\n", __FUNCTION__, err);
			return err;
		}
	}
	return err;
}

/* set decimation */
static int
wl_csi_set_decimation(unsigned int radioIndex, unsigned int decimation)
{
	int ret;
	char ifname[IFNAMSIZ];

	snprintf(ifname, sizeof(ifname) - 1, "%s%d", WLAN_PREFIX, radioIndex);
	ifname[sizeof(ifname) - 1] = '\0';

	ret = wl_iovar_set(ifname, "csi_deci", &decimation, sizeof(decimation));
	if (ret) {
		WL_CSI_ERR("%s: %s[%d] Set CSI decimation failed. err:%d\n",
			__FUNCTION__, ifname, radioIndex, ret);
	}

	return ret;
}

/* read AX/BE chip type */
static int
wl_csi_read_chip_type(unsigned int radioIndex)
{
	int err;
	char ifname[IFNAMSIZ];
	wlc_rev_info_t revinfo;

	snprintf(ifname, sizeof(ifname) - 1, "%s%d", WLAN_PREFIX, radioIndex);
	ifname[sizeof(ifname) - 1] = '\0';

	err = wl_ioctl(ifname, WLC_GET_REVINFO, &revinfo, sizeof(revinfo));
	if (err) {
		WL_CSI_ERR("%s: %s Failed to get revinfo, err: %d\n", __FUNCTION__, ifname, err);
		return -1;
	}

	if (dtoh32(revinfo.corerev) > 133)
		csi_chip_type[radioIndex] = CSI_CHIP_TYPE_BE;
	else
		csi_chip_type[radioIndex] = CSI_CHIP_TYPE_AX;

	WL_CSI_DBG("%s: chip_type[%d]: %d\n", __FUNCTION__, radioIndex, csi_chip_type[radioIndex]);

	return 0;
}

/* get AX/BE chip type */
int
wl_csi_get_chip_type(unsigned int radioIndex)
{
	if (radioIndex >= MAX_WLAN_ADAPTER)
		return -1;

	return csi_chip_type[radioIndex];
}

/* forward csi rec to upper layer  */
static void
wl_csi_rec_rx(unsigned int radioIndex, unsigned int *csi_rec)
{
	bcm_csimon_hdr_t *hdr = (bcm_csimon_hdr_t *)csi_rec;

	if (csi_msglevel & CSI_LOG_VERBOSE) {
		WL_CSI_PRT("Start %s: Header:\n", __FUNCTION__);
		WL_CSI_PRT("frameid:%x\n", hdr->data.format_id);
		WL_CSI_PRT("Client-ea:"MACF"\n", ETHERP_TO_MACF(hdr->data.client_ea));
		WL_CSI_PRT("bss-ea:"MACF"\n", ETHERP_TO_MACF(hdr->data.bss_ea));
		WL_CSI_PRT("chaspec:%04X\n", hdr->data.chanspec);
		WL_CSI_PRT("tx:%X\n", hdr->data.txstreams);
		WL_CSI_PRT("rx:%X\n", hdr->data.rxstreams);
		WL_CSI_PRT("report_ts:0x%x\n", hdr->data.report_ts);
		WL_CSI_PRT("assoc_ts:0x%x\n", hdr->data.assoc_ts);
		WL_CSI_PRT("rssi:%02x:%02x:%02x:%02x\n", hdr->data.rssi[0], hdr->data.rssi[1],
			hdr->data.rssi[2], hdr->data.rssi[3]);
		WL_CSI_PRT("cfo:0x%x\n", hdr->data.cfo);
	}

	/* call callback to forward csi to upper layer */
	if (csi_cb) {
		csi_cb(radioIndex, (char *)csi_rec);
		csi_sent++;
		WL_CSI_INFO("%s sent:%d\n", __FUNCTION__, csi_sent);
	}
	else {
		csi_skipped++;
		WL_CSI_ERR("%s: callback is NULL. Skipped:%d\n", __FUNCTION__, csi_skipped);
	}
	return;
}

/* open netlink socket for wl interafce */
static int
wl_csi_nl_sock_open(unsigned int radioIndex)
{
	int fd;
	/* csi socket portocol used by dhd driver: 23 for wlan 0, 22 for wl1, 24 for wl2 */
	unsigned int nl_socket_id[3] = {23, 22, 24};
	struct sockaddr_nl src_addr;

	WL_CSI_INFO("Enter: %s\n", __FUNCTION__);

	if (radioIndex >= ARRAYSIZE(nl_socket_id)) {
		WL_CSI_ERR("CSI doesnot support >%d adapters\n",
			ARRAYSIZE(nl_socket_id));
		return -1;
	}
	WL_CSI_DBG("%s Netlink socket for intf %d id: %d\n",
		__FUNCTION__, radioIndex, nl_socket_id[radioIndex]);

	/* Create a netlink socket */
	fd = socket(AF_NETLINK, SOCK_RAW, nl_socket_id[radioIndex]);
	if (fd < 0) {
		WL_CSI_ERR("%s Netlink socket %d create failed\n",
			__FUNCTION__,  nl_socket_id[radioIndex]);
		return (-1);
	}

	/* Associate a local address with the opened socket */
	memset(&src_addr, 0, sizeof(src_addr));
	src_addr.nl_family = AF_NETLINK;
	src_addr.nl_pid = getpid();
	src_addr.nl_groups = CSIMON_GRP_BIT;  /* mcast group */
	if (bind(fd, (struct sockaddr *)&src_addr, sizeof(src_addr)) < 0) {
		WL_CSI_ERR("%s Netlink socket %d bind failed\n",
			__FUNCTION__, nl_socket_id[radioIndex]);
		close(fd);
		return (-1);
	}

	WL_CSI_INFO("Return: %s\n", __FUNCTION__);
	return fd;
}

/* thread to read csi data from driver and forward to upper layer */
static void
wl_csi_rec_thread(void *arg)
{
	int *fd = (int *)arg;
	int sz = 0, n, idx = 0;
	static unsigned int rec_rx = 0, rec_rx_err = 0;
	struct sockaddr_nl nl_addr;
	struct msghdr msg;
	struct nlmsghdr *nlh = NULL;
	struct iovec iov;
	struct timeval stv = {1, 0};    /* timed out every second */
	fd_set fdset;
	int fdmax = -1, status;

	WL_CSI_INFO("Enter: %s\n", __FUNCTION__);

	/* Allocate memory for receiving CSI record */
	nlh = (struct nlmsghdr *)malloc(NLMSG_SPACE(CSI_MAX_PAYLOAD));
	if (nlh == NULL) {
		WL_CSI_ERR("Out of memory allocating record buffer\n");
		return;
	}

	/* Read the message from kernel */
	csi_loop = 1;
	while (csi_loop) {
		stv.tv_sec = 1;
		stv.tv_usec = 0;

		/* Fill in the netlink message header */
		memset(nlh, 0, NLMSG_SPACE(CSI_MAX_PAYLOAD));
		nlh->nlmsg_len = NLMSG_SPACE(CSI_MAX_PAYLOAD);
		nlh->nlmsg_pid = getpid();
		nlh->nlmsg_flags = 0;

		/* Fill in the socket msg structure */
		iov.iov_base = (void *)nlh;
		iov.iov_len = NLMSG_SPACE(CSI_MAX_PAYLOAD);
		memset(&msg, 0, sizeof(struct msghdr));
		msg.msg_name = (void *)&nl_addr;
		msg.msg_namelen = sizeof(nl_addr);
		msg.msg_iov = &iov;
		msg.msg_iovlen = 1;

		FD_ZERO(&fdset);
		for (n = 0; n < MAX_WLAN_ADAPTER; n++) {
			FD_SET(fd[n], &fdset);
			if (fd[n] > fdmax)
				fdmax = fd[n];
		}

		status = select(fdmax + 1, &fdset, NULL, NULL, &stv);
		if (status > 0) {
			for (n = 0; n < MAX_WLAN_ADAPTER; n++) {
				if ((fd[n] >= 0) && FD_ISSET(fd[n], &fdset)) {
					idx = n;
					WL_CSI_DBG("recv wl[%d]...\n", idx);
					break;
				}
			}
		} else {
			WL_CSI_DBG("csi rec reading timeout....\n");
			continue;
		}

		if (n >= MAX_WLAN_ADAPTER) {
			WL_CSI_DBG("%s not CSI data, continue\n", __FUNCTION__);
			continue;
		}

		rec_rx++;
		sz = recvmsg(fd[idx], &msg, 0);

		if (sz <= 0) {
			rec_rx_err++;
			WL_CSI_ERR("%s %d:recvmsg returned %d rec_rx:%d rec_rx_err:%d\n",
				__FUNCTION__, __LINE__, sz, rec_rx, rec_rx_err);
			continue;
		}

		WL_CSI_DBG("sz:%d\n", sz);
		wl_csi_rec_rx(idx, (unsigned int *)NLMSG_DATA(nlh));
	}

	free(nlh);
	csi_thread_started = 0;

	WL_CSI_INFO("%s: return\n", __FUNCTION__);
	return;
}

/* Prepare and start CSI thread */
int
wl_csi_start(unsigned int radioIndex)
{
	int ret = 0, i;
	char *ptr = wlcsm_nvram_get("csi_msglevel");

	/* read msglevel setting */
	if (ptr) {
		csi_msglevel = atoi(ptr);
	}
	WL_CSI_INFO("csi_msglevel=0X%X\n", csi_msglevel);

	if (radioIndex >= MAX_WLAN_ADAPTER) {
		WL_CSI_ERR("%s: radioIndex[%d] out of range\n", __FUNCTION__, radioIndex);
		ret = -1;
		return ret;
	}

	WL_CSI_INFO("%s starting csi thread...\n", __FUNCTION__);
	/* wl radioIndex is to collect CSI data */
	csi_engine_needed[radioIndex] = 1;

	if (csi_thread_started) {
		WL_CSI_DBG("%s: csi thread already started.\n", __FUNCTION__);
		ret = -2;
		return ret;
	}

	WL_CSI_INFO("%s: csi_sent:%u csi_skipped:%u\n", __FUNCTION__, csi_sent, csi_skipped);

	/* Open netlink socket to recive CSI records */
	for (i = 0; i < MAX_WLAN_ADAPTER; i++) {
		sock_fd[i] = wl_csi_nl_sock_open(i);
		if (sock_fd[i] < 0)
			WL_CSI_ERR("%s:csi_nl_sock_open fails[unsupported]:%d.\n",
				__FUNCTION__, sock_fd[i]);

		if (wl_csi_read_chip_type(i) < 0) {
			WL_CSI_DBG("%s: read chip type fails. ignored. \n", __FUNCTION__);
			continue;
		}

		/* Set 4x decimation to reduce CPU load */
		WL_CSI_DBG("%s: set csi decimal[%d]\n", __FUNCTION__, i);
		if (wl_csi_get_chip_type(i) == CSI_CHIP_TYPE_BE)
			wl_csi_set_decimation(i, 4);
	}

	/* create pthread to read CSI data */
	if (pthread_create(&csi_thread, NULL, (void *)&wl_csi_rec_thread, (void *)sock_fd)) {
		WL_CSI_ERR("%s: pthread_create fails\n", __FUNCTION__);
		ret = -3;
		goto exit;
	}

	WL_CSI_INFO("Done well %s \n", __FUNCTION__);
	csi_thread_started = 1;
	return 0;

exit:
	for (i = 0; i < MAX_WLAN_ADAPTER; i++) {
		if (sock_fd[i] >= 0) {
			close(sock_fd[i]);
			sock_fd[i] = -1;
		}
	}
	WL_CSI_INFO("Done exit %s \n", __FUNCTION__);
	return ret;
}

/* Stop csi thread and clean up */
int
wl_csi_stop(unsigned int radioIndex)
{
	int i, cnt = 0;

	if (radioIndex >= MAX_WLAN_ADAPTER) {
		WL_CSI_ERR("%s: radioIndex[%d] out of range\n", __FUNCTION__, radioIndex);
		return -1;
	}

	WL_CSI_INFO("%s: wl%d stop collecting csi data\n", __FUNCTION__, radioIndex);
	csi_engine_needed[radioIndex] = 0;

	if (csi_thread_started) {
		for (i = 0; i < MAX_WLAN_ADAPTER; i++) {
			if (csi_engine_needed[i]) {
				WL_CSI_DBG("wl%d is collecting CSI data."
					"Donot stop csi thread\n", i);
				return 0;
			}
		}

		csi_loop = 0;
		/* wait for a few sec to allow csi thread to exit */
		while ((csi_thread_started != 0) && (++cnt < 5))
			sleep(1);

		if (csi_thread_started) {
			WL_CSI_ERR(("Fails to stop csi therad...\n"));
			return -1;
		}

		for (i = 0; i < MAX_WLAN_ADAPTER; i++) {
			if (sock_fd[i] >= 0) {
				close(sock_fd[i]);
				sock_fd[i] = -1;
			}
		}

		WL_CSI_INFO("stopped csi thread:%d\n", csi_thread_started);
		WL_CSI_INFO("csi_sent:%u csi_skipped:%u\n", csi_sent, csi_skipped);
		return 0;
	} else {
		WL_CSI_ERR("csi thread not started:%d\n", csi_thread_started);
		return -1;
	}
}

/* Register csi callback */
void
wl_csi_register(csi_cb_t cb)
{
	csi_cb = cb;
	WL_CSI_INFO("%s: callback:%p\n", __FUNCTION__, (void *)cb);
	return;
}
