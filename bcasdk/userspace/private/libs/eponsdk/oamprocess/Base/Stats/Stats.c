//
// <:copyright-BRCM:2014:proprietary:epon
//
//    Copyright (c) 2014 Broadcom
//    All Rights Reserved
//
//  This program is the proprietary software of Broadcom and/or its
//  licensors, and may only be used, duplicated, modified or distributed pursuant
//  to the terms and conditions of a separate, written license agreement executed
//  between you and Broadcom (an "Authorized License").  Except as set forth in
//  an Authorized License, Broadcom grants no license (express or implied), right
//  to use, or waiver of any kind with respect to the Software, and Broadcom
//  expressly reserves all rights in and to the Software and all intellectual
//  property rights therein.  IF YOU HAVE NO AUTHORIZED LICENSE, THEN YOU HAVE
//  NO RIGHT TO USE THIS SOFTWARE IN ANY WAY, AND SHOULD IMMEDIATELY NOTIFY
//  BROADCOM AND DISCONTINUE ALL USE OF THE SOFTWARE.
//
//  Except as expressly set forth in the Authorized License,
//
//  1. This program, including its structure, sequence and organization,
//     constitutes the valuable trade secrets of Broadcom, and you shall use
//     all reasonable efforts to protect the confidentiality thereof, and to
//     use this information only in connection with your use of Broadcom
//     integrated circuit products.
//
//  2. TO THE MAXIMUM EXTENT PERMITTED BY LAW, THE SOFTWARE IS PROVIDED "AS IS"
//     AND WITH ALL FAULTS AND BROADCOM MAKES NO PROMISES, REPRESENTATIONS OR
//     WARRANTIES, EITHER EXPRESS, IMPLIED, STATUTORY, OR OTHERWISE, WITH
//     RESPECT TO THE SOFTWARE.  BROADCOM SPECIFICALLY DISCLAIMS ANY AND
//     ALL IMPLIED WARRANTIES OF TITLE, MERCHANTABILITY, NONINFRINGEMENT,
//     FITNESS FOR A PARTICULAR PURPOSE, LACK OF VIRUSES, ACCURACY OR
//     COMPLETENESS, QUIET ENJOYMENT, QUIET POSSESSION OR CORRESPONDENCE
//     TO DESCRIPTION. YOU ASSUME THE ENTIRE RISK ARISING OUT OF USE OR
//     PERFORMANCE OF THE SOFTWARE.
//
//  3. TO THE MAXIMUM EXTENT PERMITTED BY LAW, IN NO EVENT SHALL BROADCOM OR
//     ITS LICENSORS BE LIABLE FOR (i) CONSEQUENTIAL, INCIDENTAL, SPECIAL,
//     INDIRECT, OR EXEMPLARY DAMAGES WHATSOEVER ARISING OUT OF OR IN ANY
//     WAY RELATING TO YOUR USE OF OR INABILITY TO USE THE SOFTWARE EVEN
//     IF BROADCOM HAS BEEN ADVISED OF THE POSSIBILITY OF SUCH DAMAGES;
//     OR (ii) ANY AMOUNT IN EXCESS OF THE AMOUNT ACTUALLY PAID FOR THE
//     SOFTWARE ITSELF OR U.S. $1, WHICHEVER IS GREATER. THESE LIMITATIONS
//     SHALL APPLY NOTWITHSTANDING ANY FAILURE OF ESSENTIAL PURPOSE OF ANY
//     LIMITED REMEDY.
// :>
//

////////////////////////////////////////////////////////////////////////////////
/// \file Stats.c
/// \brief Support for EPON statistics
///
////////////////////////////////////////////////////////////////////////////////

#include <stdio.h>
#include "ethswctl_api.h"
#include "eponctl_api.h"
#include "EponDevInfo.h"
#include "OsAstMsgQ.h"
#include "OsAstEvt.h"
#include "TkOs.h"
#include "Stats.h"
#include "PonConfigDb.h"
#include "UniConfigDb.h"
#include "maclimit_api.h"
#include "AlarmCodes.h"
#include "OamIeeeEvent.h"
#include "OamOnu.h"
#if defined(BRCM_CMS_BUILD) || defined(BRCM_BDK_BUILD)
#if defined(DPOE_OAM_BUILD)
#include "RdkEponDm.h"
#endif
#endif

