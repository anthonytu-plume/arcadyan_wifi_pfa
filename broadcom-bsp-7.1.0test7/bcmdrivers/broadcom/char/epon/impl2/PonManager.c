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

/*                      Copyright(c) 2008Teknovus, Inc.                      */

////////////////////////////////////////////////////////////////////////////////
/// \file PON Manager
/// \brief Manages PON specific Configuration and detection of PON status
///
///
////////////////////////////////////////////////////////////////////////////////
#include <linux/unistd.h>
#include <linux/string.h>
#include <linux/timer.h>
#include <linux/jiffies.h>
#include "PonManager.h"
#include "bcm_epon_cfg.h"
#include "EponUser.h"
#include "rdpa_api.h"
#include "rdpa_types.h"
#include "autogen/rdpa_ag_epon.h"
#include "OntDirector.h"
#include "wan_drv.h"
#include "opticaldet.h"
#include "trxbus.h"
#include "bcm_synce_holdover.h"

#ifdef CONFIG_EPON_CLOCK_TRANSPORT
#include "ClockTransport.h"
#include "EponStats.h"
#include "OntmMpcp.h"
#endif

#if defined(EPON_NX25G_SUPPORT)
#include "N25Mpcp.h"
#include "XxvEponMac.h"
#include "XxvIf.h"
#include "XxvLdpc.h"
#endif

#define PonMgrBootDelay     30 //30*100ms = 3s

#define MpcpOamTcont        0
#define UserTrafficTcont    1 

#define PonApiShaperRateUnit    2000

/*ctc use: 1 control channel and 7 data channels*/
#define EponCtcL2ChNum    8
/*ctc dyn: 1 control channel and 1 data channels*/
#define EponCtcDynL2ChNum 2

#define EponCtcL2Map    0xFF
#define EponCtcDynL2Map 0x03

static bdmf_boolean laser_rx_enable;
// To burst or not to burst that is the question.
// We need to remember the previous burstiness accross
// laser TX power ON / OFF:
static rdpa_epon_laser_tx_mode laserTxBurstMode = rdpa_epon_laser_tx_burst;
static rdpa_epon_laser_tx_mode laser_tx_mode;
extern rdpa_epon_mode oam_mode;

static U32 l2size[EponNumL2Queues];
static U8 l2Weight[EponNumL2Queues];
static U8 l2MinWeightPerLink[TkOnuNumTxLlids];
static U32 linksAlive;
static PonCfgAlarm ponCfgAlm;
static PonMgrRptMode curRptMode;
static U32 LinkQueueInd[TkOnuMaxBiDirLlids];
static PerLinkInfo linkInfo[TkOnuMaxBiDirLlids];
U16 linkBcap[TkOnuMaxBiDirLlids][EponMaxPri];

// Reserved one link for Broadcast
U32 rxOnlyLlidStartIdx = TkOnuMaxRxOnlyLlids - TkOnuRsvNumRxOnlyLlids;

static BOOL firstSync = TRUE; // sync serdes state when bootUp
static BOOL los = TRUE;       // default means los.
static BOOL eponInSync;
static BOOL lastLos = FALSE;
static BOOL lastEponInSync;
static U16 PonLosChkime = 0;
static BOOL ponMgrInSync = FALSE;
// 10G RX FEC auto-deteciton is done per 2 second.
// Since PonManagerPoll() is done per 10ms, so 2 sec need 200 times poll.
#define Fec10gDetectInterval 200
// Counter for rx los accumulation.
static U8 fec10gLosCnt = 0;
// FEC 10G auto-switch enable or not.
static BOOL fec10gAutoSwEn = TRUE;

#define PriCount()      PonMgrRptModeToPri(curRptMode)
#define L2Base(link)    ((link) * PriCount())
#define L2End(link)     (L2Base(link) + PriCount())
#define L2(link, pri)   (L2Base(link) + (pri))

static BOOL shaperInUse[EponUpstreamShaperCount];
// Minimum burst cap.  This is what we want to use to minimise
// the delay to MPCP/OAM frame FIFO when attempting to register.
#define DefaultHardCodedBurstCap  0x400

// Used to record the links that have been started
// add link map that started by PonMgrStartLinks()
// remove link map that stopped by PonMgrStopLinks()
static LinkMap  startedLinks = 0;

#define PonDebug(lvl, args)      eponUsrDebug(lvl, args)
#define PonDebugOff              DebugDisable
#define PonDebugDefault          DebugEpon

static BOOL userTrafficEnable[TkOnuMaxBiDirLlids];
extern BOOL epon_mac_init_done;
extern BOOL g_HoldMacState;
extern bdmf_object_handle *rdpa_port_obj;

static PonMgrPpmCalState_e ppmCalState = PonMgrPpmCalToDo;

static BOOL fatalErrAutoRst = TRUE;

////////////////////////////////////////////////////////////////////////////////
/// \brief  Get Epon L2 maps based on oam mode
///
/// \return Epon L2 maps for current oam mode
////////////////////////////////////////////////////////////////////////////////
static LinkMap PonMgrEponL2Maps(LinkMap linkMaps)
{
    LinkMap eponL2Maps = 0;

    switch (oam_mode)
    {
    case rdpa_epon_cuc:
        /* fall through */
    case rdpa_epon_ctc:
        eponL2Maps = EponCtcL2Map;
        break;

    case rdpa_epon_cuc_dyn:
        /* fall through */
    case rdpa_epon_ctc_dyn:
        eponL2Maps = EponCtcDynL2Map;
        break;

    case rdpa_epon_dpoe:
        /* fall through */
    default:
        eponL2Maps = linkMaps;
        break;
    }

    return eponL2Maps;
}

////////////////////////////////////////////////////////////////////////////////
/// \brief  Get Epon L2 Channel Num based on oam mode
///
/// \return Epon L2 Channel Num for current oam mode
////////////////////////////////////////////////////////////////////////////////
U8 PonMgrGetL2ChannelNums(void)
{
    U8 l2ChannelNums = 0;

    switch (oam_mode)
    {
    case rdpa_epon_cuc:
        /* fall through */
    case rdpa_epon_ctc:
        l2ChannelNums = EponCtcL2ChNum;
        break;

    case rdpa_epon_cuc_dyn:
        /* fall through */
    case rdpa_epon_ctc_dyn:
        l2ChannelNums = EponCtcDynL2ChNum;
        break;

    case rdpa_epon_dpoe:
        /* fall through */
    default:
        if (PonCfgDbGetUpRate() == LaserRate10G)
        {
            l2ChannelNums = Bcm10gOnuNumBiDirLlids;
        }
        else
        {
            l2ChannelNums = Bcm1gOnuNumBiDirLlids;
        }

        break;
    }

    return l2ChannelNums;
}

////////////////////////////////////////////////////////////////////////////////
/// \brief  check if OAM is ctc mode
///
/// \return bool
////////////////////////////////////////////////////////////////////////////////
BOOL PonMgrOamIsCtcMode(void)
{
    return ((oam_mode == rdpa_epon_ctc) ||
            (oam_mode == rdpa_epon_cuc) ||
            (oam_mode == rdpa_epon_ctc_dyn) ||
            (oam_mode == rdpa_epon_cuc_dyn));
}

////////////////////////////////////////////////////////////////////////////////
/// \brief set the oam queue index of the link
///
/// \param link     Link index to set
///
/// \return
/// the oam queue index
////////////////////////////////////////////////////////////////////////////////
// extern

static void PonMgrLinkOamQSet(LinkIndex link, U8 queue)
{
    // save OAM queue in tracking DB
    linkInfo[link].oamQ = queue;
}

////////////////////////////////////////////////////////////////////////////////
/// \brief get the oam queue index of the link
///
/// \param link     Link index to get
///
/// \return
/// the oam queue index
////////////////////////////////////////////////////////////////////////////////
// extern
U8 PonMgrLinkOamQGet(LinkIndex link)
{
    return linkInfo[link].oamQ;
}

static void PonMgrLlidDataChannelSet(LinkIndex llid_index, BOOL enable)
{
    bdmf_object_handle llid_h = NULL;
    bdmf_error_t rc = BDMF_ERR_OK;

    if (0 == rdpa_llid_get(llid_index, &llid_h))
    {
        rc = rdpa_llid_data_enable_set(llid_h, enable);
        if (BDMF_ERR_OK != rc)
        {
            printk("set llid %d data channels %d fail, Err:%d\n", llid_index, enable, rc);
        }
        bdmf_put(llid_h);
    }
}

