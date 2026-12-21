/***********************************************************************
 *
 *  Copyright (c) 2018  Broadcom Corporation
 *  All Rights Reserved
 *
<:label-BRCM:2012:proprietary:standard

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
/* Portions of this code may have been modified by generative ai. */

#include <stdlib.h>
#include <unistd.h>
#include <string.h>
#include <stdio.h>
#include <errno.h>
#include <fcntl.h>
#include <sys/ioctl.h>
#include <sys/socket.h>
#include <sys/types.h>
#include <sys/wait.h>
#include <sys/stat.h>
#include <linux/if.h>
#include "bcmnet.h"
#include "bcm/bcmswapitypes.h"
#include "pwrctl_api.h"
#ifdef BRCM_WLAN
#include "bcm_wlan_defs.h"
#endif /* BRCM_WLAN */
#include "bcm/flexrmdefs.h"
#ifdef BRCM_VOICE_SUPPORT
#include "cms_msg.h"
#include "cms_eid.h"
#include <bcm_slicslac.h>
#endif /* BRCM_VOICE_SUPPORT */
#include "bdmf_chrdev.h"
#include <stdbool.h>
#include <limits.h>

#define SCS_UTIL "/bin/bs"

#define IS_VALID_STRTOL(val, str, endptr) !((errno == ERANGE && (val == LONG_MAX || val == LONG_MIN)) || ((endptr) == (str)))
#define __SAFE_STR(str, rep) (NULL != (str)) ? (str) : (rep)
#define SAFE_STR(str) __SAFE_STR(str, "N/A")

#define APPEND_STR(str, offset, max_size, fmt, arg ...) snprintf((str) + offset, max_size - offset, fmt, ##arg)
#define APPEND_CHR_ARR(arr, offset, fmt, arg ...) APPEND_STR(arr, offset, sizeof(arr), fmt, ##arg)

#define GET_ENM_2_STR_DESC(enum_end_sentinel, idx, ...) \
    (const char * [(enum_end_sentinel) + 1]){__VA_ARGS__}[(0 > (signed)(idx)) || ((signed)(enum_end_sentinel) < (signed)(idx)) \
    ? (enum_end_sentinel) : (idx)]
#define GET_PWR_STATE_DESC(state) \
    GET_ENM_2_STR_DESC(PWR_STATE_END, state, "UNKNOWN", "ACTIVE", "ACTIVE LOWPOWER", "STANDBY", "DEEPSLEEP", "UNKNOWN")

#define system_run(cmd) ___system_check(__FUNCTION__, system(__SAFE_STR(cmd, "")), SAFE_STR(cmd))
#define system_run_silent(cmd) ___system_check_silent(system(__SAFE_STR(cmd, "")))
#define is_resource_resident(resource) ___is_resource_resident(__FUNCTION__, SAFE_STR(resource))

#define MUTE_OUTPUT "> /dev/null"


static const pwr_feature_t *pwr_feature_get(pwr_type_t type);
static int pwr_status_show_one(const pwr_feature_t *f, char *param);

static int ___system_check(const char *caller, int status, const char *sys_cmd);
static int ___system_check_silent(int status);
static bool ___is_resource_resident(const char * caller, const char * resource);

static inline bool read_strtol(long * val, const char * line) {

    bool rc  = false;

    if ((NULL != val) && (NULL != line)) {    
        char * pend;

        *val  = strtol(line, &pend, 0);
        rc = IS_VALID_STRTOL(*val, line, pend);
    }

    return rc;
}

static int file_exist(char *filename)
{
    struct stat buffer;
    return (stat(filename, &buffer) == 0);
}

#define PMC_SMC_SYSFS_PROBE "/sys/power/dvfs"
/**
 * @brief Detect whether the running system's PMC is SMC/RPC-based (impl2)
 *        rather than the classic register-based PMC (impl1), by probing for
 *        a sysfs node that only the SMC-based driver creates at init. The
 *        result is fixed at boot, so it is cached after the first call.
 * @return int 1 if the system uses SMC-based PMC, 0 otherwise
 */
int pwr_api_is_smc(void)
{
    static int is_smc = -1;

    if (is_smc < 0)
        is_smc = file_exist(PMC_SMC_SYSFS_PROBE) ? 1 : 0;

    return is_smc;
}

#define WOL_TIMER_PROBE "/proc/driver/enet/wol_timer"
/**
 * @brief Detect whether the system implements wol_timer
 */
int pwr_api_is_wol(void)
{
    static int is_wol_timer = -1;

    if (is_wol_timer < 0)
        is_wol_timer = file_exist(WOL_TIMER_PROBE) ? 1 : 0;

    return is_wol_timer;
}


static int pwr_api_file_read_line(char *filename, char *line, int line_num)
{
    int ret = 0;
    int i;
    FILE *file;

    if (!file_exist(filename))
        return -1;

    file = fopen(filename, "r");
    if (file == NULL)
        return -1;

    for (i = 0; i < line_num; i++)
    {
        if (fgets(line, 256, file) == NULL)
            ret = -1;
    }

    fclose(file);
    return ret;
}

static int pwr_api_file_write_line(char *filename, char *line)
{
    char command[256];

    if (!file_exist(filename))
        return -1;

    snprintf(command, sizeof(command), "echo %s > %s 2>/dev/null", line, filename);
    return system(command);
}

static int pwr_api_file_read_int(char *filename, int *num)
{
    char line[256];

    if (pwr_api_file_read_line(filename, line, 1))
        return -1;

    *num = atoi(line);

    return 0;
}

static int pwr_api_file_write_int(char *filename, int num)
{
    char line[256];

    snprintf(line, sizeof(line), "%d", num);
    return pwr_api_file_write_line(filename, line);
}

static int sock_init(char *ifname, int *skfd, struct ifreq *ifr)
{
    int ret = -1;

    if ((*skfd = socket(AF_INET, SOCK_DGRAM, 0)) < 0)
        goto Exit;

    if (ifname)
    {
        strncpy(ifr->ifr_name, ifname, sizeof(ifr->ifr_name)-1);
        ifr->ifr_name[sizeof(ifr->ifr_name)-1] = '\0';
    }
    else
        strcpy(ifr->ifr_name, "bcmsw");

    if (ioctl(*skfd, SIOCGIFINDEX, ifr) < 0)
        goto Exit;

    ret = 0;

Exit:

    return ret;
}
/* WIFI Suspend */
#if !defined(WL_MAX_NUM_RADIO)
#define WL_MAX_NUM_RADIO            4
#endif

#define WIFI_SCRIPT                 "/etc/init.d/wifi.sh"
#define TMP_WIFI_CMD_LOG            "/tmp/wifi_pwrctl_log"
#define WIFI_PWR_IF_CNT_CMD         WIFI_SCRIPT " dsps status | grep %s | awk '{print $2}' | tr '\n' ' ' | awk '{print NF}' > " TMP_WIFI_CMD_LOG
#define WIFI_PWR_UP_CNT_CMD         WIFI_SCRIPT " dsps status | grep %s | awk '{print $6}' | grep 0 | tr '\n' ' ' | awk '{print NF}' > " TMP_WIFI_CMD_LOG
#define WIFI_PWR_CTRL_CMD           WIFI_SCRIPT " dsps power_%s %s %d "

/* Get available WiFi interface (s) count */
int pwr_api_wifi_dsps_ifcnt(char *param)
{
    int ifcnt=0;
    char command[256];
    char line[256];

    /* Check if the interface is valid or not */
    snprintf(command, sizeof(command), WIFI_PWR_IF_CNT_CMD,
        param ? param : "wl");

    if (system(command) == -1) {
        printf("Error: failed to execute command=[%s]\n", command);
    }

    if (pwr_api_file_read_line(TMP_WIFI_CMD_LOG, line, 1) == 0) {
        sscanf(line, "%d", &ifcnt);
    }

    return ifcnt;
}


/* Get given WiFi interface (s) power up status */
int pwr_api_wifi_dsps_upcnt(char *param)
{
    int ifcnt=0;
    char command[256];
    char line[256];

    /* Get the power up stats */
    snprintf(command, sizeof(command), WIFI_PWR_UP_CNT_CMD,
        param ? param : "wl");

    if (system(command) == -1) {
        printf("Error: failed to execute command=[%s]\n", command);
    }

    if (pwr_api_file_read_line(TMP_WIFI_CMD_LOG, line, 1) == 0) {
        sscanf(line, "%d", &ifcnt);
    }

    return ifcnt;

}

/* Get WiFi interface power down status */
int pwr_api_wifi_dsps_get(char *param, int *enable)
{
    int upcnt=0;

    if (!file_exist(WIFI_SCRIPT)) {
        return -1;
    }

    if (pwr_api_wifi_dsps_ifcnt((param) ? param : "wl") <= 0) {
        /* Failure or interface doesn't exist */
        return -1;
    }

    upcnt =  pwr_api_wifi_dsps_upcnt((param) ? param : "wl");

    /* upcnt =0 - WiFi down enable */
    /* upcnt >0 - WiFi down disable */
    *enable = (upcnt) ? 0 : 1;

    return 0;
}

/* Set WiFi interface power (down/up) */
int pwr_api_wifi_dsps_set(char *param, int enable, int preserve)
{
    int en;
    char command[256];

    if (pwr_api_wifi_dsps_get(param, &en)) {
        return -1;
    }
    /* Power up/down all available WiFi interfaces */
    snprintf(command, sizeof(command), WIFI_PWR_CTRL_CMD,
        enable ? "down" : "up", param ? param : "all", preserve); 

    return system(command);
}

/* Show WiFi interfaces power down status */
int pwr_api_wifi_dsps_show(__attribute__ ((unused)) char *param)
{
    int i;
    int ifcnt=0;
    char ifname[4];

    if (!file_exist(WIFI_SCRIPT)) {
        return -1;
    }

    if ((ifcnt = pwr_api_wifi_dsps_ifcnt("wl")) <= 0) {
        /* Failure or interface doesn't exist */
        pwr_status_show_one(pwr_feature_get(PWR_TYPE_WLDPD), NULL);
        return -1;
    }

    for (i=0; i < ifcnt; i++) {
        if (i < WL_MAX_NUM_RADIO){
	    snprintf(ifname, sizeof(ifname), "wl%1d", (unsigned int)i);
            pwr_status_show_one(pwr_feature_get(PWR_TYPE_WLDPD), ifname);
        }
    }

    return 0;
}

