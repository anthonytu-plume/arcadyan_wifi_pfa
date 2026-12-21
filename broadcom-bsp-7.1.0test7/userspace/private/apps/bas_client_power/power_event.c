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
#include "power_event.h"
#include "power_telemetry.h"


/* Power Events */
#define PWR_EVT_CHANGE     "powerChange"

#define TIMER_PWR_EVT_TIMEOUT_S  (TIMER_PWR_MON_TIMEOUT_S + 8)
#define TIMER_PWR_EVT_REPEAT_DEFAULT_S   600
#define TIMER_PWR_EVT_REPEAT_MAX_S       3600


typedef struct avgPwrStats
{
    /* in past, this struct has some other members. now, only one member is left,
    * but suggest to keep this struct wrapper for future extension.
    */
    pwrStats_t ps;
} avgPwrStats_t;


static BAS_Timer _timer_pwrEvt = NULL;
static uint32_t g_pwrEvtIntvl = TIMER_PWR_EVT_REPEAT_DEFAULT_S;
static double g_pwrChgThresh = 0.0;    /* power change threshold (W) */
static avgPwrStats_t g_avgPwrStats[2]; /* for current/last, round write */


extern uint16_t g_ifNum;
extern BAS_ClientHandle g_client;
extern BAS_ServiceHandle g_service;
extern pwrMonStats_t g_pwrMonStats;
extern uint32_t g_pwrMonIntvl;


/* Get power change configurations from profile */
static int get_pwrChgCfg(bool *enabled, double *thresh, uint32_t *interval)
{
    BAS_ObjectHandle objPwrCfg = NULL;
    int ret = 0;

    objPwrCfg = get_pwrCfgObj();
    if (objPwrCfg == NULL)
    {
        BAS_LOG_ERROR(("getCfgObj failed!\n"));
        return -1;
    }

    if (!BAS_Object_GetBool(objPwrCfg, "changeEnabled", enabled))
    {
        BAS_LOG_ERROR(("Get changeEnabled failed!\n"));
        ret = -1;
        goto exit;
    }

    if (!BAS_Object_GetDouble(objPwrCfg, "changeThreshWatt", thresh))
    {
        BAS_LOG_ERROR(("Get changeThreshWatt failed!\n"));
        ret = -1;
        goto exit;
    }

    if (!BAS_Object_GetUint32(objPwrCfg, "eventIntervalSec", interval)) /* optional */
    {
        BAS_LOG_WARNING(("Get eventInterval failed! Use default\n"));
        *interval = TIMER_PWR_EVT_REPEAT_DEFAULT_S;
    }

exit:
    BAS_Object_Destroy(objPwrCfg);

return ret;
}

static bool relocate_ifStats(const char *ifName, uint16_t ifNum, ifStats_t *ifStats, int *pos)
{
    int i;
    bool found = false;

    for (i = *pos; i < ifNum; i++)
    {
        if (IS_EMPTY_IFSTATS(ifStats[i]))
            continue;

        if (!strncmp(ifName, ifStats[i].name, IF_NAMESIZE - 1))
        {
            BAS_LOG_TRACE(("Relocate ifStats success! %s, new pos=%d\n", ifName, i));
            found = true;
            *pos = i;
            break;
        }
    }

    return found;
}