static void PonMgrLlidCtrlChannelSet(LinkIndex llid_index, BOOL enable)
{
    bdmf_object_handle llid_h = NULL;
    bdmf_error_t rc = BDMF_ERR_OK;

    if (0 == rdpa_llid_get(llid_index, &llid_h))
    {
        rc = rdpa_llid_control_enable_set(llid_h, enable);
        if (BDMF_ERR_OK != rc)
        {
            printk("set llid %d ctrl channels %d fail, Err:%d\n", llid_index, enable, rc);
        }
        bdmf_put(llid_h);
    }
}

void PonMgrUserTrafficSet(LinkIndex link, BOOL enable)
{
    int i = 0;
    int l2_nums = 0;

    if (oam_mode == rdpa_epon_dpoe)
    {
        userTrafficEnable[link] = enable;
        PonMgrLlidDataChannelSet(link, enable);
    }
    else if (link == EponCtcControlLink)
    {
        l2_nums = PonMgrGetL2ChannelNums();
        for (i = 0; i < l2_nums; i++)
        {
            userTrafficEnable[i] = enable;
            PonMgrLlidDataChannelSet(i, enable);
        }
    }
}

////////////////////////////////////////////////////////////////////////////////
/// \brief  Get user traffic Status(mainly for llid data channel)
///
/// \returnn none.
////////////////////////////////////////////////////////////////////////////////
// extern
void PonMgrUserTrafficGet(LinkIndex link, BOOL *state)
{
    *state = userTrafficEnable[link];
}

////////////////////////////////////////////////////////////////////////////////
/// \brief  enable llid's traffic channels
///
/// \returnn none.
////////////////////////////////////////////////////////////////////////////////
static void EnableLinkRunnerQueue(LinkMap links)
{
    LinkIndex link;
    LinkIndex max = PonMgrGetL2ChannelNums();
    LinkMap l2Maps = PonMgrEponL2Maps(links);

    for (link = 0; link < max; link++)
    {
        if (TestBitsSet(l2Maps, 1UL << link))
        {
            PonMgrLlidCtrlChannelSet(link, TRUE);
            if (userTrafficEnable[link])
            {
                PonMgrLlidDataChannelSet(link, TRUE);
            }
        }
    }
}

////////////////////////////////////////////////////////////////////////////////
/// \brief  disable llid's traffic channels
///
/// \returnn none.
////////////////////////////////////////////////////////////////////////////////
static void DisableLinkRunnerQueue(LinkMap links)
{
    LinkIndex link;
    LinkIndex max = PonMgrGetL2ChannelNums();
    LinkMap l2Maps = PonMgrEponL2Maps(links);

    for (link = 0; link < max; link++)
    {
        if (TestBitsSet(l2Maps, 1UL << link))
        {
            PonMgrLlidDataChannelSet(link, FALSE);
            PonMgrLlidCtrlChannelSet(link, FALSE);
        }
    }
}

////////////////////////////////////////////////////////////////////////////////
/// \brief  Get links that have been started
///
/// \return started links
////////////////////////////////////////////////////////////////////////////////
// extern
LinkMap PonMgrStartedLinksGet(void)
{
    return startedLinks;
}

////////////////////////////////////////////////////////////////////////////////
/// \brief  Get reporting mode currently provisioned in HW
///
/// \return Report mode currently setup.
////////////////////////////////////////////////////////////////////////////////
// extern
PonMgrRptMode PonMgrReportModeGet(void)
{
    return curRptMode;
}

////////////////////////////////////////////////////////////////////////////////
/// PonMgrSetMpcpTimeTransfer - Set time to transmit next pulse
///
/// This function programs the LIF or XIF transmit time for passthrough and
/// tracked operation.
///
// Parameters:
/// \param time Time to transmit pulse
///
/// \return
/// None
////////////////////////////////////////////////////////////////////////////////
// extern
void PonMgrSetMpcpTimeTransfer(U32 time)
{
#if defined(EPON_NX25G_SUPPORT)
    if (PonCfgDbGetDnRate() == LaserRate25G)
    {
        XxvIfTransportTimeSet(time);
    }
    else
#endif
    {
#ifdef CONFIG_EPON_10G_SUPPORT
        // Check for NCO state machine being ready?
        if (PonCfgDbGetDnRate() == LaserRate10G)
        {
            XifTransportTimeSet(time);
        }
        else
#endif
        {
            LifTransportTimeSet(time);
        }
    }
} // PonMgrSetMpcpTimeTransfer

////////////////////////////////////////////////////////////////////////////////
/// PonMgrGetCurMpcpTime - Get current MPCP time
///
/// This function returns the MPCP time of the most recently received downstream
/// packet. It is updated only when a downstream packet is received.
///
// Parameters:
///
/// \return
/// Current MPCP time
////////////////////////////////////////////////////////////////////////////////
// extern
U32 PonMgrGetCurMpcpTime(void)
{
#if defined(EPON_NX25G_SUPPORT)
    if (PonCfgDbGetDnRate() == LaserRate25G)
    {
        return XxvIfMpcpTimeGet();
    }
    else
#endif
    {
#ifdef CONFIG_EPON_10G_SUPPORT
        if (PonCfgDbGetDnRate() == LaserRate10G)
        {
            return XifMpcpTimeGet();
        }
        else
#endif
        {
            return LifMpcpTimeGet();
        }
    }
} // PonMgrGetCurMpcpTime

////////////////////////////////////////////////////////////////////////////////
// extern
void PonMgrL2Cfg(U8 link_num)
{
    LinkIndex link = 0;
    U16 endAddress = 0;

    while (link < link_num)
    {
        // size tracks the sizing of the L2.  In SharedL2Cfg mode
        // all frames share the same L2 for transmission order so the
        // links zeroth L2 needs to be sized for all link L1s.
        // In non-SharedL2CfgMode all L2s are sized based on the L1s that
        // they report for.
        L2Index l2;
        L2Index end = L2End(link);

        if ((PonCfgDbSchMode() != PonSchModePriorityBased) && (RptModeFrameAligned != curRptMode))
        {
            endAddress = EponSetL2EventQueue(L2Base(link), l2size[L2Base(link)], endAddress);
            EponSetBurstLimit(L2Base(link), 0, 0);
        }
        else
        {
            for (l2 = L2Base(link); l2 < end; l2++)
            {

                endAddress = EponSetL2EventQueue(l2, l2size[l2], endAddress);
                EponSetBurstLimit(l2, l2Weight[l2], l2MinWeightPerLink[link]);
            }
        }
        link++;
    }
}

////////////////////////////////////////////////////////////////////////////////
/// \brief  Return a link index associated to a phy llid
///
/// \param link     Phy LLID
///
/// \return Link index
/// None
////////////////////////////////////////////////////////////////////////////////
// extern
LinkIndex PonMgrPhyLlidToIndex(PhyLlid phy)
{
#ifdef CONFIG_EPON_10G_SUPPORT
    if (PonCfgDbGetUpRate() == LaserRate10G)
    {
        return XifPhyLlidToIndex(phy);
    }
    else
#endif
    {
        return LifPhyLlidToIndex(phy);
    }
} // PonMgrPhyLlidToIndex

////////////////////////////////////////////////////////////////////////////////
// extern
LinkIndex PonMgrGetLinkForMac(const MacAddr *mac)
{
    LinkIndex link;
    MacAddr temp;

    for (link = 0; link < TkOnuNumTxLlids; link++)
    {
        EponGetMac(link, &temp);
        if (0 == memcmp(mac, &temp, sizeof(MacAddr)))
        {
            break;
        }
    }

    return link;
}

////////////////////////////////////////////////////////////////////////////////
// extern
void PonMgrGetMacForLink(LinkIndex link, MacAddr *mac)
{
    EponGetMac(link, mac);
}

