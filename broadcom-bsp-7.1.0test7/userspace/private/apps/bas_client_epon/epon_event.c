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

#include "bas_epon.h"
#include "epon_telemetry.h"
#include "eponctl_api.h"

/* EPON Events */
#define EPON_G_MAC_ERR     "eponOnuMacErrors"

#define TIMER_MAC_TIMEOUT_S  10
#define TIMER_MAC_REPEAT_S   10



////////////////////////////////////////////////////////////////////////////////////
//////////event rate calculation description////////////////////////////////////////
////////////////////////////////////////////////////////////////////////////////////
// MAC_ERR_RX_FCS:                  delta(rxPonFcsErr)/delta(rxPonTotalFrms)
// MAC_ERR_RX_CRC8 (10G):           delta(rxPhyCrc8Err)/delta(rxPhyTotalFrms)
// MAC_ERR_RX_CRC8 (1G):            delta(rxPhyCrc8Err)/delta(rxPhyGoodFrms)
// MAC_ERR_RX_CW (10G only):        delta(rxPhyCwErr)/delta(rxPhyTotalFrms)
// MAC_ERR_RX_64B66BDEC (10G only): delta(rxPhy6466bDecErr)/delta(rxPhyTotalFrms)
// MAC_ERR_RX_ABORT (10G only):     delta(rxPhyAbortFrms)/delta(rxPhyTotalFrms)
// MAC_ERR_RX_FRMSHORT (10G):       delta(rxPhyShortFrms)/delta(rxPhyTotalFrms)
// MAC_ERR_RX_FRMSHORT (1G):        delta(rxPhyShortFrms)/delta(rxPhyGoodFrms)
// MAC_ERR_RX_FECUCCW (10G):        delta(rxPhyUnCorrFecCw)/delta(rxPhyTotalFecCw)
// MAC_ERR_RX_FECUCCW (1G):         delta(rxPhyFecUnCorrBlk)/delta(rxPhyFecFrms)
// MAC_ERR_RX_FECCCCW (10G):        delta(rxPhyFecErrCorr)/delta(rxPhyTotalFecCw)
// MAC_ERR_RX_FECCCCW (1G):         delta(rxPhyFecCorrBlk)/delta(rxPhyFecFrms)
// MAC_ERR_RX_OVERSIZE (1G only):   delta(rxPhyOversizeFrms)/delta(rxPhyGoodFrms)
// MAC_ERR_RX_FRMERR (1G only):     delta(rxPhyErrFrms)/delta(rxPhyGoodFrms)
////////////////////////////////////////////////////////////////////////////////////
////////////////////////////////////////////////////////////////////////////////////


typedef enum
{
    MAC_ERR_MIN,
    MAC_ERR_RX_FCS = MAC_ERR_MIN,
    MAC_ERR_RX_CRC8,
    MAC_ERR_RX_CW,
    MAC_ERR_RX_ABORT,
    MAC_ERR_RX_FRMSHORT,
    MAC_ERR_RX_FECUCCW,
    MAC_ERR_RX_FECCCCW,
    MAC_ERR_RX_OVERSIZE,
    MAC_ERR_RX_FRMERR,
    MAC_ERR_RX_LINE_CODE,
    MAC_ERR_MAX
} EponMacErr_t;


typedef struct EponMacEventTable
{
    bool alert;
    const char *name; /* threshold name */
    double threshold;
    double rate;      /* rate = diff(a) / diff(b) */
    uint64_t a;
    uint64_t b;
} EponMacEventTable_t;


static BAS_Timer _timer_mac = NULL;

extern BAS_ClientHandle eponClient;
extern BAS_ServiceHandle eponService;

