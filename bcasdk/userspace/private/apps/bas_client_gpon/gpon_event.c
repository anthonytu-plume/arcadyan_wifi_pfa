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

#include "bas_gpon.h"

#undef bool
#include "gponctl_api.h"


/* GPON Events */
#define XPON_G_MAC_ERR     "gponOnuMacErrors"
#define XPON_TC_ALM        "gponOnuTcAlarms"

#define TIMER_MAC_TIMEOUT_S  10
#define TIMER_MAC_REPEAT_S   10
#define TIMER_TC_TIMEOUT_S   10
#define TIMER_TC_REPEAT_S    10

typedef enum
{
    MAC_ERR_MIN,
    MAC_ERR_BIPERR = MAC_ERR_MIN,
    MAC_ERR_PSBDHECERR,
    MAC_ERR_XGTCHECERR,
    MAC_ERR_RXPLOAMMICERR,
    MAC_ERR_XGEMHECERR,
    MAC_ERR_XGEMKEYERR,
    MAC_ERR_FECUCCW,
    MAC_ERR_FECCCCW,
    MAC_ERR_RXPKTDISCARD,
    MAC_ERR_TXPKTDISCARD,
    MAC_ERR_RXOMCIMICERR,
    MAC_ERR_MAX
} GponMacErr_t;

typedef enum
{
    TC_ALM_MIN,
    TC_ALM_LOS = TC_ALM_MIN,
    TC_ALM_LOF,
    TC_ALM_SF,
    TC_ALM_SD,
    TC_ALM_LCDG,
    TC_ALM_TF,
    TC_ALM_SUF,
    TC_ALM_MEM,
    TC_ALM_DACT,
    TC_ALM_DIS,
    TC_ALM_MIS,
    TC_ALM_PEE,
    TC_ALM_RDI,
    TC_ALM_LODS,
    TC_ALM_ROGUE,
    TC_ALM_MAX
} GponTcAlarm_t;

typedef struct GponMacEventTable
{
    bool alert;
    const char *name; /* threshold name */
    double rate; /* rate = diff(a) / diff(b) */
    uint64_t a;
    uint64_t b;
} GponMacEventTable_t;

typedef struct GponTcEventTable
{
    bool alert;
    const char *name;
    const uint32_t mask;
} GponTcEventTable_t;


static BAS_Timer _timer_mac = NULL;
static BAS_Timer _timer_tc = NULL;

extern BAS_ClientHandle g_client;
extern BAS_ServiceHandle g_gponService;

static GponMacEventTable_t g_GponMacEventTable [] =
{
    [MAC_ERR_BIPERR]        = {.name = "bipErrRate"          },
    [MAC_ERR_PSBDHECERR]    = {.name = "psbdHecErrRate"      },
    [MAC_ERR_XGTCHECERR]    = {.name = "xgtcHecErrRate"      },
    [MAC_ERR_RXPLOAMMICERR] = {.name = "rxPloamMicErrRate"   },
    [MAC_ERR_XGEMHECERR]    = {.name = "xgemHecErrRate"      },
    [MAC_ERR_XGEMKEYERR]    = {.name = "xgemKeyErrRate"      },
    [MAC_ERR_FECUCCW]       = {.name = "fecUcCwRate"         },
    [MAC_ERR_FECCCCW]       = {.name = "fecCcCwRate"         },
    [MAC_ERR_RXPKTDISCARD]  = {.name = "rxPktdiscardRate"    },
    [MAC_ERR_TXPKTDISCARD]  = {.name = "txPktdiscardRate"    },
    [MAC_ERR_RXOMCIMICERR]  = {.name = "rxOmciMicErrRate"    }
};