////////////////////////////////////////////////////////////////////////////////
/// \brief  Sets idle time with target ONU laser ON/OFF
///
/// \param syncTime            sync time      (in TQ)
/// \param targetLaserOn       attempted laser ON time  (in TQ)
/// \param targetLaserOff      attempted laser OFF time (in TQ)
/// \param idleType            is it a discovery idle time or not?
///
/// \return
/// Actual grant overhead provisionned in hardware
////////////////////////////////////////////////////////////////////////////////
static U16 PonMgrSetIdleTime(MpcpInterval16 syncTime, MpcpInterval16 targetLaserOn,
                             MpcpInterval16 targetLaserOff, IdleTimeType idleType)
{
    MpcpInterval16 register_req_packet_size_in_tq = 0;

    // Cap the target values to the capacity of the ONU
    if (targetLaserOn < PonCfgDbGetLaserOnTime())
    {
        targetLaserOn = PonCfgDbGetLaserOnTime();
    }

    if (targetLaserOff < PonCfgDbGetLaserOffTime())
    {
        targetLaserOff = PonCfgDbGetLaserOffTime();
    }

#ifdef CONFIG_EPON_10G_SUPPORT
    if (idleType == DiscIdleTime)
    {
        XifSetDiscIdleTime((targetLaserOn + syncTime), targetLaserOff);
    }
    else
    {
        XifSetNonDiscIdleTime((targetLaserOn + syncTime), targetLaserOff);
    }
#endif

    LifSetIdleTime((targetLaserOn + syncTime), targetLaserOff);

    if (PonCfgDbGetUpRate() == LaserRate10G)
    {
        // This assumes 10G uses FEC and should work for non-FEC cases as
        // well.  This could possible be improved for non-FEC if so use 5TQ.
        register_req_packet_size_in_tq = 13;
    }
    else // assume 1G upstream, assume FEC to start on 1G links
    {
        // This is the data portion only of the REG_REQ burst size.
        register_req_packet_size_in_tq = 55 + 3;
    }

    return EponSetIdleTime ((targetLaserOn + syncTime),
                            targetLaserOff,
                            idleType, register_req_packet_size_in_tq);
} // PonMgrSetTargetIdleTime

////////////////////////////////////////////////////////////////////////////////
// extern
U16 PonMgrSetTargetIdleTime (MpcpInterval16 syncTime,
                             MpcpInterval16 targetLaserOn,
                             MpcpInterval16 targetLaserOff)
{
    return PonMgrSetIdleTime(syncTime, targetLaserOn + PonCfgDbIdleTimeOffset(),
                             targetLaserOff, NonDiscIdleTime);
}

////////////////////////////////////////////////////////////////////////////////
// extern
U16 PonMgrSetDefaultIdleTime(MpcpInterval16 syncTime)
{
    return PonMgrSetIdleTime(syncTime, PonCfgDbGetLaserOnTime(),
                             PonCfgDbGetLaserOffTime(), DiscIdleTime);
} // PonMgrSetDefaultIdleTime

////////////////////////////////////////////////////////////////////////////////
// extern
void PonMgrEnableL1L2(LinkMap links)
{
    U32 l2s = PonMgrEponL2Maps(links);
    U32 l1s = l2s;

    // Put L2 FIFO out of reset
    EponClearL2Reset(l2s);

    // Put L1 FIFO out of reset
    EponClearL1Reset(l1s);
}

////////////////////////////////////////////////////////////////////////////////
// extern
void PonMgrDisableL1L2(LinkMap links)
{
    U32 l2s = PonMgrEponL2Maps(links);
    U32 l1s = l2s;

    // FLush L2 FIFO
    EponRepeatlyFlushL2Fifo(links, l2s, l1s);

    // Put L1 FIFO into reset
    EponSetL1Reset(l1s);

    // Put L2 FIFO into reset
    EponSetL2Reset(l2s);
}

////////////////////////////////////////////////////////////////////////////////
// extern
void PonMgrPauseLinks(LinkMap links)
{
    LinkMap L2Maps = PonMgrEponL2Maps(links);
    EponUpstreamDisable(L2Maps);
} // PonMgrPauseLink

////////////////////////////////////////////////////////////////////////////////
// extern
void PonMgrResumeLinks(LinkMap links)
{
    LinkMap L2Maps = PonMgrEponL2Maps(links);
    EponUpstreamEnable(L2Maps);
} // PonMgrResumeLink

////////////////////////////////////////////////////////////////////////////////
// extern
void PonMgrStopLinks(LinkMap links)
{
    DisableLinkRunnerQueue(links);
    // disable upstream transmission so that no frames are in transit
    PonMgrPauseLinks(links);
    // now that no frames are coming in or going out it is safe to disable the
    // L1/L2 fifos/schedulers
    PonMgrDisableL1L2(links);
    EponBBHUpsHaultStatusClr();
    EponBBHUpsHaultClr();
    startedLinks &= ~(links);
}

////////////////////////////////////////////////////////////////////////////////
// extern
void PonMgrStartLinks(LinkMap links)
{
    // flush all fifos on the link to make sure it is clean
    // FifCmdLinkFlush(links);
    // now that we're sure the link is clean, enable the L1/L2 fifos

    PonMgrEnableL1L2(links);
    // now that the L1/L2 are back up it's safe to transmit upstream
    PonMgrResumeLinks(links);

    EnableLinkRunnerQueue(links);

    // Enable system queue
    // FifCmdLinkEnable(links, FifTypeSys);
    // Restart user traffic on all in service links
    // FifCmdLinkEnable(links & UserTrafficRdyLinkMap(), FifTypeUser);
    startedLinks |= links;
}

////////////////////////////////////////////////////////////////////////////////
// extern
void PonMgrResetLinkUpPath(LinkMap links)
{
    /* for detail of this function, please refer to JIRA SWBCACPE-18596 */
    U32 l2s = PonMgrEponL2Maps(links);
    U32 l1s = l2s;

    DisableLinkRunnerQueue(links);
    PonMgrPauseLinks(links);
    EponFlushL2Fifo(l2s, l1s);
    EponSetL2Reset(l2s);
    EponClearL2Reset(l2s);
    PonMgrDisableL1L2(links);
    EponBBHUpsHaultStatusClr();
    EponBBHUpsHaultClr();
    startedLinks &= ~(links);
    PonMgrStartLinks(links);
    PonDebug(PonDebugDefault, ("PonResetLinksUpPath:0x%08x\n", links));
}

////////////////////////////////////////////////////////////////////////////////
/// \brief set default fec on the link
///
/// \param link index of the link to set fec
///            path rate to set
///
/// \return
/// None
////////////////////////////////////////////////////////////////////////////////
// extern
void PonMgrSetDefaultFec(LinkIndex link, FecAppDirection path)
{
    BOOL enable = FALSE;

    if (TestBitsSet(path, FecApp10G))
        enable = TRUE;

    // 10G FEC has auto-deteciton feature as a backup.
    // So 1G FEC setting has higher priority.
    // When set both, we choose 1G.
    if (TestBitsSet(path, FecApp1G))
        enable = FALSE;

    (void)FecModeSet(link, enable, enable, path);
}

////////////////////////////////////////////////////////////////////////////////
/// \brief  Set the weight of a priority
///
/// \param link     Index of link
/// \param pri      Priority on link
/// \param weight   Weight to set
///
/// \return
/// None
////////////////////////////////////////////////////////////////////////////////
// extern
void PonMgrSetWeight(LinkIndex link, U8 pri, U8 weight)
{
    l2Weight[L2(link, pri)] = weight;

    // If we have a new smallest weight that is not equal to zero
    // then we want to track it for use as the base granularity.
    // Note if no weights are used (all 0) this would result in
    // a minimum weight of 100 or no weighting
    if (weight == 0)
    {
        weight = 100;
    }
    l2MinWeightPerLink[link] = (weight < l2MinWeightPerLink[link]) ? weight : l2MinWeightPerLink[link];
}

////////////////////////////////////////////////////////////////////////////////
// extern
void PonMgrFlushGrants(LinkMap linkMap)
{
    U32 l2Maps = PonMgrEponL2Maps(linkMap);

    EponGrantDisable(l2Maps);
    DelayUs(200);
    EponFlushGrantFifo(l2Maps);
    EponGrantEnable(l2Maps);
}

////////////////////////////////////////////////////////////////////////////////
/// \brief Applies a new burst cap to a link on the fly
///
/// \param link     Link index for burst cap
/// \param bcap     New burst cap values in a array of 16 bytes values
///
/// \return
/// None
////////////////////////////////////////////////////////////////////////////////
// extern
void PonMgrSetBurstCap(LinkIndex link, const U16 *bcap)
{
    U8 pri;
    U32 newBcap;

    for (pri = 0; pri < PriCount(); ++pri)
    {
        if ((bcap == NULL) || (bcap[pri] < DefaultHardCodedBurstCap))
        {
            newBcap = DefaultHardCodedBurstCap;
        }
        else
        {
            newBcap = (U32)bcap[pri];
        }

        // Apply a 10x factor when in 10/10
        if (PonCfgDbGetUpRate() == LaserRate10G)
        {
            newBcap *= 10;
        }
        linkBcap[link][pri] = newBcap;

        if (PonCfgDbGetUpRate() == LaserRate1G)
        {
            /* limit the burst cap value for BCM and CTC report 1G mode. */
            if (PonMgrReportModeGet() == RptModeFrameAligned && newBcap > MaxBcm1gBurstCap)
                newBcap = MaxBcm1gBurstCap;
            else if (PonMgrReportModeGet() == RptModeMultiPri8 && newBcap > MaxCtc1gBurstCap)
                newBcap = MaxCtc1gBurstCap;
            else
            {
            }
        }

        EponSetBurstCap(L2(link, pri), newBcap);
    }
} // PonMgrSetBurstCap

