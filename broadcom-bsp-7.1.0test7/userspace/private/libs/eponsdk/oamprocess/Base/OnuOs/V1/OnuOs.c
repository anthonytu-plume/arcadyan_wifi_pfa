/*
* <:copyright-BRCM:2012:proprietary:epon
* 
*    Copyright (c) 2012 Broadcom 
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
/// \file OnuOs.c
/// \brief ONU OS misc function implementation
/// \author Jason Armstrong
/// \date November 11, 2010
///
////////////////////////////////////////////////////////////////////////////////

#include <stdlib.h>
#include <string.h>
#include "Teknovus.h"
#include "OnuOs.h"
#include "TkOs.h"

//##############################################################################
// Assertion tracking API functions
//##############################################################################
static U64 osAssertDbase[OsAstNums];
static OnuOsAssertHandler osAssertHandle[OsAstNums];
char const *osAssertDbaseName[] =
{
    // per-ONT alarms
    "AlmOntPowerLoss", // OsAstAlmOntBase,
    "AlmOntBootInvalid",
    "AlmOntSelfTestErr",
    "AlmOntFlashBusy",
    "AlmOntSysBusy",

    "AlmOntFirmwareDownload",

    "AlmOntAuthInfoUnvld",
    "AlmOntAuthenticated",

    "AlmOntGpioLinkFault",
    "AlmOntGpioCritical",
    "AlmOntGpioDyingGasp",
    "AlmOntGpioOther",

    "AlmOnt1GDnRegistered",
    "AlmOnt1GDnActivity",
    "AlmOnt10GDnRegistered",
    "AlmOnt10GDnActivity",
    "AlmOnt1GUpRegistered",
    "AlmOnt1GUpActivity",
    "AlmOnt10GUpRegistered",
    "AlmOnt10GUpActivity",
    "AlmOntSingleLinkReg",
    "AlmOntMultiLinkReg",

    "AlmOntFecUp",
    "AlmOntFecDn",

    "AlmOntSff8472Thd",

    "AlmOntBatteryLost",
    "AlmOntBatteryFail",
    "AlmOntBatteryVoltLow",

    "AlmOntPonPriSig",
    "AlmOntPonSecSig",
    "AlmOntLearnEvent",
    "AlmOntWdt",
    "AlmOntReset",
    "AlmOntRestore",
    "AlmOntProtSwitch",
    "AlmOntRogueOnu",
    "AlmOntSleepStateUpdate",
    "AlmOntLearnTblOverflow",

    // EPON port alarms
    "AlmEponLos", // OsAstAlmEponBase,
    "AlmEponLostSync",
    "AlmEponStatThreshold",
    "AlmEponActLed",
    "AlmEponStandbyLos",
    "AlmEponLaserShutdownTemp",
    "AlmEponLaserShutdownPerm",
    "AlmEponLaserOn",
    "AlmEPonLearnTblOverflow",
    "PwrMonTempHigh",
    "PwrMonTempLow",
    "PwrMonVccHigh",
    "PwrMonVccLow",
    "PwrMonTxBiasHigh",
    "PwrMonTxBiasLow",
    "PwrMonTxPowerHigh",
    "PwrMonTxPowerLow",
    "PwrMonRxPowerHigh",
    "PwrMonRxPowerLow",

    // Ethernet port alarms
    "AlmPortLearnTblOverflow", // OsAstAlmPortBase,
    "AlmPortLoopback",
    "AlmPortStatThreshold",
    "AlmPortLinkDown",
    "AlmPortBlocked",
    "AlmPortTraffic",
    "AlmPortLinkUp",
    "AlmPortDisabled",
    "AlmPortAutoNegFailure",

    // per-LLID alarms
    "AlmLinkNoGates", // OsAstAlmLinkBase,
    "AlmLinkUnregistered",
    "AlmLinkOamTimeout",
    "AlmLinkOamDiscComplete",
    "AlmLinkStatThreshold",
    "AlmLinkKeyExchange",
    "AlmLinkLoopback",
    "AlmLinkAllDown",
    "AlmLinkDisabled",
    "AlmLinkRegStart",
    "AlmLinkRegSucc",
    "AlmLinkRegFail",
    "AlmLinkRegTimeOut",
    "AlmLinkCtcOamDiscComplete",

    // per-Queue alarms
    "AlmQueueStatThd", // OsAstAlmQueueBase,

    // other alarms        
    "AlmGpioInput",   // OsAstAlmOtherBase,

    ////////////////////////////////////////////////////////////////////////////
    /// Os Stat Assert Id
    ////////////////////////////////////////////////////////////////////////////
    // Rx stats
    "StatBytesRx", // OsAstStatRxBase,

    "StatTotalFramesRx",
    "StatUnicastFramesRx",
    "StatMcastFramesRx",
    "StatBcastFramesRx",

    "StatFcsErr",
    "StatCrc8Err",
    "StatLineCodeErr",

    "StatFrameTooShort",
    "StatFrameTooLong",
    "StatInRangeLenErr",
    "StatOutRangeLenErr",
    "StatAlignErr",    
    // bin sizes available on Ethernet ports only
    "StatRx64Bytes",
    "StatRx65_127Bytes",
    "StatRx128_255Bytes",
    "StatRx256_511Bytes",
    "StatRx512_1023Bytes",
    "StatRx1024_1518Bytes",
    "StatRx1519PlusBytes",

    "StatRxFramesDropped", // dropped in queue, that is
    "StatRxBytesDropped", // dropped in queue, that is
    "StatRxBytesDelayed",
    "StatRxMaxDelay",
    "StatRxDelayThresh",

    "StatRxPauseFrames",
    "StatRxControlFrames",

    "StatErrFrames",
    "StatErrFramePeriods",
    "StatErrFrameSummary",

    // Tx stats
    "StatBytesTx", // OsAstStatTxBase,
    "StatTotalFramesTx",
    "StatUnicastFramesTx",
    "StatMcastFramesTx",
    "StatBcastFramesTx",

    "StatSingleColl",
    "StatMultiColl",
    "StatLateColl",
    "StatFrAbortXsColl",

    // bin sizes available on Ethernet ports only
    "StatTx64Bytes",
    "StatTx65_127Bytes",
    "StatTx128_255Bytes",
    "StatTx256_511Bytes",
    "StatTx512_1023Bytes",
    "StatTx1024_1518Bytes",
    "StatTx1519PlusBytes",

    "StatTxFramesDropped", // dropped in queue, that is
    "StatTxBytesDropped", // dropped in queue, that is
    "StatTxBytesDelayed",
    "StatTxMaxDelay",
    "StatTxDelayThresh",
    "StatTxUpUnusedBytes",

    "StatTxPauseFrames",
    "StatTxControlFrames",
    "StatTxDeferredFrames",
    "StatTxExcessiveDeferralFrames",

    "StatMpcpMACCtrlFramesTx",
    "StatMpcpMACCtrlFramesRx",
    "StatMpcpTxRegAck",
    "StatMpcpTxRegRequest",
    "StatMpcpTxReport",
    "StatMpcpRxGate",
    "StatMpcpRxRegister",

    ////////////////////////////////////////////////////////////////////////////
    /// Os Diagnosis Assert Id
    ////////////////////////////////////////////////////////////////////////////
    "DiagState", //OsAstDiagBase,

    ////////////////////////////////////////////////////////////////////////////
    /// Os System Assert Id
    ////////////////////////////////////////////////////////////////////////////
    "PowerFail", // OsAstSysBase,
    "OntDir",
    "FifCmd",
    "UniMgr",
    "Master"
};

////////////////////////////////////////////////////////////////////////////////
/// \brief Map an assertion id
///
/// This function maps an assertion id to internal store id.
///
/// \param id Assertion to raise
///
/// \return
/// mapped id
////////////////////////////////////////////////////////////////////////////////
U16 OnuOsAssertMap(OnuAssertId id)
{
    U16 map;

    ////////////////////////////////////////////////////////////////////////////
    /// Os Alarm Assert Id Mapping
    ////////////////////////////////////////////////////////////////////////////
    if (id < OsAstAlmEnd)
    {
        if (id < OsAstAlmOntEnd)
        {
            map = id - OsAstAlmOntBase;
        }
        else if ((id >= OsAstAlmEponBase) && (id < OsAstAlmEponEnd))
        {
            map = (id - OsAstAlmEponBase) + OsAstAlmOntNums;
        }
        else if ((id >= OsAstAlmPortBase) && (id < OsAstAlmPortEnd))
        {
            map = (id - OsAstAlmPortBase) + OsAstAlmOntNums + OsAstAlmEponNums;
        }
        else if ((id >= OsAstAlmLinkBase) && (id < OsAstAlmLinkEnd))
        {
            map = (id - OsAstAlmLinkBase) + OsAstAlmOntNums + OsAstAlmEponNums + OsAstAlmPortNums;
        }
        else if ((id >= OsAstAlmQueueBase) && (id < OsAstAlmQueueEnd))
        {
            map = (id - OsAstAlmQueueBase) + OsAstAlmOntNums + OsAstAlmEponNums + OsAstAlmPortNums +
                  OsAstAlmLinkNums;
        }
        else
        {
            map = (id - OsAstAlmOtherBase) + OsAstAlmOntNums + OsAstAlmEponNums + OsAstAlmPortNums +
                  OsAstAlmLinkNums + OsAstAlmQueueNums;
        }
    }
    ////////////////////////////////////////////////////////////////////////////
    /// Os Stat Assert Id Mapping
    ////////////////////////////////////////////////////////////////////////////
    else if ((id >= OsAstStatBase) && (id < OsAstStatEnd))
    {
        if ((id >= OsAstStatRxBase) && (id < OsAstStatRxEnd))
        {
            map = (id - OsAstStatRxBase) + OsAstAlmNums;
        }
        else
        {
            map = (id - OsAstStatTxBase) + OsAstAlmNums + OsAstStatRxNums;
        }
    }
    ////////////////////////////////////////////////////////////////////////////
    /// Os Diagnosis Assert Id Mapping
    ////////////////////////////////////////////////////////////////////////////
    else if ((id >= OsAstDiagBase) && (id < OsAstDiagEnd))
    {
        map = (id - OsAstDiagBase) + OsAstAlmNums + OsAstStatNums;
    }
    ////////////////////////////////////////////////////////////////////////////
    /// Os System Assert Id Mapping
    ////////////////////////////////////////////////////////////////////////////
    else if ((id >= OsAstSysBase) && (id < OsAstSysEnd))
    {
        map = (id - OsAstSysBase) + OsAstAlmNums + OsAstStatNums + OsAstDiagNums;
    }
    else
    {
        map = OnuAssertIdInVld;
    }

    return map;
} // OnuOsAssertMap
static OnuOsAssertHandler BULK osAssertHandleClear[OsAstNums];

////////////////////////////////////////////////////////////////////////////////
/// \brief Set an assertion
///
/// This function sets an assertion state to TRUE.
///
/// \param id Assertion to raise
/// \param inst Instance number
///
/// \return
/// None
////////////////////////////////////////////////////////////////////////////////
void OnuOsAssertSet(OnuAssertId id, U8 inst)
{
    U16 FAST idx = OnuOsAssertMap(id);
    U64 FAST old;

    if (idx < OsAstNums)
    {
        old = osAssertDbase[idx];

        osAssertDbase[idx] |= (1ULL << inst);
        if ((old != osAssertDbase[idx]) && (osAssertHandle[idx] != NULL))
        {
            (*osAssertHandle[idx])(inst);
        }
    }
} // OnuOsAssertSet

////////////////////////////////////////////////////////////////////////////////
/// \brief Clean an assertion
///
/// This function sets an assertion state to FALSE.
///
/// \param id Assertion to clear
/// \param inst Instance number
///
/// \return
/// None
////////////////////////////////////////////////////////////////////////////////
void OnuOsAssertClr(OnuAssertId id, U8 inst)
{
    U16 FAST idx = OnuOsAssertMap(id);
    U64 FAST old;

    if (idx < OsAstNums)
    {
        old = osAssertDbase[idx];

        osAssertDbase[idx] &= ~(1ULL << inst);
        if ((old != osAssertDbase[idx]) && (osAssertHandleClear[idx] != NULL))
        {
            (*osAssertHandleClear[idx])(inst);
        }
    }
} // OnuOsAssertClr

////////////////////////////////////////////////////////////////////////////////
/// \brief Get the current state of an assertion
///
/// This function gets the active state of an assertion.
///
/// \param id Assertion to get
/// \param inst Instance number
///
/// \return
/// TRUE if the assert is active, FALSE if not
////////////////////////////////////////////////////////////////////////////////
BOOL OnuOsAssertGet(OnuAssertId id, U8 inst)
{
    U16 FAST idx = OnuOsAssertMap(id);

    if (idx < OsAstNums)
    {
        return (osAssertDbase[idx] & (1ULL << inst)) != 0;
    }

    return FALSE;
} // OnuOsAssertGet

////////////////////////////////////////////////////////////////////////////////
/// \brief Get the current assert value of some id
///
/// This function gets the active state of an assertion.
///
/// \param id Assertion to get
///
/// \return
/// the whole value of this assert
////////////////////////////////////////////////////////////////////////////////
U64 OnuOsAssertDbAll(OnuAssertId id)
{
    return osAssertDbase[id];
} // OnuOsAssertDbAll

////////////////////////////////////////////////////////////////////////////////
/// \brief Set a callback handle for assertion
///
/// This function associates a handler function with an assertion.  When an
/// assertion is raised (transitions from clear to set) the handler function
/// will be called.  The instance map is provided to the handler.
///
/// \param id Assertion to get
/// \param handler Callback to register
///
/// \return
/// None
////////////////////////////////////////////////////////////////////////////////
void OnuOsAssertHandleSet(OnuAssertId id, OnuOsAssertHandler handler)
{
    U16 FAST idx = OnuOsAssertMap(id);

    if (idx < OsAstNums)
    {
        osAssertHandle[idx] = handler;
    }
} // OnuOsAssertHandleSet

////////////////////////////////////////////////////////////////////////////////
/// \brief Set a callback handle for assertion clear
///
/// This function associates a handler function with an assertion clear.
/// When an assertion is cleared (transitions from set to clear) the handler
/// function will be called.  The instance map is provided to the handler.
///
/// \param id Assertion to get
/// \param handler Callback to register
///
/// \return
/// None
////////////////////////////////////////////////////////////////////////////////
//extern
void OnuOsAssertClearHandleSet(OnuAssertId id, OnuOsAssertHandler handler)
{
    U16 FAST idx = OnuOsAssertMap(id);

    if (idx < OsAstNums)
    {
        osAssertHandleClear[idx] = handler;
    }
}

////////////////////////////////////////////////////////////////////////////////
/// \brief Initialize assertion tracking database
///
/// This function initializes the assertion tracking database.  The database is
/// initialized with all conditions cleared.
///
/// \return
/// None
////////////////////////////////////////////////////////////////////////////////
static void OnuOsAssertInit(void)
{
    memset(osAssertDbase, 0, sizeof(osAssertDbase));
    memset(osAssertHandle, 0, sizeof(osAssertHandle));
    memset(osAssertHandleClear, 0, sizeof(osAssertHandleClear));

    if ((sizeof(osAssertDbaseName) / sizeof(char *)) != OsAstNums)
        EponSdkPrint("****** The alarm name list is not matching the alarm id!!!!*****");
} // OnuOsAssertInit

////////////////////////////////////////////////////////////////////////////////
/// \brief Start the operating system
///
/// This functions starts the operating system.  It must be called before using
/// any operating system features.
///
/// \param caching Is data caching enabled
///
/// \return
/// None
////////////////////////////////////////////////////////////////////////////////
void OnuOsInit(void)
{
    OnuOsAssertInit();
} // OnuOsInit

// End of file OnuOs.c