static GponTcEventTable_t g_GponTcEventTable [] =
{
    [TC_ALM_LOS]      = {.name = "los",    .mask = BCM_PLOAM_ALARM_ID_LOS},
    [TC_ALM_LOF]      = {.name = "lof",    .mask = BCM_PLOAM_ALARM_ID_LOF},
    [TC_ALM_SF]       = {.name = "sf",     .mask = BCM_PLOAM_ALARM_ID_SF},
    [TC_ALM_SD]       = {.name = "sd",     .mask = BCM_PLOAM_ALARM_ID_SD},
    [TC_ALM_LCDG]     = {.name = "lcdg",   .mask = BCM_PLOAM_ALARM_ID_LCDG},
    [TC_ALM_TF]       = {.name = "tf"},
    [TC_ALM_SUF]      = {.name = "suf",    .mask = BCM_PLOAM_ALARM_ID_SUF},
    [TC_ALM_MEM]      = {.name = "mem",    .mask = BCM_PLOAM_ALARM_ID_MEM},
    [TC_ALM_DACT]     = {.name = "dact",   .mask = BCM_PLOAM_ALARM_ID_DACT},
    [TC_ALM_DIS]      = {.name = "dis",    .mask = BCM_PLOAM_ALARM_ID_DIS},
    [TC_ALM_MIS]      = {.name = "mis"},
    [TC_ALM_PEE]      = {.name = "pee",    .mask = BCM_PLOAM_ALARM_ID_PEE},
    [TC_ALM_RDI]      = {.name = "rdi"},
    [TC_ALM_LODS]     = {.name = "lods"},
    [TC_ALM_ROGUE]    = {.name = "rogue"}
};


extern void appendTrxStatus(BAS_ObjectHandle rawData);
static void appendTcAlarms(BAS_ObjectHandle rawData);