////////////////////////////////////////////////////////////////////////////////
/// \brief  Add shapers for queue map
///
/// \param The map of port queues to associate with the shaper
/// \param The shaper rate
/// \param The shaper max burst size
///
/// \return
/// A handle to the shaper element or PonShaperBad if failed
////////////////////////////////////////////////////////////////////////////////
// extern
PonShaper PonMgrAddShaper(U32 shapedQueueMap, PonShaperRate rate, PonMaxBurstSize mbs)
{
    EponShpElement shp;
    for (shp = 0; shp < EponUpstreamShaperCount; ++shp)
    {
        if (!shaperInUse[shp])
        {
            U32 rate2 = (U32)rate;
            rate2 = (rate / FifoRateFactor);
            shaperInUse[shp] = TRUE;
            EponSetShaperRate(shp, (EponShaperRate)rate2);
            EponSetShaperMbs(shp, (EponMaxBurstSize)mbs);
            EponSetShaperL1Map(shp, shapedQueueMap);
            return (PonShaper)shp;
        }
    }
    return PonShaperBad;
}

////////////////////////////////////////////////////////////////////////////////
/// \brief  Delete a shaper
///
/// \param Shaper to deactivate
///
/// \return
/// None
////////////////////////////////////////////////////////////////////////////////
// extern
void PonMgrDelChannelShaper(PonShaper shp)
{
    if (shp < EponUpstreamShaperCount)
    {
        shaperInUse[shp] = FALSE;
        EponClearShaperConfig((EponShpElement)shp);
    }
}

void PonMgrLaserRxPowerGet(bdmf_boolean *on)
{
    *on = laser_rx_enable;
}

void PonMgrRxDisable(void)
{
    laser_rx_enable = 0;
#ifdef CONFIG_EPON_10G_SUPPORT
    XifRxDisable();
#endif
    LifRxDisable();
    DelayNs(1000); // 1 us to ensure all operatiosn are complete (XIF only?)
}

void PonMgrRxEnable(void)
{
    laser_rx_enable = 1;
#ifdef CONFIG_EPON_10G_SUPPORT
    XifRxEnable();
#endif
    LifRxEnable();
}

////////////////////////////////////////////////////////////////////////////////
/// \brief  Return a PhyLlid associated to a link index
///
/// \param link     Logical link number
///
/// \return
/// Physical Llid
////////////////////////////////////////////////////////////////////////////////
// extern
PhyLlid PonMgrGetPhyLlid(LinkIndex link)
{
#ifdef CONFIG_EPON_10G_SUPPORT
    if (PonCfgDbGetDnRate() == LaserRate10G)
    {
        return XifGetPhyLlid(link);
    }
#endif

    return LifGetPhyLlid(link);
} // PonMgrGetPhyLlid

void pon_mgr_q_cfg_start(void)
{
    U8 i;

    for (i = 0; i < TkOnuNumTxLlids; i++)
    {
        l2MinWeightPerLink[i] = 100;
    }
}

static __attribute__((unused)) void pon_mgr_add_link_q(U8 link, U8 pri, U8 qId, U32 size)
{
}

////////////////////////////////////////////////////////////////////////////////
/// \brief  Config Link Queue
///
/// \param *cfg    epon mac queue  config
///
/// \return void
/// None
////////////////////////////////////////////////////////////////////////////////
extern void PonMgrLinkQueueConfig(epon_mac_q_cfg_t *cfg)
{
    U8 i = 0;
    memset(LinkQueueInd, 0, sizeof(LinkQueueInd));
    if (oam_mode == rdpa_epon_dpoe || oam_mode == rdpa_epon_bcm)
    {
        for (i = 0; (i < cfg->link_num) && (i < TkOnuMaxBiDirLlids); i++)
        {
            U8 oamQ = i;
            U8 dataQ = i;

            PonMgrLinkOamQSet(i, oamQ);
            LinkQueueInd[i] |= (1 << oamQ) | (1 << dataQ);
            PonMgrSetWeight(i, cfg->q_cfg[0].level, cfg->q_cfg[0].weight);
        }
    }
    else
    {
        U8 oamQ = 0;
        U8 dataQ[CtcSLlidTotalDataQNum] = {1, 2, 3, 4, 5, 6, 7};

        // for oam queue
        PonMgrLinkOamQSet(0, oamQ);
        LinkQueueInd[0] |= (1 << oamQ);
        PonMgrSetWeight(0, cfg->q_cfg[0].level, cfg->q_cfg[0].weight);
        // for data queue
        for (i = 0; i < CtcSLlidTotalDataQNum; i++)
        {
            LinkQueueInd[0] |= 1 << dataQ[i];
            PonMgrSetWeight(0, cfg->q_cfg[i + CtcSLlidDataQMinIndex].level,
                            cfg->q_cfg[i + CtcSLlidDataQMinIndex].weight);
        }
    }
}

////////////////////////////////////////////////////////////////////////////////
/// \brief Tells if a given link keeps receiving gates
///
/// \param link Index of the link we query
///
/// \return
/// TRUE if link is alive
////////////////////////////////////////////////////////////////////////////////
// extern
BOOL PonMgrLinkAlive(LinkIndex link)
{
    return ((linksAlive & (1UL << link)) != 0);
} // PonMgrLinkAlive

void PonMgrSetLaserStatus(rdpa_epon_laser_tx_mode mode)
{
    laser_tx_mode = mode;
    if (mode != rdpa_epon_laser_tx_off)
    {
        laserTxBurstMode = mode;
    }
#ifdef CONFIG_EPON_10G_SUPPORT
    XifLaserTxModeSet((LaserTxMode)laser_tx_mode);
#endif
    LifLaserTxModeSet(laser_tx_mode);
}

rdpa_epon_laser_tx_mode PonMgrGetLaserStatus(void)
{
    return laser_tx_mode;
}

rdpa_epon_laser_tx_mode PonMgrGetLaserBurstStatus(void)
{
    return laserTxBurstMode;
}

////////////////////////////////////////////////////////////////////////////////
/// \brief enable/disable 10G FEC auto_detection
///
/// \param enable
///
/// \return
/// none
////////////////////////////////////////////////////////////////////////////////
// extern
void PonMgr10gFecAutoDetSet(BOOL enable)
{
    fec10gAutoSwEn = enable;
}

////////////////////////////////////////////////////////////////////////////////
/// \brief get 10G FEC auto_detection enable state
///
/// \return
///  BOOL enable or not
////////////////////////////////////////////////////////////////////////////////
// extern
BOOL PonMgr10gFecAutoDetGet(void)
{
    return fec10gAutoSwEn;
}

////////////////////////////////////////////////////////////////////////////////
/// \brief Remove all resources needed to register a link
///
/// \param link index of the link to destroy
///
/// \return
/// None
////////////////////////////////////////////////////////////////////////////////
// extern
void PonMgrDestroyLink(LinkIndex link)
{
#ifdef CONFIG_EPON_10G_SUPPORT
    XifDeleteLink(link);
#endif
    LifDeleteLink(link);

    if (link < TkOnuFirstRxOnlyLlid)
    {
        // disable grants while not in use, we shouldn't receive any while the
        // LLID is disabled, but this ensures the hardware is in a known state
        // and aids debugging
        EponGrantDisable(1UL << link);
        // safely shut down reporting
        PonMgrStopLinks(1UL << link);
        // now that the link is totally shut down, put the grant fifo in reset
        // this is potentially unnecessary, but ensures the link starts in a
        // known state the next time we use it
        EponGrantReset(1UL << link);
        // Default FEC on link
        PonMgrSetDefaultFec(link, FecApp1G);
    }
} // PonMgrDestroyLink