int pwr_api_wifi_suspend_get(__attribute__ ((unused)) char *param, int *enable)
{
    return pwr_api_wifi_dsps_get(NULL, enable);
}

int pwr_api_wifi_suspend_set( __attribute__ ((unused)) char *param, int enable)
{
    return pwr_api_wifi_dsps_set(NULL, enable, 0);
}

/*
 * Get power down status of wlan interface(s)
 */
int pwr_api_wldpd_get(char *param, int *enable)
{
    return pwr_api_wifi_dsps_get(param, enable);
}

/*
 * Enable/disable power down of wlan interface(s)
 */
int pwr_api_wldpd_set(char *param, int enable)
{
    return pwr_api_wifi_dsps_set(param, enable, 1);
}

/*
 * Show status of all wlan interfaces power down status
 */
int pwr_api_wldpd_show(char *param)
{
    return pwr_api_wifi_dsps_show(param);
}


/* Disk Suspend: USB, SATA etc. */
#define DISK_SCRIPT                 "/etc/init.d/disk.sh"
#define TMP_DISK_MODULES            "/tmp/disk_modules"
int pwr_api_disk_suspend_get(__attribute__ ((unused)) char *param, int *enable)
{
    char command[256];
    char line[256];

    if (!file_exist(DISK_SCRIPT))
        return -1;

    snprintf(command, sizeof(command), "%s %s > %s", DISK_SCRIPT, "modules", TMP_DISK_MODULES);
    if (system(command) == -1)
    {
        printf("Error: failed to execute command=[%s]\n", command);
    }

    *enable = pwr_api_file_read_line(TMP_DISK_MODULES, line, 1) ? 1 : 0;
    return 0;
}

int pwr_api_disk_suspend_set(__attribute__ ((unused)) char *param, int enable)
{
    int en;
    char command[256];

    if (pwr_api_disk_suspend_get(NULL, &en))
        return -1;

    if (enable == en)
        return -1;

    snprintf(command, sizeof(command), "%s %s " MUTE_OUTPUT, DISK_SCRIPT, enable ? "suspend" : "resume");
    return system(command);
}

/* UBUS DCM */
#define MODULE_UBUS_DCM             "/sys/module/ubus4_dcm/parameters/enable"
int pwr_api_ubus_dcm_get(__attribute__ ((unused)) char *param, int *enable)
{
    return pwr_api_file_read_int(MODULE_UBUS_DCM, enable);
}

int pwr_api_ubus_dcm_set(__attribute__ ((unused)) char *param, int enable)
{
    return pwr_api_file_write_int(MODULE_UBUS_DCM, enable);
}

/* Reduced performance mode (PMC) */
#define SYS_POWER_BPCM_REDUCED_PERF "/sys/power/bpcm/reduced_perf_mode"
int pwr_api_reduced_perf_get(__attribute__ ((unused)) char *param, int *enable)
{
    return pwr_api_file_read_int(SYS_POWER_BPCM_REDUCED_PERF, enable);
}

int pwr_api_reduced_perf_set(__attribute__ ((unused)) char *param, int enable)
{
    return pwr_api_file_write_int(SYS_POWER_BPCM_REDUCED_PERF, enable ? 7 : 0);
}

/* XRDP Clock Gating */
#define TMP_CLOCK_GATE              "/tmp/clock_gate"
int pwr_api_xrdp_clock_gate_get(__attribute__ ((unused)) char *param, int *enable)
{
    char line[256];
    char *p;

    if (system(SCS_UTIL " /b/e system clock_gate > "TMP_CLOCK_GATE" 2>&1"))
        return -1;

    if (pwr_api_file_read_line(TMP_CLOCK_GATE, line, 3))
        return -1;

    p = strstr(line, ":");
    if (!p)
        return -1;

    *enable = !strncmp(p + 2, "yes", 3) ? 1 : 0;

    return 0;
}

int pwr_api_xrdp_clock_gate_set(__attribute__ ((unused)) char *param, int enable)
{
    char command[256], *ptr = SCS_UTIL;

    if (false == is_resource_resident(ptr)) {
        return -1;
    }
    snprintf(command, sizeof(command), SCS_UTIL " /b/c system clock_gate=%s", enable ? "yes" : "no");
    return system(command);
}

int pwr_api_xrdp_clock_divider_get(__attribute__ ((unused)) char *param, int *enable)
{
    int ret = -1;
    int skfd;
    struct ifreq ifr;
    struct ethswctl_data ethswctl;

    memset((void *)&ifr, 0, sizeof(struct ifreq));
    memset((void *)&ethswctl, 0, sizeof(struct ethswctl_data));

    if (sock_init(NULL, &skfd, &ifr) < 0)
        goto Exit;

    ethswctl.op = ETHSWXRDPDIV; 
    ethswctl.type = TYPE_GET;
    ifr.ifr_data = (void *)&ethswctl;

    ret = ioctl(skfd, SIOCETHSWCTLOPS, &ifr);

    *enable = (ret) ? 0 : ethswctl.val;

Exit:
    if (skfd >= 0)
        close(skfd);

    return ret;
}

int pwr_api_xrdp_clock_divider_set(__attribute__ ((unused)) char *param, int enable)
{
    int ret = -1;
    int skfd;
    struct ifreq ifr;
    struct ethswctl_data ethswctl;

    memset((void *)&ifr, 0, sizeof(struct ifreq));
    memset((void *)&ethswctl, 0, sizeof(struct ethswctl_data));

    if (sock_init(NULL, &skfd, &ifr) < 0)
        goto Exit;

    ethswctl.op = ETHSWXRDPDIV; 
    ethswctl.type = TYPE_SET;
    ethswctl.val = enable;
    ifr.ifr_data = (void *)&ethswctl;

    ret = ioctl(skfd, SIOCETHSWCTLOPS, &ifr);

Exit:
    if (skfd >= 0)
        close(skfd);

    return ret;
}

/* Network device down */
static int pwr_api_net_down_get_one(char *ifname, int *enable)
{
    int ret = -1;
    int skfd;
    struct ifreq ifr;

    memset((void *)&ifr, 0, sizeof(struct ifreq));
    if (sock_init(ifname, &skfd, &ifr) < 0)
        goto Exit;

    if ((ret = ioctl(skfd, SIOCGIFFLAGS, &ifr)))
        goto Exit;

    *enable = ifr.ifr_flags & IFF_UP ? 0 : 1;

Exit:
    if (skfd >= 0)
        close(skfd);

    return ret;
}

static int pwr_api_net_down_set_one(char *ifname, int enable)
{
    int ret = -1;
    int skfd;
    struct ifreq ifr;

    memset((void *)&ifr, 0, sizeof(struct ifreq));
    if (sock_init(ifname, &skfd, &ifr) < 0)
        goto Exit;

    if ((ret = ioctl(skfd, SIOCGIFFLAGS, &ifr)))
        goto Exit;

    if (enable)
        ifr.ifr_flags &= ~IFF_UP;
    else
        ifr.ifr_flags |= IFF_UP;

    if ((ret = ioctl(skfd, SIOCSIFFLAGS, &ifr)))
        goto Exit;

Exit:
    if (skfd >= 0)
        close(skfd);

    return ret;
}

static int pwr_api_net_down_get_global(int *enable)
{
    int ret = -1;
    int skfd;
    struct ifreq ifr;
    struct ethswctl_data ethswctl;

    memset((void *)&ifr, 0, sizeof(struct ifreq));
    memset((void *)&ethswctl, 0, sizeof(struct ethswctl_data));
    if (sock_init(NULL, &skfd, &ifr) < 0)
        goto Exit;

    ethswctl.op = ETHSWLANPWR; 
    ethswctl.type = TYPE_GET;
    ifr.ifr_data = (void *)&ethswctl;

    ret = ioctl(skfd, SIOCETHSWCTLOPS, &ifr);
    *enable = ethswctl.val == 0;

Exit:
    if (skfd >= 0)
        close(skfd);

    return ret;
}

static int pwr_api_net_down_set_global(int enable)
{
    int ret = -1;
    int skfd;
    struct ifreq ifr;
    struct ethswctl_data ethswctl;

    memset((void *)&ifr, 0, sizeof(struct ifreq));
    memset((void *)&ethswctl, 0, sizeof(struct ethswctl_data));
    if (sock_init(NULL, &skfd, &ifr) < 0)
        goto Exit;

    ethswctl.op = ETHSWLANPWR; 
    ethswctl.type = TYPE_SET;
    ethswctl.val = enable ? 0 : 1;
    ifr.ifr_data = (void *)&ethswctl;

    ret = ioctl(skfd, SIOCETHSWCTLOPS, &ifr);

Exit:
    if (skfd >= 0)
        close(skfd);

    return ret;
}

int pwr_api_net_down_get(char *param, int *enable)
{
    if (param)
        return pwr_api_net_down_get_one(param, enable);
    else
        return pwr_api_net_down_get_global(enable);
}

int pwr_api_net_down_set(char *param, int enable)
{
    if (param)
        return pwr_api_net_down_set_one(param, enable);
    else
        return pwr_api_net_down_set_global(enable);
}

int pwr_api_net_down_show(__attribute__ ((unused)) char *param)
{
    int i;
    char ifname[6];

    for (i = 0; i < 16; i++)
    {
        snprintf(ifname, sizeof(ifname), "eth%d", i);
        pwr_status_show_one(pwr_feature_get(PWR_TYPE_NET), ifname);
    }

    return 0;
}