/* Check ifStats detailed changes on a pair of matching interfaces */
static void check_ifStats(BAS_ArrayHandle arrReason, uint16_t *reasonNum, 
                                   ifStats_t *lastIfs, ifStats_t *currIfs)
{
    char reason[256] = {0};

    /* powerSavingMode */
    if (lastIfs->pwrSav != currIfs->pwrSav)
    {
        snprintf(reason, sizeof(reason), "%s powerSavingMode Change (%s%s to %s)",
            currIfs->name, pwrSavType_str(currIfs->ift),
            pwrSavMode_str(lastIfs->pwrSav), pwrSavMode_str(currIfs->pwrSav));
        BAS_Array_AddString(arrReason, reason);
        (*reasonNum)++;
    }

    /* up/down */
    if (lastIfs->status != currIfs->status)
    {
        snprintf(reason, sizeof(reason), "%s %s",
            currIfs->name, ifStatus_str(currIfs->status));
        BAS_Array_AddString(arrReason, reason);
        (*reasonNum)++;
        return; /* skip other check */
    }

    /* rxLineRate */
    if ((lastIfs->rxLineRate != 0) && (currIfs->rxLineRate != 0) &&
        (lastIfs->rxLineRate != currIfs->rxLineRate))
    {
        snprintf(reason, sizeof(reason), "%s rxLineRate Change (%uMbps to %uMbps)",
            currIfs->name, lastIfs->rxLineRate, currIfs->rxLineRate);
        BAS_Array_AddString(arrReason, reason);
        (*reasonNum)++;
    }

    /* txLineRate */
    if ((lastIfs->txLineRate != 0) && (currIfs->txLineRate != 0) &&
        (lastIfs->txLineRate != currIfs->txLineRate))
    {
        snprintf(reason, sizeof(reason), "%s txLineRate Change (%uMbps to %uMbps)",
            currIfs->name, lastIfs->txLineRate, currIfs->txLineRate);
        BAS_Array_AddString(arrReason, reason);
        (*reasonNum)++;
    }

    /* real-time rxRate */
    if (((currIfs->ift != IFT_WL) && (fabs(lastIfs->rxRate - currIfs->rxRate) > 100)) ||
        ((currIfs->ift == IFT_WL) && ((lastIfs->rxRate > 0.2) || (currIfs->rxRate > 0.2)) &&
        ((fabs(lastIfs->rxRate - currIfs->rxRate) > 10) ||
         (fabs(SAFE_LOG10(lastIfs->rxRate) - SAFE_LOG10(currIfs->rxRate)) > 0.5))))
    {
        snprintf(reason, sizeof(reason), "%s Traffic rxRate %s (%.2fMbps to %.2fMbps)",
            currIfs->name, (lastIfs->rxRate > currIfs->rxRate) ? "Decrease" : "Increase",
            lastIfs->rxRate, currIfs->rxRate);
        BAS_Array_AddString(arrReason, reason);
        (*reasonNum)++;
    }

    /* real-time txRate */
    if (((currIfs->ift != IFT_WL) && (fabs(lastIfs->txRate - currIfs->txRate) > 100)) ||
        ((currIfs->ift == IFT_WL) && ((lastIfs->txRate > 0.2) || (currIfs->txRate > 0.2)) &&
        ((fabs(lastIfs->txRate - currIfs->txRate) > 10) ||
         (fabs(SAFE_LOG10(lastIfs->txRate) - SAFE_LOG10(currIfs->txRate)) > 0.5))))
    {
        snprintf(reason, sizeof(reason), "%s Traffic txRate %s (%.2fMbps to %.2fMbps)",
            currIfs->name, (lastIfs->txRate > currIfs->txRate) ? "Decrease" : "Increase",
            lastIfs->txRate, currIfs->txRate);
        BAS_Array_AddString(arrReason, reason);
        (*reasonNum)++;
    }

#ifdef BRCM_WLAN
    /* wifi private */
    if (currIfs->ift == IFT_WL)
    {
        /* radio bandwidth */
        if (lastIfs->pri.wl.bandwidth != currIfs->pri.wl.bandwidth)
        {
            snprintf(reason, sizeof(reason), "%s Bandwidth Change (%uMHz to %uMHz)",
                currIfs->name, lastIfs->pri.wl.bandwidth, currIfs->pri.wl.bandwidth);
            BAS_Array_AddString(arrReason, reason);
            (*reasonNum)++;
        }

        /* radio tx/rx chains */
        if ((lastIfs->pri.wl.txChains != currIfs->pri.wl.txChains) ||
            (lastIfs->pri.wl.rxChains != currIfs->pri.wl.rxChains))
        {
            snprintf(reason, sizeof(reason), "%s tx/rx Chains Change (%d X %d to %d X %d)",
                currIfs->name, lastIfs->pri.wl.txChains, lastIfs->pri.wl.rxChains,
                currIfs->pri.wl.txChains, currIfs->pri.wl.rxChains);
            BAS_Array_AddString(arrReason, reason);
            (*reasonNum)++;
        }
    }
#endif // BRCM_WLAN
}