////////////////////////////////////////////////////////////////////////////////
/// \brief Configure all resources needed to register a link
///
/// \param link index of the link
/// \param llid physical LLID value
///
/// \return
/// None
////////////////////////////////////////////////////////////////////////////////
// extern
void PonMgrCreateLink(LinkIndex link, PhyLlid llid)
{
    // make sure the link is in a good state before setting it up
    PonMgrDestroyLink(link);

    if (link < TkOnuNumBiDirLlids)
    {
        // Default Bcap
        PonMgrSetBurstCap(link, NULL);
        // Default FEC
        PonMgrSetDefaultFec(link, FecApp1G);

        if (EncryptModeGet(link) != EncryptModeDisable)
        {
            (void)EncryptLinkSet(link, EncryptModeDisable, EncryptOptNone);
        }

        // bring up reporting while we are guaranteed to not be processing any
        // grants
        PonMgrStartLinks(1UL << link);
        // now that the reporting hardware is up, enable grants
        EponGrantClearReset(1UL << link);
        EponGrantEnable(1UL << link);
    }

    LifCreateLink(link, llid);
#ifdef CONFIG_EPON_10G_SUPPORT
    XifCreateLink(link, llid);
#endif
} // PonMgrCreateLink

///////////////////////////////////////////////////////////////////////////////
/// \brief Get Data Queue L1 Map
///
///
/// \return L1 Map
///
////////////////////////////////////////////////////////////////////////////////
// extern
U32 PonMgrDataQueueL1MapGet(LinkIndex link)
{
    U8 i;
    U8 linkNum;
    U32 l1Map = 0;
    if (link == LinkIndexAll)
    {
        linkNum = OntmMpcpGetNumLinks();
        for (i = 0; i < linkNum; i++)
        {
            l1Map |= LinkQueueInd[i];
        }
    }
    else
    {
        l1Map |= LinkQueueInd[link];
    }
    return l1Map;
}

int PonMgrActToWanState(LinkIndex link, BOOL enable)
{
    if (enable)
    {
        if (OnuOsAssertGet(OsAstAlmLinkRegSucc, link))
        {
            PonMgrUserTrafficSet(link, TRUE);
            return 0;
        }
    }
    else
    {
        if (!OnuOsAssertGet(OsAstAlmLinkRegSucc, link))
        {
            if (link < OntmMpcpGetNumLinks())
            {
                PonMgrUserTrafficSet(link, FALSE);
                StartRegisteringNewLink(link);
            }
            return 0;
        }
    }
    return -1;
}

void PonLosCheckTimeSet(U16 time)
{
    PonLosChkime = time;
    PonDebug(PonDebugDefault, ("Epon los time %d\n", time));
    return;
}

U16 PonLosCheckTimeGet(void)
{
    return PonLosChkime;
}

////////////////////////////////////////////////////////////////////////////////
/// \brief Check Los
///
/// \return
/// None
////////////////////////////////////////////////////////////////////////////////
static BOOL Los(void)
{
#ifdef CONFIG_EPON_10G_SUPPORT
    if (PonCfgDbGetDnRate() == LaserRate10G)
    {
        return !XifLocked();
    }
    else
#endif
    {
        return !LifLocked();
    }
}

////////////////////////////////////////////////////////////////////////////////
/// \brief Pon los check handle
///
/// \return
/// None
////////////////////////////////////////////////////////////////////////////////
static BOOL PonLosCheckHandle(BOOL enable)
{
    U8 i = 3;
    BOOL ret = FALSE;
    U16 time = PonLosCheckTimeGet();

    // no configu any check time or no stats change or no los happen
    if ((time == 0) || (enable == lastLos) || (enable == FALSE))
    {
        ret = TRUE;
    }
    else
    {
        DelayMs(time);
        // clear first
        (void)Los();
        while (i-- > 0)
        {
            if (Los())
            {
                ret = TRUE;
            }
        }
    }

    if ((enable != lastLos) || firstSync)
    {
        int lof = enable ? 1 : 0;
        pon_serdes_lof_fixup_irq(lof);
    }

    lastLos = enable;
    firstSync = FALSE;

    return (ret);
}

////////////////////////////////////////////////////////////////////////////////
/// \brief Gate los check handle
///
/// \return
/// None
////////////////////////////////////////////////////////////////////////////////
BOOL GateLosCheckHandle(BOOL sync)
{
    BOOL ret = FALSE;
    U16 time = GateLosCheckTimeGet();

    if (time > PonLosCheckTimeGet())
        time = time - PonLosCheckTimeGet();
    else
        time = 0;

    // do not need continue check
    if ((time == 0) || (sync == lastEponInSync) || (sync == TRUE))
    {
        lastEponInSync = sync;
        return TRUE;
    }

    // check sync if lost
    while (!EponInSync(los))
    {
        if (time == 0)
        {
            ret = TRUE;
            break;
        }
        DelayMs(1);
        time--;
    }
    // StopPolledTimer ();
    lastEponInSync = sync;
    return ret;
}

////////////////////////////////////////////////////////////////////////////////
/// \brief  Cleanup PON side when in LOS
///
/// \return
/// None
////////////////////////////////////////////////////////////////////////////////
static void LosCleanUp(void)
{
    PonMgrRxDisable();
    // reset the Serdes Rx
    // SerDesPonLosCleanup (PonCfgDbGetActivePon());
    PonMgrRxEnable();
}

////////////////////////////////////////////////////////////////////////////////
/// \brief Do we have a signal?
///
/// \return
/// TRUE if loss of signal, FALSE otherwise
////////////////////////////////////////////////////////////////////////////////
// extern
BOOL PonMgrLos(void)
{
    return los;
} // PonMgrLos

////////////////////////////////////////////////////////////////////////////////
/// \brief 10G FEC mode switch automically.
///          RX and TX mode always keep the same.
///
/// \return
/// None
////////////////////////////////////////////////////////////////////////////////
// extern
void PonMgr10gFecAutoSwitch(void)
{
    U8 link;
    BOOL enable = TRUE;
    BOOL retVal = TRUE;
    LinkMap oldStartedLinks = 0;

    oldStartedLinks = PonMgrStartedLinksGet();

    enable = FecRxLinkState(0);
    enable = (!enable);

    PonMgrStopLinks(AllLinks);

    for (link = 0; link < TkOnuFirstRxOnlyLlid; link++)
        retVal = retVal ? FecModeSet(link, enable, enable, FecApp10G) : retVal;

    PonMgrStartLinks(oldStartedLinks);

    PonDebug(PonDebugDefault, ("10G FEC auto switch to %u, ret:%u \n", enable, retVal));
}

///////////////////////////////////////////////////////////////////////////////
/// \brief Get Pon side Ppm Calibration state
///
///
/// \return
/// current state of Pon side Ppm Calibration
////////////////////////////////////////////////////////////////////////////////
// extern
PonMgrPpmCalState_e PonMgrPpmCalStateGet(void)
{
    return ppmCalState;
}