/* PHY Power Down */
static __attribute__ ((unused)) int pwr_api_phy_down_get_one(char *ifname, int *enable)
{
    int ret = -1;
    int skfd;
    struct ifreq ifr;
    struct ethctl_data ethctl;

    memset((void *)&ifr, 0, sizeof(struct ifreq));
    memset((void *)&ethctl, 0, sizeof(ethctl));
    if (sock_init(ifname, &skfd, &ifr) < 0)
        goto Exit;

    ethctl.op = ETHGETPHYPWR; 
    ifr.ifr_data = (void *)&ethctl;

    ret = ioctl(skfd, SIOCETHCTLOPS, &ifr);
    *enable = ethctl.ret_val ? 0 : 1;

Exit:
    if (skfd >= 0)
        close(skfd);

    return ret;
}

static __attribute__ ((unused)) int pwr_api_phy_down_set_one(char *ifname, int enable)
{
    int ret = -1;
    int skfd;
    struct ifreq ifr;
    struct ethctl_data ethctl;

    memset((void *)&ifr, 0, sizeof(struct ifreq));
    memset((void *)&ethctl, 0, sizeof(ethctl));
    if (sock_init(ifname, &skfd, &ifr) < 0)
        goto Exit;

    ethctl.op = enable ? ETHSETPHYPWROFF : ETHSETPHYPWRON; 
    ifr.ifr_data = (void *)&ethctl;

    ret = ioctl(skfd, SIOCETHCTLOPS, &ifr);

Exit:
    if (skfd >= 0)
        close(skfd);

    return ret;
}

int pwr_api_eee_show(__attribute__ ((unused)) char *param)
{
    int i;
    char ifname[6];

    for (i = 0; i < 16; i++)
    {
        snprintf(ifname, sizeof(ifname), "eth%d", i);
        pwr_status_show_one(pwr_feature_get(PWR_TYPE_EEE), ifname);
    }

    return 0;
}

int pwr_api_apd_show(__attribute__ ((unused)) char *param)
{
    int i;
    char ifname[6];

    for (i = 0; i < 16; i++)
    {
        snprintf(ifname, sizeof(ifname), "eth%d", i);
        pwr_status_show_one(pwr_feature_get(PWR_TYPE_APD), ifname);
    }

    return 0;
}

/* PHY EEE: Energy Efficient Ethernet */
static int pwr_api_phy_eee_get_one(char *ifname, int *enable)
{
    int ret = -1;
    int skfd;
    struct ifreq ifr;
    struct ethctl_data ethctl;

    memset((void *)&ifr, 0, sizeof(struct ifreq));
    memset((void *)&ethctl, 0, sizeof(ethctl));

    if (sock_init(ifname, &skfd, &ifr) < 0)
        goto Exit;

    ethctl.op = ETHGETPHYEEE; 
    ethctl.sub_port = -1;
    ifr.ifr_data = (void *)&ethctl;

    ret = ioctl(skfd, SIOCETHCTLOPS, &ifr);
    *enable = ethctl.ret_val ? 1 : 0;

Exit:
    if (skfd >= 0)
        close(skfd);

    return ret;
}

static int pwr_api_phy_eee_set_one(char *ifname, int enable)
{
    int ret = -1;
    int skfd;
    struct ifreq ifr;
    struct ethctl_data ethctl;

    memset((void *)&ifr, 0, sizeof(struct ifreq));
    memset((void *)&ethctl, 0, sizeof(ethctl));
    if (sock_init(ifname, &skfd, &ifr) < 0)
        goto Exit;

    ethctl.op = enable ? ETHSETPHYEEEON : ETHSETPHYEEEOFF; 
    ethctl.sub_port = -1;
    ifr.ifr_data = (void *)&ethctl;

    ret = ioctl(skfd, SIOCETHCTLOPS, &ifr);

Exit:
    if (skfd >= 0)
        close(skfd);

    return ret;
}

static int pwr_api_phy_eee_get_global(int *enable)
{
    int ret = -1;
    int skfd;
    struct ifreq ifr;
    struct ethswctl_data ethswctl;

    memset((void *)&ifr, 0, sizeof(struct ifreq));
    memset((void *)&ethswctl, 0, sizeof(struct ethswctl_data));
    if (sock_init(NULL, &skfd, &ifr) < 0)
        goto Exit;

    ethswctl.op = ETHSWPHYEEE; 
    ethswctl.type = TYPE_GET;
    ifr.ifr_data = (void *)&ethswctl;

    ret = ioctl(skfd, SIOCETHSWCTLOPS, &ifr);
    *enable = ethswctl.val ? 1 : 0;

Exit:
    if (skfd >= 0)
        close(skfd);

    return ret;
}

static int pwr_api_phy_eee_set_global(int enable)
{
    int ret = -1;
    int skfd;
    struct ifreq ifr;
    struct ethswctl_data ethswctl;

    memset((void *)&ifr, 0, sizeof(struct ifreq));
    memset((void *)&ethswctl, 0, sizeof(struct ethswctl_data));
    if (sock_init(NULL, &skfd, &ifr) < 0)
        goto Exit;

    ethswctl.op = ETHSWPHYEEE; 
    ethswctl.type = TYPE_SET;
    ethswctl.val = enable ? 1 : 0;
    ifr.ifr_data = (void *)&ethswctl;

    ret = ioctl(skfd, SIOCETHSWCTLOPS, &ifr);

Exit:
    if (skfd >= 0)
        close(skfd);

    return ret;
}

int pwr_api_phy_eee_get(char *param, int *enable)
{
    if (param)
        return pwr_api_phy_eee_get_one(param, enable);
    else
        return pwr_api_phy_eee_get_global(enable);
}

int pwr_api_phy_eee_set(char *param, int enable)
{
    if (param)
        return pwr_api_phy_eee_set_one(param, enable);
    else
        return pwr_api_phy_eee_set_global(enable);
}

/* PHY APD: Auto Power Down */
static int pwr_api_phy_apd_get_one(char *ifname, int *enable)
{
    int ret = -1;
    int skfd;
    struct ifreq ifr;
    struct ethctl_data ethctl;

    memset((void *)&ifr, 0, sizeof(struct ifreq));
    memset((void *)&ethctl, 0, sizeof(ethctl));
    if (sock_init(ifname, &skfd, &ifr) < 0)
        goto Exit;

    ethctl.op = ETHGETPHYAPD; 
    ifr.ifr_data = (void *)&ethctl;

    ret = ioctl(skfd, SIOCETHCTLOPS, &ifr);
    *enable = ethctl.ret_val ? 1 : 0;

Exit:
    if (skfd >= 0)
        close(skfd);

    return ret;
}

static int pwr_api_phy_apd_set_one(char *ifname, int enable)
{
    int ret = -1;
    int skfd;
    struct ifreq ifr;
    struct ethctl_data ethctl;

    memset((void *)&ifr, 0, sizeof(struct ifreq));
    memset((void *)&ethctl, 0, sizeof(ethctl));
    if (sock_init(ifname, &skfd, &ifr) < 0)
        goto Exit;

    ethctl.op = enable ? ETHSETPHYAPDON : ETHSETPHYAPDOFF; 
    ifr.ifr_data = (void *)&ethctl;

    ret = ioctl(skfd, SIOCETHCTLOPS, &ifr);

Exit:
    if (skfd >= 0)
        close(skfd);

    return ret;
}

static int pwr_api_phy_apd_get_global(int *enable)
{
    int ret = -1;
    int skfd;
    struct ifreq ifr;
    struct ethswctl_data ethswctl;

    memset((void *)&ifr, 0, sizeof(struct ifreq));
    memset((void *)&ethswctl, 0, sizeof(struct ethswctl_data));
    if (sock_init(NULL, &skfd, &ifr) < 0)
        goto Exit;

    ethswctl.op = ETHSWPHYAPD; 
    ethswctl.type = TYPE_GET;
    ifr.ifr_data = (void *)&ethswctl;

    ret = ioctl(skfd, SIOCETHSWCTLOPS, &ifr);
    *enable = ethswctl.val ? 1 : 0;

Exit:
    if (skfd >= 0)
        close(skfd);

    return ret;
}

static int pwr_api_phy_apd_set_global(int enable)
{
    int ret = -1;
    int skfd;
    struct ifreq ifr;
    struct ethswctl_data ethswctl;

    memset((void *)&ifr, 0, sizeof(struct ifreq));
    memset((void *)&ethswctl, 0, sizeof(struct ethswctl_data));
    if (sock_init(NULL, &skfd, &ifr) < 0)
        goto Exit;

    ethswctl.op = ETHSWPHYAPD; 
    ethswctl.type = TYPE_SET;
    ethswctl.val = enable ? 1 : 0;
    ifr.ifr_data = (void *)&ethswctl;

    ret = ioctl(skfd, SIOCETHSWCTLOPS, &ifr);

Exit:
    if (skfd >= 0)
        close(skfd);

    return ret;
}

int pwr_api_phy_apd_get(char *param, int *enable)
{
    if (param)
        return pwr_api_phy_apd_get_one(param, enable);
    else
        return pwr_api_phy_apd_get_global(enable);
}

int pwr_api_phy_apd_set(char *param, int enable)
{
    if (param)
        return pwr_api_phy_apd_set_one(param, enable);
    else
        return pwr_api_phy_apd_set_global(enable);
}

/* SF2 DGM: Deep Green Mode */
int pwr_api_sf2_dgm_get(__attribute__ ((unused)) char *param, int *enable)
{
    int ret = -1;
    int skfd;
    struct ifreq ifr;
    struct ethswctl_data ethswctl;

    memset((void *)&ifr, 0, sizeof(struct ifreq));
    memset((void *)&ethswctl, 0, sizeof(struct ethswctl_data));
    if (sock_init(NULL, &skfd, &ifr) < 0)
        goto Exit;

    ethswctl.op = ETHSWDEEPGREENMODE; 
    ethswctl.type = TYPE_GET;
    ifr.ifr_data = (void *)&ethswctl;

    ret = ioctl(skfd, SIOCETHSWCTLOPS, &ifr);
    *enable = ethswctl.val ? 1 : 0;

Exit:
    if (skfd >= 0)
        close(skfd);

    return ret;
}

