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


#include <unistd.h>

#include "bas_power.h"
#include "bas_cpu.h"
#include "bas_network.h"
#include "power_telemetry.h"


/* File flag whether the deepsleep time is reported */
#define FFLAG_DS_TIME_REPORTED "/tmp/.bas_pwr_ds_time_reported"


typedef enum
{
    TEL_SRC_UNSPECIFIED = 0,
    TEL_SRC_SCHEDULER, /* telemetry is from bas core scheduler */
} telSource_t;


typedef enum
{
    TEL_DS_STATUS = 0,
    TEL_DS_HIST
} telDataSets_t;


/* Telemetry private params */
typedef struct telPrivParams
{
    telDataSets_t dataset;
    telSource_t src;
    uint16_t version;
    char *help;
} telPrivParams_t;


extern uint16_t g_ifNum;
extern pwrMonStats_t g_pwrMonStats;
extern uint32_t g_pwrMonIntvl;


static bool is_dsTimeReported(void)
{
    if (access(FFLAG_DS_TIME_REPORTED, F_OK) == 0)
    {
        /* exist */
        return true;
    }
    return false;
}

static void mark_dsTimeReported(void)
{
    FILE* fp = NULL;

    fp = fopen(FFLAG_DS_TIME_REPORTED, "w");
    if (fp)
    {
        fwrite("YES\n", 1, 4, fp);
        fclose(fp);
    } 
    else 
    {
        BAS_LOG_ERROR(("Open file(%s) failed! %s\n", FFLAG_DS_TIME_REPORTED, strerror(errno)));
    }
}

static int tel_get_status(BAS_ObjectHandle root, char* filter, const telPrivParams_t *privParams)
{
    static uint64_t cpuTime = 0, idleTime = 0;
    int  rc = 0;
    BAS_ObjectHandle objCpuLoad = NULL;
    BAS_ArrayHandle  arrayIf    = NULL;
    BAS_ObjectHandle objItem    = NULL;
    ifStats_t *ifStats = NULL;
    char tmpStr[32] = {0};
    int i = 0;

    BAS_Object_AddString(root, "powerSavingState", pwrSavState_str(get_pwrState()));
    BAS_Object_AddString(root, "coreDvfsMode", coreDvfsMode_str(get_coreDvfsMode()));
    BAS_Object_AddDouble(root, "powerWatt", precisionLimit(get_power(), 3));
    BAS_Object_AddDouble(root, "currentAmp", precisionLimit(get_current(), 3));
    BAS_Object_AddDouble(root, "voltageVolt", precisionLimit(get_voltage(), 3));

    objCpuLoad = BAS_Object_AddObject(root, "cpuLoadPercent");
    BAS_CHECK_PTR_ERROR_GOTO("Unable to add object", objCpuLoad, rc, -1, skipCpuLoad);
    BAS_Object_AddDouble(objCpuLoad, "total", precisionLimit(get_cpuTotalUsage(&cpuTime, &idleTime), 1));

skipCpuLoad:

    BAS_Object_AddDouble(root, "cpuTempCelsuis", precisionLimit(get_cpuTemp(), 1));

    arrayIf = BAS_Object_AddArray(root, "interface" );
    BAS_CHECK_PTR_ERROR_GOTO("Unable to add array", arrayIf, rc, -1, skipInterface);

    /* for good performance, here use 'g_ifNum' instead of bas_get_ifNum() */
    ifStats = (ifStats_t*)calloc(g_ifNum, sizeof(ifStats_t));
    BAS_CHECK_PTR_ERROR_GOTO("Unable to alloc mem", arrayIf, rc, -1, skipInterface);

    rc = bas_get_ifStats(ifStats, g_ifNum);
    BAS_CHECK_ERROR_GOTO("Unable to get ifNum", rc, errorInterface);

    for (i = 0; i < g_ifNum; i++)
    {
        BAS_ArrayHandle  arrPwrSav = NULL;

        if (IS_EMPTY_IFSTATS(ifStats[i]))
            continue;
    
        objItem = BAS_Array_AddObject(arrayIf);
        CHECK_PTR_ERROR_CONTINUE("Unable to alloc mem", objItem);

        BAS_Object_AddString(objItem, "name", ifStats[i].name);
        BAS_Object_AddString(objItem, "status", ifStatus_str(ifStats[i].status));

        arrPwrSav = BAS_Object_AddArray(objItem, "powerSavingMode");
        CHECK_PTR_ERROR_CONTINUE("Unable to alloc mem", arrPwrSav);

        /* report only one mode for now, can add more if needed in future */
        tmpStr[0] = '\0';
        snprintf(tmpStr, sizeof(tmpStr), "%s%s", 
            pwrSavType_str(ifStats[i].ift), pwrSavMode_str(ifStats[i].pwrSav));
        BAS_Array_AddString(arrPwrSav, tmpStr);

        if (ifStats[i].status != IFS_UP)
            continue;

        BAS_Object_AddUint64(objItem, "rxLineRateMbps", ifStats[i].rxLineRate);
        BAS_Object_AddUint64(objItem, "txLineRateMbps", ifStats[i].txLineRate);
        BAS_Object_AddUint64(objItem, "rxBytes", ifStats[i].rxBytes);
        BAS_Object_AddUint64(objItem, "txBytes", ifStats[i].txBytes);

#ifdef BRCM_WLAN
        if (ifStats[i].ift == IFT_WL)
        {
            snprintf(tmpStr, sizeof(tmpStr), "%uMHz", ifStats[i].pri.wl.bandwidth);
            BAS_Object_AddString(objItem, "bandwidth", tmpStr);
            BAS_Object_AddUint32(objItem, "txChains", ifStats[i].pri.wl.txChains);
            BAS_Object_AddUint32(objItem, "rxChains", ifStats[i].pri.wl.rxChains);
            BAS_Object_AddUint32(objItem, "rxRtChains", ifStats[i].pri.wl.rxRtChains);
        }
#endif // BRCM_WLAN
    }

errorInterface:

    free(ifStats);

skipInterface:

    return(rc);
}