static int fill_pwrChgReasons(BAS_ArrayHandle arrReason, pwrStats_t *last, pwrStats_t *curr)
{
    char reason[256] = {0};
    uint16_t reasonNum = 0;
    int i, j;

    /* check powerSavingState */
    if (last->state != curr->state)
    {
        snprintf(reason, sizeof(reason), "Power Saving State Change (%s to %s)",
            pwrSavState_str(last->state), pwrSavState_str(curr->state));
        BAS_Array_AddString(arrReason, reason);
        reasonNum++;
    }

    /* check coreDvfsMode */
    if (last->dvfs != curr->dvfs)
    {
        snprintf(reason, sizeof(reason), "Core DVFS Mode Change (%s to %s)",
            coreDvfsMode_str(last->dvfs), coreDvfsMode_str(curr->dvfs));
        BAS_Array_AddString(arrReason, reason);
        reasonNum++;
    }

    /* check CPU load */
    if (fabs(last->cpuTotalUsage - curr->cpuTotalUsage) > 5.0)
    {
        snprintf(reason, sizeof(reason), "CPU Load %s (%.1f%% to %.1f%%)",
            (last->cpuTotalUsage > curr->cpuTotalUsage) ? "Decrease" : "Increase",
             last->cpuTotalUsage, curr->cpuTotalUsage);
        BAS_Array_AddString(arrReason, reason);
        reasonNum++;
    }

    /* check interface stats */
    i = j = 0;
    while ((i < last->ifNum) || (j < curr->ifNum))
    {
        ifStats_t *lastIfs, *currIfs;
        bool lastValid, currValid;
        int chkPos;

        /* skip empty slots to point to valid (non-empty) nodes */
        while ((i < last->ifNum) && IS_EMPTY_IFSTATS(last->ifStats[i])) i++;
        while ((j < curr->ifNum) && IS_EMPTY_IFSTATS(curr->ifStats[j])) j++;

        lastValid = (i < last->ifNum);
        currValid = (j < curr->ifNum);

        /* both lists exhausted */
        if (!lastValid && !currValid)
        {
            break;
        }

        /* only curr list has remaining interfaces */
        else if (!lastValid && currValid)
        {
            /* check if this interface is truly new or just reordered.
             * only report as "Installed" if it doesn't exist in the last list.
             */
            chkPos = 0;
            if (!relocate_ifStats(curr->ifStats[j].name, last->ifNum, last->ifStats, &chkPos))
            {
                /* new interface is installed/appended */
                snprintf(reason, sizeof(reason), "%s Installed", curr->ifStats[j].name);
                BAS_Array_AddString(arrReason, reason);
                reasonNum++;
            }

            /* if interface exists in last, it was already processed earlier, just skip it */
            j++;
            continue;
        }
        /* only last list has remaining interfaces */
        else if (lastValid && !currValid)
        {
            /* check if this interface is truly removed or just reordered.
             * only report as "Removed" if it doesn't exist in the current list.
             */
            chkPos = 0;
            if (!relocate_ifStats(last->ifStats[i].name, curr->ifNum, curr->ifStats, &chkPos))
            {
                /* old interface is removed */
                snprintf(reason, sizeof(reason), "%s Removed", last->ifStats[i].name);
                BAS_Array_AddString(arrReason, reason);
                reasonNum++;
            }

            /* if interface exists in curr, it was already processed earlier, just skip it */
            i++;
            continue;
        }
        /* both lists have remaining interfaces, check if names match */
        else if (strncmp(last->ifStats[i].name, curr->ifStats[j].name, IF_NAMESIZE - 1))
        {
            int pos, pos2;

            pos = pos2 = j;
            BAS_LOG_TRACE(("Interface map changed(i=%d, j=%d, last=%s, curr=%s)!\n",
                i, j, last->ifStats[i].name, curr->ifStats[j].name));
            if (relocate_ifStats(last->ifStats[i].name, curr->ifNum, curr->ifStats, &pos))
            {
                j = pos;

                /* check if interfaces between pos2 and pos are truly new or just reordered.
                 * only report as "Installed" if they don't exist in the last list.
                 * if reordered, perform other checks on them here.
                 */
                while (pos2 < pos)
                {
                    chkPos = 0;
                    if (!relocate_ifStats(curr->ifStats[pos2].name, last->ifNum, last->ifStats, &chkPos))
                    {
                        /* new interface is installed/inserted */
                        snprintf(reason, sizeof(reason), "%s Installed", curr->ifStats[pos2].name);
                        BAS_Array_AddString(arrReason, reason);
                        reasonNum++;
                    }
                    else
                    {
                        /* interface exists but reordered, perform checks on it */
                        check_ifStats(arrReason, &reasonNum, &last->ifStats[chkPos], &curr->ifStats[pos2]);
                    }
                    pos2++;
                }
            }
            else
            {
                /* check if the interface is truly removed or just reordered.
                 * only report as "Removed" if it doesn't exist in the current list at all.
                 */
                chkPos = 0;
                if (!relocate_ifStats(last->ifStats[i].name, curr->ifNum, curr->ifStats, &chkPos))
                {
                    /* old interface is removed */
                    snprintf(reason, sizeof(reason), "%s Removed", last->ifStats[i].name);
                    BAS_Array_AddString(arrReason, reason);
                    reasonNum++;
                    i++;
                    continue;
                }
                else
                {
                    /* interface exists in curr but appeared earlier (chkPos < original j).
                     * it was already processed in the scan loop above, just skip it.
                     */
                    i++;
                    continue;
                }
            }
        }

        /* the last/curr ifStats should be for a same interface now, double check */
        if (strncmp(last->ifStats[i].name, curr->ifStats[j].name, IF_NAMESIZE - 1))
        {
            BAS_LOG_ERROR(("Interface mismatch(i=%d, j=%d, last=%s, curr=%s)!\n",
                i, j, last->ifStats[i].name, curr->ifStats[j].name));
            goto exit;
        }

        lastIfs = &last->ifStats[i];
        currIfs = &curr->ifStats[j];

        /* perform detailed checks on this matching interface pair */
        check_ifStats(arrReason, &reasonNum, lastIfs, currIfs);

        i++;
        j++;
    }

exit:
    if (reasonNum == 0)
    {
        BAS_Array_AddString(arrReason, "unknown");
    }

    return reasonNum;
}

