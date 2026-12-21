/*
 *  Copyright 2011, Broadcom Corporation
 *
 * <:copyright-BRCM:2011:proprietary:epon
 *
 *    Copyright (c) 2011 Broadcom
 *    All Rights Reserved
 *
 *  This program is the proprietary software of Broadcom and/or its
 *  licensors, and may only be used, duplicated, modified or distributed pursuant
 *  to the terms and conditions of a separate, written license agreement executed
 *  between you and Broadcom (an "Authorized License").  Except as set forth in
 *  an Authorized License, Broadcom grants no license (express or implied), right
 *  to use, or waiver of any kind with respect to the Software, and Broadcom
 *  expressly reserves all rights in and to the Software and all intellectual
 *  property rights therein.  IF YOU HAVE NO AUTHORIZED LICENSE, THEN YOU HAVE
 *  NO RIGHT TO USE THIS SOFTWARE IN ANY WAY, AND SHOULD IMMEDIATELY NOTIFY
 *  BROADCOM AND DISCONTINUE ALL USE OF THE SOFTWARE.
 *
 *  Except as expressly set forth in the Authorized License,
 *
 *  1. This program, including its structure, sequence and organization,
 *     constitutes the valuable trade secrets of Broadcom, and you shall use
 *     all reasonable efforts to protect the confidentiality thereof, and to
 *     use this information only in connection with your use of Broadcom
 *     integrated circuit products.
 *
 *  2. TO THE MAXIMUM EXTENT PERMITTED BY LAW, THE SOFTWARE IS PROVIDED "AS IS"
 *     AND WITH ALL FAULTS AND BROADCOM MAKES NO PROMISES, REPRESENTATIONS OR
 *     WARRANTIES, EITHER EXPRESS, IMPLIED, STATUTORY, OR OTHERWISE, WITH
 *     RESPECT TO THE SOFTWARE.  BROADCOM SPECIFICALLY DISCLAIMS ANY AND
 *     ALL IMPLIED WARRANTIES OF TITLE, MERCHANTABILITY, NONINFRINGEMENT,
 *     FITNESS FOR A PARTICULAR PURPOSE, LACK OF VIRUSES, ACCURACY OR
 *     COMPLETENESS, QUIET ENJOYMENT, QUIET POSSESSION OR CORRESPONDENCE
 *     TO DESCRIPTION. YOU ASSUME THE ENTIRE RISK ARISING OUT OF USE OR
 *     PERFORMANCE OF THE SOFTWARE.
 *
 *  3. TO THE MAXIMUM EXTENT PERMITTED BY LAW, IN NO EVENT SHALL BROADCOM OR
 *     ITS LICENSORS BE LIABLE FOR (i) CONSEQUENTIAL, INCIDENTAL, SPECIAL,
 *     INDIRECT, OR EXEMPLARY DAMAGES WHATSOEVER ARISING OUT OF OR IN ANY
 *     WAY RELATING TO YOUR USE OF OR INABILITY TO USE THE SOFTWARE EVEN
 *     IF BROADCOM HAS BEEN ADVISED OF THE POSSIBILITY OF SUCH DAMAGES;
 *     OR (ii) ANY AMOUNT IN EXCESS OF THE AMOUNT ACTUALLY PAID FOR THE
 *     SOFTWARE ITSELF OR U.S. $1, WHICHEVER IS GREATER. THESE LIMITATIONS
 *     SHALL APPLY NOTWITHSTANDING ANY FAILURE OF ESSENTIAL PURPOSE OF ANY
 *     LIMITED REMEDY.
 * :>
 */

////////////////////////////////////////////////////////////////////////////////
/// \file EponCmds.c
/// \brief Tk4701 Epon block commands
///
/// Provides basic access functions for the TK4701 Epon block.
///
////////////////////////////////////////////////////////////////////////////////
#include <linux/string.h>
#include "EponCmds.h"
#include "EponMac.h"
#include "EponStats.h"
#include "OntDirector.h"
#include "drv_epon_epn_ag.h"

#define EpnMainInrpNum 32
#define EpnMaxAccumNum 32
#if defined(EPON_10G_DSONLY)
#define XifInrpNum 9
#define LifInrpNum 23
#else
#define XifInrpNum 7
#define LifInrpNum 22
#endif
#define XpcTxInrpNum 7
#define XpcRxInrpNum 29
static U32 EpnL1AccIndex = 0xFFFFFFFF;