////////////////////////////////////////////////////////////////////////////////
/// \brief During PON signal detection this will trigger the next attempt to
/// sync
///
/// Configures
///
/// \return
/// None
////////////////////////////////////////////////////////////////////////////////
// extern
static void PonManagerPoll(EponTimerModuleId moduleId)
{
    BOOL inSync; // Does the low level tell us we are in sync?
    static BOOL lastInSync = TRUE;
    static U8 debounce = 0; // 0 means it has been debounced.
    serdes_wan_type_t wan_type;

    if (!epon_mac_init_done)
        return;

    if (!g_MpcpRegisterEn)
        return;

    if (wan_serdes_type_try_get(&wan_type))
    {
        __logDebug("wan_serdes_type_try_get() fail\n");
        return;
    }

    // Update event driven variable.
    los = Los();
    eponInSync = EponInSync(los);
    linksAlive = EponRcvdGrants() | (linksAlive & (~EponMissedGrants()));
    // I think I am in sync if epon tells me so and if I don't have LOS
    inSync = eponInSync && (!los);

    if (los)
    {
        LosCleanUp();
        DelayMs(1);
        (void)Los();
        // mpcpGateNum = 0;
    }

    // 10G RX FEC auto-detection.
    // Only done when rx rate is 10G and no link is online.
    if (PonCfgDbGetDnRate() == LaserRate10G && 
        fec10gAutoSwEn &&
        OntmMpcpLinksRegistered() == 0 &&
        OntmMpcpLinkStateGet(0) == rdpa_epon_link_registering)
    {
        fec10gLosCnt = los ? (fec10gLosCnt + 1) : 0;

        if (fec10gLosCnt >= Fec10gDetectInterval)
        {
            PonMgr10gFecAutoSwitch();
            fec10gLosCnt = 0;
        }
    }

    // capture optical los happen
    // invalid los detection if los resume between(ctc3.0).
    if (PonLosCheckHandle(los) == FALSE)
    {
        return;
    }

    // capture sync los happen
    // invalid sync los detection if sysn resume between some time(ctc3.0)
    if (GateLosCheckHandle(eponInSync) == FALSE)
    {
        return;
    }

    // If someone needs to alter my perception of the sync state
    if (PonCfgDbGetRegCb() != NULL)
    {
        inSync = (PonCfgDbGetRegCb())(los, eponInSync);
    }

    // Debouncing
    if (inSync != lastInSync)
    {
        // It was 0xFF before.
        // The loop period here is 10ms. So it seems too long, 2.56s.
        // Generally, 1s is enough. So cheng it to 100.
        debounce = 100;
        lastInSync = inSync;
    }
    else if (debounce != 0)
    {
        debounce--;
    }
    else
    {
        ;
    }

    if (wan_type == SERDES_WAN_TYPE_EPON_10G_SYM)
    {
        if (inSync && ppmCalState == PonMgrPpmCalDone)
        {
            ppmCalState = PonMgrPpmCalStable;
            PonDebug(PonDebugDefault, ("ppm calibration to stable state \n"));
        }
    }

    // Only do something if we have a transition or when the ONU is boot up
    if (inSync != ponMgrInSync)
    {
        if (!inSync)
        {
            eponUsrDebug(DebugEponUsr, ("Pon Los detected!!!\n"));
            if (g_HoldMacState)
            {
                __logDebug("ignore PonLoS\n");
                return;
            }

            // inform MPCP module of de-sync
            if (PonCfgDbGetMpcpCb() != NULL)
            {
                (PonCfgDbGetMpcpCb())();
            }
            // Set Alarm for LoS
            OsAstMsgQSet(OsAstAlmEponLos, 0, 0);
            ponMgrInSync = FALSE;
            synce_holdover_wan_linkdown_atomic_handler();

            if (wan_type == SERDES_WAN_TYPE_EPON_10G_SYM)
            {
                ppmCalState = PonMgrPpmCalToDo;
                PonDebug(PonDebugDefault, ("ppm calibration to not do yet state \n"));
            }

            PonDebug(PonDebugDefault, ("PonLoS\n"));
        }
        else if (debounce == 0)
        {
            if (wan_type == SERDES_WAN_TYPE_EPON_10G_SYM)
            {
#ifdef PLL_PPM_ADJ
                printk("pll_ppm_adj_FracN_10G(EPON_10_10, 10, FALSE);\n");
                pll_ppm_adj_FracN_10G(EPON_10_10, 10, FALSE);
#endif
                ppmCalState = PonMgrPpmCalDone;
                PonDebug(PonDebugDefault, ("ppm calibration to done state \n"));
            }
            // clear alarm for Los
            OsAstMsgQClr(OsAstAlmEponLos, 0, 0);
            ponMgrInSync = TRUE;
            synce_holdover_ae_linkup_atomic_handler();

#ifdef CONFIG_EPON_CLOCK_TRANSPORT
            ClkInit();
#endif
        }
        else
        {
            ;
        }
    }
} // PonManagerPoll

////////////////////////////////////////////////////////////////////////////////
/// \brief get fatal error auto reset cfg state
///
/// \return
///  BOOL enable or not
////////////////////////////////////////////////////////////////////////////////
// extern
BOOL PonMgrFatalErrRstEnGet(void)
{
    return fatalErrAutoRst;
}

////////////////////////////////////////////////////////////////////////////////
/// \brief enable/disable fatal error auto reset
///
/// \param enable
///
/// \return
/// none
////////////////////////////////////////////////////////////////////////////////
// extern
void PonMgrFatalErrRstEnSet(BOOL enable)
{
    fatalErrAutoRst = enable;
}

////////////////////////////////////////////////////////////////////////////////
/// OntmMpcpHandleTimer:  Background checking on links
///
// Parameters:
/// None
///
/// \return
/// None
////////////////////////////////////////////////////////////////////////////////
static void PonMgrAlmHandleTimer(EponTimerModuleId moduleId)
{
    U64 BULK eponRx;
    U64 BULK eponTx;
    static U64 BULK eponRxLast = 0;
    static U64 BULK eponTxLast = 0;

    if (!epon_mac_init_done)
        return;

    if (EponAnyFatalEvent())
    {
        //////////Reset All Upstream DataPath
        PonDebug(PonDebugDefault, ("Epon fatal event happens...\n"));

        if (PonMgrFatalErrRstEnGet())
        {
            PonDebug(PonDebugDefault, ("do reboot...\n"));
            OsAstMsgQSet(OsAstAlmLinkFailSafeReset, 0, 1);
        }
    }

    // Pon up/dn rate detection
    if (OntmMpcpLinksRegistered() != 0)
    {
        OsAstMsgQSet(ponCfgAlm.regUp, 0, 0);
        OsAstMsgQSet(ponCfgAlm.regDn, 0, 0);
    }
    else
    {
        OsAstMsgQClr(ponCfgAlm.regUp, 0, 0);
        OsAstMsgQClr(ponCfgAlm.regDn, 0, 0);
    }

    // Pon up/dn activity detection
    (void)StatsGetEpon(StatIdTotalFramesRx, &eponRx);
    (void)StatsGetEpon(StatIdTotalFramesTx, &eponTx);
    if (eponTx != eponTxLast)
    {
        eponTxLast = eponTx;
        OsAstMsgQSet(ponCfgAlm.actUp, 0, 0);
    }
    else
    {
        OsAstMsgQClr(ponCfgAlm.actUp, 0, 0);
    }
    if (eponRx != eponRxLast)
    {
        eponRxLast = eponRx;
        OsAstMsgQSet(ponCfgAlm.actDn, 0, 0);
    }
    else
    {
        OsAstMsgQClr(ponCfgAlm.actDn, 0, 0);
    }
}

////////////////////////////////////////////////////////////////////////////////
// extern
void PonMgrFlushL1L2(LinkIndex link)
{
    LinkMap linkmap = 1UL << link;
    U32 l2s = PonMgrEponL2Maps(linkmap);
    U32 l1s = l2s;

    // disable runner queue so no packet willenter l1/l2
    DisableLinkRunnerQueue(linkmap);
    // disable upstream transmission so that no frames are in transit
    PonMgrPauseLinks(linkmap);

    // now that no frames are coming in or going out it is safe to disable the
    // L1/L2 fifos/schedulers

    // only flush data l2 queues in ctc
    if (PonMgrReportModeGet() == RptModeMultiPri8)
    {
        l2s = l2s & 0xFE;
        l1s = l2s;
    }

    // FLush L2 FIFO
    EponRepeatlyFlushL2Fifo(linkmap, l2s, l1s);
    EponSetL1Reset(l1s);
    EponSetL2Reset(l2s);

    EponBBHUpsHaultStatusClr();
    EponBBHUpsHaultClr();
    startedLinks &= ~(linkmap);

    // now that we're sure the link is clean, enable the L1/L2 fifos
    PonMgrEnableL1L2(linkmap);
    // now that the L1/L2 are back up it's safe to transmit upstream
    PonMgrResumeLinks(linkmap);

    EnableLinkRunnerQueue(linkmap);
    startedLinks |= linkmap;
}

////////////////////////////////////////////////////////////////////////////////
/// \brief Register the alarm id for each pon alarm
///
/// Initial configuration for PON.
///
/// \return
/// None
////////////////////////////////////////////////////////////////////////////////
static void PonMgrAlmReg(void)
{
    if (PonCfgDbGetUpRate() == LaserRate10G)
    {
        ponCfgAlm.regUp = OsAstAlmOnt10GUpRegistered;
        ponCfgAlm.actUp = OsAstAlmOnt10GUpActivity;
    }
    else
    {
        ponCfgAlm.regUp = OsAstAlmOnt1GUpRegistered;
        ponCfgAlm.actUp = OsAstAlmOnt1GUpActivity;
    }

    if (PonCfgDbGetDnRate() == LaserRate10G)
    {
        ponCfgAlm.regDn = OsAstAlmOnt10GDnRegistered;
        ponCfgAlm.actDn = OsAstAlmOnt10GDnActivity;
    }
    else
    {
        ponCfgAlm.regDn = OsAstAlmOnt1GDnRegistered;
        ponCfgAlm.actDn = OsAstAlmOnt1GDnActivity;
    }
} // PonMgrAlmReg

////////////////////////////////////////////////////////////////////////////////
// extern
void PonMgrActivePonSet(PortInstance pon)
{
    if (pon < NumPonIf)
    {
        PonCfgDbActivePonSet(pon);
        PonMgrRxDisable();
        PonMgrFlushGrants(AllLinks);
        PonMgrRxEnable();
    }
}