typedef enum
{
    EthStatsIdOffsetRxBytes,             // rx_byte
    EthStatsIdOffsetRxFrames,            // rx_packet
    EthStatsIdOffsetRxFrame64,           // rx_frame_64
    EthStatsIdOffsetRxFrame65_127,       // rx_frame_65_127
    EthStatsIdOffsetRxFrame128_255,      // rx_frame_128_255
    EthStatsIdOffsetRxFrame256_511,      // rx_frame_256_511
    EthStatsIdOffsetRxFrame512_1023,     // rx_frame_512_1023
    EthStatsIdOffsetRxFrame1024_1518,    // rx_frame_1024_1518
    EthStatsIdOffsetRxFrame1519_mtu,     // rx_frame_1519_mtu
    EthStatsIdOffsetRxFrameMcast,        // rx_multicast_packet
    EthStatsIdOffsetRxFrameBcast,        // rx_broadcast_packet
    EthStatsIdOffsetRxFrameUcast,        // rx_unicast_packet
    EthStatsIdOffsetRxAlignErr,          // rx_alignment_error
    EthStatsIdOffsetRxLenErr,            // rx_frame_length_error
    EthStatsIdOffsetRxCodeErr,           // rx_code_error
    EthStatsIdOffsetRxSenseErr,          // rx_carrier_sense_error
    EthStatsIdOffsetRxFcsErr,            // rx_fcs_error
    EthStatsIdOffsetRxTooShort,          // rx_undersize_packet
    EthStatsIdOffsetRxTooLong,           // rx_oversize_packet
    EthStatsIdOffsetRxFrags,             // rx_fragments
    EthStatsIdOffsetRxJabber,            // rx_jabber
    EthStatsIdOffsetRxOverFlow,          // rx_overflow
    EthStatsIdOffsetRxControlFrame,      //rx_control_frame
    EthStatsIdOffsetRxPauseControlFrame, //rx_pause_control_frame
    EthStatsIdOffsetRxUnknownOpcode,     //rx_unknown_opcode

    EthStatsIdOffsetTxBytes,              // tx_byte
    EthStatsIdOffsetTxFrames,             // tx_packet
    EthStatsIdOffsetTxFrame64,            // tx_frame_64
    EthStatsIdOffsetTxFrame65_127,        // tx_frame_65_127
    EthStatsIdOffsetTxFrame128_255,       // tx_frame_128_255
    EthStatsIdOffsetTxFrame256_511,       // tx_frame_256_511
    EthStatsIdOffsetTxFrame512_1023,      // tx_frame_512_1023
    EthStatsIdOffsetTxFrame1024_1518,     // tx_frame_1024_1518
    EthStatsIdOffsetTxFrame1519_mtu,      // tx_frame_1519_mtu
    EthStatsIdOffsetTxFcsErr,             // tx_fcs_error
    EthStatsIdOffsetTxFrameMcast,         // tx_multicast_packet
    EthStatsIdOffsetTxFrameBcast,         // tx_broadcast_packet
    EthStatsIdOffsetTxFrameUcast,         // tx_unicast_packet
    EthStatsIdOffsetTxCollision,          // tx_total_collision
    EthStatsIdOffsetTxJabber,             // tx_jabber_frame
    EthStatsIdOffsetTxTooLong,            // tx_oversize_frame
    EthStatsIdOffsetTxTooShort,           // tx_undersize_frame
    EthStatsIdOffsetTxFrags,              // tx_fragments_frame
    EthStatsIdOffsetTxError,              // tx_error
    EthStatsIdOffsetTxUnderRun,           // tx_underrun
    EthStatsIdOffsetTxExcessiveCollision, // tx_excessive_collision
    EthStatsIdOffsetTxLateCollision,      // tx_late_collision
    EthStatsIdOffsetTxSingleCollision,    // tx_single_collision
    EthStatsIdOffsetTxMultipleCollision,  // tx_multiple_collision
    EthStatsIdOffsetTxPauseControlFrame,  // tx_pause_control_frame
    EthStatsIdOffsetTxDeferralPacket,     // tx_deferral_packet
    EthStatsIdOffsetTxControlFrame,       // tx_control_frame
    EthStatsIdOffsetTxExcessiveDeferral,  // tx_excessive_deferral

    EthStatsIdOffsetNum,

    EthStatsIdOffsetPortRxTooLong,
    EthStatsIdOffsetPortRxTooShort,
    EthStatsIdOffsetPortRxDropped,
    EthStatsIdOffsetPortTxDropped,

    EthStatsIdOffsetPortNum
} EthStatsIdOffset;

typedef struct
{
    StatThd statsEthThd[StatIdNumStats];
} PACK StatsThdEth;

typedef struct
{
    StatsAlarm statsAlmEth[StatIdNumStats];
} PACK StatsAlmEth;

typedef struct
{
    EthStatsIdOffset offset;
    U8 initialized; // mark the statid is mapped.
} PACK EmacStatIdMap;

