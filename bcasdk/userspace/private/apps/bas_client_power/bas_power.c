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


#include <math.h>

#include "bas_power.h"
#include "bas_cpu.h"
#include "power_telemetry.h"


BAS_ScheduleHandle g_pwrHistsched = NULL; /* power history schedule */
pwrMonStats_t g_pwrMonStats;
uint16_t g_ifNum = 1; /* interface num to be mon */
uint32_t g_pwrMonIntvl = TIMER_PWR_MON_REPEAT_DEFAULT_S;

static bool g_isPwrMonStarted = false;
static BAS_Mutex g_pwrMonStatsMutex = NULL; /* Mutex to protect g_pwrMonStats */
static BAS_Timer _timer_pwrMon = NULL;


extern BAS_ClientHandle g_client;


double precisionLimit(double x, int8_t weightLen)
{
    double weight = pow(10, weightLen);
    return (x == -HUGE_VAL) ? x : (((int64_t)(x * weight + 0.5))/ weight);
}

bool isNumber(const char *str)
{
    if (!str)
        return false;

    do
    {
        if ((*str < '0') || (*str > '9'))
           return false;

        str++;
    } while (*str);

    return true;
}

/* ----------------------------------------------------------------------------
 * This function executes cmd, and returns cmd outputs.
 * If only run cmd and don't get outputs, please use others, like system().
 *
 * Parameters:
 *    cmd (IN): cmd string.
 *    out (OUT): output buffer.
 *    outLen (INOUT): IN - output buffer size; OUT - output string len.
 *
 * Return:
 *    0: succ; others: fail
 * ----------------------------------------------------------------------------
 */
int do_cmd(char *cmd, char *out, int *outLen)
{
    FILE *p = NULL;
    int ret = 0, rc = 0;

    BAS_LOG_TRACE2(("Run: %s\n", cmd));
    p = popen(cmd, "r");
    if (!p)
    {
        BAS_LOG_ERROR(("Run ERR! cmd: %s\n", cmd));
        return -1;
    }

    *outLen = fread(out, 1, *outLen - 1, p);

    rc = pclose(p);
    if ((rc == -1) || WEXITSTATUS(rc))
    {
        BAS_LOG_ERROR(("Exit ERR! rc=%d, exitstatus=%d, cmd: %s\n", rc, WEXITSTATUS(rc), cmd));
        ret = -2;
    }

    return ret;
}

/* Find out the maxValue's index from U16 array */
int find_arrayU16_maxValIdx(uint16_t *arr, int size)
{
    int maxValIdx = 0;
    int i;

    for (i = 1; i < size; i++)
    {
        if (arr[i] > arr[maxValIdx])
            maxValIdx = i;
    }

    return maxValIdx;
}

/* Caller is still responsible to free the memory using BAS_Object_Destroy */
BAS_ObjectHandle get_pwrCfgObj(void)
{
    BAS_ObjectHandle objPwrCfg = NULL;

    objPwrCfg = BAS_Client_GetConfiguration(g_client, "services:power");
    if (objPwrCfg == NULL)
    {
        BAS_LOG_ERROR(("Unable to get power services configuration\n"));
        return NULL;
    }

    return objPwrCfg;
}

void pwrMonStats_lock(void)
{
    BAS_Mutex_Lock(g_pwrMonStatsMutex);
}

void pwrMonStats_unlock(void)
{
    BAS_Mutex_Unlock(g_pwrMonStatsMutex);
}

static void onPwrMonTimer(BAS_Timer timer)
{
    static uint64_t cpuTime = 0, idleTime = 0;
    pwrStats_t *pWr = g_pwrMonStats.pWr;
    unsigned long long int uptime = 0; /* BAS_GetUptime() requires 'ull' which is != uint64_t in 64-bit env */
    int rc;

    pwrMonStats_lock();

    BAS_GetUptime(&uptime);
    pWr->uptime = (uint64_t)uptime;
    pWr->power = get_power();
    pWr->state = get_pwrState();
    pWr->dvfs = get_coreDvfsMode();
    pWr->cpuTotalUsage = get_cpuTotalUsage(&cpuTime, &idleTime);
    BAS_LOG_TRACE2(("PwrMon: uptime=" "%"PRIu64 ", power=%f\n", pWr->uptime, pWr->power));

    rc = bas_get_ifStats(pWr->ifStats, pWr->ifNum);
    BAS_CHECK_ERROR_GOTO("Unable to get ifStats", rc, exit);

    INC_PWR_STATS_PTR(g_pwrMonStats.pWr);

exit:
    pwrMonStats_unlock();
}