char const * const  EpnMainInrpStr[EpnMainInrpNum] =
{
    "intBbhUpFrAbort",
    "intCol2sBurstCapOverFlowPres",
    "intCoEmptyRpt",
    "intCoDrxErrAbortPres",
    "intL2sFifoOverRun",
    "intCo1588TsInt",
    "intCoRptPres",
    "intCoGntPres",
    "intCoDelStaleGnt",
    "intCoGntNonPoll",
    "intCoGntMisalign",
    "intCoGntTooFar",
    "intCoGntInterval",
    "intCoGntDiscovery",
    "intCoGntMissAbort",
    "intCoGntFullAbort",
    "intBadUpFrLen",
    "intUpTardyPacket",
    "intUpRptFrXmt",
    "intBiFifoOverRun",
    "intBurstGntTooBig",
    "intWrGntTooBig",
    "intRcvGntTooBig",
    "intDnStatsOverRun",
    "intUpStatsOverRun",
    "intDnOutOfOrder",
    "intTruantBbhHalt",
    "intUpInvldGntLen",
    "intCoBbhUpsFault",
    "intDnTimeInSync",
    "intDnTimeNotInSync",
    "intDportRdy"
};

char const * const  XifInrpStr[XifInrpNum] =
{
#if defined(EPON_10G_DSONLY)
    "ts1588PktAbort",
    "ts1588TwoStepFf",
#endif 
    "secRxRplyPrtctAbrtInt",
    "secTxPktNumMaxInt",
    "tsFullUpdInt",
    "txHangInt",
    "negTimeInt",
    "pmcTsJttrInt",
    "secRxOutFfOvrflwInt"
};

char const * const  XpcTxInrpStr[XpcTxInrpNum] =
{
    "laserOnMax",
    "laserOff",
    "grantLagErr",
    "back2backGnt",
    "fecUnderrun",
    "gearBoxUnderrun",
    "gntTooShort"
};

char const * const  XpcRxInrpStr[XpcRxInrpNum] =
{
    "intRxIdleDaJit",
    "intRxFrmrMisBrst",
    "intRxIdleSopEopGapBig",
    "intRxIdleFrcIns",
    "intRx64b66bMinIpgErr",
    "intRxFecNqueCntNeq",
    "intRxIdleFifoUndRun",
    "intRxIdleFifoOvrRun",
    "intRxFecHighCor",
    "intRxFecDecStopOnErr",
    "intRxFecDecPass",
    "intRxStatFrmrHighBer",
    "intRxFrmrExitBySp",
    "intRxFrmrBadShMax",
    "intRxDscramBurstSeqOut",
    "intRxTestPsudoLock",
    "intRxTestPsudoType",
    "intRxTestPsudoErr",
    "intRxTestPrbsLock",
    "intRxTestPrbsErr",
    "intRxFecPsistDecFail",
    "intRxFramerBadSH",
    "intRxFramerCwLoss",
    "intRxFramerCwLock",
    "intRxFecDecFail",
    "intRx64b66bDecErr",
    "intRxFrmrNoLockLos",
    "intRxFrmrRogue",
    "int_regs_err"
};

char const * const  LifInrpStr[LifInrpNum] =
{
#if defined(EPON_10G_DSONLY)
    "sgmiiAbortFrInt",
#endif
    "intSopSfecIpgViolation",
    "laserOnMax",
    "laserOff",
    "secDnReplayProtctAbort",
    "secUpPktNumOverflow",
    "intLaserOffDurBurst",
    "intRxBerThreshExc",
    "intFecRxFecRecvStatus",
    "intFecRxCorErrFifoFullStatus",
    "intFecRxCorErrFifoUnExpEmpty",
    "intFecBufPopEmptyPush",
    "intFecBufPopEmptyNoPush",
    "intFecBufPushFull",
    "intUpTimeFullUpdStat",
    "intFrOutOfAlignStat",
    "intGrntStartTimeLagStat",
    "intAbortRxFrmStat",
    "intNoRxClkStat",
    "intRxMaxLenErrStat",
    "intRxErrAftAlignStat",
    "intRxSynchAcqStat",
    "intRxOutOfSynchStat"
};