static EmacStatIdMap mapStatsIdToEmac[] =
{
    //StatIdFirst
    // Rx stats
    //StatIdRxFirst = StatIdFirst
    //StatIdBytesRx = StatIdRxFirst
    [StatIdBytesRx]                    = {EthStatsIdOffsetRxBytes,                 1},
    [StatIdTotalFramesRx]              = {EthStatsIdOffsetRxFrames,                1},
    [StatIdUnicastFramesRx]            = {EthStatsIdOffsetRxFrameUcast,            1},
    [StatIdMcastFramesRx]              = {EthStatsIdOffsetRxFrameMcast,            1},
    [StatIdBcastFramesRx]              = {EthStatsIdOffsetRxFrameBcast,            1},
    [StatIdFcsErr]                     = {EthStatsIdOffsetRxFcsErr,                1},
    [StatIdCrc8Err]                    = {EthStatsIdOffsetNum,                     1},
    [StatIdLineCodeErr]                = {EthStatsIdOffsetRxCodeErr,               1},
    [StatIdFrameTooShort]              = {EthStatsIdOffsetRxTooShort,              1},
    [StatIdFrameTooLong]               = {EthStatsIdOffsetRxTooLong,               1},
    [StatIdInRangeLenErr]              = {EthStatsIdOffsetRxLenErr,                1},
    [StatIdOutRangeLenErr]             = {EthStatsIdOffsetNum,                     1},
    [StatIdAlignErr]                   = {EthStatsIdOffsetRxAlignErr,              1},

    // bin sizes available on Ethernet ports only
    [StatIdRx64Bytes]                  = {EthStatsIdOffsetRxFrame64,               1},
    [StatIdRx65_127Bytes]              = {EthStatsIdOffsetRxFrame65_127,           1},
    [StatIdRx128_255Bytes]             = {EthStatsIdOffsetRxFrame128_255,          1},
    [StatIdRx256_511Bytes]             = {EthStatsIdOffsetRxFrame256_511,          1},
    [StatIdRx512_1023Bytes]            = {EthStatsIdOffsetRxFrame512_1023,         1},
    [StatIdRx1024_1518Bytes]           = {EthStatsIdOffsetRxFrame1024_1518,        1},
    [StatIdRx1519PlusBytes]            = {EthStatsIdOffsetRxFrame1519_mtu,         1},
    [StatIdRx2048_4095Bytes]           = {EthStatsIdOffsetNum,                     1},
    [StatIdRx4096_9216Bytes]           = {EthStatsIdOffsetNum,                     1},
    [StatIdRx9216PlusBytes]            = {EthStatsIdOffsetNum,                     1},
    [StatIdRxFramesDropped]            = {EthStatsIdOffsetPortRxDropped,           1},
    [StatIdRxBytesDropped]             = {EthStatsIdOffsetNum,                     1},
    [StatIdRxBytesDelayed]             = {EthStatsIdOffsetNum,                     1},
    [StatIdRxMaxDelay]                 = {EthStatsIdOffsetNum,                     1},
    [StatIdRxDelayThresh]              = {EthStatsIdOffsetNum,                     1},

    [StatIdRxPauseFrames]              = {EthStatsIdOffsetRxPauseControlFrame,     1},
    [StatIdRxControlFrames]            = {EthStatsIdOffsetRxControlFrame,          1},
    [StatIdErrFrames]                  = {EthStatsIdOffsetNum,                     1},
    [StatIdErrFramePeriods]            = {EthStatsIdOffsetNum,                     1},
    [StatIdErrFrameSummary]            = {EthStatsIdOffsetNum,                     1},

    [StatIdMpcpRxMacCtrlFrames]        = {EthStatsIdOffsetNum,                     1},
    [StatIdMpcpRxGate]                 = {EthStatsIdOffsetNum,                     1},
    [StatIdMpcpRxRegister]             = {EthStatsIdOffsetNum,                     1},
    [StatIdMpcpRxOamFrames]            = {EthStatsIdOffsetNum,                     1},
    [StatIdMpcpRxOamBytes]             = {EthStatsIdOffsetNum,                     1},

    //StatIdNumRxStats,

    // Tx stats
    //StatIdTxFirst = StatIdNumRxStats
    //StatIdBytesTx = StatIdTxFirst
    [StatIdBytesTx]                    = {EthStatsIdOffsetTxBytes,                 1},
    [StatIdTotalFramesTx]              = {EthStatsIdOffsetTxFrames,                1},
    [StatIdUnicastFramesTx]            = {EthStatsIdOffsetTxFrameUcast,            1},
    [StatIdMcastFramesTx]              = {EthStatsIdOffsetTxFrameMcast,            1},
    [StatIdBcastFramesTx]              = {EthStatsIdOffsetTxFrameBcast,            1},
    [StatIdSingleColl]                 = {EthStatsIdOffsetTxSingleCollision,       1},
    [StatIdMultiColl]                  = {EthStatsIdOffsetTxMultipleCollision,     1},
    [StatIdLateColl]                   = {EthStatsIdOffsetTxLateCollision,         1},
    [StatIdFrAbortXsColl]              = {EthStatsIdOffsetTxExcessiveCollision,    1},

    // bin sizes available on Ethernet ports only
    [StatIdTx64Bytes]                  = {EthStatsIdOffsetTxFrame64,               1},
    [StatIdTx65_127Bytes]              = {EthStatsIdOffsetTxFrame65_127,           1},
    [StatIdTx128_255Bytes]             = {EthStatsIdOffsetTxFrame128_255,          1},
    [StatIdTx256_511Bytes]             = {EthStatsIdOffsetTxFrame256_511,          1},
    [StatIdTx512_1023Bytes]            = {EthStatsIdOffsetTxFrame512_1023,         1},
    [StatIdTx1024_1518Bytes]           = {EthStatsIdOffsetTxFrame1024_1518,        1},
    [StatIdTx1519PlusBytes]            = {EthStatsIdOffsetTxFrame1519_mtu,         1},
    [StatIdTx2048_4095Bytes]           = {EthStatsIdOffsetNum,                     1},
    [StatIdTx4096_9216Bytes]           = {EthStatsIdOffsetNum,                     1},
    [StatIdTx9216PlusBytes]            = {EthStatsIdOffsetNum,                     1},
    [StatIdTxFramesDropped]            = {EthStatsIdOffsetPortTxDropped,           1},
    [StatIdTxBytesDropped]             = {EthStatsIdOffsetNum,                     1},
    [StatIdTxBytesDelayed]             = {EthStatsIdOffsetNum,                     1},
    [StatIdTxMaxDelay]                 = {EthStatsIdOffsetNum,                     1},
    [StatIdTxDelayThresh]              = {EthStatsIdOffsetNum,                     1},
    [StatIdTxUpUnusedBytes]            = {EthStatsIdOffsetNum,                     1},
    [StatIdTxPauseFrames]              = {EthStatsIdOffsetTxPauseControlFrame,     1},
    [StatIdTxControlFrames]            = {EthStatsIdOffsetTxControlFrame,          1},
    [StatIdTxDeferredFrames]           = {EthStatsIdOffsetTxDeferralPacket,        1},
    [StatIdTxExcessiveDeferralFrames]  = {EthStatsIdOffsetTxExcessiveDeferral,     1},

    [StatIdMpcpTxMacCtrlFrames]        = {EthStatsIdOffsetNum,                     1},
    [StatIdMpcpTxRegAck]               = {EthStatsIdOffsetNum,                     1},
    [StatIdMpcpTxRegRequest]           = {EthStatsIdOffsetNum,                     1},
    [StatIdMpcpTxReport]               = {EthStatsIdOffsetNum,                     1},
    [StatIdMpcpTxOamFrames]            = {EthStatsIdOffsetNum,                     1},
    [StatIdMpcpTxOamBytes]             = {EthStatsIdOffsetNum,                     1},

    [StatIdL2cpFramesRx]               = {EthStatsIdOffsetNum,                     1},
    [StatIdL2cpOctetsRx]               = {EthStatsIdOffsetNum,                     1},
    [StatIdL2cpFramesTx]               = {EthStatsIdOffsetNum,                     1},
    [StatIdL2cpOctetsTx]               = {EthStatsIdOffsetNum,                     1},
    [StatIdL2cpFramesDiscarded]        = {EthStatsIdOffsetNum,                     1},
    [StatIdL2cpOctetsDiscarded]        = {EthStatsIdOffsetNum,                     1},
    [StatIdL2ErrorsTx]                 = {EthStatsIdOffsetNum,                     1},
    [StatIdL2ErrorsRx]                 = {EthStatsIdOffsetNum,                     1},

    [StatIdEponIfRxFecCorrBlocks]      = {EthStatsIdOffsetNum,                     1},
    [StatIdEponIfRxFecUnCorrBlocks]    = {EthStatsIdOffsetNum,                     1},

    [StatIdEponIfRxGoodFrames]         = {EthStatsIdOffsetNum,                     1},
    [StatIdEponIfRxErroredFrames]      = {EthStatsIdOffsetNum,                     1},
    [StatIdEponIfRx64b66bErr]          = {EthStatsIdOffsetNum,                     1},
    [StatIdEponIfRxFrms]               = {EthStatsIdOffsetNum,                     1},
    [StatIdEponIfRxCwErr]              = {EthStatsIdOffsetNum,                     1},
    [StatIdEponIfRxSecAbortFrames]     = {EthStatsIdOffsetNum,                     1},
    [StatIdEponIfTxDataFrames]         = {EthStatsIdOffsetNum,                     1},
    [StatIdEponIfTxMpcpFrames]         = {EthStatsIdOffsetNum,                     1},
    [StatIdEponIfTxOamFrames]          = {EthStatsIdOffsetNum,                     1},
    [StatIdEponIfTxOverSizeFrames]     = {EthStatsIdOffsetNum,                     1},
    [StatIdEponIfRxFecFrames]          = {EthStatsIdOffsetNum,                     1},
    [StatIdEponIfRxNonFecFrames]       = {EthStatsIdOffsetNum,                     1},
    [StatIdEponIfRxFecNoErrBlocks]     = {EthStatsIdOffsetNum,                     1},
    [StatIdEponIfTxFrames]             = {EthStatsIdOffsetNum,                     1},
    [StatIdEponIfTxNonFecFrames]       = {EthStatsIdOffsetNum,                     1},
    [StatIdEponIfTxFecFrames]          = {EthStatsIdOffsetNum,                     1},
    [StatIdEponIfRxFecCorrBytes]       = {EthStatsIdOffsetNum,                     1},
    [StatIdEponIfRxFecBytes]           = {EthStatsIdOffsetNum,                     1}
    //StatIdNumStats
};