/* If some system states (e.g. enumState) changed, the 'average' power/status may not 
** yet have reached a stable state during a event monitor cycle, need to postpone the 
** event check to the next cycle.
*/
static bool need_postpone(pwrStats_t *last, pwrStats_t *curr)
{
    int i, j;

    /* check powerSavingState */
    if (last->state != curr->state)
    {
        BAS_LOG_TRACE(("Power Saving State Change (%s to %s)\n",
            pwrSavState_str(last->state), pwrSavState_str(curr->state)));
        return true;
    }

    /* check coreDvfsMode */
    if (last->dvfs != curr->dvfs)
    {
        BAS_LOG_TRACE(("Core DVFS Mode Change (%s to %s)\n",
            coreDvfsMode_str(last->dvfs), coreDvfsMode_str(curr->dvfs)));
        return true;
    }

    /* check interface stats */
    i = j = 0;
    while ((i < last->ifNum) && (j < curr->ifNum))
    {
        ifStats_t *lastIfs, *currIfs;

        if (IS_EMPTY_IFSTATS(last->ifStats[i]) && IS_EMPTY_IFSTATS(curr->ifStats[j]))
            break;

        /* interface map changed (unlikely) */
        if (strncmp(last->ifStats[i].name, curr->ifStats[j].name, IF_NAMESIZE - 1))
        {
            BAS_LOG_TRACE(("Interface map changed(i=%d, j=%d, last=%s, curr=%s)!\n",
                i, j, last->ifStats[i].name, curr->ifStats[j].name));
            return true;
        }

        /* the last/curr ifStats should be for a same interface now */
        lastIfs = &last->ifStats[i];
        currIfs = &curr->ifStats[j];

        /* powerSavingMode */
        if (lastIfs->pwrSav != currIfs->pwrSav)
        {
            BAS_LOG_TRACE(("%s powerSavingMode Change (%s%s to %s)\n",
                currIfs->name, pwrSavType_str(currIfs->ift),
                pwrSavMode_str(lastIfs->pwrSav), pwrSavMode_str(currIfs->pwrSav)));
            return true;
        }

        /* up/down */
        if (lastIfs->status != currIfs->status)
        {
            BAS_LOG_TRACE(("%s %s\n", currIfs->name, ifStatus_str(currIfs->status)));
            return true;
        }

        /* rxLineRate */
        if (lastIfs->rxLineRate != currIfs->rxLineRate)
        {
            BAS_LOG_TRACE(("%s rxLineRate Change (%uMbps to %uMbps)\n",
                currIfs->name, lastIfs->rxLineRate, currIfs->rxLineRate));
            return true;
        }

        /* txLineRate */
        if (lastIfs->txLineRate != currIfs->txLineRate)
        {
            BAS_LOG_TRACE(("%s txLineRate Change (%uMbps to %uMbps)\n",
                currIfs->name, lastIfs->txLineRate, currIfs->txLineRate));
            return true;
        }

#ifdef BRCM_WLAN
        /* wifi private */
        if (currIfs->ift == IFT_WL)
        {
            /* radio bandwidth */
            if (lastIfs->pri.wl.bandwidth != currIfs->pri.wl.bandwidth)
            {
                BAS_LOG_TRACE(("%s Bandwidth Change (%uMHz to %uMHz)\n",
                    currIfs->name, lastIfs->pri.wl.bandwidth, currIfs->pri.wl.bandwidth));
                return true;
            }

            /* radio tx/rx chains */
            if ((lastIfs->pri.wl.txChains != currIfs->pri.wl.txChains) ||
                (lastIfs->pri.wl.rxChains != currIfs->pri.wl.rxChains))
            {
                BAS_LOG_TRACE(("%s tx/rx Chains Change (%d X %d to %d X %d)\n",
                    currIfs->name, lastIfs->pri.wl.txChains, lastIfs->pri.wl.rxChains,
                    currIfs->pri.wl.txChains, currIfs->pri.wl.rxChains));
                return true;
            }
        }
#endif // BRCM_WLAN

    i++;
    j++;
    }

    return false;
}