int pwr_api_sf2_dgm_set(__attribute__ ((unused)) char *param, int enable)
{
    int ret = -1;
    int skfd;
    struct ifreq ifr;
    struct ethswctl_data ethswctl;

    memset((void *)&ifr, 0, sizeof(struct ifreq));
    memset((void *)&ethswctl, 0, sizeof(struct ethswctl_data));
    if (sock_init(NULL, &skfd, &ifr) < 0)
        goto Exit;

    ethswctl.op = ETHSWDEEPGREENMODE; 
    ethswctl.type = TYPE_SET;
    ethswctl.val = enable ? 1 : 0;
    ifr.ifr_data = (void *)&ethswctl;

    ret = ioctl(skfd, SIOCETHSWCTLOPS, &ifr);

Exit:
    if (skfd >= 0)
        close(skfd);

    return ret;
}

/* CPU Wait */
#define SYS_CPU_BCM_CPUWAIT         "/sys/devices/system/cpu/bcm_cpuwait"
int pwr_api_cpu_wait_get(__attribute__ ((unused)) char *param, int *enable)
{
    return pwr_api_file_read_int(SYS_CPU_BCM_CPUWAIT, enable);
}

int pwr_api_cpu_wait_set(__attribute__ ((unused)) char *param, int enable)
{
    return pwr_api_file_write_int(SYS_CPU_BCM_CPUWAIT, !!enable);
}

#define SYS_CPUFREQ_SCALING_        "/sys/devices/system/cpu/cpu0/cpufreq/scaling_"

/**
 * @brief Check if the values in the list are all equal  
 * @param values_list: the list of values
 * @return true if the at least one different value, false otherwise
 */
static bool check_differrent_values(const char * values_list)
{
    const char *p = values_list;
    char *endptr;
    long first_val, next_val;
    bool has_different = false;

    first_val = strtol(p, &endptr, 10);
    if (endptr == p) 
    {
        return false;
    }

    p = endptr;
    next_val = strtol(p, &endptr, 10);
    while (p != endptr && !has_different) 
    {
        if (next_val != first_val) 
        {
            has_different = true;
        } 
        else 
        {
            p = endptr;
            next_val = strtol(p, &endptr, 10);
        }
    }

    return has_different;
}
/**
 * @brief Check if the available frequencies are all equal or no frequencies
 * @return false if no frequencies/the available frequencies are all equal, true otherwise
 */
bool check_available_different_frequencies()
{
    char avail_freqs[256];
    bool rc = true;

    if ((0 != pwr_api_file_read_line(SYS_CPUFREQ_SCALING_"available_frequencies", avail_freqs, 1)) || 
        (false == check_differrent_values(avail_freqs)))
    {
        rc = false;
    }

    return rc;
}
/** 
 * @brief Check if CPU governor feature is supported
 * @param param: the parameter to the governor (not used)
 * @param enable: the enable flag
 * @return 0 if successful, -1 otherwise
 */
int pwr_api_cpu_governor_get(__attribute__ ((unused)) char *param, int *enable)
{
    int rc = -1;

    *enable = 0;
    if (file_exist(SYS_CPUFREQ_SCALING_"available_governors"))
    {
        *enable = 1;
        rc = 0;
    }

    return rc;
}
/** 
 * @brief Set the CPU governor
 * @param param: governor prefix / full name
 * @param enable: the enable flag (not used)
 * @return 0 if successful - param is found in available-governors-list, -1 otherwise
 */
int pwr_api_cpu_governor_set(char *param, __attribute__ ((unused)) int enable)
{
    int rc = -1;
    char avail_govs[256], *gov;

    if ((NULL != param) && 
        (0 == pwr_api_file_read_line(SYS_CPUFREQ_SCALING_"available_governors", avail_govs, 1)))
    {
        /* Match the governor prefix with the parameter in the list of available governors */
        for (gov = avail_govs; (-1 == rc) && (NULL != (gov = strstr(gov, param))); gov++)
        {
            /* Check new governor name at the beginning of the governor string or after a space delimiter (if not the first governor) */
            if ((gov == avail_govs) || (*(gov - 1) == ' '))
            {
                /* Complete the governor string by removing the trailing spaces and newlines*/
                gov[strcspn(gov, " \r\n")] = '\0';
                /* Write the governor to the sysfs */
                if (!pwr_api_file_write_line(SYS_CPUFREQ_SCALING_"governor", gov))
                {
                    rc = 0;
                }
            }
        }
    }

    return rc;
}
/** 
 * @brief show the current governor (if supported)
 * @param param: the parameter to the governor (not used)
 * @return 0 if successful, -1 otherwise
 */
int pwr_api_cpu_governor_show(__attribute__ ((unused)) char *param)
{
    int rc = -1;
    char gov[256];

    if (!pwr_api_file_read_line(SYS_CPUFREQ_SCALING_"governor", gov, 1))
    {
        gov[strcspn(gov, "\r\n")] = '\0';
        pwr_status_show_one(pwr_feature_get(PWR_TYPE_CPU_GOV), gov);
        rc = 0;
    }
    return rc;
}

#if defined(BCM_PON)
int pwr_api_cpu_speed_get(__attribute__ ((unused)) char *param, int *enable)
{
    char gov[256];
    int cur, max;

    *enable = 0;

    if (false == check_available_different_frequencies())
    {
        return -1;
    }

    if (!pwr_api_file_read_line(SYS_CPUFREQ_SCALING_"governor", gov, 1) &&
        !strncmp(gov, "userspace", 9) &&
        !pwr_api_file_read_int(SYS_CPUFREQ_SCALING_"cur_freq", &cur) &&
        !pwr_api_file_read_int(SYS_CPUFREQ_SCALING_"max_freq", &max))
    {
        *enable = cur != max;
    }

    return 0;
}

int pwr_api_cpu_speed_set(char *param, int enable)
{
    int freq = param ? atoi(param) : 0;
    int max, min;

    if (!pwr_api_file_write_line(SYS_CPUFREQ_SCALING_"governor", "userspace") && 
        !pwr_api_file_read_int(SYS_CPUFREQ_SCALING_"min_freq", &min) &&
        !pwr_api_file_read_int(SYS_CPUFREQ_SCALING_"max_freq", &max) &&
        !pwr_api_file_write_int(SYS_CPUFREQ_SCALING_"setspeed", enable ? (freq ? : min) : max))
    {
        return 0;
    }

    return -1;
}
#else
/* CPU Speed */
#define SYS_CPU_BCM_ARM_CPUIDLE     "/sys/devices/system/cpu/bcm_arm_cpuidle/"
static int pwr_api_bcm_arm_cpuidle_attr_get(const char *name, int *value)
{
    char fn[256];
    int ret;

    ret = snprintf(fn, sizeof(fn), SYS_CPU_BCM_ARM_CPUIDLE"%s", name);
    if (ret < 0 || ret >= (int) sizeof(fn))
        return -1;
    return pwr_api_file_read_int(fn, value);
}

static int pwr_api_bcm_arm_cpuidle_attr_set(const char *name, int value)
{
    char fn[256];
    int ret;

    ret = snprintf(fn, sizeof(fn), SYS_CPU_BCM_ARM_CPUIDLE"%s", name);
    if (ret < 0 || ret >= (int) sizeof(fn))
        return -1;
    return pwr_api_file_write_int(fn, value);
}

int pwr_api_cpu_speed_get(__attribute__ ((unused)) char *param, int *enable)
{
    // Special value "256" just means "1, but with auto enabled".
    // Note: there are no special "but with auto enabled" values for 2, 4 and
    // 8.  So if auto is enabled for them, we must return the values as if the
    // auto is disabled.
    unsigned int cpuspeed = 0;
    char gov[256];
    int cur, max;

    if (false == check_available_different_frequencies())
    {
        return -1;
    }

    if (!pwr_api_file_read_line(SYS_CPUFREQ_SCALING_"governor", gov, 1)) {
        if (strcmp(gov, "userspace\n"))
            cpuspeed = 256;
        else if (!pwr_api_file_read_int(SYS_CPUFREQ_SCALING_"cur_freq",
                                &cur) &&
                 !pwr_api_file_read_int(SYS_CPUFREQ_SCALING_"max_freq",
                                &max))
            cpuspeed = cur ? (max + cur - 1) / cur : 256;
    } else {
        int clk_divider, auto_clock_divide_enabled;

	if (pwr_api_bcm_arm_cpuidle_attr_get("admin_max_freq", &cur))
            return -1;
        if (pwr_api_bcm_arm_cpuidle_attr_get("valid_freq_list", &max))
            return -1;
        if (pwr_api_bcm_arm_cpuidle_attr_get("enable_auto_clkdiv",
                                &auto_clock_divide_enabled))
            return -1;

        clk_divider = cur ? (max + cur - 1) / cur : 1;
        if (clk_divider == 1)
	    cpuspeed = auto_clock_divide_enabled ? 256 : 1;
        else
            cpuspeed = clk_divider;
    }

    *enable = (cpuspeed==256) ? 1 : 0;
    return 0;
}