static StatsCntOne epon_stat[StatIdNumStats] = {{0}};
static StatsCntOne link_stat[TkOnuNumTotalLlids][StatIdNumStats] = {{{0}}};
static struct emac_stats *emac_stat;
static L2cpStats *port_l2cp_stat;
static StatThd statsThdEpon[StatIdNumStats];
static StatThd statsThdLink[TkOnuMaxBiDirLlids][StatIdNumStats];
static StatsThdEth *statsThdEth;
static OptStatThd statsThdOpt[optStatIdNum];
static StatsAlarm statsAlmEpon[StatIdNumStats] = {{0}};
static StatsAlarm statsAlmLink[TkOnuMaxBiDirLlids][StatIdNumStats];
static StatsAlmEth *statsAlmEth;
static OptStatsAlarm statsAlmOpt[optStatIdNum];
BOOL statsInitDone = FALSE;
MacTableOverflowAlarm *macTableOverflowAlmPort; //user port
BOOL macTableOverflowAlmEponRaised = FALSE;     //pon port
BOOL macTableOverflowAlmOnuRaised = FALSE;      //onu

static BOOL isStatsAlmRaise(U64 val, U32 thd, const StatsAlarm *almInfo)
{
    return ((val >= thd) && (!almInfo->raised));
}

static BOOL isStatsAlmClear(U64 val, U32 thd, const StatsAlarm *almInfo)
{
    return ((val <= thd) && (almInfo->raised));
}

static void CheckStatsThdAlm(StatId id, U8 inst, const StatThd *thd,
                             StatsAlarm *alm, U64 curData)
{
    U64 tmpData;

    if (thd->raise == 0)
    {
        alm->lastVal = curData;
        return;
    }
    tmpData = (curData > alm->lastVal) ? (curData - alm->lastVal) : 0;

    if (isStatsAlmRaise(tmpData, thd->raise, alm))
    {
        alm->periodVal = tmpData;
        alm->raised = TRUE;
#if defined(BRCM_CMS_BUILD) || defined(BRCM_BDK_BUILD)
#if defined(DPOE_OAM_BUILD)
        if (id == StatIdEponIfRxFecUnCorrBlocks && inst == OsAstStatEponInst(0))
        {
            if (EponDevGetOnuType() == EponOnuHgu)
            {
                dmRdkEpon_setAlarmDataModel(AlmNumConditions, TRUE, OsAstStatEponInst(0), id);
            }
        }
#endif
#endif
        OsAstMsgQSet(OnuAssertStatId(id), inst, id);
    }
    if (isStatsAlmClear(tmpData, thd->clear, alm))
    {
        alm->periodVal = tmpData;
        alm->raised = FALSE;
#if defined(BRCM_CMS_BUILD) || defined(BRCM_BDK_BUILD)
#if defined(DPOE_OAM_BUILD)
        if (id == StatIdEponIfRxFecUnCorrBlocks && inst == OsAstStatEponInst(0))
        {
            if (EponDevGetOnuType() == EponOnuHgu)
            {
                dmRdkEpon_setAlarmDataModel(AlmNumConditions, FALSE, OsAstStatEponInst(0), id);
            }
        }
#endif
#endif
        OsAstMsgQClr(OnuAssertStatId(id), inst, id);
    }
    alm->lastVal = curData;
}

static void CheckStatsAlmEpon(BOOL isFirst)
{
    U32 i;

    if (isFirst)
    {
        for (i = 0; i < StatIdNumStats; i++)
        {
            statsAlmEpon[i].lastVal = epon_stat[i].statsVal;
        }
        return;
    }

    for (i = 0; i < StatIdNumStats; i++)
    {
        CheckStatsThdAlm(i, OsAstStatEponInst(0), &statsThdEpon[i], &statsAlmEpon[i],
                         epon_stat[i].statsVal);
    }
}