char const * const  EponStatStrTab[] =
{
    [EponUnmappedLlidBigFrameAboutCount] = "Oversized",
    [EponUnmappedLlidFrameCount] =         "Frm",
    [EponUnmappedLlidFcsErrorCount] =      "FcsErr",
    [EponUnmappedLlidGateCount] =          "GateRx",
    [EponUnmappedLlidOamFrameCount] =      "OamFrm",
    [EponUnmappedLlidSmallFrameCount] =    "Undersized"
};

////////////////////////////////////////////////////////////////////////////////
/// DisplayLinkStats: Display EPON link stats
///
/// \param argc Argument count
/// \param argv Argument values
///
/// \return None
////////////////////////////////////////////////////////////////////////////////
static void DisplayLinkStats(U8 linkStart, U8 linkEnd)
{
    StatId stat_rx, stat_tx;
    LinkIndex link;

    for (link = linkStart; link < linkEnd; ++link)
    {
        printk("\nLink 0x%0x ( 0x%x )\n", link, PonMgrGetPhyLlid(link));
        for (stat_rx = StatIdRxFirst, stat_tx = StatIdTxFirst;
             stat_rx < StatIdNumRxStats || stat_tx <= StatIdMaxTxStats;)
        {
            U64 upbuf;
            U64 upbuf_fake;
            U64 dnbuf;

            while (stat_rx < StatIdNumRxStats && hwStatIdMap[stat_rx].biDirLlidStat == EponLinkStatNotSupport)
            {
                stat_rx++;
            }

            while (stat_tx <= StatIdMaxTxStats &&
                   hwStatIdMap[stat_tx].biDirLlidStat == EponLinkStatNotSupport)
            {
                stat_tx++;
            }

            if (stat_rx < StatIdNumRxStats && stat_tx <= StatIdMaxTxStats)
            {
                EponReadLinkStat(link, hwStatIdMap[stat_rx].biDirLlidStat, &dnbuf, FALSE);
                EponReadLinkStat(link, hwStatIdMap[stat_tx].biDirLlidStat, &upbuf, FALSE);
                EponReadLinkStat(link, hwStatIdMap[stat_tx].biDirLlidStat, &upbuf_fake, TRUE);
                printk("%25s: %10lld %25s: %10lld %25s_fake: %10lld\n", hwStatIdMap[stat_tx].statStr, upbuf,
                       hwStatIdMap[stat_rx].statStr, dnbuf, hwStatIdMap[stat_tx].statStr, upbuf_fake);
                stat_rx++, stat_tx++;
            }
            else if (stat_rx < StatIdNumRxStats)
            {
                EponReadLinkStat(link, hwStatIdMap[stat_rx].biDirLlidStat, &dnbuf, FALSE);
                printk("%26s %10s %25s: %10lld\n", "", "", hwStatIdMap[stat_rx].statStr, dnbuf);
                stat_rx++;
            }
            else if (stat_tx <= StatIdMaxTxStats)
            {
                EponReadLinkStat(link, hwStatIdMap[stat_tx].biDirLlidStat, &upbuf, FALSE);
                EponReadLinkStat(link, hwStatIdMap[stat_tx].biDirLlidStat, &upbuf_fake, TRUE);
                printk("%25s: %10lld %25s: %10s %25s_fake: %10lld\n", hwStatIdMap[stat_tx].statStr, upbuf, "",
                       "", hwStatIdMap[stat_tx].statStr, upbuf_fake);
                stat_tx++;
            }
        }
        printk("\n");
    }
} // DisplayLinkStats