static void avg_ifRate(pwrStats_t *pFt, pwrStats_t *curr)
{
    pwrStats_t *last = NULL;
    pwrStats_t *pEl = NULL; /* the end of the last cycle */
    int i, j;

    /* if there is only one event cycle records (i.e. the first cycle), use the first/end of the curr
    ** cycle for the calculation. otherwise, use the end of the last/curr cycles, even the last cycle
    ** is skipped in postpone case.
    */

    pEl = pFt;
    DEC_PWR_STATS_PTR(pEl);

    if (pEl->uptime == 0) /* the first cycle */
        last = pFt;
    else
        last = pEl;

    if (curr->uptime <= last->uptime)
    {
        BAS_LOG_WARNING(("%s: Exception! uptime: last=%"PRIu64 ", curr=%"PRIu64"\n",
            __FUNCTION__, last->uptime, curr->uptime));
        return;
    }

    i = j = 0;
    while ((i < last->ifNum) && (j < curr->ifNum))
    {
        if (IS_EMPTY_IFSTATS(last->ifStats[i]) || IS_EMPTY_IFSTATS(curr->ifStats[j]))
        {
            break;
        }

        /* interface map changed (unlikely) */
        if (strncmp(last->ifStats[i].name, curr->ifStats[j].name, IF_NAMESIZE - 1))
        {
            int pos = j;

            BAS_LOG_TRACE(("Interface map changed(i=%d, j=%d, last=%s, curr=%s)!\n",
                i, j, last->ifStats[i].name, curr->ifStats[j].name));
            if (relocate_ifStats(last->ifStats[i].name, curr->ifNum, curr->ifStats, &pos))
            {
                j = pos;
            }
            else
            {
                /* old interface is removed, skip it */
                i++;
                continue;
            }
        }

        /* the last/curr ifStats should be for a same interface now, double check */
        if (strncmp(last->ifStats[i].name, curr->ifStats[j].name, IF_NAMESIZE - 1))
        {
            BAS_LOG_ERROR(("Interface mismatch(i=%d, j=%d, last=%s, curr=%s)!\n",
                i, j, last->ifStats[i].name, curr->ifStats[j].name));
            return;
        }

        curr->ifStats[j].rxRate =
            SAFE_DIV((curr->ifStats[j].rxBytes - last->ifStats[i].rxBytes) * 8,
            (curr->uptime - last->uptime) * 1000.0);
        curr->ifStats[j].txRate =
            SAFE_DIV((curr->ifStats[j].txBytes - last->ifStats[i].txBytes) * 8,
            (curr->uptime - last->uptime) * 1000.0);

        i++;
        j++;
    }
}

static void clean_avgPwrStats(avgPwrStats_t *aps)
{
    ifStats_t *ifStats;

    /* save inner mem pointer */
    ifStats = aps->ps.ifStats;

    /* clean inner mem */
    memset(ifStats, 0, g_ifNum * sizeof(ifStats_t));

    /* clean outer mem */
    memset(aps, 0, sizeof(avgPwrStats_t));

    /* restore inner mem pointer */
    aps->ps.ifStats = ifStats;
}