static BOOL isOptStatsAlmRaise(U32 val, U32 thd, const OptStatsAlarm *almInfo)
{
    return ((val >= thd) && (!almInfo->raised));
}

static BOOL isOptStatsAlmClear(U32 val, U32 thd, const OptStatsAlarm *almInfo)
{
    return ((val <= thd) && (almInfo->raised));
}

static void CheckOptStatsThdAlm(OptStatId id, U8 inst, const OptStatThd *thd, OptStatsAlarm *alm)
{
    Bool result = FALSE;
    U16 val = 0;

    if (thd->raise == 0)
    {
        return;
    }

    switch (id)
    {
        case optStatIdTemperature:
            result = optical_temp(&val);
            break;

        case optStatIdVcc:
            result = optical_vcc(&val);
            break;

        case optStatIdTxBias:
            result = optical_bias(&val);
            break;

        case optStatIdTxPower:
            result = optical_txpower(&val);
            break;

        case optStatIdRxPower:
            result = optical_rxpower(&val);
            break;

        default:
            break;
    }

    if (result)
    {
        if (isOptStatsAlmRaise(val, thd->raise, alm))
        {
            alm->raised = TRUE;
            OsAstMsgQSet(OsAssertOptStatId(id), inst, 0);
        }

        if (isOptStatsAlmClear(val, thd->clear, alm))
        {
            alm->raised = FALSE;
            OsAstMsgQClr(OsAssertOptStatId(id), inst, 0);
        }
    }
    else
    {
        EponSdkError("optical stat %d read failed\n", id);
    }
}

static void CheckStatsAlmOpt()
{
    U32 i;

    for (i = 0; i < optStatIdNum; i++)
    {
        CheckOptStatsThdAlm(i, OsAstStatOptInst(0), &statsThdOpt[i], &statsAlmOpt[i]);
    }
}

static void CheckStatsAlmLink(U8 link, BOOL isFirst)
{
    U32 i;

    if (isFirst)
    {
        for (i = 0; i < StatIdNumStats; i++)
        {
            statsAlmLink[link][i].lastVal = link_stat[link][i].statsVal;
        }
        return;
    }

    for (i = 0; i < StatIdNumStats; i++)
    {
        CheckStatsThdAlm(i,
                         OsAstStatLinkInst(link),
                         &statsThdLink[link][i],
                         &statsAlmLink[link][i],
                         link_stat[link][i].statsVal);
    }
}

static void CheckStatsAlmEth(TkOnuEthPort port, BOOL isFirst)
{
    U32 i;
    U64 tmpVal;
    if (isFirst)
    {
        for (i = 0; i < StatIdNumStats; i++)
        {
            if (StatsGetEth(port, i, &tmpVal))
            {
                statsAlmEth[port].statsAlmEth[i].lastVal = tmpVal;
            }
        }
        return;
    }

    for (i = 0; i < StatIdNumStats; i++)
    {
        if (StatsGetEth(port, i, &tmpVal))
        {
            CheckStatsThdAlm(i,
                             OsAstStatPortInst(port),
                             &statsThdEth[port].statsEthThd[i],
                             &statsAlmEth[port].statsAlmEth[i],
                             tmpVal);
        }
    }
}

static void CheckErroredFramePeriod(void)
{
    static U64 framePeriodLastVal = 0;
    static U64 errPeriodLastVal = 0;
    static U64 erroredPeriodVal = 0;
    U64 framePeriodtVal;

    framePeriodtVal = epon_stat[StatIdTotalFramesRx].statsVal - framePeriodLastVal;
    erroredPeriodVal = epon_stat[StatIdErrFrames].statsVal - errPeriodLastVal;

    if (framePeriodtVal >= Max10GbEFramesPer100Ms * 10)
    {
        framePeriodLastVal = epon_stat[StatIdTotalFramesRx].statsVal;
        errPeriodLastVal = epon_stat[StatIdErrFrames].statsVal;
        epon_stat[StatIdErrFramePeriods].statsVal = erroredPeriodVal;
    }
}

static void CheckErroredFrameSecondsSummary(void)
{
    static U64 errFrameSecondsLastVal = 0;
    static U64 sTick = 0;
    U64 errorPeriodtVal;
    static U64 errorSummary = 0;

    errorPeriodtVal = epon_stat[StatIdErrFrames].statsVal - errFrameSecondsLastVal;
    if (errorPeriodtVal)
    {
        errorSummary++;
        errFrameSecondsLastVal = epon_stat[StatIdErrFrames].statsVal;
    }

    /*refer to IEEE 57.5.3.4, The default value is 60 seconds.*/
    if (sTick % 60 == 0)
    {
        epon_stat[StatIdErrFrameSummary].statsVal = errorSummary;
        errorSummary = 0;
    }

    sTick++;
}

static void StatsEponIeeeEventUpdate()
{
    CheckErroredFramePeriod();
    CheckErroredFrameSecondsSummary();
}