////////////////////////////////////////////////////////////////////////////////
// extern
void PonMgrSetReporting(PonMgrRptMode rptMode)
{
    U8 i;
    U32 size;
    curRptMode = rptMode;
    EponSetNumPri(PonMgrRptModeToPri(rptMode), PonCfgDbSchMode());

    if (PonCfgDbGetUpRate() == LaserRate10G)
    {
        size = Com10gL2DefSize;
    }
    else
    {
        if (curRptMode == RptModeFrameAligned)
        {

            size = BcmRpt1gL2DefSize;
        }
        else
        {
            size = CtcRpt1gL2DefSize;
        }
    }

    for (i = 0; i < EponNumL2Queues; ++i)
    {
        l2size[i] = size;
    }
}

////////////////////////////////////////////////////////////////////////////////
/// \brief Set L1 queue byte limit.
///
///
/// \return
/// True:success; False:fail
////////////////////////////////////////////////////////////////////////////////
// extern
BOOL PonMgrL1ByteLimitSet(U8 queue, U8 limit)
{
    return TRUE;
}

///////////////////////////////////////////////////////////////////////////////
/// \brief Get L1 queue byte limit.
///
///
/// \return
/// True:success; False:fail
////////////////////////////////////////////////////////////////////////////////
// extern
BOOL PonMgrL1ByteLimitGet(U8 queue, U8 *limit)
{
    *limit = 0;

    return TRUE;
}

////////////////////////////////////////////////////////////////////////////////
/// \brief Set received max frame size of epon mac
///
///
/// \return
/// None
////////////////////////////////////////////////////////////////////////////////
// extern
void PonMgrMaxFrameSizeSet(U16 maxFrameSize)
{
    EponSetMaxFrameSize(maxFrameSize);
}

////////////////////////////////////////////////////////////////////////////////
/// \brief Init Epon Mac Queue Config
///
///
/// \return
/// None
////////////////////////////////////////////////////////////////////////////////
// extern
void PonMgrEponMacQueueConfigInit(epon_mac_q_cfg_t *cfg)
{
    switch (oam_mode)
    {
        case rdpa_epon_dpoe:
            /* fall through */
        case rdpa_epon_bcm:
        {
            cfg->rpt_mode = RptModeFrameAligned;
            if (PonCfgDbGetUpRate() == LaserRate10G)
            {
                cfg->link_num = Bcm10gOnuNumBiDirLlids;
            }
            else
            {
                cfg->link_num = Bcm1gOnuNumBiDirLlids;
            }
            break;
        }
        default:
        {
            cfg->link_num = DefLinkNum;
            cfg->rpt_mode = RptModeMultiPri8;
            break;
        }
    }
}

////////////////////////////////////////////////////////////////////////////////
/// \brief set rdpa llid fec overhead
///
///
/// \return
/// None
////////////////////////////////////////////////////////////////////////////////
// extern
void PonMgrRdpaLlidFecSet(LinkIndex link, BOOL enable)
{
    bdmf_object_handle llid_h = NULL;
    bdmf_error_t rc = BDMF_ERR_OK;
    if (0 == rdpa_llid_get(link, &llid_h))
    {
        rc = rdpa_llid_fec_overhead_set(llid_h, enable);
        if (BDMF_ERR_OK != rc)
        {
            printk("set llid %u fec set %d fail, Err:%d\n", link, enable, rc);
        }
        bdmf_put(llid_h);
    }
}

////////////////////////////////////////////////////////////////////////////////
/// \brief set rdpa llid 8021AE overhead
///
///
/// \return
/// None
////////////////////////////////////////////////////////////////////////////////
// extern
void PonMgrRdpaLlid8021AESet(LinkIndex link, BOOL enable)
{
    bdmf_object_handle llid_h = NULL;
    bdmf_error_t rc = BDMF_ERR_OK;
    if (0 == rdpa_llid_get(link, &llid_h))
    {
        rc = rdpa_llid_q_802_1ae_set(llid_h, enable);
        if (BDMF_ERR_OK != rc)
        {
            printk("set llid %u fec set %d fail, Err:%d\n", link, enable, rc);
        }
        bdmf_put(llid_h);
    }
}

////////////////////////////////////////////////////////////////////////////////
/// \brief set rdpa llid SCI overhead
///
///
/// \return
/// None
////////////////////////////////////////////////////////////////////////////////
// extern
void PonMgrRdpaLlidSciSet(LinkIndex link, BOOL enable)
{
    bdmf_object_handle llid_h = NULL;
    bdmf_error_t rc = BDMF_ERR_OK;
    if (0 == rdpa_llid_get(link, &llid_h))
    {
        rc = rdpa_llid_sci_overhead_set(llid_h, enable);
        if (BDMF_ERR_OK != rc)
        {
            printk("set llid %u fec set %d fail, Err:%d\n", link, enable, rc);
        }
        bdmf_put(llid_h);
    }
}

////////////////////////////////////////////////////////////////////////////////
/// \brief configure epon mac polarity
///
/// \return
/// None
////////////////////////////////////////////////////////////////////////////////
static int trx_detect(int bus, void *opticaldet_desc)
{
    TRX_SIG_ACTIVE_POLARITY lbe_polarity = TRX_ACTIVE_HIGH;
    Polarity PonTxPolarity;

    if (_trx_get_lbe_polarity(opticaldet_desc, &lbe_polarity))
    {
        BCM_LOG_ERROR(BCM_LOG_ID_EPON, "error setting trx polarity\n");
        return 0;
    }

    PonTxPolarity = (TRX_ACTIVE_HIGH == lbe_polarity) ? ActiveHi : ActiveLo;

    if (PonCfgDbGetUpRate() < LaserRate10G)
    {
        LifLbePolaritySet(PonTxPolarity);
    }

#if defined(EPON_10G_COMMON) && !defined(CONFIG_BCM963158)
    if (PonCfgDbGetDnRate() == LaserRate10G)
    {
        XifXpcsLbePolaritySet(PonTxPolarity);
    }
#endif

    return 0;
}

#if defined(EPON_NX25G_SUPPORT)

////////////////////////////////////////////////////////////////////////////////
/// \brief Create discovery PLID
///
/// \param link  Link index
///
/// \return
/// None
////////////////////////////////////////////////////////////////////////////////
// extern
void PonMgr25gCreateDiscPlid(LinkIndex link)
{
    XxvIfCreateLink(link, N25_DISCOVERY_PLID);
    XxvEpnSetDiscoveryLink(link);
    XxvEpnUpsLlidDataPathSet(link, TRUE);
}

////////////////////////////////////////////////////////////////////////////////
/// \brief Pause the data path of 25G links
///
/// \param links  Bitmap of links to pause
///
/// \return
/// None
////////////////////////////////////////////////////////////////////////////////
// extern
void PonMgr25gPauseLinks(LinkMap links)
{
    U8 link;
    LinkMap L2Maps = PonMgrEponL2Maps(links);

    for (link = 0; link < TkOnuNumTotalLlids; link++)
    {
        if ((L2Maps >> link) & 0x1)
        {
            XxvEpnUpsLlidDataPathSet(link, FALSE);
        }
    }
} // PonMgr25gPauseLinks

////////////////////////////////////////////////////////////////////////////////
/// \brief Resume the data path of 25G links
///
/// \param links  Bitmap of links to resume
///
/// \return
/// None
////////////////////////////////////////////////////////////////////////////////
// extern
void PonMgr25gResumeLinks(LinkMap links)
{
    U8 link;
    LinkMap L2Maps = PonMgrEponL2Maps(links);

    for (link = 0; link < TkOnuNumTotalLlids; link++)
    {
        if ((L2Maps >> link) & 0x1)
        {
            XxvEpnUpsLlidDataPathSet(link, TRUE);
        }
    }
} // PonMgr25gResumeLinks

////////////////////////////////////////////////////////////////////////////////
/// \brief Disable L1/L2 queues of 25G links
///
/// \param links  Bitmap of links to disable
///
/// \return
/// None
////////////////////////////////////////////////////////////////////////////////
// extern
void PonMgr25gDisableL1L2(LinkMap links)
{
    U32 l2s = PonMgrEponL2Maps(links);
    U32 l1s = l2s;

    /* To do: add xxv repeat flush here */

    XxvEpnSetL2Reset(l2s);
    XxvEpnSetL1Reset(l1s);
}