static void onGponMacTimer(BAS_Timer timer)
{
    static bool isLastStatValid = false;
    BCM_Ploam_StatCounters gStats;
    BCM_Ploam_GemPortCounters gemStats;
    BCM_Omci_Counters omciStats;
    BAS_ObjectHandle info = NULL;
    BAS_ObjectHandle rawData = NULL;
    BAS_MessageHandle message = NULL;
    GponMacEventTable_t *ntfTbl;
    double threshold;
    int64_t diff_a, diff_b;
    bool isAlarmOn;
    int rc, i;

    UNUSED(timer);

    if (!atomic_read(&g_is_connected))
        return;

    gStats.reset = 0;
    if (gponCtl_getStats(&gStats) != 0)
    {
        BAS_LOG_ERROR(("Get ploamStats failed!\n"));
        return;
    }

    gemStats.reset = 0;
    gemStats.gemPortIndex = BCM_PLOAM_GEM_PORT_IDX_ALL;
    gemStats.gemPortID = BCM_PLOAM_GEM_PORT_ID_UNASSIGNED;
    if (gponCtl_getGemPortCounters(&gemStats) !=0 )
    {
        BAS_LOG_ERROR(("Get gemStats failed!\n"));
        return;
    }

    omciStats.reset = 0;
    if (gponCtl_getOmciCounters(&omciStats) !=0 )
    {
        BAS_LOG_ERROR(("Get omciStats failed!\n"));
        return;
    }

    if (!isLastStatValid)
        goto exit_1;

    /* collect errors */
    for (i = 0; i < sizeof(g_GponMacEventTable) / sizeof(GponMacEventTable_t); i++)
    {
        ntfTbl = &g_GponMacEventTable[i];
        isAlarmOn = false;
        rc = BAS_Events_GetParamDouble(g_client, XPON_G_MAC_ERR, ntfTbl->name, &threshold);
        if (rc)
        {
            BAS_LOG_ERROR(("Invalid cfg for MAC %s alerts!\n", ntfTbl->name));
            continue;
        }
        BAS_LOG_TRACE2(("MAC %s, threshold=%.9f\n", ntfTbl->name, threshold));

        diff_a = diff_b = 0;
        switch (i)
        {
        case MAC_ERR_BIPERR:
            diff_a = RollOverDiff32(gStats.bipErr, ntfTbl->a);
            diff_b = RollOverDiff64(gStats.dsFSbytes, ntfTbl->b);
            break;

        case MAC_ERR_PSBDHECERR:
            diff_a = RollOverDiff32(gStats.psbdHecErr, ntfTbl->a);
            diff_b = RollOverDiff64(gStats.dsPSBdFrames, ntfTbl->b);
            break;

        case MAC_ERR_XGTCHECERR:
            diff_a = RollOverDiff32(gStats.fsHecErr, ntfTbl->a);
            diff_b = RollOverDiff64(gStats.dsGtcFrames, ntfTbl->b);
            break;

        case MAC_ERR_RXPLOAMMICERR:
            diff_a = RollOverDiff32(gStats.crcErr, ntfTbl->a);
            diff_b = RollOverDiff32(gStats.rxPloam, ntfTbl->b);
            break;

        case MAC_ERR_XGEMHECERR:
            diff_a = RollOverDiff32(gStats.gemHecErr, ntfTbl->a);
            diff_b = RollOverDiff32(gStats.xgemFramesOnPonLink, ntfTbl->a);
            break;

        case MAC_ERR_XGEMKEYERR:
            diff_a = RollOverDiff32(gStats.gemKeyErr, ntfTbl->a);
            diff_b = RollOverDiff64(gemStats.rxFrames, ntfTbl->b);
            break;

        case MAC_ERR_FECUCCW:
            diff_a = RollOverDiff32(gStats.fecUcCw, ntfTbl->a);
            diff_b = RollOverDiff64(gStats.fecTotalCw, ntfTbl->b);
            break;

        case MAC_ERR_FECCCCW:
            diff_a = RollOverDiff32(gStats.fecCorrectedCw, ntfTbl->a);
            diff_b = RollOverDiff64(gStats.fecTotalCw, ntfTbl->b);
            break;

        case MAC_ERR_RXPKTDISCARD:
            diff_a = RollOverDiff64(gemStats.rxDroppedFrames, ntfTbl->a);
            diff_b = RollOverDiff64(gemStats.rxFrames, ntfTbl->b);
            break;

        case MAC_ERR_TXPKTDISCARD:
            diff_a = RollOverDiff64(gemStats.txDroppedFrames, ntfTbl->a);
            diff_b = RollOverDiff64(gemStats.txFrames, ntfTbl->b);
            break;

        case MAC_ERR_RXOMCIMICERR:
            diff_a = RollOverDiff32(omciStats.rxMicCrcErrCnt, ntfTbl->a);
            diff_b = RollOverDiff32(omciStats.rxMessagesTotal, ntfTbl->b);
            break;

        default:
            BAS_LOG_ERROR(("Invalid MAC event index(%d)!\n", i));
            continue;
        }

        ntfTbl->rate = diff_b ? (double)diff_a / diff_b : 0;
        if (ntfTbl->rate > threshold)
        {
            isAlarmOn = true;
        }

        if (ntfTbl->alert != isAlarmOn)
        {
            char evt_name[BUFFER_LEN_64];

            if (info == NULL)
            {
                info = BAS_Object_Create();
            }
            /* "- 3 = -4 + 1", "-4" for removing the suffix 'Rate', "+1" for adding '\0' */
            snprintf(evt_name, strlen(ntfTbl->name) - 3, "%s", ntfTbl->name);
            BAS_Object_AddBool(info, evt_name, isAlarmOn);
            ntfTbl->alert = isAlarmOn;
            BAS_LOG_TRACE(("MacErr Evt: %s(%d)\n", evt_name, isAlarmOn));
        }
    }

    /* just save last stats for diff calculation if no any error */
    if (info == NULL)
        goto exit_1;

    /* go ahead to append raw data to the event if an error occurs */
    rawData = BAS_Object_AddObject(info, "rawData");

    if (NULL == rawData)
    {
        BAS_LOG_ERROR(("failed to create rawData object!\n"));
        goto exit_1;
    }

    /* populate all event's current status */
    for (i = 0; i < sizeof(g_GponMacEventTable) / sizeof(GponMacEventTable_t); i++)
    {
        char evt_name[BUFFER_LEN_64];

        ntfTbl = &g_GponMacEventTable[i];
        snprintf(evt_name, strlen(ntfTbl->name) - 3, "%s", ntfTbl->name);
        BAS_Object_AddBool(rawData, evt_name, ntfTbl->alert);
    }

    for (i = 0; i < sizeof(g_GponMacEventTable) / sizeof(GponMacEventTable_t); i++)
    {
        ntfTbl = &g_GponMacEventTable[i];
        BAS_Object_AddDouble(rawData, ntfTbl->name, ntfTbl->rate);
    }

    /* in the future, expect to replace appending TrxStatus/TcAlarms by querying them from BAS-P */
    appendTrxStatus(rawData);
    appendTcAlarms(rawData);
    appendInitData(rawData);

    message = BAS_Message_Create();
    BAS_Message_SetVersion(message, GPON_EVENT_VERSION);
    BAS_Message_SetName(message, XPON_G_MAC_ERR);
    BAS_Message_SetData(message, info);

    BAS_LOG_TRACE(("Send event: %s\n", XPON_G_MAC_ERR));
    BAS_Service_SendEvent(g_client, g_gponService, message);

    /* save last stats */
exit_1:
    for (i = 0; i < sizeof(g_GponMacEventTable) / sizeof(GponMacEventTable_t); i++)
    {
        ntfTbl = &g_GponMacEventTable[i];
        ntfTbl->a = ntfTbl->b = 0;
        switch (i)
        {
        case MAC_ERR_BIPERR:
            ntfTbl->a = gStats.bipErr;
            ntfTbl->b = gStats.dsFSbytes;
            break;

        case MAC_ERR_PSBDHECERR:
            ntfTbl->a = gStats.psbdHecErr;
            ntfTbl->b = gStats.dsPSBdFrames;
            break;

        case MAC_ERR_XGTCHECERR:
            ntfTbl->a = gStats.fsHecErr;
            ntfTbl->b = gStats.dsGtcFrames;
            break;

        case MAC_ERR_RXPLOAMMICERR:
            ntfTbl->a = gStats.crcErr;
            ntfTbl->b = gStats.rxPloam;
            break;

        case MAC_ERR_XGEMHECERR:
            ntfTbl->a = gStats.gemHecErr;
            ntfTbl->b = gStats.xgemFramesOnPonLink;
            break;

        case MAC_ERR_XGEMKEYERR:
            ntfTbl->a = gStats.gemKeyErr;
            ntfTbl->b = gemStats.rxFrames;
            break;

        case MAC_ERR_FECUCCW:
            ntfTbl->a = gStats.fecUcCw;
            ntfTbl->b = gStats.fecTotalCw;
            break;

        case MAC_ERR_FECCCCW:
            ntfTbl->a = gStats.fecCorrectedCw;
            ntfTbl->b = gStats.fecTotalCw;
            break;

        case MAC_ERR_RXPKTDISCARD:
            ntfTbl->a = gemStats.rxDroppedFrames;
            ntfTbl->b = gemStats.rxFrames;
            break;

        case MAC_ERR_TXPKTDISCARD:
            ntfTbl->a = gemStats.txDroppedFrames;
            ntfTbl->b = gemStats.txFrames;
            break;

        case MAC_ERR_RXOMCIMICERR:
            ntfTbl->a = omciStats.rxMicCrcErrCnt;
            ntfTbl->b = omciStats.rxMessagesTotal;
            break;

        default:
            BAS_LOG_ERROR(("Invalid MAC event index(%d)!\n", i));
            continue;
        }
    }

    isLastStatValid = true;
}