void StatsTimerHandle1s(void)
{
    TkOnuEthPort port;
    int rc;
    U8 id;
    U8 link, maxLinks, onlineLinks;
    static BOOL isFirst = TRUE;
    U16 LlidValue = 0;
    U16 McastIdx;
    U16 MaxLlidNum = 0;

    if (!statsInitDone)
    {
        return;
    }

    memset(&epon_stat, 0, sizeof(StatsCntOne) * StatIdNumStats);

    for (id = 0; id < StatIdNumStats; id++)
    {
        epon_stat[id].statsId = id;
    }

    rc = eponStack_CtlPonStatsGet(epon_stat, StatIdNumStats);
    if (rc < 0)
    {
        EponSdkError("read epon stats fail\n");
    }

#ifdef CONFIG_EPON_10G_SUPPORT
    rc = eponStack_CtlXpcs32StatsGet(&epon_stat[StatIdEponIfRxFecUnCorrBlocks], 1);
    if (rc < 0)
    {
        EponSdkError("read xpcs32 stats fail\n");
    }
#endif

    StatsEponIeeeEventUpdate();

    CheckStatsAlmEpon(isFirst);
    CheckStatsAlmOpt();
    eponStack_CfgLinkNum(EponGetOpe, &maxLinks, &onlineLinks);

    for (link = 0; link < maxLinks; link++)
    {
        memset(&link_stat[link], 0, sizeof(StatsCntOne) * StatIdNumStats);

        for (id = 0; id < StatIdNumStats; id++)
        {
            link_stat[link][id].statsId = id;
        }
        rc = eponStack_CtlLinkStatsGet(link, link_stat[link], StatIdNumStats);
        CheckStatsAlmLink(link, isFirst);
    }

    if (eponStack_CtlGetMaxPhyLlidNum(&MaxLlidNum) != 0)
    {
        EponSdkError("GetMaxPhyLlidNum fail!\n");
    }
    else
    {
        for (McastIdx = 0; McastIdx < MaxLlidNum; McastIdx++)
        {
            if (eponStack_CtlGetMcast(0, &LlidValue,
                &McastIdx, ActGetMcastLlidByMcastIdx)!= 0)
            {
                EponSdkError("GetMcastLlid fail!\n");
                continue;
            }
            if (InvalidPhyLlid != LlidValue)
            {
                memset(&link_stat[McastIdx], 0, sizeof(StatsCntOne) * StatIdNumStats);

                for (id = 0; id < StatIdNumStats; id++)
                {
                    link_stat[McastIdx][id].statsId = id;
                }
                rc = eponStack_CtlLinkStatsGet(McastIdx, link_stat[McastIdx], StatIdNumStats);
            }
        }
    }
    for (port = 0; port < UniCfgDbGetActivePortCount(); port++)
    {
        rc = EponDevIsPhysicalPort(port);

        if (rc)
        {
            rc = bcm_stat_get_emac_by_name(EponGetUniRealIfName(port), &emac_stat[port], 0);
            rc = eponStack_CtlL2cpStatsGet(port, &port_l2cp_stat[port]);
            CheckStatsAlmEth(port, isFirst);
        }
    }
    isFirst = FALSE;
} // Stats1sTimer

static void StatsGetEponIf(StatId id, U64 *dst)
{
    StatsCntOne stat;
    int err;

    stat.statsId = id;
#ifdef CONFIG_EPON_10G_SUPPORT
    if (EponDevGetDnPonRate() == LaserRate10G)
    {
        err = eponStack_CtlXifStatsGet(&stat, 1);
    }
    else
#endif
    {
        err = eponStack_CtlLifStatsGet(&stat, 1);
    }

    if (err != 0)
        EponSdkError("get pon if stats fail\n");
    else
        *dst = stat.statsVal;
}

BOOL StatsGetEpon(StatId id, U64 *dst)
{
    if (id >= StatIdNumStats)
    {
        return FALSE;
    }
    if ((id == StatIdCrc8Err) || (id == StatIdFrameTooShort))
    {
        StatsGetEponIf(id, dst);
    }
    else if (id <= StatIdMaxTxStats)
    {
        *dst = epon_stat[id].statsVal;
    }
    else
    {
        switch (id)
        {
            case StatIdL2cpFramesRx:
                *dst = epon_stat[id].statsVal;
                break;
            case StatIdL2cpOctetsRx:
                *dst = epon_stat[id].statsVal;
                break;
            case StatIdL2cpFramesTx:
                *dst = epon_stat[id].statsVal;
                break;
            case StatIdL2cpOctetsTx:
                *dst = epon_stat[id].statsVal;
                break;
            case StatIdL2cpFramesDiscarded:
                *dst = epon_stat[id].statsVal;
                break;
            case StatIdL2cpOctetsDiscarded:
                *dst = epon_stat[id].statsVal;
                break;
            case StatIdL2ErrorsTx:
                *dst = epon_stat[StatIdTxFramesDropped].statsVal;
                break;
            case StatIdL2ErrorsRx:
                *dst = epon_stat[StatIdFcsErr].statsVal + epon_stat[StatIdFrameTooShort].statsVal +
                       epon_stat[StatIdFrameTooLong].statsVal;
                break;
            default:
                break;
        }
    }
    return TRUE;
}

BOOL StatsGetLink(LinkIndex link, StatId id, U64 *dst)
{
    if (id >= StatIdNumStats)
    {
        return FALSE;
    }

    *dst = link_stat[link][id].statsVal;
    return TRUE;
}

BOOL StatsGetEth(TkOnuEthPort port, StatId id, U64 *dst)
{
    if ((port >= UniCfgDbGetActivePortCount()) || (id >= StatIdNumStats))
    {
        return FALSE;
    }

    if (id <= StatIdMaxTxStats)
    {
        if (mapStatsIdToEmac[id].offset < EthStatsIdOffsetNum)
        {
            *dst = *(((U64 *)(&emac_stat[port])) + mapStatsIdToEmac[id].offset);
        }
        else
        {
            /* DPoE doesn't require port Tx, Rx Dropped statisitcs, to keep here processing fast, assign the value 0*/
            switch (mapStatsIdToEmac[id].offset)
            {
                case EthStatsIdOffsetPortRxDropped:
                    *dst = 0;
                    break;
                case EthStatsIdOffsetPortTxDropped:
                    *dst = 0;
                    break;
                default:
                    break;
            }
        }
        return TRUE;
    }
    else
    {
        switch (id)
        {
            case StatIdL2cpFramesRx:
                *dst = port_l2cp_stat[port].rxL2cpFrames;
                break;
            case StatIdL2cpOctetsRx:
                *dst = port_l2cp_stat[port].rxL2cpBytes;
                break;
            case StatIdL2cpFramesTx:
                *dst = port_l2cp_stat[port].txL2cpFrames;
                break;
            case StatIdL2cpOctetsTx:
                *dst = port_l2cp_stat[port].txL2cpBytes;
                break;
            case StatIdL2cpFramesDiscarded:
                *dst = port_l2cp_stat[port].rxL2cpFramesDropped;
                break;
            case StatIdL2cpOctetsDiscarded:
                *dst = port_l2cp_stat[port].rxL2cpBytesDropped;
                break;
            case StatIdL2ErrorsRx:
                *dst = emac_stat[port].rx_alignment_error + emac_stat[port].rx_frame_length_error +
                       emac_stat[port].rx_code_error + emac_stat[port].rx_carrier_sense_error +
                       emac_stat[port].rx_fcs_error;
                break;
            case StatIdL2ErrorsTx:
                *dst = emac_stat[port].tx_error;
                break;

            default:
                break;
        }
        return TRUE;
    }
    return FALSE;
} // StatsGetEth