int pwr_api_cpu_speed_set(char *param, int enable)
{
    unsigned int speed = enable ? 256 : 1;
    unsigned int cpuspeed = param ? (unsigned int) atoi(param) : speed;
    int max;

    if (cpuspeed == 256) {
        if (!pwr_api_file_write_line(SYS_CPUFREQ_SCALING_"governor",
                                "schedutil") ||
            !pwr_api_file_write_line(SYS_CPUFREQ_SCALING_"governor",
                                "interactive"))
            return 0;
    } else {
        if (!pwr_api_file_write_line(SYS_CPUFREQ_SCALING_"governor",
                                "userspace") && 
            !pwr_api_file_read_int(SYS_CPUFREQ_SCALING_"max_freq",
                                &max) &&
            !pwr_api_file_write_int(SYS_CPUFREQ_SCALING_"setspeed",
                                max / (cpuspeed ? : 1)))
            return 0;
    }

    if (pwr_api_bcm_arm_cpuidle_attr_get("valid_freq_list", &max))
        return -1;
    switch (cpuspeed) {
    case 0:
        cpuspeed = 1;
        // fall through
    case 1:
        // fall through
    case 2:
        // fall through
    case 4:
        // fall through
    case 8:
        if (pwr_api_bcm_arm_cpuidle_attr_set("admin_max_freq",
                                (max+cpuspeed-1)/cpuspeed))
            return -1;
        if (pwr_api_bcm_arm_cpuidle_attr_set("enable_auto_clkdiv", 0))
            return -1;
        break;
    case 256:
        if (pwr_api_bcm_arm_cpuidle_attr_set("admin_max_freq", max))
            return -1;
        if (pwr_api_bcm_arm_cpuidle_attr_set("enable_auto_clkdiv", 1))
            return -1;
        break;
    default:
        return -1;
    }

    return 0;
}
#endif

/* DRAM SR: Self Refresh */
#define DRAM_SR_FN                  "/sys/module/bcm_memc/parameters/enable_self_refresh"
#define DRAM_SR_IMPL2_FN            "/sys/memc/ddr/en_set_thresh_ddr_autosr"
#define DRAM_SR_IMPL2_FN_DISABLE    "/sys/memc/ddr/dis_ddr_ddr_autosr"
#define DRAM_SR_IMPL2_THRESH_ENABLE 20

static int api_dram_sr_is_smc(void)
{
    return file_exist(DRAM_SR_IMPL2_FN);
}

int pwr_api_dram_sr_get(__attribute__ ((unused)) char *param, int *enable)
{
    int ret;
    int value;

    if (api_dram_sr_is_smc())
    {
        /* impl2 (SMC): Read threshold from sysfs */
        ret = pwr_api_file_read_int(DRAM_SR_IMPL2_FN, &value);
        if (ret == 0) /* Success */
        {
            /* If threshold >= 0, it's enabled; if -1, it's disabled */
            *enable = (-1 >= value) ? 0 : 1;
        }
        else /* Workaround: en_set_thre_ddr_autosr_dscr implementation returns error if disabled */
        {
            *enable = 0;
            ret = 0;
        }
    }
    else 
    {
        /* impl1 (PMC): Use original implementation */
        ret = pwr_api_file_read_int(DRAM_SR_FN, enable);
    }
    return ret;
}

int pwr_api_dram_sr_set(__attribute__ ((unused)) char *param, int enable)
{
    char *filename;
    int value = -1; /* Disable: Set threshold to -1 */

    if (api_dram_sr_is_smc())
    {
        /* impl2 (SMC): Use threshold-based interface */
        filename = DRAM_SR_IMPL2_FN;
        if (enable)
        {
            /* Enable: Set threshold to 20 */
            value = DRAM_SR_IMPL2_THRESH_ENABLE;
        }
    }
    else
    {
        /* impl1 (PMC): Use original implementation */
        filename = DRAM_SR_FN;
        value = !!enable;
    }

    return pwr_api_file_write_int(filename, value);
}

/* PMD: Control the reset state of the PMD chip */
#define PROC_PMD_RESET              "/proc/pmd/reset"
int pwr_api_pmd_get(__attribute__ ((unused)) char *param, int *enable)
{
    return pwr_api_file_read_int(PROC_PMD_RESET, enable);
}

int pwr_api_pmd_set(__attribute__ ((unused)) char *param, int enable)
{
    return pwr_api_file_write_int(PROC_PMD_RESET, enable);
}

/* PHY speed limit */
int pwr_api_phy_speed_get(__attribute__ ((unused)) char *param, int *enable)
{
    int ret = -1;
    int skfd;
    struct ifreq ifr;
    struct ethswctl_data ethswctl;

    memset((void *)&ifr, 0, sizeof(struct ifreq));
    memset((void *)&ethswctl, 0, sizeof(struct ethswctl_data));
    if (sock_init(NULL, &skfd, &ifr) < 0)
        goto Exit;

    ethswctl.op = ETHSWPHYSPEED; 
    ethswctl.type = TYPE_GET;
    ifr.ifr_data = (void *)&ethswctl;

    ret = ioctl(skfd, SIOCETHSWCTLOPS, &ifr);
    *enable = ethswctl.val >= 0;

Exit:
    if (skfd >= 0)
        close(skfd);

    return ret;
}

#define LOWEST_PHY_SPEED	0
#define DISABLE_PHY_SPEED	-1

int pwr_api_phy_speed_set(char *param, int enable)
{
    int speed = enable ? (param ? atoi(param) : LOWEST_PHY_SPEED) : DISABLE_PHY_SPEED;
    int ret = -1;
    int skfd;
    struct ifreq ifr;
    struct ethswctl_data ethswctl;

    memset((void *)&ifr, 0, sizeof(struct ifreq));
    memset((void *)&ethswctl, 0, sizeof(struct ethswctl_data));
    if (sock_init(NULL, &skfd, &ifr) < 0)
        goto Exit;

    ethswctl.op = ETHSWPHYSPEED; 
    ethswctl.type = TYPE_SET;
    ethswctl.val = speed;
    ifr.ifr_data = (void *)&ethswctl;

    ret = ioctl(skfd, SIOCETHSWCTLOPS, &ifr);

Exit:
    if (skfd >= 0)
        close(skfd);

    return ret;
}
/* SPU Suspend / Resume */
#define SPU_SCRIPT                  "/etc/init.d/spu_pwr.sh"

/**
 * @brief Check if SPU script and FLEXRM module are available
 * @return int 0 if available, -1 otherwise
 */
static __attribute__ ((unused)) int pwr_api_spu_check_availability(void)
{
    int rc = -1;
#ifdef SPU_CTL_SUPPORT
    char cmd[256] = {SPU_SCRIPT};

    if (true == is_resource_resident(&cmd[0])) {
        snprintf(cmd, sizeof(cmd), "%s check", SPU_SCRIPT);
        rc = system_run_silent(cmd);
    }
#endif /*SPU_CTL_SUPPORT*/
    return rc;
}

/**
 * @brief Set 'SPU Off' (HW accelerator for ipsec de/encryption) feature on/off
 * @param enable 0 - set the feature off, set on otherwise
 * @return int 0 if the feature is supported, -1 otherwise
 */
int pwr_api_spu_set(__attribute__ ((unused)) char *param, __attribute__ ((unused)) int enable)
{
    int rc = -1;
#ifdef SPU_CTL_SUPPORT
    char cmd[256];

    /* First check if SPU script and FLEXRM module are available */
    if (pwr_api_spu_check_availability() != 0) {
        return -1;  /* Feature not supported */
    }

    int is_spu_on = file_exist(FLEX_CHAR_DEV_PATH);

    if ((enable && is_spu_on) || (!enable && !is_spu_on)) {
        snprintf(cmd, sizeof(cmd), "%s %s", SPU_SCRIPT,
                 (0 != enable) ? "suspend" : "resume");
        rc = system_run(cmd);
    }
#endif /*SPU_CTL_SUPPORT*/
    return rc;
}
/**
 * @brief Read 'SPU Off' (HW accelerator for ipsec de/encryption) feature suppport status
 * @param param N/A
 * @param enable 0 (false) if the feature is disabled, 1 (true) otherwise
 * @return int 0 if the feature is supported, -1 otherwise
 */
int pwr_api_spu_get(__attribute__ ((unused)) char *param, __attribute__ ((unused)) int * enable)
{
    int rc = -1;
#ifdef SPU_CTL_SUPPORT
    /* First check if SPU script and FLEXRM module are available */
    if (pwr_api_spu_check_availability() != 0) {
        return -1;  /* Feature not supported */
    }

    *enable = !file_exist(FLEX_CHAR_DEV_PATH);
    rc = 0;
#endif /*SPU_CTL_SUPPORT*/

    return rc;
}

#define SPU_STATIC_PWM_STATUS "/tmp/ssps"

#ifdef SPU_CTL_SUPPORT
static char *pwr_control_path(void)
{
    static char cmd[256];
    char dev_name[32], dev_path[32];
    char *end, *start;
    FILE *file;

    snprintf(cmd, sizeof(cmd), "grep brcm,spu-crypto /proc/device-tree/ -R > /tmp/spu_device");
    system_run(cmd);

    file = fopen("/tmp/spu_device", "r");

    if (!file) {
        printf("ERROR: Failed to open file");
        return NULL;
    }

    // Read the first line from the file
    if (fgets(cmd, sizeof(cmd), file) == NULL) {
        printf("ERROR: /tmp/spu_device is empty or could not read.\n");
	fclose(file);
	return NULL;
    }

    fclose(file);

    // Find crypto device name used in sysfs
    end = strstr(cmd, "/compatible");
    if (!end) {
        printf("ERROR: Path does not contain '/compatible'\n");
        return NULL;
    }
    *end = 0;
    start = end;
    while(*(start - 1) != '/' && (start != cmd))
      	start --;

    /* coverity[dont_call] The line following strncpy addresses the issue */
    strncpy(dev_name, start, sizeof(dev_name));
    dev_name[sizeof(dev_name)-1]=0;
    *(start - 1) = 0;

    // Find the device path after /proc/device-tree
    start = cmd + strlen("/proc/device-tree");
    start += (*start == '/') ? 1 : 0;

    /* coverity[dont_call] The line following strncpy addresses the issue */
    strncpy(dev_path, start, sizeof(dev_path));
    dev_path[sizeof(dev_path)-1]=0;

    if (strlen(dev_path))
        snprintf(cmd, sizeof(cmd), "/sys/devices/platform/%s/*.%s/static_pwr", dev_path, dev_name);
    else
        snprintf(cmd, sizeof(cmd), "/sys/devices/platform/*.%s/static_pwr", dev_name);

    return cmd;
}
#endif

/**
 * @brief set Dynamic SPU HW crypto accelerator power control status
 * @param param 
 * @param enable 
 * @return int
 */