static void onGponTcTimer(BAS_Timer timer)
{
    BCM_Ploam_AlarmStatusInfo tcAlmSts;
    BAS_ObjectHandle info = NULL;
    BAS_MessageHandle message = NULL;
    GponTcEventTable_t *ntfTbl;
    bool isAlarmOn;
    int i;

    UNUSED(timer);

    if (!atomic_read(&g_is_connected))
        return;

    if (gponCtl_getAlarmStatus(&tcAlmSts) != 0)
    {
        BAS_LOG_ERROR(("Get tcAlarmStatus failed!\n"));
        return;
    }

    for (i = 0; i < sizeof(g_GponTcEventTable) / sizeof(GponTcEventTable_t); i++)
    {
        ntfTbl = &g_GponTcEventTable[i];
        isAlarmOn = false;

        switch (i)
        {
        case TC_ALM_LOS:
        case TC_ALM_LOF:
        case TC_ALM_SF:
        case TC_ALM_SD:
        case TC_ALM_LCDG:
        case TC_ALM_SUF:
        case TC_ALM_MEM:
        case TC_ALM_DACT:
        case TC_ALM_DIS:
        case TC_ALM_PEE:
            if (tcAlmSts.alarmStatusBitmap & ntfTbl->mask)
            {
                isAlarmOn = true;
            }
            break;

        case TC_ALM_TF:
        case TC_ALM_MIS:
        case TC_ALM_RDI:
        case TC_ALM_LODS:
        case TC_ALM_ROGUE:
            continue; /* TODO: */
            break;

        default:
            BAS_LOG_ERROR(("Invalid TC event index(%d)!\n", i));
            continue;
        }

        if (ntfTbl->alert != isAlarmOn)
        {
            if (info == NULL)
            {
                info = BAS_Object_Create();
            }
            BAS_Object_AddBool(info, ntfTbl->name, isAlarmOn);
            ntfTbl->alert = isAlarmOn;
            BAS_LOG_TRACE(("TcAlm Evt: %s(%d)\n", ntfTbl->name, isAlarmOn));
        }
    }

    if (info != NULL)
    {
        message = BAS_Message_Create();
        BAS_Message_SetVersion(message, GPON_EVENT_VERSION);
        BAS_Message_SetName(message, XPON_TC_ALM);
        BAS_Message_SetData(message, info);

        BAS_LOG_TRACE(("Send event: %s\n", XPON_TC_ALM));
        BAS_Service_SendEvent(g_client, g_gponService, message);
    }
}