BOOL StatsAlmValGetEpon(StatId id, StatsAlarm *alarm)
{
    if (id >= StatIdNumStats)
    {
        return FALSE;
    }

    alarm->periodVal = statsAlmEpon[id].periodVal;
    alarm->raised = statsAlmEpon[id].raised;
    return TRUE;
}

BOOL StatsThdGetEpon(StatId id, StatThdVal *val)
{
    if (id >= StatIdNumStats)
    {
        return FALSE;
    }

    val->raise = statsThdEpon[id].raise;
    val->clear = statsThdEpon[id].clear;
    return TRUE;
}

BOOL StatsThdGetLink(LinkIndex link, StatId id, StatThdVal *val)
{
    if (id >= StatIdNumStats)
    {
        return FALSE;
    }

    val->raise = statsThdLink[link][id].raise;
    val->clear = statsThdLink[link][id].clear;
    return TRUE;
}

BOOL StatsThdGetEth(TkOnuEthPort port, StatId id, StatThdVal *val)
{
    if ((port >= UniCfgDbGetActivePortCount()) || (id >= StatIdNumStats))
    {
        return FALSE;
    }

    val->raise = statsThdEth[port].statsEthThd[id].raise;
    val->clear = statsThdEth[port].statsEthThd[id].clear;
    return TRUE;
}

BOOL StatsThdGetOpt(OptStatId id, StatThdVal *val)
{
    if (id >= optStatIdNum)
    {
        return FALSE;
    }
    val->raise = statsThdOpt[id].raise;
    val->clear = statsThdOpt[id].clear;
    return TRUE;
}

BOOL StatsThdSetEpon(StatId id, const StatThdVal *val)
{
    if (id >= StatIdNumStats)
    {
        return FALSE;
    }

    statsThdEpon[id].raise = val->raise;
    statsThdEpon[id].clear = val->clear;
    if (val->raise == 0)
    {
        statsAlmEpon[id].raised = FALSE;
        OnuOsAssertClr(OnuAssertStatId(id), OsAstStatEponInst(0));
#if defined(BRCM_CMS_BUILD) || defined(BRCM_BDK_BUILD)
#if defined(DPOE_OAM_BUILD)
        if (id == StatIdEponIfRxFecUnCorrBlocks)
        {
            if (EponDevGetOnuType() == EponOnuHgu)
            {
                dmRdkEpon_setAlarmDataModel(AlmNumConditions, FALSE, OsAstStatEponInst(0), id);
            }
        }
#endif
#endif
    }
    return TRUE;
}

BOOL StatsThdSetLink(LinkIndex link, StatId id, const StatThdVal *val)
{
    if (id >= StatIdNumStats)
    {
        return FALSE;
    }

    statsThdLink[link][id].raise = val->raise;
    statsThdLink[link][id].clear = val->clear;
    if (val->raise == 0)
    {
        statsAlmLink[link][id].raised = FALSE;
        OnuOsAssertClr(OnuAssertStatId(id), OsAstStatLinkInst(link));
    }
    return TRUE;
}

BOOL StatsThdSetEth(TkOnuEthPort port, StatId id, const StatThdVal *val)
{
    if ((port >= UniCfgDbGetActivePortCount()) || (id >= StatIdNumStats))
    {
        return FALSE;
    }

    statsThdEth[port].statsEthThd[id].raise = val->raise;
    statsThdEth[port].statsEthThd[id].clear = val->clear;
    if (val->raise == 0)
    {
        statsAlmEth[port].statsAlmEth[id].raised = FALSE;
        OnuOsAssertClr(OnuAssertStatId(id), OsAstStatPortInst(port));
    }
    return TRUE;
}

BOOL StatsThdSetOpt(OptStatId id, const StatThdVal *val)
{
    if (id >= optStatIdNum)
    {
        return FALSE;
    }

    statsThdOpt[id].raise = val->raise;
    statsThdOpt[id].clear = val->clear;
    if (val->raise == 0)
    {
        statsAlmOpt[id].raised = FALSE;
        OnuOsAssertClr(OsAssertOptStatId(id), OsAstStatOptInst(0));
    }
    return TRUE;
}

void StatsMacTableOverflowAlm(char *ifname, OnuAssertId almId, BOOL *almRaised, U8 inst)
{
    struct mac_limit mac_limit = {0};
    int rc = 0;

    rc = mac_limit_get(ifname, &mac_limit);
    if (!rc)
    {
        if (mac_limit.enable && mac_limit.learning_max && mac_limit.drop_count &&
            (mac_limit.learning_count >= mac_limit.learning_max))
        {
            if (!*almRaised)
            {
                OsAstMsgQSet(almId, inst, mac_limit.learning_max);
                *almRaised = TRUE;
            }
        }
        else
        {
            if (*almRaised)
            {
                OsAstMsgQClr(almId, inst, mac_limit.learning_max);
                *almRaised = FALSE;
            }
        }
    }
}