#if !defined(EPON_10G_BIDIRECT)
////////////////////////////////////////////////////////////////////////////////
/// DisplayMcastLinkStats: Display EPON link stats
///
/// \param argc Argument count
/// \param argv Argument values
///
/// \return None
////////////////////////////////////////////////////////////////////////////////
static void DisplayMcastLinkStats(U8 linkStart, U8 linkEnd)
{
    StatId stat;
    LinkIndex link;

    for (link = linkStart; link < linkEnd; ++link)
    {
        printk("\nLink 0x%0x ( 0x%x )\n", link, PonMgrGetPhyLlid(link));
        for (stat = StatIdRxFirst; stat < StatIdNumRxStats; stat++)
        {
            U64 dnbuf;

            if (hwStatIdMap[stat].rxOnlyLlidStat == EponLinkStatNotSupport)
                continue;

            EponReadLinkStat(link, hwStatIdMap[stat].rxOnlyLlidStat, &dnbuf, FALSE);

            printk("%26s %10s %25s: %10lld\n", "", "", hwStatIdMap[stat].statStr, dnbuf);
        }
        printk("\n");
    }
} // DisplayMcastLinkStats
#endif

////////////////////////////////////////////////////////////////////////////////
/// DisplayNonLinkStats: Display EPON non-link stats
///
/// \param argc Argument count
/// \param argv Argument values
///
/// \return None
////////////////////////////////////////////////////////////////////////////////
static void DisplayNonLinkStats(void)
{
    U8 stat;
    printk("unmapped stats:\n");
    // general EPON stats
    for (stat = 0; stat <= EponUnmappedLlidSmallFrameCount; ++stat)
    {
        printk("%15s: 0x%0x \n", EponStatStrTab[stat], EponReadStat(stat));
    }
} // DisplayNonLinkStats

////////////////////////////////////////////////////////////////////////////////
/// DisplayL1AccInfo: Signed number of bytes in the selected L1S Shaped Virtual Accumulator
///
/// input: None
///
/// \return None
////////////////////////////////////////////////////////////////////////////////
static void DisplayL1AccInfo(void)
{
    U32 l1svasize[EpnMaxAccumNum] = {0};
    U32 l1uvasize[EpnMaxAccumNum] = {0};
    U8 i = 0;

    printk("EPn index: 0x%08x\n", EpnL1AccIndex);
    for (i = 0; i < EpnMaxAccumNum; i++)
    {
        if (TestBitsSet(EpnL1AccIndex, 1 << i))
        {
            EponL1AccSel(i, i);
            EponL1AccBytesGet(&l1svasize[i], &l1uvasize[i]);
        }
    }

    for (i = 0; i < EpnMaxAccumNum; i++)
    {
        if (TestBitsSet(EpnL1AccIndex, 1 << i))
        {
            printk("\nvirtual accumulator[%d] was selected to report:\n", i);
            printk("\n");
            printk("%25s:0x%x\n", "shaped Virtual bytes", l1svasize[i]);
            printk("%25s:%d\n", "actual number of bytes", l1svasize[i] & 0x0FFFFFFF);
            printk("%25s:%d\n", "overflow indication", (l1svasize[i] >> 28) & 0x00000001);
            printk("%25s:%d\n", "Runner/BBH created a rounding error", (l1svasize[i] >> 29) & 0x00000001);
            printk("\n");
            printk("%25s:0x%x\n", "Un-shaped Virtual bytes", l1uvasize[i]);
            printk("%25s:%d\n", "actual number of bytes", l1uvasize[i] & 0x0FFFFFFF);
            printk("%25s:%d\n", "overflow indication", (l1uvasize[i] >> 28) & 0x00000001);
            printk("%25s:%d\n", "Runner/BBH created a rounding error", (l1uvasize[i] >> 29) & 0x00000001);
            printk("\n\n");
        }
    }
} // DisplayL1AccInfo