static int onTcAlarms(void)
{
    BCM_Ploam_MaskAlarmInfo mask;
    BCM_Ploam_AlarmStatusInfo tcAlmSts;

    if (gponCtl_getAlarmStatus(&tcAlmSts) != 0)
    {
        BAS_LOG_ERROR(("Get tcAlarmStatus failed!\n"));
        return -1;
    }

    mask.alarmMaskBitmap = tcAlmSts.alarmMaskBitmap;
    mask.alarmMaskBitmap |= (BCM_PLOAM_ALARM_ID_LOS  \
                           | BCM_PLOAM_ALARM_ID_LOF  \
                           | BCM_PLOAM_ALARM_ID_SF   \
                           | BCM_PLOAM_ALARM_ID_SD   \
                           | BCM_PLOAM_ALARM_ID_LCDG \
                           | BCM_PLOAM_ALARM_ID_SUF  \
                           | BCM_PLOAM_ALARM_ID_MEM  \
                           | BCM_PLOAM_ALARM_ID_DACT \
                           | BCM_PLOAM_ALARM_ID_DIS  \
                           | BCM_PLOAM_ALARM_ID_PEE);

    if (gponCtl_maskAlarm(&mask) != 0)
    {
        BAS_LOG_ERROR(("Set tcAlarmMask failed!\n"));
        return -1;
    }

    return 0;
}

