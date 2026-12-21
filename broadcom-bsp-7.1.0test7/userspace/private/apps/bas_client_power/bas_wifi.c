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
 *  Created on: Jun, 2025
 *  Author    : Fuguo Xu <fuguo.xu@broadcom.com>
 */


#include <unistd.h>

#include "bas_power.h"
#include "bas_wifi.h"

#include "typedefs.h"
#include "bcmwifi_channels.h"


uint8_t g_wl_ifNum;

static const char *g_wlIfName_str[] =
{
    [0]  = "wl0",
    [1]  = "wl1",
    [2]  = "wl2",
    [3]  = "wl3"
};


/* Get wl interface(radio) number, including DPD one(not present in Linux) */
static uint8_t wl_get_ifNum(void)
{
    char *cmd = "nvram get lan_ifnames | grep -o wl | grep -c wl"; /* reference: /etc/init.d/wifi.sh */
    char buff[8] = {0};
    int size = sizeof(buff);
    uint8_t val = 0;

    if (do_cmd(cmd, buff, &size) || (size == 0))
        goto exit;

    /* remove the '\n' from buff tail */
    buff[strlen(buff)-1] = '\0';

    if (!isNumber(buff))
        goto exit;

    sscanf(buff, "%" SCNu8, &val);

exit:
    BAS_LOG_TRACE(("wl radio number: %u\n", val));
    return val;
}

/* Check and wait for wlan init done.
** need to consider the case of running GWO image without wlan adapter.
*/
static bool is_wlan_ready(void)
{
#define TIME_OUT  600   /* sec */
    int timeout  = 0;
    int interval = 1;   /* sec */
    bool wlDriver_ready = false;
    bool wlAdapter_checked = false;

    BAS_LOG_MSG(("wait wlan init ...\n"));

    while (timeout < TIME_OUT)
    {
        /* refer to: /etc/init.d/wifi_md.sh */
        if (!wlDriver_ready && (access("/tmp/.brcm_bcacpe_wifi", F_OK) == 0))
        {
            /* step1:  wait wlan driver loading done */
            wlDriver_ready = true;
            interval = 2;
        }

        if (wlDriver_ready)
        {
            /* step2: check if wlssk init done */
            if (access("/tmp/wlssk_init_done", F_OK) == 0) /* exist */
            {
                BAS_LOG_MSG(("wlan init done\n"));
                return true;
            }

            /* step3: check wlan adapter only once.
            note: wlssk init may delete wl interface from Linux later if WLDPD enabled.
            so, check wlssk init done first. case example: start bas_power after system fully booted */
            if (!wlAdapter_checked)
            {
                if (system("grep -q -e '^\\s*wl[0-9]' /proc/net/dev"))
                {
                    BAS_LOG_MSG(("no wlan adapter is found\n"));
                    return false;
                }
                wlAdapter_checked = true;
            }
        }

        sleep(interval);
        timeout += interval;
    }

    BAS_LOG_ERROR(("wait wlan init time out!\n"));
    return false;
}

uint16_t wl_get_bw(const char *ifName)
{
    char *cmdFmt = "wl -i %s chanspec";
    char cmd[32] = {0};
    char buff[32] = {0};
    char *p1 = NULL, *p2 = NULL;
    int size = sizeof(buff);
    uint32_t chanspec = 0;
    uint16_t bw = 0; /* bandwidth */

    snprintf(cmd, sizeof(cmd), cmdFmt, ifName);

    if (do_cmd(cmd, buff, &size) || (size == 0))
        return 0;

    /* the output format looks like: "161u (0xd99f)" or "149/80 (0xe09b)" */
    p1 = strchr(buff, '(');
    p2 = strchr(buff, ')');
    if (p1 && p2)
    {
        p1++;
        *p2 = '\0';
        sscanf(p1, "%x", &chanspec);
    }
    else
    {
        BAS_LOG_ERROR(("Invalid format! buff=%s\n", buff));
        return 0;
    }

    if (CHSPEC_BW(chanspec) == WL_CHANSPEC_BW_320)
        bw = 320;
    else if (CHSPEC_BW(chanspec) == WL_CHANSPEC_BW_160)
        bw = 160;
    else if (CHSPEC_BW(chanspec) == WL_CHANSPEC_BW_80)
        bw = 80;
    else if (CHSPEC_BW(chanspec) == WL_CHANSPEC_BW_40)
        bw = 40;
    else
        bw = 20;

    return bw;
}

/* Get admin rx/tx chains */
uint8_t wl_get_chains(const char *ifName, const char *dir)
{
    char *cmdFmt = "nvram get %s_%schain"; /* e.g. wl0_txchain */
    char cmd[32] = {0};
    char buff[16] = {0};
    int size = sizeof(buff);
    uint32_t val = 0;
    uint8_t chains = 0;

    snprintf(cmd, sizeof(cmd), cmdFmt, ifName, dir);

    if (do_cmd(cmd, buff, &size) || (size == 0))
        return 0;

    sscanf(buff, "%u", &val);

    if (val == 1)
        chains = 1;
    else if (val == 3)
        chains = 2;
    else if (val == 7)
        chains = 3;
    else if (val == 15)
        chains = 4;

    return chains;
}

/* Get real-time rx/tx chains */
uint8_t wl_get_rtChains(const char *ifName, const char *dir)
{
    /* e.g. wl -i wl0 rxchain */
    char *cmdFmt = "wl -i %s %schain | awk -F ' ' '{print $1}'";
    char cmd[64] = {0};
    char buff[16] = {0};
    int size = sizeof(buff);
    uint32_t val = 0;
    uint8_t chains = 0;

    snprintf(cmd, sizeof(cmd), cmdFmt, ifName, dir);

    if (do_cmd(cmd, buff, &size) || (size == 0))
        return 0;

    sscanf(buff, "%u", &val);

    if (val == 1)
        chains = 1;
    else if (val == 3)
        chains = 2;
    else if (val == 7)
        chains = 3;
    else if (val == 15)
        chains = 4;

    return chains;
}

const char *wlIfName_str(int idx)
{
    if (idx >= ARRAY_SIZE(g_wlIfName_str))
        return NULL;

    return g_wlIfName_str[idx];
}

void wl_init(void)
{
    uint8_t ifNum = 0;

    if (is_wlan_ready())
    {
        ifNum = wl_get_ifNum();
        g_wl_ifNum = MIN(ifNum, WL_MAX_NUM_RADIO);
    }

    BAS_LOG_MSG(("wl ifNum=%d\n", g_wl_ifNum));
}