static void InitStatsOnce(void)
{
    emac_stat = (struct emac_stats *)malloc(sizeof(struct emac_stats)*UniCfgDbGetActivePortCount());
    if (emac_stat == NULL)
    {
        EponSdkPrint("no memory for emac stats!\n");
    }

    port_l2cp_stat = (L2cpStats *)malloc(sizeof(L2cpStats) * UniCfgDbGetActivePortCount());
    if (port_l2cp_stat == NULL)
    {
        EponSdkPrint("no memory for enetx lan port stats!\n");
    }

    statsThdEth = (StatsThdEth *)malloc(sizeof(StatsThdEth) * UniCfgDbGetActivePortCount());
    if (statsThdEth == NULL)
    {
        EponSdkPrint("no memory for stats thd!\n");
    }

    statsAlmEth = (StatsAlmEth *)malloc(sizeof(StatsAlmEth) * UniCfgDbGetActivePortCount());
    if (statsAlmEth == NULL)
    {
        EponSdkPrint("no memory for stats alarm!\n");
    }

    macTableOverflowAlmPort = (MacTableOverflowAlarm *)malloc(sizeof(MacTableOverflowAlarm)*(UniCfgDbGetActivePortCount()));
    if (macTableOverflowAlmPort == NULL)
    {
        EponSdkPrint("no memory for stats alarm!\n");
    }

    memset(macTableOverflowAlmPort, 0, sizeof(MacTableOverflowAlarm)*(UniCfgDbGetActivePortCount())); //user port
} // StatsInitOnce

static void InitStatsThdVal(void)
{
    memset(&statsThdEpon[0], 0, sizeof(StatThd) * StatIdNumStats);
    memset(&statsThdLink[0][0], 0, sizeof(StatThd) * StatIdNumStats * TkOnuMaxBiDirLlids);
    memset(statsThdEth, 0, sizeof(StatsThdEth) * UniCfgDbGetActivePortCount());
    memset(&statsAlmEpon[0], 0, sizeof(StatsAlarm) * StatIdNumStats);
    memset(&statsAlmLink[0][0], 0, sizeof(StatsAlarm) * StatIdNumStats * TkOnuMaxBiDirLlids);
    memset(statsAlmEth, 0, sizeof(StatsAlmEth) * UniCfgDbGetActivePortCount());
}

static void InitOptStatsThdVal(void)
{
    memset(&statsThdOpt[0], 0, sizeof(OptStatThd) * optStatIdNum);
    memset(&statsAlmOpt[0], 0, sizeof(OptStatsAlarm) * optStatIdNum);
}

void StatsClearAll(void)
{
    TkOnuEthPort port;
    U16 link;
    int rc;

    if (eponStack_CtlPonStatsClear() < 0)
    {
        EponSdkError("clear epon stats fail\n");
    }
    memset(&epon_stat[0], 0, sizeof(StatsCntOne) * StatIdNumStats);

    for (link = 0; link < TkOnuMaxBiDirLlids; link++)
    {
        if (eponStack_CtlLinkStatsClear(link) < 0)
        {
            EponSdkError("clear link %d statistic fail\n", link);
        }
    }
    memset(&link_stat[0][0], 0, sizeof(StatsCntOne) * TkOnuMaxBiDirLlids * StatIdNumStats);

    for (port = 0; port < UniCfgDbGetActivePortCount(); port++)
    {
        if (EponDevDpoePortType(port) == DpoePortTypeUnspecified)
        {
            rc = bcm_stat_clear_emac_by_name(EponGetUniRealIfName(port), 0);
            if (rc < 0)
            {
                EponSdkError("clear %s statistic fail\n", EponGetUniRealIfName(port));
            }
        }
    }
    memset(&emac_stat[0], 0, sizeof(emac_stat[0]) * UniCfgDbGetActivePortCount());

    for (port = 0; port < UniCfgDbGetActivePortCount(); port++)
    {
        if (EponDevDpoePortType(port) == DpoePortTypeUnspecified)
        {
            rc = bcm_stat_port_clear_by_name(EponGetUniRealIfName(port), 0);
            if (rc < 0)
            {
                EponSdkError("clear lan%d statistic fail\n", port);
            }
        }
    }

    rc = eponStack_CtlL2cpStatsClearAll();
    if (rc < 0)
    {
        EponSdkError("clear lan%d statistic fail\n", port);
    }

    memset(&port_l2cp_stat[0], 0, sizeof(port_l2cp_stat[0]) * UniCfgDbGetActivePortCount());
}

static void EmacStatIdMapCheck(void)
{
    StatId id;
    int num;

    num = ARRAYSIZE(mapStatsIdToEmac);
    if (num != StatIdNumStats)
    {
        EponSdkError("BUG, statId mapping error, total:%d, mapped:%d!!!\n", StatIdNumStats, num);
        sleep(1);
        abort();
    }

    for (id = 0; id < StatIdNumStats; id++)
    {
        if (mapStatsIdToEmac[id].initialized == 0)
        {
            EponSdkError("BUG, statId:%d not mapped!!!\n", id);
            sleep(1);
            abort();
        }
    }
}

void StatsInit(void)
{
    if (!statsInitDone)
    {
        EmacStatIdMapCheck();
        InitStatsOnce();
        statsInitDone = TRUE;
    }
    StatsClearAll();
    InitStatsThdVal();
    InitOptStatsThdVal();
} // StatsInit

void StatsClearEponUserLinkStats(U8 link)
{
    if (link < TkOnuMaxBiDirLlids)
    {
        if (eponStack_CtlLinkStatsClear(link) < 0)
        {
            EponSdkError("clear link %d statistic fail\n", link);
        }

        memset(&link_stat[link][0], 0, sizeof(StatsCntOne) * StatIdNumStats);
    }
}

// end Stats.c