/* Append TC alarms into rawData of the gponOnuMacErrors event.
** this workaround is just for BAS-P request, expects BAS-P to query them by itself in the future.
*/
static void appendTcAlarms(BAS_ObjectHandle rawData)
{
    BCM_Ploam_AlarmStatusInfo tcAlmSts;
    GponTcEventTable_t *ntfTbl;
    bool isAlarmOn;
    int i;

    if (gponCtl_getAlarmStatus(&tcAlmSts) != 0)
    {
        BAS_LOG_ERROR(("Get tcAlarmStatus failed!\n"));
        return;
    }

    for (i = 0; i < sizeof(g_GponTcEventTable) / sizeof(GponTcEventTable_t); i++)
    {
        ntfTbl = &g_GponTcEventTable[i];
        isAlarmOn = false;

        switch (i)
        {
        case TC_ALM_LOS:
        case TC_ALM_LOF:
        case TC_ALM_SF:
        case TC_ALM_SD:
        case TC_ALM_LCDG:
        case TC_ALM_SUF:
        case TC_ALM_MEM:
        case TC_ALM_DACT:
        case TC_ALM_DIS:
        case TC_ALM_PEE:
            if (tcAlmSts.alarmStatusBitmap & ntfTbl->mask)
            {
                isAlarmOn = true;
            }
            break;

        case TC_ALM_TF:
        case TC_ALM_MIS:
        case TC_ALM_RDI:
        case TC_ALM_LODS:
        case TC_ALM_ROGUE:
            isAlarmOn = false; /* TODO: just tmp set false always */
            break;

        default:
            BAS_LOG_ERROR(("Invalid TC event index(%d)!\n", i));
            continue;
        }

        BAS_Object_AddBool(rawData, ntfTbl->name, isAlarmOn);
    }
}

static BAS_Timer start_timer_macError(BAS_EventLoop loop)
{
    BAS_LOG_MSG(("Start MAC ERR Timer\n"));
    return BAS_EventLoop_StartTimer(loop, onGponMacTimer,
                 TIMER_MAC_TIMEOUT_S * 1000, TIMER_MAC_REPEAT_S * 1000, NULL);
}

static BAS_Timer start_timer_tcAlarm(BAS_EventLoop loop)
{
    BAS_LOG_MSG(("Start TC ALM Timer\n"));
    return BAS_EventLoop_StartTimer(loop, onGponTcTimer,
                 TIMER_TC_TIMEOUT_S * 1000, TIMER_TC_REPEAT_S * 1000, NULL);
}

static void stop_timer_macError(BAS_EventLoop loop)
{
    BAS_LOG_MSG(("Stop MAC ERR Timer\n"));
    BAS_EventLoop_StopTimer(loop, _timer_mac);
    _timer_mac = NULL;
}

static void stop_timer_tcAlarm(BAS_EventLoop loop)
{
    BAS_LOG_MSG(("Stop TC ALM Timer\n"));
    BAS_EventLoop_StopTimer(loop, _timer_tc);
    _timer_tc = NULL;
}

void start_evtProc_gponStatus(BAS_EventLoop loop)
{
    if (BAS_Events_GetEnabled(g_client, XPON_G_MAC_ERR) && (_timer_mac == NULL))
    {
        _timer_mac = start_timer_macError(loop);
    }

    if (BAS_Events_GetEnabled(g_client, XPON_TC_ALM) && (_timer_tc == NULL) && !onTcAlarms())
    {
        _timer_tc = start_timer_tcAlarm(loop);
    }
}

void stop_evtProc_gponStatus(BAS_EventLoop loop)
{
    if (_timer_mac)
    {
        stop_timer_macError(loop);
    }

    if (_timer_tc)
    {
        stop_timer_tcAlarm(loop);
    }
}

void update_evtProc_gponStatus(BAS_EventLoop loop)
{
    if (BAS_Events_GetEnabled(g_client, XPON_G_MAC_ERR) && (_timer_mac == NULL))
    {
        _timer_mac = start_timer_macError(loop);
    }
    else if (!BAS_Events_GetEnabled(g_client, XPON_G_MAC_ERR) && _timer_mac)
    {
        stop_timer_macError(loop);
    }

    if (BAS_Events_GetEnabled(g_client, XPON_TC_ALM) && (_timer_tc == NULL) && !onTcAlarms())
    {
        _timer_tc = start_timer_tcAlarm(loop);
    }
    else if (!BAS_Events_GetEnabled(g_client, XPON_TC_ALM) && _timer_tc)
    {
        stop_timer_tcAlarm(loop);
    }
}
