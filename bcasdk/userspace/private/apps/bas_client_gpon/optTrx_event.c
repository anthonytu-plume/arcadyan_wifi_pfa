/*****************************************************************************
 *
 *  Copyright (c) 2022  Broadcom Corporation
 *  All Rights Reserved
 *
<:label-BRCM:2022:proprietary:standard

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

#include <math.h>

#include "bas_gpon.h"
#include "bcm_optrx.h"

/* Transceiver Events */
#define XPON_OPT_TRX_ALM   "onuTransceiverAlarms"

#define TIMER_TRX_TIMEOUT_S  10
#define TIMER_TRX_REPEAT_S   10

typedef enum
{
    TRX_ALM_MIN,
    TRX_ALM_RXPOWER = TRX_ALM_MIN,
    TRX_ALM_TXPOWER,
    TRX_ALM_TEMPERATURE,
    TRX_ALM_BIASCURRENT,
    TRX_ALM_MAX
} OptTrxEvent_t;

typedef struct BOptTrxEventTable
{
    bool alert;
    const char *alarm;
    const char *rawData;
}BOptTrxEventTable_t;

static BAS_Timer _timer_trx = NULL;

extern BAS_ClientHandle g_client;
extern BAS_ServiceHandle g_gponService;

static BOptTrxEventTable_t g_BOptTrxEventTable [] =
{
    [TRX_ALM_RXPOWER]        = {.alarm = "rxPower",       .rawData = "rxPowerdBm"},
    [TRX_ALM_TXPOWER]        = {.alarm = "txPower",       .rawData = "txPowerdBm"},
    [TRX_ALM_TEMPERATURE]    = {.alarm = "temperature",   .rawData = "temperatureCelsius"},
    [TRX_ALM_BIASCURRENT]    = {.alarm = "biasCurrent",   .rawData = "biasCurrentmA"}
};

static void onXponTrxTimer(BAS_Timer timer)
{
    OpticalTrxData trxData;
    BAS_ObjectHandle info = NULL;
    BAS_ObjectHandle rawData = NULL;
    BAS_MessageHandle message = NULL;
    BOptTrxEventTable_t *ntfTbl;
    double thresholdMax, thresholdMin;
    double val[TRX_ALM_MAX];
    char buff[BUFFER_LEN_32];
    int rc, i;
    bool isTooLow, isTooHigh;
    bool isAlarmOn;
    char *alarmMsg = NULL;

    UNUSED(timer);

    if (!atomic_read(&g_is_connected))
        return;

    if (bcmOpTrx_getOpticalTrxInfo(&trxData) != BCMRET_SUCCESS)
    {
        BAS_LOG_ERROR(("Get TrxInfo failed!\n"));
        return;
    }

    buff[sizeof(buff) - 1] = '\0';
    for (i = 0; i < sizeof(g_BOptTrxEventTable) / sizeof(BOptTrxEventTable_t); i++)
    {
        ntfTbl = &g_BOptTrxEventTable[i];
        isAlarmOn = false;
        snprintf(buff, sizeof(buff), "%s%s", ntfTbl->alarm, "Max");
        rc = BAS_Events_GetParamDouble(g_client, XPON_OPT_TRX_ALM, buff, &thresholdMax);
        if (rc)
        {
            BAS_LOG_ERROR(("Invalid cfg for Trx %s alerts!\n", buff));
            continue;
        }

        snprintf(buff, sizeof(buff), "%s%s", ntfTbl->alarm, "Min");
        rc = BAS_Events_GetParamDouble(g_client, XPON_OPT_TRX_ALM, buff, &thresholdMin);
        if (rc)
        {
            BAS_LOG_ERROR(("Invalid cfg for Trx %s alerts!\n", buff));
            continue;
        }
        BAS_LOG_TRACE2(("Trx %s, thresholdMin=%.1f, thresholdMax=%.1f\n", ntfTbl->alarm, thresholdMin, thresholdMax));

        switch (i)
        {
        case TRX_ALM_RXPOWER:
            val[i] = precisionLimit(10 * log10(trxData.rxPower / 10000.0), 3);
            LASER_POWER_PROTECT(val[i]);
            break;

        case TRX_ALM_TXPOWER:
            val[i] = precisionLimit(10 * log10(trxData.txPower / 10000.0), 3);
            LASER_POWER_PROTECT(val[i]);
            break;

        case TRX_ALM_TEMPERATURE:
            val[i] = precisionLimit(((trxData.temperature >> 8) & 0xff) + (trxData.temperature & 0xff) / 256.0, 1);
            break;

        case TRX_ALM_BIASCURRENT:
            val[i] = precisionLimit((trxData.biasCurrent * 2) / 1000.0, 3);
            break;

        default:
            BAS_LOG_ERROR(("Invalid Trx event index(%d)!\n", i));
            continue;
        }

        isTooLow = (val[i] < thresholdMin);
        isTooHigh = (val[i] > thresholdMax);

        if (isTooLow || isTooHigh)
        {
            isAlarmOn = true;
        }

        if (ntfTbl->alert != isAlarmOn)
        {
            if (info == NULL)
            {
                info = BAS_Object_Create();
            }

            if (isTooLow)
                alarmMsg = "too low";
            else if (isTooHigh)
                alarmMsg = "too high";
            else
                alarmMsg = "normal";

            BAS_Object_AddString(info, ntfTbl->alarm, alarmMsg);
            ntfTbl->alert = isAlarmOn;
            BAS_LOG_TRACE(("Trx Evt: %s(%d)\n", ntfTbl->alarm, isAlarmOn));
        }
    }

    /* exit if no any error */
    if (info == NULL)
        return;

    /* go ahead to append raw data to the event if an error occurs */
    rawData = BAS_Object_AddObject(info, "rawData");

    /* populate all event's current status */
    for (i = TRX_ALM_MIN; i < TRX_ALM_MAX; i++)
    {
        ntfTbl = &g_BOptTrxEventTable[i];
        BAS_Object_AddBool(rawData, ntfTbl->alarm, ntfTbl->alert);
    }

    for (i = TRX_ALM_MIN; i < TRX_ALM_MAX; i++)
    {
        ntfTbl = &g_BOptTrxEventTable[i];
        BAS_Object_AddDouble(rawData, ntfTbl->rawData, val[i]);
    }

    message = BAS_Message_Create();
    BAS_Message_SetVersion(message, GPON_EVENT_VERSION);
    BAS_Message_SetName(message, XPON_OPT_TRX_ALM);
    BAS_Message_SetData(message, info);

    BAS_LOG_TRACE(("Send event: %s\n", XPON_OPT_TRX_ALM));
    BAS_Service_SendEvent(g_client, g_gponService, message);
}