////////////////////////////////////////////////////////////////////////////////
/// \brief Enable L1/L2 queues of 25G links
///
/// \param links  Bitmap of links to enable
///
/// \return
/// None
////////////////////////////////////////////////////////////////////////////////
// extern
void PonMgr25gEnableL1L2(LinkMap links)
{
    U32 l2s = PonMgrEponL2Maps(links);
    U32 l1s = l2s;

    XxvEpnClearL2Reset(l2s);
    XxvEpnClearL1Reset(l1s);
}

////////////////////////////////////////////////////////////////////////////////
/// \brief Start 25G links
///
/// \param links  Bitmap of links to start
///
/// \return
/// None
////////////////////////////////////////////////////////////////////////////////
// extern
void PonMgr25gStartLinks(LinkMap links)
{
    // flush all fifos on the link to make sure it is clean
    // FifCmdLinkFlush(links);
    // now that we're sure the link is clean, enable the L1/L2 fifos

    PonMgr25gEnableL1L2(links);
    // now that the L1/L2 are back up it's safe to transmit upstream
    PonMgr25gResumeLinks(links);

    EnableLinkRunnerQueue(links);

    startedLinks |= links;
}

////////////////////////////////////////////////////////////////////////////////
/// \brief Stop 25G links
///
/// \param links  Bitmap of links to stop
///
/// \return
/// None
////////////////////////////////////////////////////////////////////////////////
// extern
void PonMgr25gStopLinks(LinkMap links)
{
    DisableLinkRunnerQueue(links);
    // disable upstream transmission so that no frames are in transit
    PonMgr25gPauseLinks(links);
    // now that no frames are coming in or going out it is safe to disable the
    // L1/L2 fifos/schedulers
    PonMgr25gDisableL1L2(links);

    // To do: add bbh int clear here???

    startedLinks &= ~(links);
}

////////////////////////////////////////////////////////////////////////////////
/// \brief Remove 25G link
///
/// \param link index of the link to destroy
///
/// \return
/// None
////////////////////////////////////////////////////////////////////////////////
// extern
void PonMgr25gDestroyLink(LinkIndex link)
{
    XxvIfDeleteLink(link);
    XxvEpnConfigDnsLlid(link, 0, FALSE, FALSE);

    if (link < TkOnuNumTotalLlids)
    {
        // safely shut down reporting
        PonMgr25gStopLinks(1UL << link);
    }
} // PonMgr25gDestroyLink

////////////////////////////////////////////////////////////////////////////////
/// \brief Create 25G link
///
/// \param link  Link index
/// \param llid  Physical LLID
///
/// \return
/// None
////////////////////////////////////////////////////////////////////////////////
// extern
void PonMgr25gCreateLink(LinkIndex link, PhyLlid llid)
{
    PonMgr25gDestroyLink(link);

    if (link < TkOnuNumTotalLlids)
    {
        PonMgr25gStartLinks(1UL << link);
    }

    XxvIfCreateLink(link, llid);
    XxvEpnConfigDnsLlid(link, llid, TRUE, FALSE);
}

////////////////////////////////////////////////////////////////////////////////
/// \brief Create 25G PLID link
///
/// \param link  Link index
/// \param llid  Physical LLID
///
/// \return
/// None
////////////////////////////////////////////////////////////////////////////////
// extern
void PonMgr25gCreatePlidLink(LinkIndex link, PhyLlid llid)
{
    XxvEpnConfigUpstreamPlid(llid, TRUE);
    XxvIfPlidSciSet(llid);
    PonMgr25gCreateLink(link, llid);
}

////////////////////////////////////////////////////////////////////////////////
/// \brief Create 25G MLID link
///
/// \param link  Link index
/// \param llid  Physical LLID
///
/// \return
/// None
////////////////////////////////////////////////////////////////////////////////
// extern
void PonMgr25gCreateMlidLink(LinkIndex link, PhyLlid llid)
{
    XxvEpnConfigUpstreamMlid(llid, TRUE);
    PonMgr25gCreateLink(link, llid);
}

////////////////////////////////////////////////////////////////////////////////
/// \brief Initialization of Pon Configuration for 25G or more
///
/// Initial configuration for PON.
///
/// \return
/// None
////////////////////////////////////////////////////////////////////////////////
static void PonMgr25gInit(void)
{
    XxvLdpcInit();

    XxvTopClearReset(XXV_TOP_PBI_RESET_TOP, TRUE);
    mdelay(20);

    XxvEpnInit(PonCfgDbGetUpRate());
    XxvIfInit(PonCfgDbGetUpRate());

    // register timer to check gates
    EponUsrModuleTimerRegister(EPON_TIMER_TO1, PonPollingTimer, PonManagerPoll);
    // Event monitor timer.
    EponUsrModuleTimerRegister(EPON_TIMER_TO1, PonEventTimer, PonMgrAlmHandleTimer);

} // PonMgr25gInit
#endif

////////////////////////////////////////////////////////////////////////////////
/// \brief Initialization of Pon Configuration for 10G or less
///
/// Initial configuration for PON.
///
/// \return
/// None
////////////////////////////////////////////////////////////////////////////////
static void PonMgr10gInit(void)
{
    U8 idx;
    LinkIndex link;
    MacAddr baseEponMac;
    U16 macLow16;
    Polarity polarity = GetEponDefTxPolarity(0);

    FecInit();

    memset(userTrafficEnable, 0, sizeof(userTrafficEnable));
    PonMgrUserTrafficSet(0, FALSE);

    EponEpnInit(PonCfgDbGetMaxFrameSize(), PonCfgDbGetPreDraft2Dot1(),
                PonCfgDbGetNttReporting(), PonCfgDbGetUpRate());

    if (PonCfgDbGetUpRate() < LaserRate10G)
    {
        LifInit(PonCfgDbGetOffTimeOffset(), PonCfgDbGettxOffIdle(),
                polarity, PonCfgDbGetUpRate(), PonCfgDbGetDnRate());
    }

    if (PonCfgDbGetDnRate() == LaserRate10G)
    {
#ifdef CONFIG_EPON_10G_SUPPORT
        XifInit(PonCfgDbGetOffTimeOffset(), PonCfgDbGettxOffIdle(),
                polarity, PonCfgDbGetUpRate(), PonCfgDbGetDnRate());
#endif
    }

    PonMgrAlmReg();

    for (idx = 0; idx < EponNumL2Queues; ++idx)
    {
        if (PonCfgDbGetUpRate() == LaserRate10G)
        {
            l2size[idx] = Com10gL2DefSize;
        }
        else
        {
            l2size[idx] = CtcRpt1gL2DefSize;
        }
    }

    memset(linkBcap, 0, sizeof(linkBcap));

    // Whether to enable/disable the IPG for Shaper.
    for (idx = 0; idx < EponUpstreamShaperCount; ++idx)
    {
        shaperInUse[idx] = FALSE;
        EponSetShaperIpg(idx, PonCfgDbGetIpg());
    }

    memcpy(&baseEponMac, PonCfgDbGetBaseMacAddr(), sizeof(baseEponMac));

    // We need to load the MAC addresses for the links
    for (link = 0; link < TkOnuNumTxLlids; link++)
    {
        EponSetMac(link, &baseEponMac);

        if (baseEponMac.word[2] == 0xFFFF)
        {
            baseEponMac.byte[3]++;
        }

        /* baseEponMac.word[2]++ */
        macLow16 = EPON_NTOHS(baseEponMac.word[2]);
        macLow16++;
        baseEponMac.word[2] = EPON_HTONS(macLow16);
    }

    // register timer to check gates
    EponUsrModuleTimerRegister(EPON_TIMER_TO1, PonPollingTimer, PonManagerPoll);
    // Event monitor timer.
    EponUsrModuleTimerRegister(EPON_TIMER_TO1, PonEventTimer, PonMgrAlmHandleTimer);

    // ppm calibration now is only for 10G10G mode.
    // So mark the state to stable always when in other modes.
    if ((PonCfgDbGetUpRate() != LaserRate10G) || (PonCfgDbGetDnRate() != LaserRate10G))
    {
        ppmCalState = PonMgrPpmCalStable;
    }

    trxbus_register_mac(wantop_bus_get(), 0, 0, trx_detect, NULL);
} // PonMgr10gInit

////////////////////////////////////////////////////////////////////////////////
/// \brief Initialization of Pon Configuration
///
/// Initial configuration for PON.
///
/// \return
/// None
////////////////////////////////////////////////////////////////////////////////
// extern
void PonMgrInit(void)
{
#if defined(EPON_NX25G_SUPPORT)
    if (PonCfgDbGetDnRate() == LaserRate25G)
    {
        PonMgr25gInit();
    }
    else
#endif
    {
        PonMgr10gInit();
    }
} // PonMgrInit

// end of PonManager.c
