/*****************************************************************************
 *
 *  Copyright (c) 2025  Broadcom Corporation
 *  All Rights Reserved
 *
<:label-BRCM:2025:proprietary:standard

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
*********************************************************************/

/*
 *  Created on: May, 2025
 *  Author    : Fuguo Xu <fuguo.xu@broadcom.com>
 */


#include "bas_power.h"


/* Unit: uW*/
#define SYS_ENTRY_POWER         "/sys/class/hwmon/hwmon0/power1_input"
/* Unit: mA*/
#define SYS_ENTRY_CURRENT       "/sys/class/hwmon/hwmon0/curr1_input"
/* Unit: mV*/
#define SYS_ENTRY_VOLTAGE       "/sys/class/hwmon/hwmon0/in1_input"


static const char *g_pwrSavState_str[] =
{
    [PWR_STATE_UNKNOWN]     = "unknown",
    [PWR_STATE_ACTIVE]      = "active",
    [PWR_STATE_ACTIVE_LP]   = "active lowpower",
    [PWR_STATE_STANDBY]     = "standby",
    [PWR_STATE_DEEP_SLEEP]  = "deepsleep"
};

static const char *g_coreDvfsMod_str[] =
{
    [CORE_DVFS_UNKNOWN]     = "unknown",
    [CORE_DVFS_BASE]        = "base",
    [CORE_DVFS_FULL]        = "full"
};

static const char *g_pwrSavMod_str[] =
{
    [PWR_MOD_NA]   = "NA",
    [PWR_MOD_EN]   = "enabled",
    [PWR_MOD_DIS]  = "disabled"
};

static const char *g_pwrSavType_str[] =
{
    /* only one type for a port type for now. 
    can extend this array to 2-D for more types if needed in future */
    [IFT_GPON]   = "",    
    [IFT_EPON]   = "",
    [IFT_ETH]    = "phyEee: ",
#ifdef BRCM_WLAN
    [IFT_WL]     = "deepPowerDown: "
#endif // BRCM_WLAN
};


bool isPowerMeterPresent(void)
{
    int ret;

    ret = system("ls /sys/class/hwmon/hwmon0 &> /dev/null");
    return (ret == 0) ? true : false;
}

static int read_sysEntryU32(const char *entry, uint32_t *val)
{
    char *contents = NULL;

    if (!entry || !val)
    {
        BAS_LOG_ERROR(("Params Invalid!\n"));
        return -1;
    }    

    contents = BAS_GetFileContentProc(entry, 16);
    if (!contents)
    {
        BAS_LOG_ERROR(("Read %s failed!\n", entry));
        return -1;
    }

    sscanf(contents, "%u", val);
    FRE(contents);

    return 0;
}

#define power_mon_get(entry, val)  do                   \
{                                                       \
    int ret = 0;                                        \
    ret = read_sysEntryU32(entry, &val);                \
    BAS_CHECK_ERROR("Error", ret);                      \
} while (0)

/* The unit: Watt */
float get_power(void)
{
    uint32_t val = 0.0;
    power_mon_get(SYS_ENTRY_POWER, val);
    return (val / 1000000.0);
}

/* The unit: Amp */
float get_current(void)
{
    uint32_t val = 0.0;
    power_mon_get(SYS_ENTRY_CURRENT, val);
    return (val / 1000.0);
}

/* The unit: Volt */
float get_voltage(void)
{
    uint32_t val = 0.0;
    power_mon_get(SYS_ENTRY_VOLTAGE, val);
    return (val / 1000.0);
}

/* Get deepSleep enter time (seconds_since_1970) */
int get_dsTime(uint64_t *time)
{
     // TODO: prefer to get this via 'pwr' util instead of accessing its internal file. Require 'pwr' support
    char *cmd = "cat /data/deepsleep_timestamp | sed -n '1p'";
    char buff[64] = {0};
    int size = sizeof(buff);

    if (do_cmd(cmd, buff, &size) || (size == 0))
        return -1;

    /* remove the '\n' from buff tail */
    buff[strlen(buff)-1] = '\0';

    if (!isNumber(buff))
        return -1;

    sscanf(buff, "%"PRIu64, time);
    return 0;    
}

/* Test if system boots from deepSleep */
bool is_dsBoot(void)
{
    char *cmd = "bcmcli getRebootReason";
    const char *key = "Deep Sleep";
    char buff[64] = {0};
    int size = sizeof(buff);

    if (do_cmd(cmd, buff, &size) || (size == 0))
        return false;

    /* remove the '\n' from buff tail */
    buff[strlen(buff)-1] = '\0';

    if (!strcmp(buff, key))
        return true;

    return false;
}