static void alloc_pwrStatsCache(void)
{
    uint16_t totalNum = 1;
    uint32_t recordSec;
    int i = 0;

    pwrMonStats_lock();

    if (g_pwrMonStats.records != NULL)
    {
        BAS_LOG_ERROR(("Double alloc?\n"));
        goto exit;
    }

    recordSec = PWR_MON_RECORD_DURATION_M * 60;
    if (recordSec > g_pwrMonIntvl)
    {
        totalNum = recordSec / g_pwrMonIntvl;
    }

    BAS_LOG_MSG(("Alloc power stats cache. totalNum=%d\n", totalNum));

    g_pwrMonStats.maxNum = totalNum;
    g_pwrMonStats.pWr = g_pwrMonStats.records = \
        (pwrStats_t*)calloc(totalNum, sizeof(pwrStats_t)); /* alloc records cache */
    if (g_pwrMonStats.records == NULL)
    {
        BAS_LOG_ERROR(("Alloc records cache faild! Out of memory?\n"));
        exit(-1);
    }

    if (bas_get_ifNum(&g_ifNum) == 0)
    {
        g_ifNum += 2; /* +2 reserved for upnp netdev */
        g_ifNum = MIN(g_ifNum, NET_MAX_IF_NUM);
        BAS_LOG_MSG(("ifNum=%d\n", g_ifNum));
        for (i = 0; i < totalNum; i++)
        {
            pwrStats_t *records;

            records = &g_pwrMonStats.records[i];
            records->ifNum = g_ifNum;
            /* alloc ifStats cache for each records */
            records->ifStats = (ifStats_t*)calloc(g_ifNum, sizeof(ifStats_t));
            if (records->ifStats == NULL)
            {
                BAS_LOG_ERROR(("Alloc ifStats cache faild! Out of memory?\n"));
                exit(-1);
            }
        }
    }

exit:
    pwrMonStats_unlock();
}

static void free_pwrStatsCache(void)
{
    int i = 0;

    BAS_LOG_MSG(("Free power stats cache\n"));

    pwrMonStats_lock();

    /* free ifStats cache for each records */
    for (i = 0; i < g_pwrMonStats.maxNum; i++)
    {
        pwrStats_t *records;

        records = &g_pwrMonStats.records[i];
        if (!records && (records->ifStats != NULL))
        {
            free(records->ifStats);
            records->ifStats = NULL;
        }
    }

    /* free records cache */
    if (g_pwrMonStats.records != NULL)
    {
        free(g_pwrMonStats.records);
    }

    memset(&g_pwrMonStats, 0, sizeof(g_pwrMonStats));

    pwrMonStats_unlock();
}

static BAS_Timer start_timer_pwrMon(BAS_EventLoop loop)
{
    BAS_LOG_MSG(("Start Power Mon Timer\n"));
    return BAS_EventLoop_StartTimer(loop, onPwrMonTimer,
                 TIMER_PWR_MON_TIMEOUT_S * 1000, g_pwrMonIntvl * 1000, NULL);
}

static void stop_timer_pwrMon(BAS_EventLoop loop)
{
    BAS_LOG_MSG(("Stop Power Mon Timer\n"));
    BAS_EventLoop_StopTimer(loop, _timer_pwrMon);
    _timer_pwrMon = NULL;
}

/* Get power mon configurations from profile */
static int get_pwrMonCfg(uint32_t *interval)
{
    BAS_ObjectHandle objPwrCfg = NULL;
    int ret = 0;

    objPwrCfg = get_pwrCfgObj();
    if (objPwrCfg == NULL)
    {
        BAS_LOG_ERROR(("getCfgObj failed!\n"));
        return -1;
    }

    if (!BAS_Object_GetUint32(objPwrCfg, "pwrMonIntervalSec", interval))  /* optional */
    {
        BAS_LOG_WARNING(("Get pwrMonIntervalSec failed! Use default\n"));
        *interval = TIMER_PWR_MON_REPEAT_DEFAULT_S;
    }

    BAS_Object_Destroy(objPwrCfg);

    return ret;
}