static void onPwrEvtTimer(BAS_Timer timer)
{
    BAS_MessageHandle message  = NULL;
    BAS_ObjectHandle info      = NULL;
    BAS_ArrayHandle arrReason  = NULL;

    static avgPwrStats_t *last = &g_avgPwrStats[0];
    static avgPwrStats_t *curr = &g_avgPwrStats[1];
    static bool allow_postpone = true;
    static pwrStats_t *pLt = NULL; /* last/latest */

    avgPwrStats_t *tmpAps;
    pwrStats_t *pRd = NULL;
    pwrStats_t *pFt = NULL; /* first */
    float diff = 0.0f;
    int cnt = 0;

    UNUSED(timer);

    pwrMonStats_lock();

    pRd = g_pwrMonStats.pRd_evt;

    /* the first round */
    if (pRd == NULL)
    {
        INIT_PWR_STATS_PTR(pRd);
        pLt = pRd;
    }

    pFt = pRd;
    do
    {
        /* no any records yet */
        if ((pRd == NULL) || (pRd->uptime == 0))
            break;

        /* if need postpone, skip/drop all pwrStats records during in this round,
        **  postpone the check to the next round until it becomes false.
        */
        if (need_postpone(pLt, pRd))
        {
            BAS_LOG_TRACE(("Postpone event check: %s. system states changed\n",
                PWR_EVT_POWER_CHANGE));
            pLt = g_pwrMonStats.pRd_evt = g_pwrMonStats.pWr; /* skip all other left records */
            DEC_PWR_STATS_PTR(pLt);
            pwrMonStats_unlock();
            clean_avgPwrStats(curr); /* clean curr for the next round */
            return;
        }

        curr->ps.power += pRd->power;
        curr->ps.cpuTotalUsage += pRd->cpuTotalUsage;

        pLt = pRd;
        cnt++;
        INC_PWR_STATS_PTR(pRd);
    } while ((pRd != g_pwrMonStats.pWr));

    g_pwrMonStats.pRd_evt = pRd;

    curr->ps.power = SAFE_DIV(curr->ps.power, cnt);
    curr->ps.cpuTotalUsage = SAFE_DIV(curr->ps.cpuTotalUsage, cnt);

    /* save the latest absolute ifStats (rxBytes, txBytes, etc) to average */
    curr->ps.uptime = pLt->uptime;
    curr->ps.state = pLt->state; /* use the latest enough, because of need_postpone() */
    curr->ps.dvfs = pLt->dvfs; /* use the latest enough, because of need_postpone() */
    curr->ps.ifNum = g_ifNum;
    (void)memcpy_s(curr->ps.ifStats, g_ifNum * sizeof(ifStats_t), 
                   pLt->ifStats,     g_ifNum * sizeof(ifStats_t));

    /* update and average ifRate.
    ** here use pFt rather than last->ps for calculation, because last->ps will not be updated
    ** in postpone case, and it may result in average ifRate (during multiple cycles) lower.
    */
    avg_ifRate(pFt, &curr->ps);

    pwrMonStats_unlock();

    BAS_LOG_TRACE2(("%s: uptime: last=%"PRIu64 ", curr=%"PRIu64"\n",
        __FUNCTION__, last->ps.uptime, curr->ps.uptime));

    if (last->ps.uptime == 0) /* the first round */
        goto exit;

    diff = curr->ps.power - last->ps.power;
    BAS_LOG_TRACE2(("%s: Check power. last=%f, curr=%f, diff=%f\n",
        __FUNCTION__, last->ps.power, curr->ps.power, diff));

    if (fabsf(diff) > g_pwrChgThresh)
    {
        info = BAS_Object_Create();
        BAS_Object_AddDouble(info, "powerDiffWatt", precisionLimit(diff, 3));
        BAS_Object_AddDouble(info, "powerWatt", precisionLimit(curr->ps.power, 3));
        arrReason = BAS_Object_AddArray(info, "reason");
        if (arrReason != NULL)
        {
            int reasonNum;

            reasonNum = fill_pwrChgReasons(arrReason, &last->ps, &curr->ps);
            if (allow_postpone && (reasonNum == 0))
            {
                /* maybe, the 'average' power/status still has not yet reached a stable state,
                ** postpone the decision to the next round 
                */
                BAS_LOG_TRACE(("Postpone event: %s. power diff=%f, no reason\n",
                    PWR_EVT_POWER_CHANGE, diff));
                BAS_Object_Destroy(info);
                clean_avgPwrStats(curr); /* clean curr for the next round */
                allow_postpone = false;  /* only allow postpone one time */
                return;
            }
        }
        else
        {
            BAS_LOG_ERROR(("Unable to add arrReason\n"));
        }

        message = BAS_Message_Create();
        BAS_Message_SetVersion(message, PWR_EVT_VERSION);
        BAS_Message_SetName(message, PWR_EVT_POWER_CHANGE);
        BAS_Message_SetData(message, info);

        if (BAS_Log_GetLevel() <= Bas_DebugTraceLevel1) /* BAS_LOG_TRACE */
        {
            char *strMsg = BAS_Message_DumpOutput(message);
            BAS_LOG_TRACE(("Send event: %s. Message: %s\n", PWR_EVT_POWER_CHANGE, strMsg));
            FRE(strMsg);
        }

        BAS_Service_SendEvent(g_client, g_service, message);
    }

exit:

    allow_postpone = true;

    /* swap */
    tmpAps = last;
    last = curr;
    curr = tmpAps;

    clean_avgPwrStats(curr); /* clean curr for the next round */
}