/* Get power saving state */
pwrState_t get_pwrState(void)
{
    const char *key[] =
    {
        [PWR_STATE_ACTIVE]      = "ACTIVE",
        [PWR_STATE_ACTIVE_LP]   = "ACTIVE LOWPOWER",
        [PWR_STATE_STANDBY]     = "STANDBY",
        [PWR_STATE_DEEP_SLEEP]  = "DEEPSLEEP"
    };
    char *cmd = "pwr state";
    char buff[64] = {0};
    int size = sizeof(buff);
    pwrState_t state = PWR_STATE_UNKNOWN;
    int i;

    if (do_cmd(cmd, buff, &size) || (size == 0))
        return state;

    /* remove the '\n' from buff tail */
    buff[strlen(buff)-1] = '\0';

    for (i = 0; i < ARRAY_SIZE(key); i++)
    {
        if (key[i] && !strcmp(buff, key[i]))
        {
            state = i;
            break;
        }
    }

    return state;
}

/* Get core dvfs mode */
coreDvfs_t get_coreDvfsMode(void)
{
    const char *key[] =
    {
        [CORE_DVFS_BASE]   = "Base",
        [CORE_DVFS_FULL]   = "Full"
    };
    char *cmd = "cat /sys/power/dvfs/Core_AVS | awk -F ' ' '{print $3}'";
    char buff[16] = {0};
    int size = sizeof(buff);
    coreDvfs_t mode = CORE_DVFS_UNKNOWN;
    int i;

    if (do_cmd(cmd, buff, &size) || (size == 0))
        return mode;

    /* remove the '\n' from buff tail */
    buff[strlen(buff)-1] = '\0';

    for (i = 0; i < ARRAY_SIZE(key); i++)
    {
        if (key[i] && !strcmp(buff, key[i]))
        {
            mode = i;
            break;
        }
    }

    return mode;
}

/* Get interface(port) power saving mode */
pwrSavMod_t get_ifPwrMode(const char *ifName, ifType_t ift)
{
    const char *key[] =
    {
        [PWR_MOD_EN]    = "Enabled",
        [PWR_MOD_DIS]   = "Disabled"
    };
    char *cmdFmt_eth = "pwr show --eee %s | awk -F ' ' '{print $4}'";
    char *cmdFmt_pon = "pwr show --pon | awk -F ' ' '{print $4}'";
#ifdef BRCM_WLAN
    /* deep (WiFi+PCIe) power down */
    char *cmdFmt_wldpd = "pwr show --wldpd %s | awk -F ' ' '{print $4}'";
#endif // BRCM_WLAN
    char cmd[64] = {0};
    char buff[64] = {0};
    int size = sizeof(buff);
    pwrSavMod_t mode = PWR_MOD_NA;
    int i;

    if (ift == IFT_ETH)
        snprintf(cmd, sizeof(cmd), cmdFmt_eth, ifName);
    else if ((ift == IFT_GPON) || (ift == IFT_EPON))
        snprintf(cmd, sizeof(cmd), "%s", cmdFmt_pon);
#ifdef BRCM_WLAN
    else if (ift == IFT_WL)
        snprintf(cmd, sizeof(cmd), cmdFmt_wldpd, ifName);
#endif // BRCM_WLAN
    else
        return mode;

    if (do_cmd(cmd, buff, &size) || (size == 0))
        return mode;

    /* remove the '\n' from buff tail */
    buff[strlen(buff)-1] = '\0';

    for (i = 0; i < ARRAY_SIZE(key); i++)
    {
        if (key[i] && !strcmp(buff, key[i]))
        {
            mode = i;
            break;
        }
    }

    return mode;
}

const char *pwrSavState_str(pwrState_t state)
{
    if (state >= ARRAY_SIZE(g_pwrSavState_str))
        return NULL;

    return g_pwrSavState_str[state];
}

const char *coreDvfsMode_str(coreDvfs_t mode)
{
    if (mode >= ARRAY_SIZE(g_coreDvfsMod_str))
        return NULL;

    return g_coreDvfsMod_str[mode];
}

const char *pwrSavMode_str(pwrSavMod_t mode)
{
    if (mode >= ARRAY_SIZE(g_pwrSavMod_str))
        return NULL;

    return g_pwrSavMod_str[mode];
}

const char *pwrSavType_str(ifType_t ift)
{
    if (ift >= ARRAY_SIZE(g_pwrSavType_str))
        return NULL;

    return g_pwrSavType_str[ift];
}