void pwr_mon_start(BAS_EventLoop loop)
{
    uint32_t interval;

    if (g_isPwrMonStarted)
        return;

    if (get_pwrMonCfg(&interval) == 0)
    {
        if ((interval >= TIMER_PWR_MON_REPEAT_MIN_S) && (interval <= TIMER_PWR_MON_REPEAT_MAX_S))
        {
            g_pwrMonIntvl = interval;
        }
        else
        {
            BAS_LOG_ERROR(("pwrMonIntervalSec(%d) out of range(%d - %d)! Use default\n",
                interval, TIMER_PWR_MON_REPEAT_MIN_S, TIMER_PWR_MON_REPEAT_MAX_S));
        }
    }
    else
    {
        BAS_LOG_ERROR(("get_pwrMonCfg failed! Use default\n"));
    }

    BAS_LOG_MSG(("pwrMonIntervalSec=%d\n", g_pwrMonIntvl));

    alloc_pwrStatsCache();

    if (_timer_pwrMon == NULL)
    {
        _timer_pwrMon = start_timer_pwrMon(loop);
    }

    g_isPwrMonStarted = true;
}

void pwr_mon_stop(BAS_EventLoop loop)
{
    if (!g_isPwrMonStarted)
        return;

    if (_timer_pwrMon)
    {
        stop_timer_pwrMon(loop);
    }

    free_pwrStatsCache();

    g_isPwrMonStarted = false;
}

void pwr_mon_update(BAS_EventLoop loop)
{
    pwr_mon_stop(loop);
    pwr_mon_start(loop);
}

void pwr_hist_sched_start(void)
{
    BAS_ObjectHandle objPwrCfg = NULL;
    BAS_ObjectHandle objSchedCfg = NULL;
    BAS_ObjectHandle objPwrHist = NULL;
    char *strSched = NULL;

    if (g_pwrHistsched != NULL)
        return;

    objPwrCfg = get_pwrCfgObj();
    if (objPwrCfg == NULL)
    {
        BAS_LOG_ERROR(("getCfgObj failed!\n"));
        return;
    }

    strSched = BAS_Object_GetString(objPwrCfg, "historySchedule");
    if (!strSched)
    {
        BAS_LOG_ERROR(("Get historySchedule failed!\n"));
        goto exit;
    }

    objSchedCfg = BAS_Object_Create();
    objPwrHist = BAS_Object_AddObject(objSchedCfg, PWR_TEL_HIST_NAME);
    BAS_Object_AddString(objPwrHist, "include", "");
    BAS_Object_AddString(objPwrHist, "exclude", "");
    BAS_Object_AddString(objPwrHist, "source", "scheduler");
    BAS_Object_AddString(objPwrHist, "schedule", strSched);

    g_pwrHistsched = BAS_Telemetry_AddSchedule(g_client, objSchedCfg);
    BAS_Object_Destroy(objSchedCfg);

exit:
    BAS_Object_Destroy(objPwrCfg);
}

void pwr_hist_sched_stop(void)
{
    if (g_pwrHistsched == NULL)
        return;

    BAS_Telemetry_RemoveSchedule(g_client, g_pwrHistsched);
    g_pwrHistsched = NULL;
}

void pwr_hist_sched_update(void)
{
    pwr_hist_sched_stop();
    pwr_hist_sched_start();
}

void bas_pwr_init(void)
{
    if (g_pwrMonStatsMutex == NULL)
    {
        g_pwrMonStatsMutex = BAS_Mutex_Create();
    }

#ifdef BRCM_WLAN
    wl_init();
#endif // BRCM_WLAN
}

void bas_pwr_unInit(void)
{
    if (g_pwrMonStatsMutex != NULL)
    {
        BAS_Mutex_Destroy(g_pwrMonStatsMutex);
        g_pwrMonStatsMutex = NULL;
    }
}