static BAS_Timer start_timer_pwrEvt(BAS_EventLoop loop)
{
    int i;

    /* alloc mem for avg ifStats */
    BAS_LOG_MSG(("Alloc mem for avg PwrStats\n"));
    for (i = 0; i < ARRAY_SIZE(g_avgPwrStats); i++)
    {
        if (g_avgPwrStats[i].ps.ifStats)
        {
            BAS_LOG_WARNING(("Double alloc?\n"));
            continue;
        }
    
        g_avgPwrStats[i].ps.ifStats = (ifStats_t*)calloc(g_ifNum, sizeof(ifStats_t));
    }

    BAS_LOG_MSG(("Start Power Event Timer\n"));
    return BAS_EventLoop_StartTimer(loop, onPwrEvtTimer,
                 TIMER_PWR_EVT_TIMEOUT_S * 1000, g_pwrEvtIntvl * 1000, NULL);
}

static void stop_timer_pwrEvt(BAS_EventLoop loop)
{
    int i;

    BAS_LOG_MSG(("Stop Power Event Timer\n"));
    BAS_EventLoop_StopTimer(loop, _timer_pwrEvt);
    _timer_pwrEvt = NULL;

    pwrMonStats_lock();
    /* free mem for avg ifStats */
    BAS_LOG_MSG(("Free mem for avg PwrStats\n"));
    for (i = 0; i < ARRAY_SIZE(g_avgPwrStats); i++)
    {
        FRE(g_avgPwrStats[i].ps.ifStats);
    }
    pwrMonStats_unlock();
}

void pwr_evtProc_start(BAS_EventLoop loop)
{
    bool isEnabled = false;
    uint32_t interval;

    if (_timer_pwrEvt)
        return;

    if (get_pwrChgCfg(&isEnabled, &g_pwrChgThresh, &interval))
    {
        BAS_LOG_ERROR(("get_pwrChgCfg failed! Won't start event timer\n"));
        return;
    }

    if ((interval >= g_pwrMonIntvl) && (interval <= TIMER_PWR_EVT_REPEAT_MAX_S))
    {
        g_pwrEvtIntvl = interval;
    }
    else
    {
        BAS_LOG_ERROR(("eventIntervalSec(%d) out of range(%d - %d)! Use default\n",
            interval, g_pwrMonIntvl, TIMER_PWR_EVT_REPEAT_MAX_S));
    }

    BAS_LOG_MSG(("changeEnabled=%d, eventIntervalSec=%d, changeThreshWatt=%.2f\n",
        isEnabled, g_pwrEvtIntvl, g_pwrChgThresh));

    if (isEnabled)
    {
        _timer_pwrEvt = start_timer_pwrEvt(loop);
    }
}

void pwr_evtProc_stop(BAS_EventLoop loop)
{
    if (_timer_pwrEvt)
    {
        stop_timer_pwrEvt(loop);
    }
}

void pwr_evtProc_update(BAS_EventLoop loop)
{
    pwr_evtProc_stop(loop);
    pwr_evtProc_start(loop);
}