int pwr_api_dynamic_spu_set(__attribute__ ((unused)) char *param, __attribute__ ((unused)) int enable)
{
    int rc = -1;
#ifdef SPU_CTL_SUPPORT
    char cmd[256];
    char *path;

    /* First check if SPU script and FLEXRM module are available */
    if (pwr_api_spu_check_availability() != 0) {
        return -1;  /* Feature not supported */
    }

    if (! file_exist(FLEX_CHAR_DEV_PATH))
        return rc;

    if ((path = pwr_control_path())) {
        snprintf(cmd, sizeof(cmd), "echo %d > $(echo %s)", !!!enable, path);

	rc = system_run(&cmd[0]);
    }
#endif /*SPU_CTL_SUPPORT*/

    return rc;
}

/**
 * @brief get Dynamic SPU HW crypto accelerator power control status
 * @param param 
 * @param enable 
 * @return int 
 */
int pwr_api_dynamic_spu_get(__attribute__ ((unused)) char *param, __attribute__ ((unused)) int *enable)
{
    int rc = -1;
#ifdef SPU_CTL_SUPPORT
    int spu_enable;
    char cmd[256];
    char *path;

    /* First check if SPU script and FLEXRM module are available */
    if (pwr_api_spu_check_availability() != 0) {
        return -1;  /* Feature not supported */
    }

    if (! file_exist(FLEX_CHAR_DEV_PATH))
        return rc;

    if ((path = pwr_control_path())) {
        *enable = 0;
	snprintf(cmd, sizeof(cmd), "echo $(cat $(echo %s)) > %s", path, SPU_STATIC_PWM_STATUS);
	if ((0 == (rc = system_run(&cmd[0]))) && 
	    (0 == (rc = pwr_api_file_read_int(SPU_STATIC_PWM_STATUS, &spu_enable))))
	  *enable = !spu_enable;
    }
#endif /*SPU_CTL_SUPPORT*/

    return rc;
}
#define PON_PWM_UTIL SCS_UTIL       " /d/pon_pwm"
#define PON_PPWSM_STATE             "/tmp/ppwm_state"
#define PON_PPWSM_SMODE             "/tmp/ppwm_smode"

int pwr_api_pon_cond()
{
    int rc = 0;
    char *ptr = SCS_UTIL;
    char *ptr1 = PON_PWM_UTIL " stack_mode | grep -i mode: | cut -d'(' -f 2 | cut -d')' -f 1 > " PON_PPWSM_SMODE;
    char *ptr2 = PON_PPWSM_SMODE;
    
    if ((true == is_resource_resident(ptr)) &&
        (0 == system_run(ptr1) &&
         (true == is_resource_resident(ptr2)))) {
            
        char line[256]; 
        if (0 == pwr_api_file_read_line(PON_PPWSM_SMODE, line, 1)) {
             
            rc = (NULL != strstr(line, "XGS") || NULL != strstr(line, "GPON")) ? true : false;
        }
    }
    return rc;
}

int pwr_api_pon_set_inline(int enable)
{
    char cmd[256];

    snprintf(cmd, sizeof(cmd), PON_PWM_UTIL " %s", (enable) ? "lsi" : "lwi");

    return system_run(&cmd[0]);
}
/**
 * @brief En/Disable PON Power Saving Mode
 * @param[in] param 
 * @param[out] enable 
 * @return int 0 if the feature is supported, -1 otherwise 
 */
int pwr_api_pon_set(__attribute__ ((unused)) char *param, int enable)
{
    int rc = -1;
    char *ptr = SCS_UTIL;
    
    if ((true == pwr_api_pon_cond()) && 
        (true == is_resource_resident(ptr))) {

        char cmd[256] = {PON_PWM_UTIL};
        unsigned cmd_len = strlen(cmd);

        snprintf(&cmd[cmd_len], sizeof(cmd) - cmd_len, enable ? " lsi" : " lwi");
        rc = system_run(cmd);
    }
    return rc;
}
/**
 * @brief Check whether PON is in Power Saving Mode
 * @param[in] param 
 * @param[out] enable 0 - PON is in Active-Held state, 1 PON is in Power Saving mode
 * @return int 0 if the feature is supported, -1 otherwise
 */
int pwr_api_pon_get(__attribute__ ((unused)) char *param, int *enable)
{
    int rc = -1;
    char *ptr = PON_PWM_UTIL " state | grep -i State: | cut -d'(' -f 2 | cut -d')' -f 1 > " PON_PPWSM_STATE;

    if ((true == pwr_api_pon_cond()) && 
        (0 != file_exist(SCS_UTIL))) {

        /*Parsing string of type: 'State:  Low-Power/Aware (en/disabled)'*/
        rc = system_run(ptr);
        if ((0 == rc) && (true == is_resource_resident(PON_PPWSM_STATE))) {

            char line[256]; 
            if (0 == pwr_api_file_read_line(PON_PPWSM_STATE, line, 1)) {

                *enable = !strncmp(line, "enabled", 7) ? 1 : 0;
                rc = 0;
            }
        }
    }
    return rc;
}

#define XFP_SFP_TRX_ENABLE          "/sys/devices/platform/xfp_sfp/%s_enable"
#define WAN_SFP_TRX_ENABLE          "/sys/devices/platform/wan_sfp/%s_enable"
#define PON_STACK_UTIL              SCS_UTIL " /d pon_stack"
/**
 * @brief disable WAN SFP tx/rx status
 * @param[i] tx/rx
 * @param[i] enable 0 - off, otherwise - on
 * @return int 
 */
static int _pwr_api_wan_sfp_set(char *param, int enable)
{
    int rc = -1, cmd_len  = 0;
    char dev_path[256], cmd[512] = {0}; 
    char *ptr = SCS_UTIL;
    bool  is_tx;

    if (!param)
        return -1;

    if (false == is_resource_resident(ptr))
        return -1;

    snprintf(dev_path, sizeof(dev_path), XFP_SFP_TRX_ENABLE, param);
    if (false == is_resource_resident(&dev_path[0]))
    {
        snprintf(dev_path, sizeof(dev_path), WAN_SFP_TRX_ENABLE, param);
        if (false == is_resource_resident(&dev_path[0]))
        {
            return -1;
        }
    }

    is_tx = !strcmp(param, "tx");
    if (is_tx && enable)
        cmd_len += APPEND_CHR_ARR(cmd, cmd_len, "echo $(" PON_STACK_UTIL " ld) " MUTE_OUTPUT ";"); /* Turn off Rx MAC */
    cmd_len += APPEND_CHR_ARR(cmd, cmd_len, "echo %d > %s" , !!!enable, dev_path);
    if (is_tx && !enable)
        cmd_len += APPEND_CHR_ARR(cmd, cmd_len, "; echo $(" PON_STACK_UTIL " la off) " MUTE_OUTPUT); /* Turn on Rx MAC */
    rc = system_run(cmd);

    return rc;
}

int pwr_api_wan_sfp_set(char *param, int enable)
{
    int rc = 0;

    if (!param || !strcmp(param, "rx"))
        rc |= _pwr_api_wan_sfp_set("rx", enable);

    if (!param || !strcmp(param, "tx"))
        rc |= _pwr_api_wan_sfp_set("tx", enable);

    return rc;
}

/**
 * @brief get WAN SFP tx/rx disable status
 * @param[i] param tx/rx
 * @param[o] enable enable 0 - off, 1 - on 
 * @return int 0 - supported, -1 - N/A
 */
int _pwr_api_wan_sfp_get(char *param, int *enable)
{
    int trx_enable, rc = -1;
    char dev_path[256];
    *enable = 0;

    if (!param)
        return -1;

    snprintf(dev_path, sizeof(dev_path), XFP_SFP_TRX_ENABLE, param);
    if (false == is_resource_resident(&dev_path[0]))
    {
        snprintf(dev_path, sizeof(dev_path), WAN_SFP_TRX_ENABLE, param);
    }

    if ((0 == pwr_api_file_read_int(dev_path, &trx_enable)) &&
        (0 <= trx_enable))
    {
        *enable = !((int)trx_enable);
        rc = 0;
    }

    return rc;
}

int pwr_api_wan_sfp_get(char *param, int *enable)
{
    int rc_rx = -1, rc_tx = -1;
    int rx_en = 0, tx_en = 0;

    if (!param || !strcmp(param, "rx"))
        rc_rx = _pwr_api_wan_sfp_get("rx", &rx_en);

    if (!param || !strcmp(param, "tx"))
        rc_tx = _pwr_api_wan_sfp_get("tx", &tx_en);

    *enable = rx_en || tx_en;

    return (-1 != rc_rx || -1 != rc_tx) ? 0 : -1;
}

int pwr_api_wan_sfp_show(__attribute__ ((unused)) char *param)
{
    pwr_status_show_one(pwr_feature_get(PWR_TYPE_WAN_SFP), "rx");
    pwr_status_show_one(pwr_feature_get(PWR_TYPE_WAN_SFP), "tx");

    return 0;
}

/* VOIP */
#ifdef BRCM_VOICE_SUPPORT
#define VOICE_DEV_FILE       "/dev/" SSDEV_NAME
#endif /* BRCM_VOICE_SUPPORT */
#define VOICE_CONTROL_FMT    "/bin/send_cms_msg -r -v -t 1000 -c voice 0x%x %d " MUTE_OUTPUT
static int pwr_api_voip_set(__attribute__ ((unused)) char *param, __attribute__ ((unused)) int enable)
{
    int rc = 0;
#ifdef BRCM_VOICE_SUPPORT
    char command_pwr[512];

    enable = !!enable;
    snprintf(command_pwr, sizeof(command_pwr),
                VOICE_CONTROL_FMT "; sleep 1",
                enable ? CMS_MSG_VOICE_STOP : CMS_MSG_VOICE_START, EID_VOICE);
    rc = system(command_pwr);
#endif /* BRCM_VOICE_SUPPORT */
    return rc;
}