static int tel_get_history(BAS_ObjectHandle root, char* filter, telPrivParams_t *privParams)
{
    pwrStats_t *pRd = NULL;
    int rc = 0;
    uint16_t cnt = 0;
    uint16_t cnt_pwrState[PWR_STATE_MAX] = {0}; /* count each state */
    pwrState_t avgState = PWR_STATE_UNKNOWN; /* the 'average' (most frequent) pwrState */
    float avgPower = 0.0f;
    float peakPower = 0.0f;
    uint64_t dsTime = 0; /* deepsleep enter time */

    pwrMonStats_lock();

    /* read starting from g_pwrMonStats.pRd_hist when the telemetry is from local scheduler. read all if it is from BAS-P */
    if (privParams->src == TEL_SRC_SCHEDULER)
    {
        pRd = g_pwrMonStats.pRd_hist;
    }

    /* the first round */
    if (pRd == NULL)
    {
        INIT_PWR_STATS_PTR(pRd);
    }

    do
    {
        /* no any records yet */
        if ((pRd == NULL) || (pRd->uptime == 0))
            break;

        BAS_LOG_TRACE2(("PwrHist: uptime=" "%"PRIu64 "\n", pRd->uptime));
        
        if (pRd->state < PWR_STATE_MAX)
        {
            cnt_pwrState[pRd->state]++;
        }

        avgPower += pRd->power;

        if (pRd->power > peakPower)
        {
            peakPower = pRd->power;
        }

        cnt++;
        INC_PWR_STATS_PTR(pRd);
    } while ((pRd != g_pwrMonStats.pWr));

    avgPower = SAFE_DIV(avgPower, cnt);
    avgState = find_arrayU16_maxValIdx(cnt_pwrState, PWR_STATE_MAX);

    BAS_Object_AddString(root, "powerSavingState", pwrSavState_str(avgState));
    BAS_Object_AddDouble(root, "avgPowerWatt", precisionLimit(avgPower, 3));
    BAS_Object_AddDouble(root, "peakPowerWatt", precisionLimit(peakPower, 3));
    BAS_Object_AddUint64(root, "durationSec", cnt * g_pwrMonIntvl);

    /* only update g_pwrMonStats.pRd_hist when the telemetry is from local scheduler. don't if it is from BAS-P */
    if (privParams->src == TEL_SRC_SCHEDULER)
    {
        BAS_LOG_TRACE2(("PwrHist: udpate pRd_hist. cnt=%d\n", cnt));
        g_pwrMonStats.pRd_hist = pRd;
    }

    pwrMonStats_unlock();

    if (is_dsBoot() && !is_dsTimeReported() && (get_dsTime(&dsTime) == 0))
    {
        struct timeval tv = {0};
        unsigned long long int uptime = 0; /* millisec */

        gettimeofday(&tv, NULL);
        BAS_GetUptime(&uptime);

        BAS_Object_AddDouble(root, "deepSleepDurationSec", tv.tv_sec - dsTime - uptime / 1000);
        mark_dsTimeReported();
    }
 
    return(rc);
}

static void pwr_tel_handler(BAS_MessageHandle req, BAS_MessageHandle resp, telPrivParams_t *privParams)
{
    BAS_ObjectHandle objReq = NULL;
    BAS_ObjectHandle root = NULL;
    char* filter = NULL;
    char* source = NULL;
    int rc = -1;

    objReq = BAS_Message_GetData(req);
    root = BAS_TelemetryObject_Create(req);
    filter = BAS_Message_GetFilter(req);

    /* check for help */
    if (filter && strstr( filter, "help" ))
    {
        BAS_Object_AddString(root, "help", privParams->help);
        goto out;
    }

    source = BAS_Object_GetString(objReq, "source");
    if (source && (!strcmp(source, "scheduler")))
    {
        privParams->src = TEL_SRC_SCHEDULER;
    }

    switch (privParams->dataset)
    {
        case TEL_DS_STATUS:
            rc = tel_get_status(root, filter, privParams);
            break;

        case TEL_DS_HIST:
            rc = tel_get_history(root, filter, privParams);
            break;

        default:
            BAS_LOG_ERROR(("Unknown dataset type(%d)!\n", privParams->dataset));
            break;
    }

    if (rc != 0)
    {
        BAS_Message_SetError(resp, rc, "telemetry", "internal error");
        BAS_LOG_ERROR(("Get data failed! rc=%d\n", rc));
    }

out:
    BAS_Message_SetVersion(resp, privParams->version);
    BAS_Message_SetData(resp, root);
}

void pwr_tel_status_handler(BAS_MessageHandle req, BAS_MessageHandle resp)
{
    telPrivParams_t privParams = 
    {
        .dataset = TEL_DS_STATUS,
        .src     = TEL_SRC_UNSPECIFIED,
        .version = PWR_TEL_STATUS_VERSION,
        .help    = "BCA Power Status Query"
    };

    pwr_tel_handler(req, resp, &privParams);
}

void pwr_tel_hist_handler(BAS_MessageHandle req, BAS_MessageHandle resp)
{
    telPrivParams_t privParams = 
    {
        .dataset = TEL_DS_HIST,
        .src     = TEL_SRC_UNSPECIFIED,
        .version = PWR_TEL_HIST_VERSION,
        .help    = "BCA Power History Status Query"
    };

    pwr_tel_handler(req, resp, &privParams);
}