static EponMacEventTable_t g_EponMacEventTable [] =
{
    [MAC_ERR_RX_FCS]        = {.name = "rxFcsErrRate",       .threshold = 0.0001 },
    [MAC_ERR_RX_CRC8]       = {.name = "rxCrc8ErrRate",      .threshold = 0.0001 },
    [MAC_ERR_RX_CW]         = {.name = "rxCwErrRate",        .threshold = 0.0001 },
    [MAC_ERR_RX_ABORT]      = {.name = "rxFrmAbortRate",     .threshold = 0.0001 },
    [MAC_ERR_RX_FRMSHORT]   = {.name = "rxFrmShortRate",     .threshold = 0.0001 },
    [MAC_ERR_RX_FECUCCW]    = {.name = "rxFecUcCwRate",      .threshold = 0.0001 },
    [MAC_ERR_RX_FECCCCW]    = {.name = "rxFecCcCwRate",      .threshold = 0.0001 },
    [MAC_ERR_RX_OVERSIZE]   = {.name = "rxFrmOversizeRate",  .threshold = 0.0001 },
    [MAC_ERR_RX_FRMERR]     = {.name = "rxFrmErrRate",       .threshold = 0.0001 },
    [MAC_ERR_RX_LINE_CODE]  = {.name = "rxLineCodeErrRate",  .threshold = 0.0001 }
};


extern void appendTrxStatus(BAS_ObjectHandle rawData);


static void get_epon_event_cfg(bool *enabled)
{
    int i = 0;
    EponMacEventTable_t *ntfTbl = NULL;
    BAS_ObjectHandle objEponCfg = NULL;

    objEponCfg = BAS_Client_GetConfiguration(eponClient, "services:epon");
    if (objEponCfg == NULL)
    {
        BAS_LOG_ERROR(("Unable to retrieve epon services configuration\n"));
        return;
    }

    if (!BAS_Object_GetBool(objEponCfg, (const char*)"macErrorEnabled", (void*)enabled))
    {
        BAS_LOG_ERROR(("Get macErrorEnabled failed!\n"));
        return;
    }

    for (i = 0; i < sizeof(g_EponMacEventTable) / sizeof(EponMacEventTable_t); i++)
    {
        ntfTbl = &g_EponMacEventTable[i];

        if (!BAS_Object_GetDouble(objEponCfg, ntfTbl->name, &(ntfTbl->threshold)))
        {
            BAS_LOG_ERROR(("get EPON MAC %s threshold failed!\n", ntfTbl->name));    
            continue;
        }
    }
}