static int pwr_api_voip_get(__attribute__ ((unused)) char *param, __attribute__ ((unused)) int *enable)
{
#ifdef BRCM_VOICE_SUPPORT
    int fd, ret;

    fd = open(VOICE_DEV_FILE, O_RDONLY);
    if (fd < 0)
        return -1;

    ret = ioctl(fd, SS_CMD_GETINITSTATUS);
    close(fd);
    if (ret < 0)
        return -1;

    /* ss_cmd_getinitstatus() returns 1 when voice is running (SS_CMD_INIT
     * was called); "enable" here means the VOIP-Off feature is engaged,
     * i.e. voice has been stopped, so invert to match pwr_api_voip_set(). */
    *enable = !ret;

    return 0;
#else
    return -1;
#endif /* BRCM_VOICE_SUPPORT */
}

#define LED_SCRIPT                  "/etc/init.d/led.sh"
#define TMP_LED_STATUS              "/tmp/led"

int pwr_api_led_get(__attribute__ ((unused)) char *param, int *enable)
{
	if (!file_exist(LED_SCRIPT))
		return -1;

	*enable = file_exist(TMP_LED_STATUS);

	return 0;
}

int pwr_api_led_set(__attribute__ ((unused)) char *param, int enable)
{
	char command[256];

    if (!file_exist(LED_SCRIPT))
        return -1;

    if (enable == file_exist(TMP_LED_STATUS))
        return -1;

    snprintf(command, sizeof(command), "%s %s " MUTE_OUTPUT, LED_SCRIPT, enable ? "suspend" : "resume");
    return system(command);
}

#define PWR_MON_EN "/sys/pwr_mon/enable"
int pwr_api_cdm_get(__attribute__ ((unused)) char *param, int *enable)
{
    return pwr_api_file_read_int(PWR_MON_EN, enable);
}

int pwr_api_cdm_set(__attribute__ ((unused)) char *param, int enable)
{
    char cmd[256];
    snprintf(cmd, sizeof(cmd), "echo %d > " PWR_MON_EN, !!enable);
    return system_run(&cmd[0]);
}

int pwr_api_dying_gasp_start(void)
{
    int ret = -1;
    int skfd;
    struct ifreq ifr;
    struct ethswctl_data ethswctl;

    memset((void *)&ifr, 0, sizeof(struct ifreq));
    memset((void *)&ethswctl, 0, sizeof(struct ethswctl_data));
    if (sock_init(NULL, &skfd, &ifr) < 0)
        goto Exit;

    ethswctl.op = ETHSWDYINGGASP; 
    ethswctl.type = TYPE_SET;
    ethswctl.val = 1;
    ifr.ifr_data = (void *)&ethswctl;

    ret = ioctl(skfd, SIOCETHSWCTLOPS, &ifr);

Exit:
    if (skfd >= 0)
        close(skfd);

    return ret;
}

#define PWR_CURR_STATE "/tmp/pwr_cur_state"
/**
 * @brief Writes state_param respective string representing current power state to PWR_CURR_STATE
 * @param state_param 
 * @return int 
 */
int pwr_api_state_set(const pwr_state_type_t state_type)
{
    char cmd[256];
    snprintf(cmd, sizeof(cmd),
             "echo %s | dd of=" PWR_CURR_STATE " conv=fsync" " &" MUTE_OUTPUT, GET_PWR_STATE_DESC(state_type));
    return system(cmd);
}
/**
 * @brief Displays PWR_CURR_STATE file content or PWR_STATE_DEFAULT respective string in case the file is not found
 * @return int 
 */
int pwr_api_state_get(void)
{
    int rc = 0;

    if (file_exist(PWR_CURR_STATE))
    {
        rc = system("cat " PWR_CURR_STATE);
    }
    else /* No state file is found - rollback to default state */
    {
        char cmd[256];
        snprintf(cmd, sizeof(cmd), "echo %s", GET_PWR_STATE_DESC(PWR_STATE_DEFAULT));
        rc = system(cmd);
    }
    return rc;
}

/* Unified feature table — single source of truth for CLI dispatch, help text, and driver functions. */
const pwr_feature_t pwr_features[] = {
    {
        .type        = PWR_TYPE_DISK,
        .opt         = "--disk",
        .name        = "DISK Off",
        .desc        = "Disk Suspend: USB, SATA etc.",
        .cfg_args    = "on|off",
        .show_args   = "",
        .enable_set  = pwr_api_disk_suspend_set,
        .enable_get  = pwr_api_disk_suspend_get,
        .enable_show = NULL
    },
    {
        .type        = PWR_TYPE_WIFI,
        .opt         = "--wifi",
        .name        = "WIFI Off",
        .desc        = "WIFI suspend",
        .cfg_args    = "on|off",
        .show_args   = "",
        .enable_set  = pwr_api_wifi_suspend_set,
        .enable_get  = pwr_api_wifi_suspend_get,
        .enable_show = NULL
    },
    {
        .type        = PWR_TYPE_UBUS,
        .opt         = "--ubus",
        .name        = "UBUS DCM",
        .desc        = "UBUS DCM",
        .cfg_args    = "on|off",
        .show_args   = "",
        .enable_set  = pwr_api_ubus_dcm_set,
        .enable_get  = pwr_api_ubus_dcm_get,
        .enable_show = NULL
    },
    {
        .type        = PWR_TYPE_CPU_WAIT,
        .opt         = "--cpuwait",
        .name        = "CPU Wait",
        .desc        = "CPU Wait",
        .cfg_args    = "on|off",
        .show_args   = "",
        .enable_set  = pwr_api_cpu_wait_set,
        .enable_get  = pwr_api_cpu_wait_get,
        .enable_show = NULL
    },
    {
        .type        = PWR_TYPE_CPU_SPEED,
        .opt         = "--cpuspeed",
        .name        = "CPU Speed",
        .desc        = "CPU Speed",
        .cfg_args    = "on|off [speed]",
        .show_args   = "",
        .enable_set  = pwr_api_cpu_speed_set,
        .enable_get  = pwr_api_cpu_speed_get,
        .enable_show = NULL
    },
    {
        .type        = PWR_TYPE_CPU_GOV,
        .opt         = "--cpugov",
        .name        = "CPU Governor",
        .desc        = "CPU Governor",
        .cfg_args    = "[governor]",
        .show_args   = "",
        .enable_set  = pwr_api_cpu_governor_set,
        .enable_get  = pwr_api_cpu_governor_get,
        .enable_show = pwr_api_cpu_governor_show
    },
    {
        .type        = PWR_TYPE_XRDP,
        .opt         = "--xrdp",
        .name        = "XRDP Gate",
        .desc        = "XRDP Clock Gating",
        .cfg_args    = "on|off",
        .show_args   = "",
        .enable_set  = pwr_api_xrdp_clock_gate_set,
        .enable_get  = pwr_api_xrdp_clock_gate_get,
        .enable_show = NULL
    },
    {
        .type        = PWR_TYPE_XRDP_DIV,
        .opt         = "--xrdpdiv",
        .name        = "XRDP Divider",
        .desc        = "XRDP Clock Divider",
        .cfg_args    = "on|off",
        .show_args   = "",
        .enable_set  = pwr_api_xrdp_clock_divider_set,
        .enable_get  = pwr_api_xrdp_clock_divider_get,
        .enable_show = NULL
    },
    {
        .type        = PWR_TYPE_NET,
        .opt         = "--net",
        .name        = "NET Down",
        .desc        = "Network device down",
        .cfg_args    = "on|off [ifname]",
        .show_args   = "[ifname]",
        .enable_set  = pwr_api_net_down_set,
        .enable_get  = pwr_api_net_down_get,
        .enable_show = pwr_api_net_down_show
    },
    {
        .type        = PWR_TYPE_EEE,
        .opt         = "--eee",
        .name        = "PHY EEE",
        .desc        = "PHY EEE: Energy Efficient Ethernet",
        .cfg_args    = "on|off [ifname]",
        .show_args   = "[ifname]",
        .enable_set  = pwr_api_phy_eee_set,
        .enable_get  = pwr_api_phy_eee_get,
        .enable_show = pwr_api_eee_show
    },
    {
        .type        = PWR_TYPE_APD,
        .opt         = "--apd",
        .name        = "PHY APD",
        .desc        = "PHY APD: Auto Power Down",
        .cfg_args    = "on|off [ifname]",
        .show_args   = "[ifname]",
        .enable_set  = pwr_api_phy_apd_set,
        .enable_get  = pwr_api_phy_apd_get,
        .enable_show = pwr_api_apd_show
    },
    {
        .type        = PWR_TYPE_DGM,
        .opt         = "--dgm",
        .name        = "SF2 DGM",
        .desc        = "SF2 DGM: Deep Green Mode",
        .cfg_args    = "on|off",
        .show_args   = "",
        .enable_set  = pwr_api_sf2_dgm_set,
        .enable_get  = pwr_api_sf2_dgm_get,
        .enable_show = NULL
    },
    {
        .type        = PWR_TYPE_SR,
        .opt         = "--sr",
        .name        = "DRAM SR",
        .desc        = "DRAM SR: Self Refresh",
        .cfg_args    = "on|off",
        .show_args   = "",
        .enable_set  = pwr_api_dram_sr_set,
        .enable_get  = pwr_api_dram_sr_get,
        .enable_show = NULL
    },
    {
        .type        = PWR_TYPE_PMD,
        .opt         = "--pmd",
        .name        = "PMD Off",
        .desc        = "PMD: Physical Media Device",
        .cfg_args    = "on|off",
        .show_args   = "",
        .enable_set  = pwr_api_pmd_set,
        .enable_get  = pwr_api_pmd_get,
        .enable_show = NULL
    },
    {
        .type        = PWR_TYPE_WLDPD,
        .opt         = "--wldpd",
        .name        = "WLAN Down",
        .desc        = "WLAN deep (WiFi+PCIe) power down",
        .cfg_args    = "on|off [ifname]",
        .show_args   = "[ifname]",
        .enable_set  = pwr_api_wldpd_set,
        .enable_get  = pwr_api_wldpd_get,
        .enable_show = pwr_api_wldpd_show
    },
    {
        .type        = PWR_TYPE_PHY_SPEED,
        .opt         = "--physpeed",
        .name        = "PHY Speed",
        .desc        = "PHYs speed limit",
        .cfg_args    = "on|off [speed]",
        .show_args   = "",
        .enable_set  = pwr_api_phy_speed_set,
        .enable_get  = pwr_api_phy_speed_get,
        .enable_show = NULL
    },
    {
        .type        = PWR_TYPE_SPU,
        .opt         = "--spu_off",
        .name        = "SPU Off",
        .desc        = "Security Processor Unit Crypto HW (on -> turned off)",
        .cfg_args    = "on|off",
        .show_args   = "",
        .enable_set  = pwr_api_spu_set,
        .enable_get  = pwr_api_spu_get,
        .enable_show = NULL
    },
    {
        .type        = PWR_TYPE_DYN_SPU,
        .opt         = "--dspu",
        .name        = "SPU Dynamic Mode",
        .desc        = "Dynamic SPU Crypto HW power control (on -> dynamic)",
        .cfg_args    = "on|off",
        .show_args   = "",
        .enable_set  = pwr_api_dynamic_spu_set,
        .enable_get  = pwr_api_dynamic_spu_get,
        .enable_show = NULL
    },
    {
        .type        = PWR_TYPE_PON,
        .opt         = "--pon",
        .name        = "PON Saving Mode",
        .desc        = "PON Power Management Mode on/off",
        .cfg_args    = "on|off [timeout]",
        .show_args   = "",
        .enable_set  = pwr_api_pon_set,
        .enable_get  = pwr_api_pon_get,
        .enable_show = NULL
    },
    {
        .type        = PWR_TYPE_WAN_SFP,
        .opt         = "--wansfp",
        .name        = "SFP TRX Control",
        .desc        = "Disable PON SFP TX/RX.",
        .cfg_args    = "on|off [tx|rx]",
        .show_args   = "[tx|rx]",
        .enable_set  = pwr_api_wan_sfp_set,
        .enable_get  = pwr_api_wan_sfp_get,
        .enable_show = pwr_api_wan_sfp_show
    },
    {
        .type        = PWR_TYPE_VOIP,
        .opt         = "--voip",
        .name        = "VOIP Off",
        .desc        = "VOIP de-initialize",
        .cfg_args    = "on|off",
        .show_args   = "",
        .enable_set  = pwr_api_voip_set,
        .enable_get  = pwr_api_voip_get,
        .enable_show = NULL
    },
    {
        .type        = PWR_TYPE_LED,
        .opt         = "--led",
        .name        = "LEDs Off",
        .desc        = "LEDs power down",
        .cfg_args    = "on|off",
        .show_args   = "",
        .enable_set  = pwr_api_led_set,
        .enable_get  = pwr_api_led_get,
        .enable_show = NULL
    },
    {
        .type        = PWR_TYPE_REDUCED_PERF,
        .opt         = "--reducedperf",
        .name        = "Reduced Performance",
        .desc        = "Reduced performance mode",
        .cfg_args    = "on|off",
        .show_args   = "",
        .enable_set  = pwr_api_reduced_perf_set,
        .enable_get  = pwr_api_reduced_perf_get,
        .enable_show = NULL
    },
    {
        .type        = PWR_TYPE_CDM,
        .opt         = "--cdm",
        .name        = "Core DVFS Monitor",
        .desc        = "Core DVFS monitoring",
        .cfg_args    = "on|off",
        .show_args   = "",
        .enable_set  = pwr_api_cdm_set,
        .enable_get  = pwr_api_cdm_get,
        .enable_show = NULL
    },
};
const int pwr_feature_count = (int)(sizeof(pwr_features) / sizeof(pwr_features[0]));