/* Append OptTrx status into rawData of the gponOnuMacErrors event.
** this workaround is just for BAS-P request, expects BAS-P to query them by itself in the future.
*/
void appendTrxStatus(BAS_ObjectHandle rawData)
{
    OpticalTrxData trxData;
    BOptTrxEventTable_t *ntfTbl;
    double val[TRX_ALM_MAX];
    int i;

    if (bcmOpTrx_getOpticalTrxInfo(&trxData) != BCMRET_SUCCESS)
    {
        BAS_LOG_ERROR(("Get TrxInfo failed!\n"));
        return;
    }

    for (i = 0; i < sizeof(g_BOptTrxEventTable) / sizeof(BOptTrxEventTable_t); i++)
    {
        switch (i)
        {
        case TRX_ALM_RXPOWER:
            val[i] = precisionLimit(10 * log10(trxData.rxPower / 10000.0), 3);
            LASER_POWER_PROTECT(val[i]);
            break;

        case TRX_ALM_TXPOWER:
            val[i] = precisionLimit(10 * log10(trxData.txPower / 10000.0), 3);
            LASER_POWER_PROTECT(val[i]);
            break;

        case TRX_ALM_TEMPERATURE:
            val[i] = precisionLimit(((trxData.temperature >> 8) & 0xff) + (trxData.temperature & 0xff) / 256.0, 1);
            break;

        case TRX_ALM_BIASCURRENT:
            val[i] = precisionLimit((trxData.biasCurrent * 2) / 1000.0, 3);
            break;

        default:
            BAS_LOG_ERROR(("Invalid Trx event index(%d)!\n", i));
            continue;
        }
    }

    for (i = TRX_ALM_MIN; i < TRX_ALM_MAX; i++)
    {
        ntfTbl = &g_BOptTrxEventTable[i];
        BAS_Object_AddDouble(rawData, ntfTbl->rawData, val[i]);
    }
}

static BAS_Timer start_timer_trxStatus(BAS_EventLoop loop)
{
    BAS_LOG_MSG(("Start OPT TRX Timer\n"));
    return BAS_EventLoop_StartTimer(loop, onXponTrxTimer,
                TIMER_TRX_TIMEOUT_S * 1000, TIMER_TRX_REPEAT_S * 1000, NULL);
}

static void stop_timer_trxStatus(BAS_EventLoop loop)
{
    BAS_LOG_MSG(("Stop OPT TRX Timer\n"));
    BAS_EventLoop_StopTimer(loop, _timer_trx);
    _timer_trx = NULL;
}

void start_evtProc_trxStatus(BAS_EventLoop loop)
{
    if (BAS_Events_GetEnabled(g_client, XPON_OPT_TRX_ALM) && (_timer_trx == NULL))
    {
        _timer_trx = start_timer_trxStatus(loop);
    }
}

void stop_evtProc_trxStatus(BAS_EventLoop loop)
{
    if (_timer_trx)
    {
        stop_timer_trxStatus(loop);
    }
}

void update_evtProc_trxStatus(BAS_EventLoop loop)
{
    if (BAS_Events_GetEnabled(g_client, XPON_OPT_TRX_ALM) && (_timer_trx == NULL))
    {
        _timer_trx = start_timer_trxStatus(loop);
    }
    else if (!BAS_Events_GetEnabled(g_client, XPON_OPT_TRX_ALM) && _timer_trx)
    {
        stop_timer_trxStatus(loop);
    }
}