static void onEponMacTimer(BAS_Timer timer)
{
    static bool isLastStatValid = false;
    U8 upRate = 0;
    U8 dnRate = 0;
    EponCfgParam eponCfgValue;
    BasEponPhyStats_t phyStats;
    BasEponPonStats_t ponStats;
    BAS_ObjectHandle info = NULL;
    BAS_ObjectHandle rawData = NULL;
    BAS_MessageHandle message = NULL;
    EponMacEventTable_t *ntfTbl;
    int64_t diff_a, diff_b;
    bool isAlarmOn;
    int i;

    UNUSED(timer);

    memset(&eponCfgValue, 0, sizeof(eponCfgValue));
    eponCfgValue.index = EponCfgItemPortUpRate;
    if (eponStack_CtlCfgEponCfg(EponGetOpe, &eponCfgValue) != 0)
    {
        BAS_LOG_ERROR(("Event get epon up rate cfg failed!"));
        return;
    }
    upRate = eponCfgValue.eponparm.upRate;

    memset(&eponCfgValue, 0, sizeof(eponCfgValue));
    eponCfgValue.index = EponCfgItemPortDnRate;
    if (eponStack_CtlCfgEponCfg(EponGetOpe, &eponCfgValue) != 0)
    {
        BAS_LOG_ERROR(("Event get epon dn rate cfg failed!"));
        return;
    }
    dnRate = eponCfgValue.eponparm.dnRate;

    memset(&phyStats, 0, sizeof(phyStats));
    if (bas_epon_get_phy_stats(&phyStats, dnRate, upRate) != 0)
    {
        BAS_LOG_ERROR(("Get bas epon phy stats failed!\n"));
        return;
    }

    memset(&ponStats, 0, sizeof(ponStats));
    if (bas_epon_get_pon_stats(&ponStats) !=0 )
    {
        BAS_LOG_ERROR(("Get bas epon pon stats failed!\n"));
        return;
    }

    if (!isLastStatValid)
        goto exit_1;

    /* collect errors */
    for (i = 0; i < sizeof(g_EponMacEventTable) / sizeof(EponMacEventTable_t); i++)
    {
        ntfTbl = &g_EponMacEventTable[i];
        isAlarmOn = false;
        
        BAS_LOG_TRACE2(("MAC %s, threshold=%.9f\n", ntfTbl->name, ntfTbl->threshold));

        diff_a = diff_b = 0;
        switch (i)
        {
        case MAC_ERR_RX_FCS:
            diff_a = RollOverDiff64(ponStats.basPonStats[RX_PON_FCS_ERR], ntfTbl->a);
            diff_b = RollOverDiff64(ponStats.basPonStats[RX_PON_TOTAL_FRMS], ntfTbl->b);
            break;

        case MAC_ERR_RX_CRC8:
            if (dnRate == LaserRate10G)
            {
                diff_a = RollOverDiff64(phyStats.basPhyStats[RX_10G_PHY_CRC8_ERR], ntfTbl->a);
                diff_b = RollOverDiff64(phyStats.basPhyStats[RX_10G_PHY_TOTAL_FRMS], ntfTbl->b);
            }
            else
            {
                diff_a = RollOverDiff64(phyStats.basPhyStats[RX_1G_PHY_CRC8_FRMS], ntfTbl->a);
                diff_b = RollOverDiff64(phyStats.basPhyStats[RX_1G_PHY_GOOD_FRMS], ntfTbl->b);
            }
            break;

        case MAC_ERR_RX_CW:
            if (dnRate == LaserRate10G)
            {
                diff_a = RollOverDiff64(phyStats.basPhyStats[RX_10G_PHY_CW_ERR], ntfTbl->a);
                diff_b = RollOverDiff64(phyStats.basPhyStats[RX_10G_PHY_TOTAL_BYTES], ntfTbl->b)/223;
            }
            break;

        case MAC_ERR_RX_ABORT:
            if (dnRate == LaserRate10G)
            {
                diff_a = RollOverDiff64(phyStats.basPhyStats[RX_10G_PHY_SEC_ABT_FRMS], ntfTbl->a);
                diff_b = RollOverDiff64(phyStats.basPhyStats[RX_10G_PHY_TOTAL_FRMS], ntfTbl->a);
            }
            break;

        case MAC_ERR_RX_FRMSHORT:
            if (dnRate == LaserRate10G)
            {
                diff_a = RollOverDiff64(phyStats.basPhyStats[RX_10G_PHY_SHORT_FRMS], ntfTbl->a);
                diff_b = RollOverDiff64(phyStats.basPhyStats[RX_10G_PHY_TOTAL_FRMS], ntfTbl->b);
            }
            else
            {
                diff_a = RollOverDiff64(phyStats.basPhyStats[RX_1G_PHY_SHORT_FRMS], ntfTbl->a);
                diff_b = RollOverDiff64(phyStats.basPhyStats[RX_1G_PHY_GOOD_FRMS], ntfTbl->b);
            }
            break;

        case MAC_ERR_RX_FECUCCW:
            if (dnRate == LaserRate10G)
            {
                diff_a = RollOverDiff64(phyStats.basPhyStats[RX_10G_PHY_UNCORR_FEC_CW], ntfTbl->a);
                diff_b = RollOverDiff64(phyStats.basPhyStats[RX_10G_PHY_TOTAL_FEC_CW], ntfTbl->b);
            }
            break;

        case MAC_ERR_RX_FECCCCW:
            if(dnRate == LaserRate1G || dnRate == LaserRate2G)
            {
                diff_a = RollOverDiff64(phyStats.basPhyStats[RX_1G_PHY_FEC_CORR_BYTES], ntfTbl->a);
                diff_b = RollOverDiff64(phyStats.basPhyStats[RX_1G_PHY_FEC_BYTES], ntfTbl->b);
            }
            break;

        case MAC_ERR_RX_OVERSIZE:
            if(dnRate == LaserRate1G || dnRate == LaserRate2G)
            {
                diff_a = RollOverDiff64(phyStats.basPhyStats[RX_1G_PHY_OVERSIZE_FRMS], ntfTbl->a);
                diff_b = RollOverDiff64(phyStats.basPhyStats[RX_1G_PHY_GOOD_FRMS], ntfTbl->b);
            }
            break;

        case MAC_ERR_RX_FRMERR:
            if(dnRate == LaserRate1G || dnRate == LaserRate2G)
            {
                diff_a = RollOverDiff64(phyStats.basPhyStats[RX_1G_PHY_ERR_FRMS], ntfTbl->a);
                diff_b = RollOverDiff64(phyStats.basPhyStats[RX_1G_PHY_GOOD_FRMS], ntfTbl->b);
            }
            break;
        case MAC_ERR_RX_LINE_CODE:
            if(dnRate == LaserRate1G || dnRate == LaserRate2G)
            {
                diff_a = RollOverDiff64(phyStats.basPhyStats[RX_1G_PHY_LINE_CODE_ERR], ntfTbl->a);
                diff_b = RollOverDiff64(phyStats.basPhyStats[RX_1G_PHY_GOOD_BYTES], ntfTbl->b);
            }
            break;
        default:
            BAS_LOG_ERROR(("Invalid EPON MAC event index(%d)!\n", i));
            continue;
        }

        ntfTbl->rate = diff_b ? (double)diff_a / diff_b : 0;
        if (ntfTbl->rate > ntfTbl->threshold)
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
            BAS_LOG_TRACE(("EponMacErr Evt: %s(%d)\n", evt_name, isAlarmOn));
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
    for (i = 0; i < sizeof(g_EponMacEventTable) / sizeof(EponMacEventTable_t); i++)
    {
        char evt_name[BUFFER_LEN_64];

        ntfTbl = &g_EponMacEventTable[i];
        snprintf(evt_name, strlen(ntfTbl->name) - 3, "%s", ntfTbl->name);
        BAS_Object_AddBool(rawData, evt_name, ntfTbl->alert);
    }

    for (i = 0; i < sizeof(g_EponMacEventTable) / sizeof(EponMacEventTable_t); i++)
    {
        ntfTbl = &g_EponMacEventTable[i];
        BAS_Object_AddDouble(rawData, ntfTbl->name, ntfTbl->rate);
    }

    /* in the future, expect to replace appending TrxStatus by querying them from BAS-P */
    appendTrxStatus(rawData);
    appendInitData(rawData);

    message = BAS_Message_Create();
    BAS_Message_SetVersion(message, EPON_EVENT_VERSION);
    BAS_Message_SetName(message, EPON_G_MAC_ERR);
    BAS_Message_SetData(message, info);

    BAS_LOG_TRACE(("Send event: %s\n", EPON_G_MAC_ERR));
    BAS_Service_SendEvent(eponClient, eponService, message);

    /* save last stats */
exit_1:

    for (i = 0; i < sizeof(g_EponMacEventTable) / sizeof(EponMacEventTable_t); i++)
    {
        ntfTbl = &g_EponMacEventTable[i];
        ntfTbl->a = ntfTbl->b = 0;
        switch (i)
        {
        case MAC_ERR_RX_FCS:
            ntfTbl->a = ponStats.basPonStats[RX_PON_FCS_ERR];
            ntfTbl->b = ponStats.basPonStats[RX_PON_TOTAL_FRMS];
            break;

        case MAC_ERR_RX_CRC8:
            if (dnRate == LaserRate10G)
            {
                ntfTbl->a = phyStats.basPhyStats[RX_10G_PHY_CRC8_ERR];
                ntfTbl->b = phyStats.basPhyStats[RX_10G_PHY_TOTAL_FRMS];
            }
            else
            {
                ntfTbl->a = phyStats.basPhyStats[RX_1G_PHY_CRC8_FRMS];
                ntfTbl->b = phyStats.basPhyStats[RX_1G_PHY_GOOD_FRMS];
            }
            break;

        case MAC_ERR_RX_CW:
            if (dnRate == LaserRate10G)
            {
                ntfTbl->a = phyStats.basPhyStats[RX_10G_PHY_CW_ERR];
                ntfTbl->b = phyStats.basPhyStats[RX_10G_PHY_TOTAL_BYTES];
            }
            break;

        case MAC_ERR_RX_ABORT:
            if (dnRate == LaserRate10G)
            {
                ntfTbl->a = phyStats.basPhyStats[RX_10G_PHY_SEC_ABT_FRMS];
                ntfTbl->b = phyStats.basPhyStats[RX_10G_PHY_TOTAL_FRMS];
            }
            break;

        case MAC_ERR_RX_FRMSHORT:
            if (dnRate == LaserRate10G)
            {
                ntfTbl->a = phyStats.basPhyStats[RX_10G_PHY_SHORT_FRMS];
                ntfTbl->b = phyStats.basPhyStats[RX_10G_PHY_TOTAL_FRMS];
            }
            else
            {
                ntfTbl->a = phyStats.basPhyStats[RX_1G_PHY_SHORT_FRMS];
                ntfTbl->b = phyStats.basPhyStats[RX_1G_PHY_GOOD_FRMS];
            }
            break;

        case MAC_ERR_RX_FECUCCW:
            if (dnRate == LaserRate10G)
            {
                ntfTbl->a = phyStats.basPhyStats[RX_10G_PHY_UNCORR_FEC_CW];
                ntfTbl->b = phyStats.basPhyStats[RX_10G_PHY_TOTAL_FEC_CW];
            }
            break;

        case MAC_ERR_RX_FECCCCW:
            if(dnRate == LaserRate1G || dnRate == LaserRate2G)
            {
                ntfTbl->a = phyStats.basPhyStats[RX_1G_PHY_FEC_CORR_BYTES];
                ntfTbl->b = phyStats.basPhyStats[RX_1G_PHY_FEC_BYTES];
            }
            break;

        case MAC_ERR_RX_OVERSIZE:
            if(dnRate == LaserRate1G || dnRate == LaserRate2G)
            {
                ntfTbl->a = phyStats.basPhyStats[RX_1G_PHY_OVERSIZE_FRMS];
                ntfTbl->b = phyStats.basPhyStats[RX_1G_PHY_GOOD_FRMS];
            }
            break;

        case MAC_ERR_RX_FRMERR:
            if(dnRate == LaserRate1G || dnRate == LaserRate2G)
            {
                ntfTbl->a = phyStats.basPhyStats[RX_1G_PHY_ERR_FRMS];
                ntfTbl->b = phyStats.basPhyStats[RX_1G_PHY_GOOD_FRMS];
            }
            break;

        case MAC_ERR_RX_LINE_CODE:
            if(dnRate == LaserRate1G || dnRate == LaserRate2G)
            {
                ntfTbl->a = phyStats.basPhyStats[RX_1G_PHY_LINE_CODE_ERR];
                ntfTbl->b = phyStats.basPhyStats[RX_1G_PHY_GOOD_BYTES];
            }
            break;

        default:
            BAS_LOG_ERROR(("Invalid EPON MAC event index(%d)!\n", i));
            continue;
        }
    }

    isLastStatValid = true;
}


static BAS_Timer start_timer_macError(BAS_EventLoop loop)
{
    BAS_LOG_MSG(("Start MAC ERR Timer\n"));
    return BAS_EventLoop_StartTimer(loop, onEponMacTimer,
                 TIMER_MAC_TIMEOUT_S * 1000, TIMER_MAC_REPEAT_S * 1000, NULL);
}


static void stop_timer_macError(BAS_EventLoop loop)
{
    BAS_LOG_MSG(("Stop MAC ERR Timer\n"));
    BAS_EventLoop_StopTimer(loop, _timer_mac);
    _timer_mac = NULL;
}


void start_evtProc_eponStatus(BAS_EventLoop loop)
{
    bool enabled = false;

    if (_timer_mac == NULL)
    {
        get_epon_event_cfg(&enabled);

        if (enabled)
        {
            _timer_mac = start_timer_macError(loop);
        }
    }
}

void stop_evtProc_eponStatus(BAS_EventLoop loop)
{
    if (_timer_mac)
    {
        stop_timer_macError(loop);
    }
}

void update_evtProc_eponStatus(BAS_EventLoop loop)
{
    stop_evtProc_eponStatus(loop);
    start_evtProc_eponStatus(loop);
}