static int pwr_status_show_one(const pwr_feature_t *f, char *param)
{
    int enable;

    printf("%-20s %-10s ", f->name, (param) ? param : "");

    if (f->enable_get && !f->enable_get(param, &enable))
        printf("%s\n", enable ? "Enabled" : "Disabled");
    else
        printf("%s\n", "N/A");

    return 0;
}

static const pwr_feature_t *pwr_feature_get(pwr_type_t type)
{
    int i;

    for (i = 0; i < pwr_feature_count; i++)
    {
        if (pwr_features[i].type == type)
            return &pwr_features[i];
    }

    return NULL;
}

int pwr_enable_set(pwr_type_t type, char *param, int enable)
{
    const pwr_feature_t *f;
    char __unused_param[256] = {0};
    int rc = 0, __unused_en __attribute__((unused));

    /* Make sure param stays unchanged after applicability check */
    if (param)
    {
        strncpy(__unused_param, param, sizeof(__unused_param) - 1);
    }
 
    /* Check availablity and applicability first (not considered as error) */
    if ((!(f = pwr_feature_get(type))) || (!f->enable_get) ||
        (0 != f->enable_get(param ? __unused_param : NULL, &__unused_en)))
    {
        printf("%s N/A\n", (f) ? f->name : "Unknown pwr feature" );
    }
    else if (0 == (rc = f->enable_set(param, enable)))
    {
        printf("%s (%s) ==> %s\n", f->name, param ? param : "*", enable ? "Enable" : "Disable");
    }
    else 
    {
        printf("ERROR: %s (%s) ==> %s failed, rc: %d\n", f->name, param ? param : "*", enable ? "Enable" : "Disable", rc);
    }

    return rc;
}

int pwr_profile_activate(pwr_entry_t *profile)
{
    int ret = 0;

    while (profile->type != PWR_TYPE_UNKNOWN)
    {
        ret |= pwr_enable_set(profile->type, profile->param, profile->enable);
        profile++;
    }

    return ret;
}

static int pwr_status_show_global(void)
{
    int i;
    for (i = 0; i < pwr_feature_count; i++)
    {
        pwr_status_show_one(&pwr_features[i], NULL);
    }

    return 0;
}

int pwr_status_show(pwr_type_t type, char *param)
{
    const pwr_feature_t *f;

    if (!(f = pwr_feature_get(type)))
        return pwr_status_show_global();

    if (param)
        return pwr_status_show_one(f, param);

    if (f->enable_show)
        return f->enable_show(param);
    else
        return pwr_status_show_one(f, NULL);

    return -1;
}
/**
 * @brief Checks system command return code
 * @param caller calling method
 * @param status system return code
 * @param sys_cmd system command line
 * @note should be calledby it's macro wrapper system_check defined in this file header
 * @return int 0 on success, -1 otherwise
 */
static int ___system_check(const char *caller, int status, const char *sys_cmd)
{
    int rc = 0;//Assuming success

    if ((-1 == status) || (0 == WIFEXITED(status)) || (0 != WEXITSTATUS(status))) {

        printf("%s|ERROR|Failed to '%s'. Reason: WIFEXITED %d, WEXITSTATUS %d\n",
               caller, sys_cmd, WIFEXITED(status), WEXITSTATUS(status));
        rc = -1;
    }

   return rc;
}

/**
 * @brief check if the passed system command returned successfuly without producing error messages
 * @param status system return code
 * @return int 0 on success, -1 otherwise
 */
static __attribute__ ((unused)) int ___system_check_silent(int status)
{
    int rc = 0;//Assuming success

    if ((-1 == status) || (0 == WIFEXITED(status)) || (0 != WEXITSTATUS(status))) {
        rc = -1;
    }

   return rc;
}
/**
 * @brief checks if resource is residend in the system
 * @param caller calling method
 * @param resource resource location in the file system
 * @return true if resident
 * @return false if not resident
 */
static bool ___is_resource_resident(__attribute__ ((unused)) const char * caller, const char *resource)
{
    bool rc = true;//Assuming success

    if (!file_exist((char *)resource)) {

        // printf("%s|ERROR|%s is not found.\n", caller, resource);
        rc  = false;
    }
    return rc;
}

int pwr_wake_set(wake_type_t wake_type, char *param1, char *param2)
{
    int ret = -1;
    int skfd;
    char *ifname = NULL;
    struct ifreq ifr;
    struct ethctl_data ethctl;

    memset((void *)&ifr, 0, sizeof(struct ifreq));
    memset((void *)&ethctl, 0, sizeof(ethctl));

    if (wake_type == WAKE_TYPE_MAGIC || wake_type == WAKE_TYPE_ARP || wake_type == WAKE_TYPE_LINK)
    {
        ifname = param1;

        if (!ifname)
            return -1;

        if (wake_type == WAKE_TYPE_MAGIC)
            ethctl.flags |= ETHCTL_FLAG_WAKE_MPD_SET;
        else if (wake_type == WAKE_TYPE_ARP)
            ethctl.flags |= ETHCTL_FLAG_WAKE_ARD_SET;
        else if (wake_type == WAKE_TYPE_LINK)
            ethctl.flags |= ETHCTL_FLAG_WAKE_LNK_SET;

        if (param2 && !strcasecmp(param2, "int"))
            ethctl.flags |= ETHCTL_FLAG_WAKE_INT_SET;
    }

    if (wake_type == WAKE_TYPE_BUTTON)
        ethctl.flags |= ETHCTL_FLAG_WAKE_BTN_SET;

    if (wake_type == WAKE_TYPE_TIMER)
    {
        ethctl.flags |= ETHCTL_FLAG_WAKE_TME_SET;
        ethctl.val = param1 ? atoi(param1) : 0;
    }

    if (wake_type == WAKE_TYPE_WAN)
        ethctl.flags |= ETHCTL_FLAG_WAKE_WAN_SET;

    if (sock_init(ifname, &skfd, &ifr) < 0)
        goto Exit;

    ethctl.op = ETHPHYWAKEENABLE; 
    ethctl.sub_port = -1;

    ifr.ifr_data = (void *)&ethctl;

    ret = ioctl(skfd, SIOCETHCTLOPS, &ifr);

Exit:
    if (skfd >= 0)
        close(skfd);

    return ret;
}