////////////////////////////////////////////////////////////////////////////////
/// DisplayEpnInrptInfo: display epon mac interrupts and debug information
///
/// input: None
///
/// \return None
////////////////////////////////////////////////////////////////////////////////
void DisplayEpnInrptInfo(void)
{
    epn_main_int_status epnMainInrpStatus;
    lif_int_status lifInrpStatus;
    char LifInrpStatus[LifInrpNum] = {0};
#ifdef EPON_10G_COMMON
    xif_int_status xifInrpStatus;
    xpcstx_tx_int_stat xpcsTxInrpStatus;
    xpcsrx_rx_int_stat xpcsRxIntStat;
    char XifInrpStatus[XifInrpNum] = {0};
    char XpcsTxInrpStatus[XpcTxInrpNum] = {0};
    char XpcsRxIntStat[XpcRxInrpNum] = {0};
#endif
    U8 l1sDquQueEmpty = 0, l1sUnshapedQueEmpty = 0, l2QueEmpty = 0, l2QueFull = 0, l2QueStopped = 0;
    U8 queueIdx = 0;
    U32 l1shp = 0, l1unshp = 0, l2Empty = 0, l2Full = 0, l2Stop = 0;
    U32 l1shpOverflow = 0, l1unshpOverflow = 0;
    char EpnMainInrpStatus[EpnMainInrpNum] = {0};
    int i = 0;

    memset(&epnMainInrpStatus, 0, sizeof(epn_main_int_status));

    EponMainInrpStatusGet(&epnMainInrpStatus);
    EponTxL1QueOverflowStatusGet(&l1shpOverflow, &l1unshpOverflow);

    for (queueIdx = 0; queueIdx < EpnMaxAccumNum; queueIdx++)
    {
        EponTxL1QueStatusGet(queueIdx, &l1sDquQueEmpty, &l1sUnshapedQueEmpty);
        EponTxL2QueStatusGet(queueIdx, &l2QueEmpty, &l2QueFull, &l2QueStopped);
        l1shp |= (((U32)l1sDquQueEmpty) << queueIdx);
        l1unshp |= (((U32)l1sUnshapedQueEmpty) << queueIdx);
        l2Empty |= (((U32)l2QueEmpty) << queueIdx);
        l2Full |= (((U32)l2QueFull) << queueIdx);
        l2Stop |= (((U32)l2QueStopped) << queueIdx);
    }

    memcpy(EpnMainInrpStatus, &epnMainInrpStatus, EpnMainInrpNum);

    printk("\n Main Interrupt status for the EPON module:\n");
    for (i = 0; i < EpnMainInrpNum; i++)
    {
        printk(KERN_CONT "%25s: %d       ", EpnMainInrpStr[i], EpnMainInrpStatus[i]);
        if (((i + 1) % 2) == 0)
        {
            printk(KERN_CONT "\n");
        }
    }

    printk("\n\n");
    printk("\nL1 shaped/unshaped queues Empty status:\n");
    printk("%25s:0x%08x       %25s:0x%08x\n", "l1sDquQueEmpty", l1shp, "l1sUnshapedQueEmpty", l1unshp);
    printk("\n\n");

    printk("\n\n");
    printk("\nL1 shaped/unshaped queues overflow status:\n");
    printk("%25s:0x%08x       %25s:0x%08x\n", "l1shpOverflow", l1shpOverflow, "l1unshpOverflow", l1unshpOverflow);
    printk("\n\n");

    printk("\nL2 queues Empty/Full/Stopped status:\n");
    printk("%25s:0x%08x       %25s:0x%08x\n%25s:0x%08x\n",
           "l2sQueEmpty", l2Empty, "l2sQueFull", l2Full, "l2sStoppedQueues", l2Stop);
    printk("\n\n");

#ifdef EPON_10G_COMMON
    if (EponGetMacDnRate() == LaserRate10G)
    {
        memset(&xifInrpStatus, 0, sizeof(xif_int_status));
        memset(&xpcsRxIntStat, 0, sizeof(xpcsrx_rx_int_stat));
        XifInrpStatusGet(&xifInrpStatus);
        XifXpcsRxInrpStatGet(&xpcsRxIntStat);
        memcpy(XifInrpStatus, &xifInrpStatus, XifInrpNum);
        memcpy(XpcsRxIntStat, &xpcsRxIntStat, XpcRxInrpNum);

        printk("\nInterrupt status for the Xif module:\n");
        for (i = 0; i < XifInrpNum; i++)
        {
            printk(KERN_CONT "%25s: %d       ", XifInrpStr[i], XifInrpStatus[i]);
            if (((i + 1) % 2) == 0)
            {
                printk(KERN_CONT "\n");
            }
        }
        printk("\n\n");

        printk("\nInterrupt status for the Xpcs Rx module:\n");
        for (i = 0; i < XpcRxInrpNum; i++)
        {
            printk(KERN_CONT "%25s: %d       ", XpcRxInrpStr[i], XpcsRxIntStat[i]);
            if (((i + 1) % 2) == 0)
            {
                printk(KERN_CONT "\n");
            }
        }
        printk("\n\n");
    }

    if (EponGetMacUpRate() == LaserRate10G)
    {
        memset(&xpcsTxInrpStatus, 0, sizeof(xpcstx_tx_int_stat));
        XifXpcsInrpStatusGet(&xpcsTxInrpStatus);
        memcpy(XpcsTxInrpStatus, &xpcsTxInrpStatus, XpcTxInrpNum);

        printk("\nInterrupt status for the Xpcs Tx module:\n");
        for (i = 0; i < XpcTxInrpNum; i++)
        {
            printk(KERN_CONT "%25s: %d       ", XpcTxInrpStr[i], XpcsTxInrpStatus[i]);
            if (((i + 1) % 2) == 0)
            {
                printk(KERN_CONT "\n");
            }
        }
        printk("\n\n");
    }
    else
#endif /* EPON_10G_COMMON */
    {
        memset(&lifInrpStatus, 0, sizeof(lif_int_status));
        LifInrpStatusGet(&lifInrpStatus);
        memcpy(LifInrpStatus, &lifInrpStatus, LifInrpNum);

        printk("\nInterrupt status for the Lif module:\n");
        for (i = 0; i < LifInrpNum; i++)
        {
            printk(KERN_CONT "%29s: %d       ", LifInrpStr[i], LifInrpStatus[i]);
            if (((i + 1) % 2) == 0)
            {
                printk(KERN_CONT "\n");
            }
        }
        printk("\n\n");
    }
} // DisplayEpnInrptInfo

////////////////////////////////////////////////////////////////////////////////
/// CmdLinkStat: Display EPON link stats
///
/// \param argc Argument count
/// \param argv Argument values
///
/// \return None
////////////////////////////////////////////////////////////////////////////////
// extern
void CmdLinkStat(U8 linkid)
{
    U8 link;
    U8 linkStart = TkOnuFirstTxLlid;
    U8 linkEnd = TkOnuFirstRxOnlyLlid + TkOnuNumRxOnlyLlids;

    if (linkid < linkEnd)
    {
        linkStart = linkid;
        linkEnd = (linkid + 1);
    }

    for (link = linkStart; link < linkEnd; ++link)
    {
        if (link < TkOnuNumTxLlids)
        {
            DisplayLinkStats(link, link + 1);
        }
#if !defined(EPON_10G_BIDIRECT)
        else if ((link >= TkOnuFirstRxOnlyLlid) && 
                 (link < (TkOnuFirstRxOnlyLlid + TkOnuNumRxOnlyLlids)))
        {
            DisplayMcastLinkStats(link, link + 1);
        }
        else
        {
            // And one for my homey lint.
        }
#endif
    }
} // CmdLinkStat

////////////////////////////////////////////////////////////////////////////////
/// CmdL1AccSel: selects which virtual accumulator sizes are reported
///
/// input: The L1 index
///
/// \return None
////////////////////////////////////////////////////////////////////////////////
// extern
void CmdL1AccSel(U32 index)
{
    EpnL1AccIndex = index;
} // CmdL1AccSel

////////////////////////////////////////////////////////////////////////////////
/// CmdL1AccSel: show Epon MAc L1 info
///
/// input: None
///
/// \return None
////////////////////////////////////////////////////////////////////////////////
// extern
void CmdEponEpnInfoShow(U8 eponInfoId)
{
    if (eponInfoId == EpnInfoL1Cnt)
    {
        DisplayL1AccInfo();
    }
    else if (eponInfoId == EpnInfoInterrupt)
    {
        DisplayEpnInrptInfo();
    }
} // CmdL1AccSel

////////////////////////////////////////////////////////////////////////////////
/// CmdEponStats: Display all EPON stats
///
/// \param argc Argument count
/// \param argv Argument values
///
/// \return None
////////////////////////////////////////////////////////////////////////////////
// extern
void CmdEponStats(void)
{
    DisplayNonLinkStats();

    DisplayLinkStats(TkOnuFirstTxLlid, TkOnuNumTxLlids);

#if !defined(EPON_10G_BIDIRECT)
    DisplayMcastLinkStats(TkOnuFirstRxOnlyLlid, (TkOnuFirstRxOnlyLlid + TkOnuNumRxOnlyLlids));
#endif
} // CmdEponStats

// end EponCmds.c
