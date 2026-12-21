/***********************************************************************
 *
 *  Copyright (c) 2014 Broadcom
 *  All Rights Reserved
 *
<:label-BRCM:2012:proprietary:omcid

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
 *
 ************************************************************************/

/*****************************************************************************
*    Description:
*
*      OMCI PM lib counter collection functions.
*
*****************************************************************************/

/* ---- Include Files ----------------------------------------------------- */

#include <time.h>
#include <math.h>

#include "omci_pm_priv.h"


/* ---- Private Constants and Types --------------------------------------- */

#define GEM_PORTIDX_MAPPER_MAX 32
#define READ_BUF_SIZE_MAX      1024


/* ---- Macro API definitions --------------------------------------------- */

/*
 * Handle the cases that ANI-G, GEM port, and ETH UNI (including VEIP)
 * may be monitored by multiple PM MEs.
 */
#define isPmEntryMatchPollType(entryType, pollType) \
  (((pollType == MDMOID_ANI_G) && \
  ((entryType == MDMOID_FEC_PM_HISTORY_DATA) || \
  (entryType == MDMOID_X_GPON_TC_PM_HISTORY_DATA) || \
  (entryType == MDMOID_X_GPON_DS_MGMT_PM_HISTORY_DATA) || \
  (entryType == MDMOID_X_GPON_US_MGMT_PM_HISTORY_DATA) || \
  (entryType == MDMOID_ENHANCED_FEC_PM_HD) || \
  (entryType == MDMOID_ENERGY_CONSUMPTION_PM_HISTORY_DATA) || \
  (entryType == MDMOID_ENHANCED_TC_PM_HD))) || \
  ((pollType == MDMOID_GEM_PORT_NETWORK_CTP) && \
  ((entryType == MDMOID_GEM_PORT_PM_HISTORY_DATA) || \
  (entryType == MDMOID_GEM_PORT_PM_HISTORY_DATA9844))) ||\
  ((pollType == MDMOID_PPTP_ETHERNET_UNI) && \
  ((entryType == MDMOID_ETHERNET_PM_HISTORY_DATA) || \
  (entryType == MDMOID_ETHERNET_PM_HISTORY_DATA2) || \
  (entryType == MDMOID_ETHERNET_PM_HISTORY_DATA3) || \
  (entryType == MDMOID_DOWNSTREAM_ETHERNET_FRAME_PM_HISTORY_DATA) || \
  (entryType == MDMOID_UPSTREAM_ETHERNET_FRAME_PM_HISTORY_DATA) || \
  (entryType == MDMOID_ETHERNET_FRAME_EXTENDED_PM) || \
  (entryType == MDMOID_ETHERNET_FRAME_EXTENDED_PM64_BIT))))

#define incCounter32bit(actStatP, baseStatP, localStatP, offset, name, debug) \
{ \
  UINT32 *actValP = getCounterVal32bit(actStatP, offset); \
  UINT32 *baseValP = getCounterVal32bit(baseStatP, offset); \
  UINT32 *localValP = getCounterVal32bit(localStatP, offset); \
 \
  omci_pm_incStatWithCeiling(actValP, \
    omci_pm_calcStatDelta(*baseValP, *localValP)); \
  if (debug != FALSE) \
  { \
      omci_pm_debugStatOutput(name, *localValP, *baseValP, *actValP); \
  } \
}

#define incCounter64bit(actStatP, baseStatP, localStatP, offset, name, debug) \
{ \
  UINT64 *actValP = getCounterVal64bit(actStatP, offset); \
  UINT64 *baseValP = getCounterVal64bit(baseStatP, offset); \
  UINT64 *localValP = getCounterVal64bit(localStatP, offset); \
 \
  omci_pm_incStatWithCeiling_64x(actValP, \
    omci_pm_calcStatDelta_64(*baseValP, *localValP)); \
  if (debug != FALSE) \
  { \
      omci_pm_debugStatOutput_64(name, *localValP, *baseValP, *actValP); \
  } \
}

/* ETH counter for EXT PM. */
#define getLocalEthCounter(_port, _isDs, _localStatP, _pmRet) \
{ \
    if ((_isDs) == TRUE) \
    { \
        (_pmRet) = bcm_omcipm_getCounters(BCM_OMCI_PM_CLASS_ENETDN, \
          (_port), (_localStatP)); \
    } \
    else \
    { \
        (_pmRet) = bcm_omcipm_getCounters(BCM_OMCI_PM_CLASS_ENETUP, \
          (_port), (_localStatP)); \
    } \
}

/* ETH counter for EXT PM with filters. */
#define getLocalEthCounterExt(_handle, _port, _isDs, _filters, _localStatP, _pmRet) \
{ \
    BCM_OMCI_EXTPM_CTRL ctl = {0};  \
    ctl.portType = OMCI_PM_ETHFRAME_PORTTYPE_UNI; \
    ctl.handle = &(_handle); \
    ctl.physPortId = (_port); \
    ctl.isDs = (_isDs); \
    ctl.filters = (_filters); \
    ctl.counters = (_localStatP); \
    (_pmRet) = bcm_omcipm_getCountersEthFrameExt(&ctl); \
}

/* GEM counter for EXT PM, localStat is 64bit. */
#define addLocalGemCounter(isDs, localStatP, gemLocal) \
{ \
    if (isDs == TRUE) \
    { \
        ((BCM_OMCI_PM_ETHERNET_UPDN_COUNTER64*)localStatP)->octets += \
          gemLocal.receivedPayloadBytes; \
        ((BCM_OMCI_PM_ETHERNET_UPDN_COUNTER64*)localStatP)->packets += \
          gemLocal.receivedGEMFrames; \
    } \
    else \
    { \
        ((BCM_OMCI_PM_ETHERNET_UPDN_COUNTER64*)localStatP)->octets += \
          gemLocal.transmittedPayloadBytes; \
        ((BCM_OMCI_PM_ETHERNET_UPDN_COUNTER64*)localStatP)->packets += \
          gemLocal.transmittedGEMFrames; \
    } \
}

#define incLocalGemCounter(_port, _isDs, _localStat, _pmRet) \
{ \
    BCM_OMCI_PM_GEM_PORT_COUNTER gemLocal = {0}; \
  \
    (_pmRet) = bcm_omcipm_getCounters(BCM_OMCI_PM_CLASS_GEM_PORT, \
      (_port), &gemLocal); \
    if ((_pmRet) == OMCI_PM_STATUS_SUCCESS) \
    { \
        addLocalGemCounter((_isDs), (_localStat), gemLocal); \
    } \
}

/* GEM ETH counter for EXT PM with filters. */
#define incLocalGemCounterExt(_handle, _port, _isDs, _filters, _localStatP, _pmRet) \
{ \
    BCM_OMCI_EXTPM_CTRL ctl = {0};  \
    ctl.portType = OMCI_PM_ETHFRAME_PORTTYPE_GEM; \
    ctl.handle = &(_handle); \
    ctl.physPortId = (_port); \
    ctl.isDs = (_isDs); \
    ctl.filters = (_filters); \
    ctl.counters = (_localStatP); \
    (_pmRet) = bcm_omcipm_getCountersEthFrameExt(&ctl); \
}

/* MOCA counter for EXT PM, localStat is 64bit. */
#define addLocalMocaCounter(isDs, localStatP, mocaLocal) \
{ \
    if (isDs == TRUE) \
    { \
        ((BCM_OMCI_PM_ETHERNET_UPDN_COUNTER64*)localStatP)->octets = \
          mocaLocal.outgoingOctets_low; \
        ((BCM_OMCI_PM_ETHERNET_UPDN_COUNTER64*)localStatP)->broadcastPackets = \
          mocaLocal.outgoingBroadcastPackets; \
        ((BCM_OMCI_PM_ETHERNET_UPDN_COUNTER64*)localStatP)->multicastPackets = \
          mocaLocal.outgoingMulticastPackets; \
        ((BCM_OMCI_PM_ETHERNET_UPDN_COUNTER64*)localStatP)->packets = \
          mocaLocal.outgoingUnicastPackets + \
          mocaLocal.outgoingBroadcastPackets + \
          mocaLocal.outgoingMulticastPackets; \
     } \
     else \
     { \
         ((BCM_OMCI_PM_ETHERNET_UPDN_COUNTER64*)localStatP)->octets = \
           mocaLocal.incomingOctets_low; \
         ((BCM_OMCI_PM_ETHERNET_UPDN_COUNTER64*)localStatP)->broadcastPackets = \
           mocaLocal.incomingBroadcastPackets; \
         ((BCM_OMCI_PM_ETHERNET_UPDN_COUNTER64*)localStatP)->multicastPackets = \
           mocaLocal.incomingMulticastPackets; \
         ((BCM_OMCI_PM_ETHERNET_UPDN_COUNTER64*)localStatP)->packets = \
           mocaLocal.incomingUnicastPackets + \
           mocaLocal.incomingBroadcastPackets + \
           mocaLocal.incomingMulticastPackets; \
    } \
}

#define incLocalMocaCounter(_port, _isDs, _localStatP, _pmRet) \
{ \
    BCM_OMCI_PM_MOCA_ETHERNET_COUNTER mocaLocal = {0}; \
  \
    (_pmRet) = bcm_omcipm_getCounters(BCM_OMCI_PM_CLASS_MOCA_ENET, \
      (_port), &mocaLocal); \
    if ((_pmRet) == OMCI_PM_STATUS_SUCCESS) \
    { \
        addLocalMocaCounter((_isDs), (_localStatP), mocaLocal); \
    } \
}

#define setUpdnCounter64(d64P, s64P) \
  memcpy(d64P, s64P, sizeof(BCM_OMCI_PM_ETHERNET_UPDN_COUNTER64))


/* ---- Private Function Prototypes --------------------------------------- */

static void setUpdnCounter32(BCM_OMCI_PM_ETHERNET_UPDN_COUNTER *d32P,
  BCM_OMCI_PM_ETHERNET_UPDN_COUNTER64 *s64P);


/* ---- Private Variables ------------------------------------------------- */

/* Increase by one every 15 minutes. */
static UINT8 pmIntervalCounter = 0;
static UBOOL8 pmIntervalFlag = FALSE;

/* Use a fixed buffer to avoid memory allocation, max size = UINT64 * 14. */
static UINT8 counterbuffer[READ_BUF_SIZE_MAX];


/* ---- Functions --------------------------------------------------------- */

/*****************************************************************************
*  FUNCTION:  pm_poll_generic
*  PURPOSE:   Generic counter polling function.
*  PARAMETERS:
*      pmClassId - counter class id.
*      omcipmEntry - pointer to pm entry.
*      statSize - counter structure size.
*      schemaArrayP - pointer to the counter schema array.
*      paramNum - number of parameters in the given counter structure.
*      usrGetCounterFunc - user-provided get counter function.
*      intervalCounter - PM interval counter.
*  RETURNS:
*      None.
*  NOTES:
*      None.
*****************************************************************************/
void pm_poll_generic(BCM_OMCI_PM_CLASS_ID pmClassId, BCM_OMCIPM_ENTRY *pmEntryP,
  UINT32 statSize, BCM_OMCI_PM_SCHEMA *schemaArrayP, UINT32 paramNum,
  PM_GET_COUNTER usrGetCounterFunc, UINT8 intervalCounter)
{
    void *actStatP = NULL;
    void *baseStatP = NULL;
    void *localStatP = (void*)&counterbuffer;
    UINT32 idx;
    BCM_OMCI_PM_SCHEMA *schemaP = schemaArrayP;
    BCM_OMCI_PM_STATUS pmRet = OMCI_PM_STATUS_SUCCESS;

    if (pmEntryP->omcipm.accumulationDisable & EXTPM_GLOBAL_DISABLE)
    {
        /* PM collection is inhibited. */
        omciLog_debug("PM collection inhibited globally, class=%d", pmClassId);
        return;
    }

    actStatP = (void*)pmEntryP->pm[intervalCounter & 1];
    baseStatP = (void*)pmEntryP->pm[OMCIPM_COUNTER_TYPE_BASE];

    memset(counterbuffer, 0x0, sizeof(counterbuffer));
    if (usrGetCounterFunc != NULL)
    {
        pmRet = usrGetCounterFunc(&pmEntryP->omcipm, localStatP);
    }
    else
    {
        pmRet = bcm_omcipm_getCounters(pmClassId, pmEntryP->omcipm.portID,
          localStatP);
    }

    if (pmRet != OMCI_PM_STATUS_SUCCESS)
    {
        omciLog_notice("bcm_omcipm_getCounters error:%d, portId:%d",
          pmRet, pmEntryP->omcipm.portID);
        memcpy(baseStatP, localStatP, statSize);
        return;
    }

    /* Base data has been collected. */
    if (pmEntryP->initBaseFlag != 0)
    {
        for (idx = 0; idx < paramNum; idx++, schemaP++)
        {
            /* PM collection inhibited on this attribute. */
            if ((pmEntryP->omcipm.accumulationDisable & (1 << idx)))
            {
                continue;
            }
            /* 32-bit counter handling. */
            if (schemaP->size == sizeof(UINT32))
            {
                incCounter32bit(actStatP, baseStatP, localStatP,
                  schemaP->offset, schemaP->name,
                  pmEntryP->debugFlag);
            }
            /* 64-bit counter handling. */
            else if (schemaP->size == sizeof(UINT64))
            {
                incCounter64bit(actStatP, baseStatP, localStatP,
                  schemaP->offset, schemaP->name,
                  pmEntryP->debugFlag);
            }
            else
            {
                omciLog_error("Invalid PM counter, class:%d, idx:%d, "
                  "name:%s, size:%d, offset:%d",
                  pmClassId, idx,
                  schemaP->name, schemaP->size, schemaP->offset);
            }
        }

        if (pmEntryP->debugFlag != FALSE)
        {
            pmPrintf("\n");
        }

        omci_th_check(pmEntryP, (const void*)actStatP);
    }
    else
    {
        pmEntryP->initBaseFlag = 1;
    }

    memcpy(baseStatP, localStatP, statSize);
}

/*****************************************************************************
*  FUNCTION:  pm_poll_gem_port
*  PURPOSE:   Poll the counters.
*  PARAMETERS:
*      omcipmEntry - pointer to pm entry.
*      intervalCounter - PM interval counter.
*  RETURNS:
*      None.
*  NOTES:
*      None.
*****************************************************************************/
static void pm_poll_gem_port(BCM_OMCIPM_ENTRY *omcipmEntry,
  UINT8 intervalCounter)
{
    BCM_OMCI_PM_GEM_PORT_COUNTER_64 *activeStatPtr = NULL;
    BCM_OMCI_PM_GEM_PORT_COUNTER_64 *baseStatPtr = NULL;
    BCM_OMCI_PM_GEM_PORT_COUNTER_64 localStatRec_64 = {0};
    BCM_OMCI_PM_GEM_PORT_COUNTER localStatRec = {0};
    BCM_OMCI_PM_STATUS pmRet = OMCI_PM_STATUS_SUCCESS;
    UINT32 rxBytesDelta32 = 0;
    UINT32 txBytesDelta32 = 0;

    // Test for valid port.
    if (omcipmEntry->omcipm.portID >= GPON_PORT_MAX)
    {
        return;
    }

    // Setup current stat buffer pointer.
    activeStatPtr = (BCM_OMCI_PM_GEM_PORT_COUNTER_64*)
      omcipmEntry->pm[intervalCounter & 1];

    // Read current GPON stats into local stats rec.
    pmRet = bcm_omcipm_getCounters(BCM_OMCI_PM_CLASS_GEM_PORT,
      omcipmEntry->omcipm.portID, &localStatRec);
    if (pmRet != OMCI_PM_STATUS_SUCCESS)
    {
        omciLog_error("bcm_omcipm_getCounters error:%d, portId:%d",
          pmRet, omcipmEntry->omcipm.portID);
        return;
    }

    // Convert 32-bit stat rec to 64-bit stat rec.
    localStatRec_64.transmittedGEMFrames = localStatRec.transmittedGEMFrames;
    localStatRec_64.receivedGEMFrames = localStatRec.receivedGEMFrames;
    localStatRec_64.receivedPayloadBytes_32 =
      localStatRec.receivedPayloadBytes;
    localStatRec_64.transmittedPayloadBytes_32 =
      localStatRec.transmittedPayloadBytes;

    // Setup base stats buffer pointer.
    baseStatPtr = (BCM_OMCI_PM_GEM_PORT_COUNTER_64*)
      omcipmEntry->pm[OMCIPM_COUNTER_TYPE_BASE];

    // Test for operational PM object.
    if (omcipmEntry->initBaseFlag != 0)
    {
        // Inc GPON stats (ceiling on overflow) with delta
        // between base value and current value.
        omci_pm_incStatWithCeiling(&activeStatPtr->transmittedGEMFrames,
          omci_pm_calcStatDelta(baseStatPtr->transmittedGEMFrames,
          localStatRec.transmittedGEMFrames));
        omci_pm_incStatWithCeiling(&activeStatPtr->receivedGEMFrames,
          omci_pm_calcStatDelta(baseStatPtr->receivedGEMFrames,
          localStatRec.receivedGEMFrames));

        // Calc 32-bit delta values from current stat & base
        rxBytesDelta32 = (UINT64)omci_pm_calcStatDelta(
          baseStatPtr->receivedPayloadBytes_32,
          localStatRec_64.receivedPayloadBytes_32);
        txBytesDelta32 = (UINT64)omci_pm_calcStatDelta(
          baseStatPtr->transmittedPayloadBytes_32,
          localStatRec_64.transmittedPayloadBytes_32);

        // Inc 64-bit stats with ceiling.
        omci_pm_incStatWithCeiling_64x(&activeStatPtr->receivedPayloadBytes_64,
          rxBytesDelta32);
        omci_pm_incStatWithCeiling_64x(&activeStatPtr->transmittedPayloadBytes_64,
          txBytesDelta32);

        // Test for debug.
        if (omcipmEntry->debugFlag != FALSE)
        {
            // Output latest 32-bit GPON stats.
            omci_pm_debugStatOutput("GPON TX GEM Frames   ",
              localStatRec.transmittedGEMFrames,
              baseStatPtr->transmittedGEMFrames,
              activeStatPtr->transmittedGEMFrames);
            omci_pm_debugStatOutput("GPON RX GEM Frames   ",
              localStatRec.receivedGEMFrames,
              baseStatPtr->receivedGEMFrames,
              activeStatPtr->receivedGEMFrames);

            // Output latest 64-bit GPON stats.
            omci_pm_debugStatOutput_64("GPON RX Payload Bytes  ",
              localStatRec_64.receivedPayloadBytes_64,
              baseStatPtr->receivedPayloadBytes_64,
              rxBytesDelta32);
            omci_pm_debugStatOutput_64("GPON TX Payload Bytes  ",
              localStatRec_64.transmittedPayloadBytes_64,
              baseStatPtr->transmittedPayloadBytes_64,
              txBytesDelta32);
        }

        // Test for counters that cross over threshold.
        omci_th_check(omcipmEntry, (const void*)activeStatPtr);
    }
    else
    {
        // Signal omcipmEntry stats initialization has occurred.
        omcipmEntry->initBaseFlag = 1;
    }

    // Reset (or init) omcipmEntry Base stats rec.
    memcpy(baseStatPtr, &localStatRec_64,
      sizeof(BCM_OMCI_PM_GEM_PORT_COUNTER_64));
}

/*****************************************************************************
*  FUNCTION:  pm_poll_mac_bridge
*  PURPOSE:   Poll the counters.
*  PARAMETERS:
*      omcipmEntry - pointer to pm entry.
*      intervalCounter - PM interval counter.
*  RETURNS:
*      None.
*  NOTES:
*      None.
*****************************************************************************/
static void pm_poll_mac_bridge(BCM_OMCIPM_ENTRY *omcipmEntry,
  UINT8 intervalCounter)
{
    BCM_OMCI_PM_MAC_BRIDGE_COUNTER *activeStatPtr = NULL;
    BCM_OMCI_PM_MAC_BRIDGE_COUNTER *baseStatPtr = NULL;
    BCM_OMCI_PM_MAC_BRIDGE_COUNTER localStatRec = {0};
    BCM_OMCI_PM_STATUS pmRet = OMCI_PM_STATUS_SUCCESS;

    // Setup current stat buffer pointer.
    activeStatPtr = (BCM_OMCI_PM_MAC_BRIDGE_COUNTER*)
      omcipmEntry->pm[intervalCounter & 1];

    // Read current MAC bridge stats into local stats rec.
    pmRet = bcm_omcipm_getCounters(BCM_OMCI_PM_CLASS_BRIDGE,
      omcipmEntry->omcipm.objID, &localStatRec);
    if (pmRet != OMCI_PM_STATUS_SUCCESS)
    {
        omciLog_error("bcm_omcipm_getCounters error:%d, objId:%d",
          pmRet, omcipmEntry->omcipm.objID);
        return;
    }

    // Setup pointer to base stats.
    baseStatPtr = (BCM_OMCI_PM_MAC_BRIDGE_COUNTER*)
      omcipmEntry->pm[OMCIPM_COUNTER_TYPE_BASE];

    // Test for operational PM object.
    if (omcipmEntry->initBaseFlag != 0)
    {
        // Inc MAC bridge stats (ceiling on overflow) with delta
        // between base value and current value.
        omci_pm_incStatWithCeiling(&activeStatPtr->learningDiscaredEntries,
          omci_pm_calcStatDelta(baseStatPtr->learningDiscaredEntries,
          localStatRec.learningDiscaredEntries));

        // Test for debug.
        if (omcipmEntry->debugFlag != FALSE)
        {
            // Output latest MAC bridge stats.
            omci_pm_debugStatOutput("MAC bridge learning discard entries",
              localStatRec.learningDiscaredEntries,
              baseStatPtr->learningDiscaredEntries,
              activeStatPtr->learningDiscaredEntries);
        }

        // Test for MAC bridge counters that cross over threshold.
        omci_th_check(omcipmEntry, (const void*)activeStatPtr);
    }
    else
    {
        // Signal omcipmEntry stats initialization has occurred.
        omcipmEntry->initBaseFlag = 1;
    }

    // Reset (or init) omcipmEntry Base stats rec.
    memcpy(baseStatPtr, &localStatRec,
      sizeof(BCM_OMCI_PM_MAC_BRIDGE_COUNTER));
}

/*****************************************************************************
*  FUNCTION:  pm_poll_mac_bridge_port
*  PURPOSE:   Poll the counters.
*  PARAMETERS:
*      omcipmEntry - pointer to pm entry.
*      intervalCounter - PM interval counter.
*  RETURNS:
*      None.
*  NOTES:
*      None.
*****************************************************************************/
static void pm_poll_mac_bridge_port(BCM_OMCIPM_ENTRY *omcipmEntry,
  UINT8 intervalCounter)
{
    BCM_OMCI_PM_MAC_BRIDGE_PORT_COUNTER *activeStatPtr = NULL;
    BCM_OMCI_PM_MAC_BRIDGE_PORT_COUNTER *baseStatPtr = NULL;
    BCM_OMCI_PM_MAC_BRIDGE_PORT_COUNTER localStatRec = {0};
    BCM_OMCI_PM_STATUS pmRet = OMCI_PM_STATUS_SUCCESS;

    // Setup current stat buffer pointer.
    activeStatPtr = (BCM_OMCI_PM_MAC_BRIDGE_PORT_COUNTER*)
      omcipmEntry->pm[intervalCounter & 1];

    // Read current MAC bridge port stats into local stats rec.
    pmRet = bcm_omcipm_getCounters(BCM_OMCI_PM_CLASS_BRIDGE_PORT,
      omcipmEntry->omcipm.portID, &localStatRec);
    if (pmRet != OMCI_PM_STATUS_SUCCESS)
    {
        omciLog_error("bcm_omcipm_getCounters error:%d, portId:%d",
          pmRet, omcipmEntry->omcipm.portID);
        return;
    }

    // Setup pointer to base stats.
    baseStatPtr = (BCM_OMCI_PM_MAC_BRIDGE_PORT_COUNTER*)
      omcipmEntry->pm[OMCIPM_COUNTER_TYPE_BASE];

    // Test for operational PM object.
    if (omcipmEntry->initBaseFlag != 0)
    {
        // Inc MAC bridge port stats (ceiling on overflow) with delta
        // between base value and current value.
        omci_pm_incStatWithCeiling(&activeStatPtr->delayDiscardedFrames,
          omci_pm_calcStatDelta(baseStatPtr->delayDiscardedFrames,
          localStatRec.delayDiscardedFrames));
        omci_pm_incStatWithCeiling(&activeStatPtr->forwardedFrames,
          omci_pm_calcStatDelta(baseStatPtr->forwardedFrames,
          localStatRec.forwardedFrames));
        omci_pm_incStatWithCeiling(&activeStatPtr->mtuDiscardedFrames,
          omci_pm_calcStatDelta(baseStatPtr->mtuDiscardedFrames,
          localStatRec.mtuDiscardedFrames));
        omci_pm_incStatWithCeiling(&activeStatPtr->receivedDiscardedFrames,
          omci_pm_calcStatDelta(baseStatPtr->receivedDiscardedFrames,
          localStatRec.receivedDiscardedFrames));
        omci_pm_incStatWithCeiling(&activeStatPtr->receivedFrames,
          omci_pm_calcStatDelta(baseStatPtr->receivedFrames,
          localStatRec.receivedFrames));

        // Test for debug.
        if (omcipmEntry->debugFlag != FALSE)
        {
            // Output latest MAC bridge port stats.
            omci_pm_debugStatOutput("MAC bridge port delay discard frames",
              localStatRec.delayDiscardedFrames,
              baseStatPtr->delayDiscardedFrames,
              activeStatPtr->delayDiscardedFrames);
            omci_pm_debugStatOutput("MAC bridge port forwarded frames",
              localStatRec.forwardedFrames,
              baseStatPtr->forwardedFrames,
              activeStatPtr->forwardedFrames);
            omci_pm_debugStatOutput("MAC bridge port MTU discard frames",
              localStatRec.mtuDiscardedFrames,
              baseStatPtr->mtuDiscardedFrames,
              activeStatPtr->mtuDiscardedFrames);
            omci_pm_debugStatOutput("MAC bridge port received discard frames",
              localStatRec.receivedDiscardedFrames,
              baseStatPtr->receivedDiscardedFrames,
              activeStatPtr->receivedDiscardedFrames);
            omci_pm_debugStatOutput("MAC bridge port received frames",
              localStatRec.receivedFrames,
              baseStatPtr->receivedFrames,
              activeStatPtr->receivedFrames);
        }

        // Test for MAC bridge port counters that cross over threshold.
        omci_th_check(omcipmEntry, (const void*)activeStatPtr);
    }
    else
    {
        // Signal omcipmEntry stats initialization has occurred.
        omcipmEntry->initBaseFlag = 1;
    }

    // Reset (or init) omcipmEntry Base stats rec.
    memcpy(baseStatPtr, &localStatRec,
      sizeof(BCM_OMCI_PM_MAC_BRIDGE_PORT_COUNTER));
}

/*****************************************************************************
*  FUNCTION:  pm_poll_enet
*  PURPOSE:   Poll the counters.
*  PARAMETERS:
*      omcipmEntry - pointer to pm entry.
*      intervalCounter - PM interval counter.
*  RETURNS:
*      None.
*  NOTES:
*      None.
*****************************************************************************/
static void pm_poll_enet(BCM_OMCIPM_ENTRY *omcipmEntry,
  UINT8 intervalCounter)
{
    BCM_OMCI_PM_ETHERNET_COUNTER *activeStatPtr = NULL;
    BCM_OMCI_PM_ETHERNET_COUNTER *baseStatPtr = NULL;
    BCM_OMCI_PM_ETHERNET_COUNTER localStatRec = {0};
    BCM_OMCI_PM_STATUS pmRet = OMCI_PM_STATUS_SUCCESS;
    UINT32 ethLanNum = omci_pm_getEthLanNum();

    // Test for valid port number.
    if ((omcipmEntry->omcipm.portID >= ethLanNum) &&
      (omcipmEntry->omcipm.portID != PORT_VEIP))
    {
        return;
    }

    // Setup current stat buffer pointer.
    activeStatPtr = (BCM_OMCI_PM_ETHERNET_COUNTER*)
      omcipmEntry->pm[intervalCounter & 1];

    // Read current ENET stats into local stats rec & test for success.
    pmRet = bcm_omcipm_getCounters(BCM_OMCI_PM_CLASS_ENET,
      omcipmEntry->omcipm.portID, &localStatRec);
    if (pmRet != OMCI_PM_STATUS_SUCCESS)
    {
        omciLog_error("bcm_omcipm_getCounters error:%d, portId:%d",
          pmRet, omcipmEntry->omcipm.portID);
        return;
    }

    // Setup base stats buffer pointer.
    baseStatPtr = (BCM_OMCI_PM_ETHERNET_COUNTER*)
      omcipmEntry->pm[OMCIPM_COUNTER_TYPE_BASE];

    // Test if base stats have been initialized.
    if (omcipmEntry->initBaseFlag != 0)
    {
        // Inc ENET stats (ceiling on overflow) with delta
        // between base value and current value.
        omci_pm_incStatWithCeiling(&activeStatPtr->fcsErrors,
          omci_pm_calcStatDelta(baseStatPtr->fcsErrors, localStatRec.fcsErrors));
        omci_pm_incStatWithCeiling(&activeStatPtr->excessiveCollisionCounter,
          omci_pm_calcStatDelta(baseStatPtr->excessiveCollisionCounter,
          localStatRec.excessiveCollisionCounter));
        omci_pm_incStatWithCeiling(&activeStatPtr->lateCollisionCounter,
          omci_pm_calcStatDelta(baseStatPtr->lateCollisionCounter,
          localStatRec.lateCollisionCounter));
        omci_pm_incStatWithCeiling(&activeStatPtr->frameTooLongs,
          omci_pm_calcStatDelta(baseStatPtr->frameTooLongs,
          localStatRec.frameTooLongs));
        omci_pm_incStatWithCeiling(&activeStatPtr->bufferOverflowsOnReceive,
          omci_pm_calcStatDelta(baseStatPtr->bufferOverflowsOnReceive,
          localStatRec.bufferOverflowsOnReceive));
        omci_pm_incStatWithCeiling(&activeStatPtr->bufferOverflowsOnTransmit,
          omci_pm_calcStatDelta(baseStatPtr->bufferOverflowsOnTransmit,
          localStatRec.bufferOverflowsOnTransmit));
        omci_pm_incStatWithCeiling(&activeStatPtr->singleCollisionFrameCounter,
          omci_pm_calcStatDelta(baseStatPtr->singleCollisionFrameCounter,
          localStatRec.singleCollisionFrameCounter));
        omci_pm_incStatWithCeiling(&activeStatPtr->multipleCollisionsFrameCounter,
          omci_pm_calcStatDelta(baseStatPtr->multipleCollisionsFrameCounter,
          localStatRec.multipleCollisionsFrameCounter));
        omci_pm_incStatWithCeiling(&activeStatPtr->sqeCounter,
          omci_pm_calcStatDelta(baseStatPtr->sqeCounter,
          localStatRec.sqeCounter));
        omci_pm_incStatWithCeiling(&activeStatPtr->deferredTransmissionCounter,
          omci_pm_calcStatDelta(baseStatPtr->deferredTransmissionCounter,
          localStatRec.deferredTransmissionCounter));
        omci_pm_incStatWithCeiling(&activeStatPtr->internalMacTransmitErrorCounter,
          omci_pm_calcStatDelta(baseStatPtr->internalMacTransmitErrorCounter,
          localStatRec.internalMacTransmitErrorCounter));
        omci_pm_incStatWithCeiling(&activeStatPtr->carrierSenseErrorCounter,
          omci_pm_calcStatDelta(baseStatPtr->carrierSenseErrorCounter,
          localStatRec.carrierSenseErrorCounter));
        omci_pm_incStatWithCeiling(&activeStatPtr->alignmentErrorCounter,
          omci_pm_calcStatDelta(baseStatPtr->alignmentErrorCounter,
          localStatRec.alignmentErrorCounter));
        omci_pm_incStatWithCeiling(&activeStatPtr->internalMacReceiveErrorCounter,
          omci_pm_calcStatDelta(baseStatPtr->internalMacReceiveErrorCounter,
          localStatRec.internalMacReceiveErrorCounter));

        // Test for debug.
        if (omcipmEntry->debugFlag != FALSE)
        {
            // Output latest ENET stats.
            omci_pm_debugStatOutput("ENET fcsErrors\n  ",
              localStatRec.fcsErrors,
              baseStatPtr->fcsErrors,
              activeStatPtr->fcsErrors);
            omci_pm_debugStatOutput("ENET excessiveCollisionCounter\n  ",
              localStatRec.excessiveCollisionCounter,
              baseStatPtr->excessiveCollisionCounter,
              activeStatPtr->excessiveCollisionCounter);
            omci_pm_debugStatOutput("ENET lateCollisionCounter\n  ",
              localStatRec.lateCollisionCounter,
              baseStatPtr->lateCollisionCounter,
              activeStatPtr->lateCollisionCounter);
            omci_pm_debugStatOutput("ENET frameTooLongs\n  ",
              localStatRec.frameTooLongs,
              baseStatPtr->frameTooLongs,
              activeStatPtr->frameTooLongs);
            omci_pm_debugStatOutput("ENET bufferOverflowsOnReceive\n  ",
              localStatRec.bufferOverflowsOnReceive,
              baseStatPtr->bufferOverflowsOnReceive,
              activeStatPtr->bufferOverflowsOnReceive);
            omci_pm_debugStatOutput("ENET bufferOverflowsOnTransmit\n  ",
              localStatRec.bufferOverflowsOnTransmit,
              baseStatPtr->bufferOverflowsOnTransmit,
              activeStatPtr->bufferOverflowsOnTransmit);
            omci_pm_debugStatOutput("ENET singleCollisionFrameCounter\n  ",
              localStatRec.singleCollisionFrameCounter,
              baseStatPtr->singleCollisionFrameCounter,
              activeStatPtr->singleCollisionFrameCounter);
            omci_pm_debugStatOutput("ENET multipleCollisionsFrameCounter\n  ",
              localStatRec.multipleCollisionsFrameCounter,
              baseStatPtr->multipleCollisionsFrameCounter,
              activeStatPtr->multipleCollisionsFrameCounter);
            omci_pm_debugStatOutput("ENET sqeCounter\n  ",
              localStatRec.sqeCounter,
              baseStatPtr->sqeCounter,
              activeStatPtr->sqeCounter);
            omci_pm_debugStatOutput("ENET deferredTransmissionCounter\n  ",
              localStatRec.deferredTransmissionCounter,
              baseStatPtr->deferredTransmissionCounter,
              activeStatPtr->deferredTransmissionCounter);
            omci_pm_debugStatOutput("ENET internalMacTransmitErrorCounter\n  ",
              localStatRec.internalMacTransmitErrorCounter,
              baseStatPtr->internalMacTransmitErrorCounter,
              activeStatPtr->internalMacTransmitErrorCounter);
            omci_pm_debugStatOutput("ENET carrierSenseErrorCounter\n  ",
              localStatRec.carrierSenseErrorCounter,
              baseStatPtr->carrierSenseErrorCounter,
              activeStatPtr->carrierSenseErrorCounter);
            omci_pm_debugStatOutput("ENET alignmentErrorCounter\n  ",
              localStatRec.alignmentErrorCounter,
              baseStatPtr->alignmentErrorCounter,
              activeStatPtr->alignmentErrorCounter);
            omci_pm_debugStatOutput("ENET internalMacReceiveErrorCounter\n  ",
              localStatRec.internalMacReceiveErrorCounter,
              baseStatPtr->internalMacReceiveErrorCounter,
              activeStatPtr->internalMacReceiveErrorCounter);
        }

        // Test for ENET counters that cross over threshold.
        omci_th_check(omcipmEntry, activeStatPtr);
    }
    else
    {
        // Signal base stats initialization has occurred.
        omcipmEntry->initBaseFlag = 1;
    }

    // Reset base stats rec.
    memcpy(baseStatPtr, &localStatRec, sizeof(BCM_OMCI_PM_ETHERNET_COUNTER));
}

/*****************************************************************************
*  FUNCTION:  pm_poll_enet2
*  PURPOSE:   Poll the counters.
*  PARAMETERS:
*      omcipmEntry - pointer to pm entry.
*      intervalCounter - PM interval counter.
*  RETURNS:
*      None.
*  NOTES:
*      None.
*****************************************************************************/
static void pm_poll_enet2(BCM_OMCIPM_ENTRY *omcipmEntry,
  UINT8 intervalCounter)
{
    BCM_OMCI_PM_ETHERNET_2_COUNTER *activeStatPtr = NULL;
    BCM_OMCI_PM_ETHERNET_2_COUNTER *baseStatPtr = NULL;
    BCM_OMCI_PM_ETHERNET_2_COUNTER localStatRec = {0};
    BCM_OMCI_PM_STATUS pmRet = OMCI_PM_STATUS_SUCCESS;
    UINT32 ethLanNum = omci_pm_getEthLanNum();

    // Test for valid port number.
    if ((omcipmEntry->omcipm.portID >= ethLanNum) &&
      (omcipmEntry->omcipm.portID != PORT_VEIP))
    {
        return;
    }

    // Setup current stat buffer pointer.
    activeStatPtr = (BCM_OMCI_PM_ETHERNET_2_COUNTER*)
      omcipmEntry->pm[intervalCounter & 1];

    // Read current ENET2 stats into local stats rec.
    pmRet = bcm_omcipm_getCounters(BCM_OMCI_PM_CLASS_ENET2,
      omcipmEntry->omcipm.portID, &localStatRec);
    if (pmRet != OMCI_PM_STATUS_SUCCESS)
    {
        omciLog_error("bcm_omcipm_getCounters error:%d, portId:%d",
          pmRet, omcipmEntry->omcipm.portID);
        return;
    }

    // Setup base stats buffer pointer.
    baseStatPtr = (BCM_OMCI_PM_ETHERNET_2_COUNTER*)
      omcipmEntry->pm[OMCIPM_COUNTER_TYPE_BASE];

    // Test for operational PM object.
    if (omcipmEntry->initBaseFlag != 0)
    {
        // Inc ENET2 stats (ceiling on overflow) with delta
        // between base value and current value.
        omci_pm_incStatWithCeiling(&activeStatPtr->pppoeFilterFrameCounter,
         omci_pm_calcStatDelta(baseStatPtr->pppoeFilterFrameCounter,
         localStatRec.pppoeFilterFrameCounter));

        // Test for debug.
        if (omcipmEntry->debugFlag != FALSE)
        {
            // Output latest ENET2 stats.
            omci_pm_debugStatOutput("ENET2 pppoeFilterFrameCounter",
              localStatRec.pppoeFilterFrameCounter,
              baseStatPtr->pppoeFilterFrameCounter,
              activeStatPtr->pppoeFilterFrameCounter);
        }

        // Test for ENET2 counters that cross over threshold.
        omci_th_check(omcipmEntry, activeStatPtr);
    }
    else
    {
        // Signal base stats initialization has occurred.
        omcipmEntry->initBaseFlag = 1;
    }

    // Reset omcipmEntry Base stats rec.
    memcpy(baseStatPtr, &localStatRec,
      sizeof(BCM_OMCI_PM_ETHERNET_2_COUNTER));
}

/*****************************************************************************
*  FUNCTION:  pm_poll_enet3
*  PURPOSE:   Poll the counters.
*  PARAMETERS:
*      omcipmEntry - pointer to pm entry.
*      intervalCounter - PM interval counter.
*  RETURNS:
*      None.
*  NOTES:
*      None.
*****************************************************************************/
static void pm_poll_enet3(BCM_OMCIPM_ENTRY *omcipmEntry,
  UINT8 intervalCounter)
{
    BCM_OMCI_PM_ETHERNET_3_COUNTER *activeStatPtr = NULL;
    BCM_OMCI_PM_ETHERNET_3_COUNTER *baseStatPtr = NULL;
    BCM_OMCI_PM_ETHERNET_3_COUNTER localStatRec = {0};
    BCM_OMCI_PM_STATUS pmRet = OMCI_PM_STATUS_SUCCESS;
    UINT32 ethLanNum = omci_pm_getEthLanNum();

    if ((omcipmEntry->omcipm.portID >= ethLanNum) &&
      (omcipmEntry->omcipm.portID != PORT_VEIP))
    {
        return;
    }

    // Setup current stat buffer pointer.
    activeStatPtr = (BCM_OMCI_PM_ETHERNET_3_COUNTER*)
      omcipmEntry->pm[intervalCounter & 1];

    // Read current ENET3 stats into local stats rec.
    pmRet = bcm_omcipm_getCounters(BCM_OMCI_PM_CLASS_ENET3,
      omcipmEntry->omcipm.portID, &localStatRec);
    if (pmRet != OMCI_PM_STATUS_SUCCESS)
    {
        omciLog_error("bcm_omcipm_getCounters error:%d, portId:%d",
          pmRet, omcipmEntry->omcipm.portID);
        return;
    }

    // Setup base stats buffer pointer.
    baseStatPtr = (BCM_OMCI_PM_ETHERNET_3_COUNTER*)
      omcipmEntry->pm[OMCIPM_COUNTER_TYPE_BASE];

    // Test if base stats have been initialized.
    if (omcipmEntry->initBaseFlag != 0)
    {
        // Inc ENET3 stats (ceiling on overflow) with delta
        // between base value and current value.
        omci_pm_incStatWithCeiling(&activeStatPtr->dropEvents,
          omci_pm_calcStatDelta(baseStatPtr->dropEvents,
          localStatRec.dropEvents));
        omci_pm_incStatWithCeiling(&activeStatPtr->octets,
          omci_pm_calcStatDelta(baseStatPtr->octets,
          localStatRec.octets));
        omci_pm_incStatWithCeiling(&activeStatPtr->packets,
          omci_pm_calcStatDelta(baseStatPtr->packets,
          localStatRec.packets));
        omci_pm_incStatWithCeiling(&activeStatPtr->broadcastPackets,
          omci_pm_calcStatDelta(baseStatPtr->broadcastPackets,
          localStatRec.broadcastPackets));
        omci_pm_incStatWithCeiling(&activeStatPtr->multicastPackets,
          omci_pm_calcStatDelta(baseStatPtr->multicastPackets,
          localStatRec.multicastPackets));
        omci_pm_incStatWithCeiling(&activeStatPtr->undersizePackets,
          omci_pm_calcStatDelta(baseStatPtr->undersizePackets,
          localStatRec.undersizePackets));
        omci_pm_incStatWithCeiling(&activeStatPtr->fragments,
          omci_pm_calcStatDelta(baseStatPtr->fragments,
          localStatRec.fragments));
        omci_pm_incStatWithCeiling(&activeStatPtr->jabbers,
          omci_pm_calcStatDelta(baseStatPtr->jabbers,
          localStatRec.jabbers));
        omci_pm_incStatWithCeiling(&activeStatPtr->packets64Octets,
          omci_pm_calcStatDelta(baseStatPtr->packets64Octets,
          localStatRec.packets64Octets));
        omci_pm_incStatWithCeiling(&activeStatPtr->packets127Octets,
          omci_pm_calcStatDelta(baseStatPtr->packets127Octets,
          localStatRec.packets127Octets));
        omci_pm_incStatWithCeiling(&activeStatPtr->packets255Octets,
          omci_pm_calcStatDelta(baseStatPtr->packets255Octets,
          localStatRec.packets255Octets));
        omci_pm_incStatWithCeiling(&activeStatPtr->packets511Octets,
          omci_pm_calcStatDelta(baseStatPtr->packets511Octets,
          localStatRec.packets511Octets));
        omci_pm_incStatWithCeiling(&activeStatPtr->packets1023Octets,
          omci_pm_calcStatDelta(baseStatPtr->packets1023Octets,
          localStatRec.packets1023Octets));
        omci_pm_incStatWithCeiling(&activeStatPtr->packets1518Octets,
          omci_pm_calcStatDelta(baseStatPtr->packets1518Octets,
          localStatRec.packets1518Octets));

        // Test for debug.
        if (omcipmEntry->debugFlag != FALSE)
        {
            // Output latest ENET3 stats.
            omci_pm_debugStatOutput("ENET3 dropEvents       ",
              localStatRec.dropEvents,
              baseStatPtr->dropEvents,
              activeStatPtr->dropEvents);
            omci_pm_debugStatOutput("ENET3 octets           ",
              localStatRec.octets,
              baseStatPtr->octets,
              activeStatPtr->octets);
            omci_pm_debugStatOutput("ENET3 packets          ",
              localStatRec.packets,
              baseStatPtr->packets,
              activeStatPtr->packets);
            omci_pm_debugStatOutput("ENET3 broadcastPackets ",
              localStatRec.broadcastPackets,
              baseStatPtr->broadcastPackets,
              activeStatPtr->broadcastPackets);
            omci_pm_debugStatOutput("ENET3 multicastPackets ",
              localStatRec.multicastPackets,
              baseStatPtr->multicastPackets,
              activeStatPtr->multicastPackets);
            omci_pm_debugStatOutput("ENET3 undersizePackets ",
              localStatRec.undersizePackets,
              baseStatPtr->undersizePackets,
              activeStatPtr->undersizePackets);
            omci_pm_debugStatOutput("ENET3 fragments        ",
              localStatRec.fragments,
              baseStatPtr->fragments,
              activeStatPtr->fragments);
            omci_pm_debugStatOutput("ENET3 jabbers          ",
              localStatRec.jabbers,
              baseStatPtr->jabbers,
              activeStatPtr->jabbers);
            omci_pm_debugStatOutput("ENET3 packets64Octets  ",
              localStatRec.packets64Octets,
              baseStatPtr->packets64Octets,
              activeStatPtr->packets64Octets);
            omci_pm_debugStatOutput("ENET3 packets127Octets ",
              localStatRec.packets127Octets,
              baseStatPtr->packets127Octets,
              activeStatPtr->packets127Octets);
            omci_pm_debugStatOutput("ENET3 packets255Octets ",
              localStatRec.packets255Octets,
              baseStatPtr->packets255Octets,
              activeStatPtr->packets255Octets);
            omci_pm_debugStatOutput("ENET3 packets511Octets ",
              localStatRec.packets511Octets,
              baseStatPtr->packets511Octets,
              activeStatPtr->packets511Octets);
            omci_pm_debugStatOutput("ENET3 packets1023Octets",
              localStatRec.packets1023Octets,
              baseStatPtr->packets1023Octets,
              activeStatPtr->packets1023Octets);
            omci_pm_debugStatOutput("ENET3 packets1518Octets",
              localStatRec.packets1518Octets,
              baseStatPtr->packets1518Octets,
              activeStatPtr->packets1518Octets);
        }

        // Test for ENET3 counters that cross over threshold.
        omci_th_check(omcipmEntry, activeStatPtr);
    }
    else
    {
        // Signal base stats initialization has occurred.
        omcipmEntry->initBaseFlag = 1;
    }

    // Reset (or init) omcipmEntry Base stats rec.
    memcpy(baseStatPtr, &localStatRec,
      sizeof(BCM_OMCI_PM_ETHERNET_3_COUNTER));
}

/*****************************************************************************
*  FUNCTION:  pm_poll_enetdn
*  PURPOSE:   Poll the counters.
*  PARAMETERS:
*      omcipmEntry - pointer to pm entry.
*      intervalCounter - PM interval counter.
*  RETURNS:
*      None.
*  NOTES:
*      None.
*****************************************************************************/
static void pm_poll_enetdn(BCM_OMCIPM_ENTRY *omcipmEntry,
  UINT8 intervalCounter)
{
    BCM_OMCI_PM_ETHERNET_UPDN_COUNTER *activeStatPtr = NULL;
    BCM_OMCI_PM_ETHERNET_UPDN_COUNTER *baseStatPtr = NULL;
    BCM_OMCI_PM_ETHERNET_UPDN_COUNTER64 localStatRec = {0};
    BCM_OMCI_PM_STATUS pmRet = OMCI_PM_STATUS_SUCCESS;
    UINT32 ethLanNum = omci_pm_getEthLanNum();

    // Test for valid port number.
    if ((omcipmEntry->omcipm.portID >= ethLanNum) &&
      (omcipmEntry->omcipm.portID != PORT_VEIP))
    {
        return;
    }

    // Setup current stat buffer pointer.
    activeStatPtr = (BCM_OMCI_PM_ETHERNET_UPDN_COUNTER*)
      omcipmEntry->pm[intervalCounter & 1];

    // Read current ENETDN stats into local stats rec.
    pmRet = bcm_omcipm_getCounters(BCM_OMCI_PM_CLASS_ENETDN,
      omcipmEntry->omcipm.portID, &localStatRec);
    if (pmRet != OMCI_PM_STATUS_SUCCESS)
    {
        omciLog_error("bcm_omcipm_getCounters error:%d, portId:%d",
          pmRet, omcipmEntry->omcipm.portID);
        return;
    }

    // Setup base stats buffer pointer.
    baseStatPtr = (BCM_OMCI_PM_ETHERNET_UPDN_COUNTER*)
      omcipmEntry->pm[OMCIPM_COUNTER_TYPE_BASE];

    // Test if base stats have been initialized.
    if (omcipmEntry->initBaseFlag != 0)
    {
        // Inc ENET stats (ceiling on overflow) with delta
        // between base value and current value.
        omci_pm_incStatWithCeiling(&activeStatPtr->dropEvents,
          omci_pm_calcStatDelta(baseStatPtr->dropEvents,
          localStatRec.dropEvents));
        omci_pm_incStatWithCeiling(&activeStatPtr->octets,
          omci_pm_calcStatDelta(baseStatPtr->octets,
          localStatRec.octets));
        omci_pm_incStatWithCeiling(&activeStatPtr->packets,
          omci_pm_calcStatDelta(baseStatPtr->packets,
          localStatRec.packets));
        omci_pm_incStatWithCeiling(&activeStatPtr->broadcastPackets,
          omci_pm_calcStatDelta(baseStatPtr->broadcastPackets,
          localStatRec.broadcastPackets));
        omci_pm_incStatWithCeiling(&activeStatPtr->multicastPackets,
          omci_pm_calcStatDelta(baseStatPtr->multicastPackets,
          localStatRec.multicastPackets));
        omci_pm_incStatWithCeiling(&activeStatPtr->crcErroredPackets,
          omci_pm_calcStatDelta(baseStatPtr->crcErroredPackets,
          localStatRec.crcErroredPackets));
        omci_pm_incStatWithCeiling(&activeStatPtr->undersizePackets,
          omci_pm_calcStatDelta(baseStatPtr->undersizePackets,
          localStatRec.undersizePackets));
        omci_pm_incStatWithCeiling(&activeStatPtr->oversizePackets,
          omci_pm_calcStatDelta(baseStatPtr->oversizePackets,
          localStatRec.oversizePackets));
        omci_pm_incStatWithCeiling(&activeStatPtr->packets64Octets,
          omci_pm_calcStatDelta(baseStatPtr->packets64Octets,
          localStatRec.packets64Octets));
        omci_pm_incStatWithCeiling(&activeStatPtr->packets127Octets,
          omci_pm_calcStatDelta(baseStatPtr->packets127Octets,
          localStatRec.packets127Octets));
        omci_pm_incStatWithCeiling(&activeStatPtr->packets255Octets,
          omci_pm_calcStatDelta(baseStatPtr->packets255Octets,
          localStatRec.packets255Octets));
        omci_pm_incStatWithCeiling(&activeStatPtr->packets511Octets,
          omci_pm_calcStatDelta(baseStatPtr->packets511Octets,
          localStatRec.packets511Octets));
        omci_pm_incStatWithCeiling(&activeStatPtr->packets1023Octets,
          omci_pm_calcStatDelta(baseStatPtr->packets1023Octets,
          localStatRec.packets1023Octets));
        omci_pm_incStatWithCeiling(&activeStatPtr->packets1518Octets,
          omci_pm_calcStatDelta(baseStatPtr->packets1518Octets,
          localStatRec.packets1518Octets));

        // Test for debug.
        if (omcipmEntry->debugFlag != FALSE)
        {
            // Output latest ENETDN stats.
            omci_pm_debugStatOutput("ENETDN dropEvents\n        ",
              localStatRec.dropEvents,
              baseStatPtr->dropEvents,
              activeStatPtr->dropEvents);
            omci_pm_debugStatOutput("ENETDN octets\n            ",
              localStatRec.octets,
              baseStatPtr->octets,
              activeStatPtr->octets);
            omci_pm_debugStatOutput("ENETDN packets\n           ",
              localStatRec.packets,
              baseStatPtr->packets,
              activeStatPtr->packets);
            omci_pm_debugStatOutput("ENETDN broadcastPackets\n  ",
              localStatRec.broadcastPackets,
              baseStatPtr->broadcastPackets,
              activeStatPtr->broadcastPackets);
            omci_pm_debugStatOutput("ENETDN multicastPackets\n  ",
              localStatRec.multicastPackets,
                baseStatPtr->multicastPackets,
              activeStatPtr->multicastPackets);
            omci_pm_debugStatOutput("ENETDN crcErroredPackets\n ",
              localStatRec.crcErroredPackets,
                baseStatPtr->crcErroredPackets,
              activeStatPtr->crcErroredPackets);
            omci_pm_debugStatOutput("ENETDN undersizePackets\n  ",
              localStatRec.undersizePackets,
                baseStatPtr->undersizePackets,
              activeStatPtr->undersizePackets);
            omci_pm_debugStatOutput("ENETDN oversizePackets\n   ",
              localStatRec.oversizePackets,
                baseStatPtr->oversizePackets,
              activeStatPtr->oversizePackets);
            omci_pm_debugStatOutput("ENETDN packets64Octets     ",
              localStatRec.packets64Octets,
                baseStatPtr->packets64Octets,
              activeStatPtr->packets64Octets);
            omci_pm_debugStatOutput("ENETDN packets127Octets    ",
              localStatRec.packets127Octets,
                baseStatPtr->packets127Octets,
              activeStatPtr->packets127Octets);
            omci_pm_debugStatOutput("ENETDN packets255Octets    ",
              localStatRec.packets255Octets,
                baseStatPtr->packets255Octets,
              activeStatPtr->packets255Octets);
            omci_pm_debugStatOutput("ENETDN packets511Octets    ",
              localStatRec.packets511Octets,
                baseStatPtr->packets511Octets,
              activeStatPtr->packets511Octets);
            omci_pm_debugStatOutput("ENETDN packets1023Octets   ",
              localStatRec.packets1023Octets,
                baseStatPtr->packets1023Octets,
              activeStatPtr->packets1023Octets);
            omci_pm_debugStatOutput("ENETDN packets1518Octets   ",
              localStatRec.packets1518Octets,
                baseStatPtr->packets1518Octets,
              activeStatPtr->packets1518Octets);
        }

        // Test for ENETDN counters that cross over threshold.
        omci_th_check(omcipmEntry, activeStatPtr);
    }
    else
    {
        // Signal base stats initialization has occurred.
        omcipmEntry->initBaseFlag = 1;
    }

    // Reset base stats rec.
    setUpdnCounter32(baseStatPtr, &localStatRec);
}

/*****************************************************************************
*  FUNCTION:  pm_poll_enetup
*  PURPOSE:   Poll the counters.
*  PARAMETERS:
*      omcipmEntry - pointer to pm entry.
*      intervalCounter - PM interval counter.
*  RETURNS:
*      None.
*  NOTES:
*      None.
*****************************************************************************/
static void pm_poll_enetup(BCM_OMCIPM_ENTRY *omcipmEntry,
  UINT8 intervalCounter)
{
    BCM_OMCI_PM_ETHERNET_UPDN_COUNTER *activeStatPtr = NULL;
    BCM_OMCI_PM_ETHERNET_UPDN_COUNTER *baseStatPtr = NULL;
    BCM_OMCI_PM_ETHERNET_UPDN_COUNTER64 localStatRec = {0};
    BCM_OMCI_PM_STATUS pmRet = OMCI_PM_STATUS_SUCCESS;
    UINT32 ethLanNum = omci_pm_getEthLanNum();

    // Test for valid port number.
    if ((omcipmEntry->omcipm.portID >= ethLanNum) &&
      (omcipmEntry->omcipm.portID != PORT_VEIP))
    {
        return;
    }

    // Setup current stat buffer pointer.
    activeStatPtr = (BCM_OMCI_PM_ETHERNET_UPDN_COUNTER*)
      omcipmEntry->pm[intervalCounter & 1];

    // Read current ENET stats into local stats rec.
    pmRet = bcm_omcipm_getCounters(BCM_OMCI_PM_CLASS_ENETUP,
      omcipmEntry->omcipm.portID, &localStatRec);

    // Test for bcm_omcipm_getCounters success.
    if (pmRet != OMCI_PM_STATUS_SUCCESS)
    {
        omciLog_error("bcm_omcipm_getCounters error:%d, portId:%d",
          pmRet, omcipmEntry->omcipm.portID);
        return;
    }

    // Setup base stats buffer pointer.
    baseStatPtr = (BCM_OMCI_PM_ETHERNET_UPDN_COUNTER*)
      omcipmEntry->pm[OMCIPM_COUNTER_TYPE_BASE];

    // Test if base stats have been initialized.
    if (omcipmEntry->initBaseFlag != 0)
    {
        // Inc ENETUP stats (ceiling on overflow) with delta
        // between base value and current value.
        omci_pm_incStatWithCeiling(&activeStatPtr->dropEvents,
          omci_pm_calcStatDelta(baseStatPtr->dropEvents,
          localStatRec.dropEvents));
        omci_pm_incStatWithCeiling(&activeStatPtr->octets,
          omci_pm_calcStatDelta(baseStatPtr->octets,
          localStatRec.octets));
        omci_pm_incStatWithCeiling(&activeStatPtr->packets,
          omci_pm_calcStatDelta(baseStatPtr->packets,
          localStatRec.packets));
        omci_pm_incStatWithCeiling(&activeStatPtr->broadcastPackets,
          omci_pm_calcStatDelta(baseStatPtr->broadcastPackets,
          localStatRec.broadcastPackets));
        omci_pm_incStatWithCeiling(&activeStatPtr->multicastPackets,
          omci_pm_calcStatDelta(baseStatPtr->multicastPackets,
          localStatRec.multicastPackets));
        omci_pm_incStatWithCeiling(&activeStatPtr->crcErroredPackets,
          omci_pm_calcStatDelta(baseStatPtr->crcErroredPackets,
          localStatRec.crcErroredPackets));
        omci_pm_incStatWithCeiling(&activeStatPtr->undersizePackets,
          omci_pm_calcStatDelta(baseStatPtr->undersizePackets,
          localStatRec.undersizePackets));
        omci_pm_incStatWithCeiling(&activeStatPtr->oversizePackets,
          omci_pm_calcStatDelta(baseStatPtr->oversizePackets,
          localStatRec.oversizePackets));
        omci_pm_incStatWithCeiling(&activeStatPtr->packets64Octets,
          omci_pm_calcStatDelta(baseStatPtr->packets64Octets,
          localStatRec.packets64Octets));
        omci_pm_incStatWithCeiling(&activeStatPtr->packets127Octets,
          omci_pm_calcStatDelta(baseStatPtr->packets127Octets,
          localStatRec.packets127Octets));
        omci_pm_incStatWithCeiling(&activeStatPtr->packets255Octets,
          omci_pm_calcStatDelta(baseStatPtr->packets255Octets,
          localStatRec.packets255Octets));
        omci_pm_incStatWithCeiling(&activeStatPtr->packets511Octets,
          omci_pm_calcStatDelta(baseStatPtr->packets511Octets,
          localStatRec.packets511Octets));
        omci_pm_incStatWithCeiling(&activeStatPtr->packets1023Octets,
          omci_pm_calcStatDelta(baseStatPtr->packets1023Octets,
          localStatRec.packets1023Octets));
        omci_pm_incStatWithCeiling(&activeStatPtr->packets1518Octets,
          omci_pm_calcStatDelta(baseStatPtr->packets1518Octets,
          localStatRec.packets1518Octets));

        // Test for debug.
        if (omcipmEntry->debugFlag != FALSE)
        {
            // Output latest ENETUP stats.
            omci_pm_debugStatOutput("ENETUP dropEvents\n        ",
              localStatRec.dropEvents,
              baseStatPtr->dropEvents,
              activeStatPtr->dropEvents);
            omci_pm_debugStatOutput("ENETUP octets\n            ",
              localStatRec.octets,
              baseStatPtr->octets,
              activeStatPtr->octets);
            omci_pm_debugStatOutput("ENETUP packets\n           ",
              localStatRec.packets,
              baseStatPtr->packets,
              activeStatPtr->packets);
            omci_pm_debugStatOutput("ENETUP broadcastPackets\n  ",
              localStatRec.broadcastPackets,
              baseStatPtr->broadcastPackets,
              activeStatPtr->broadcastPackets);
            omci_pm_debugStatOutput("ENETUP multicastPackets\n  ",
              localStatRec.multicastPackets,
              baseStatPtr->multicastPackets,
              activeStatPtr->multicastPackets);
            omci_pm_debugStatOutput("ENETUP crcErroredPackets\n ",
              localStatRec.crcErroredPackets,
              baseStatPtr->crcErroredPackets,
              activeStatPtr->crcErroredPackets);
            omci_pm_debugStatOutput("ENETUP undersizePackets\n  ",
              localStatRec.undersizePackets,
              baseStatPtr->undersizePackets,
              activeStatPtr->undersizePackets);
            omci_pm_debugStatOutput("ENETUP oversizePackets\n   ",
              localStatRec.oversizePackets,
              baseStatPtr->oversizePackets,
              activeStatPtr->oversizePackets);
            omci_pm_debugStatOutput("ENETUP packets64Octets     ",
              localStatRec.packets64Octets,
              baseStatPtr->packets64Octets,
              activeStatPtr->packets64Octets);
            omci_pm_debugStatOutput("ENETUP packets127Octets    ",
              localStatRec.packets127Octets,
              baseStatPtr->packets127Octets,
              activeStatPtr->packets127Octets);
            omci_pm_debugStatOutput("ENETUP packets255Octets    ",
              localStatRec.packets255Octets,
              baseStatPtr->packets255Octets,
              activeStatPtr->packets255Octets);
            omci_pm_debugStatOutput("ENETUP packets511Octets    ",
              localStatRec.packets511Octets,
              baseStatPtr->packets511Octets,
              activeStatPtr->packets511Octets);
            omci_pm_debugStatOutput("ENETUP packets1023Octets   ",
              localStatRec.packets1023Octets,
              baseStatPtr->packets1023Octets,
              activeStatPtr->packets1023Octets);
            omci_pm_debugStatOutput("ENETUP packets1518Octets   ",
              localStatRec.packets1518Octets,
              baseStatPtr->packets1518Octets,
              activeStatPtr->packets1518Octets);
        }

        // Test for ENETUP counters that cross over threshold.
        omci_th_check(omcipmEntry, activeStatPtr);
    }
    else
    {
        // Signal base stats initialization has occurred.
        omcipmEntry->initBaseFlag = 1;
    }

    // Reset base stats rec.
    setUpdnCounter32(baseStatPtr, &localStatRec);
}

/*****************************************************************************
*  FUNCTION:  pm_poll_moca_enet
*  PURPOSE:   Poll the counters.
*  PARAMETERS:
*      omcipmEntry - pointer to pm entry.
*      intervalCounter - PM interval counter.
*  RETURNS:
*      None.
*  NOTES:
*      None.
*****************************************************************************/
static void pm_poll_moca_enet(BCM_OMCIPM_ENTRY *omcipmEntry,
  UINT8 intervalCounter)
{
    BCM_OMCI_PM_MOCA_ETHERNET_COUNTER *activeStatPtr = NULL;
    BCM_OMCI_PM_MOCA_ETHERNET_COUNTER *baseStatPtr = NULL;
    BCM_OMCI_PM_MOCA_ETHERNET_COUNTER localStatRec = {0};
    BCM_OMCI_PM_STATUS pmRet = OMCI_PM_STATUS_SUCCESS;
    UINT64 inStat64 = 0;
    UINT64 inBase64 = 0;
    UINT64 inDelta64 = 0;
    UINT64 outStat64 = 0;
    UINT64 outBase64 = 0;
    UINT64 outDelta64 = 0;

    // Setup current stat buffer pointer.
    activeStatPtr = (BCM_OMCI_PM_MOCA_ETHERNET_COUNTER*)
      omcipmEntry->pm[intervalCounter & 1];

    // Read current MOCA ENET stats into local stats rec.
    pmRet = bcm_omcipm_getCounters(BCM_OMCI_PM_CLASS_MOCA_ENET,
      omcipmEntry->omcipm.portID, &localStatRec);
    if (pmRet != OMCI_PM_STATUS_SUCCESS)
    {
        omciLog_error("bcm_omcipm_getCounters error:%d, portId:%d",
          pmRet, omcipmEntry->omcipm.portID);
        return;
    }

    // Setup base stats buffer pointer.
    baseStatPtr = (BCM_OMCI_PM_MOCA_ETHERNET_COUNTER*)
      omcipmEntry->pm[OMCIPM_COUNTER_TYPE_BASE];

    // Test for operational PM object.
    if (omcipmEntry->initBaseFlag != 0)
    {
        // Inc MOCA ENET stats (ceiling on overflow) with delta
        // between base value and current value.
        omci_pm_incStatWithCeiling(&activeStatPtr->incomingUnicastPackets,
          omci_pm_calcStatDelta(baseStatPtr->incomingUnicastPackets,
          localStatRec.incomingUnicastPackets));
        omci_pm_incStatWithCeiling(&activeStatPtr->incomingDiscardedPackets,
          omci_pm_calcStatDelta(baseStatPtr->incomingDiscardedPackets,
          localStatRec.incomingDiscardedPackets));
        omci_pm_incStatWithCeiling(&activeStatPtr->incomingErroredPackets,
          omci_pm_calcStatDelta(baseStatPtr->incomingErroredPackets,
          localStatRec.incomingErroredPackets));
        omci_pm_incStatWithCeiling(&activeStatPtr->incomingUnknownPackets,
          omci_pm_calcStatDelta(baseStatPtr->incomingUnknownPackets,
          localStatRec.incomingUnknownPackets));
        omci_pm_incStatWithCeiling(&activeStatPtr->incomingMulticastPackets,
          omci_pm_calcStatDelta(baseStatPtr->incomingMulticastPackets,
          localStatRec.incomingMulticastPackets));
        omci_pm_incStatWithCeiling(&activeStatPtr->incomingBroadcastPackets,
          omci_pm_calcStatDelta(baseStatPtr->incomingBroadcastPackets,
          localStatRec.incomingBroadcastPackets));

        // Setup 64-bit values for current stat & base.
        inStat64 = ((UINT64)localStatRec.incomingOctets_hi << 32) |
          localStatRec.incomingOctets_low;
        inBase64 = ((UINT64)baseStatPtr->incomingOctets_hi << 32) |
          baseStatPtr->incomingOctets_low;
        inDelta64 = omci_pm_calcStatDelta_64(inBase64, inStat64);
        omci_pm_incStatWithCeiling_64(&activeStatPtr->incomingOctets_hi,
          &activeStatPtr->incomingOctets_low, NULL, inDelta64);

        omci_pm_incStatWithCeiling(&activeStatPtr->outgoingUnicastPackets,
          omci_pm_calcStatDelta(baseStatPtr->outgoingUnicastPackets,
          localStatRec.outgoingUnicastPackets));
        omci_pm_incStatWithCeiling(&activeStatPtr->outgoingDiscardedPackets,
          omci_pm_calcStatDelta(baseStatPtr->outgoingDiscardedPackets,
          localStatRec.outgoingDiscardedPackets));
        omci_pm_incStatWithCeiling(&activeStatPtr->outgoingErroredPackets,
          omci_pm_calcStatDelta(baseStatPtr->outgoingErroredPackets,
          localStatRec.outgoingErroredPackets));
        omci_pm_incStatWithCeiling(&activeStatPtr->outgoingUnknownPackets,
          omci_pm_calcStatDelta(baseStatPtr->outgoingUnknownPackets,
          localStatRec.outgoingUnknownPackets));
        omci_pm_incStatWithCeiling(&activeStatPtr->outgoingMulticastPackets,
          omci_pm_calcStatDelta(baseStatPtr->outgoingMulticastPackets,
          localStatRec.outgoingMulticastPackets));
        omci_pm_incStatWithCeiling(&activeStatPtr->outgoingBroadcastPackets,
          omci_pm_calcStatDelta(baseStatPtr->outgoingBroadcastPackets,
          localStatRec.outgoingBroadcastPackets));

        // Setup 64-bit values for current stat & base.
        outStat64 = ((UINT64)localStatRec.outgoingOctets_hi << 32) |
          localStatRec.outgoingOctets_low;
        outBase64 = ((UINT64)baseStatPtr->outgoingOctets_hi << 32) |
          baseStatPtr->outgoingOctets_low;
        outDelta64 = omci_pm_calcStatDelta_64(outBase64, outStat64);
        omci_pm_incStatWithCeiling_64(&activeStatPtr->outgoingOctets_hi,
          &activeStatPtr->outgoingOctets_low, NULL, outDelta64);

        // Test for debug.
        if (omcipmEntry->debugFlag != FALSE)
        {
            // Output latest stats.
            omci_pm_debugStatOutput("MOCA_ENET incomingUnicastPackets\n  ",
              localStatRec.incomingUnicastPackets,
              baseStatPtr->incomingUnicastPackets,
              activeStatPtr->incomingUnicastPackets);
            omci_pm_debugStatOutput("MOCA_ENET incomingDiscardedPackets\n  ",
              localStatRec.incomingDiscardedPackets,
              baseStatPtr->incomingDiscardedPackets,
              activeStatPtr->incomingDiscardedPackets);
            omci_pm_debugStatOutput("MOCA_ENET incomingErroredPackets\n  ",
              localStatRec.incomingErroredPackets,
              baseStatPtr->incomingErroredPackets,
              activeStatPtr->incomingErroredPackets);
            omci_pm_debugStatOutput("MOCA_ENET incomingUnknownPackets\n  ",
              localStatRec.incomingUnknownPackets,
              baseStatPtr->incomingUnknownPackets,
              activeStatPtr->incomingUnknownPackets);
            omci_pm_debugStatOutput("MOCA_ENET incomingMulticastPackets\n  ",
              localStatRec.incomingMulticastPackets,
              baseStatPtr->incomingMulticastPackets,
              activeStatPtr->incomingMulticastPackets);
            omci_pm_debugStatOutput("MOCA_ENET incomingBroadcastPackets\n  ",
              localStatRec.incomingBroadcastPackets,
              baseStatPtr->incomingBroadcastPackets,
              activeStatPtr->incomingBroadcastPackets);
            omci_pm_debugStatOutput("MOCA_ENET incomingOctets_hi\n  ",
              localStatRec.incomingOctets_hi,
              baseStatPtr->incomingOctets_hi,
              activeStatPtr->incomingOctets_hi);
            omci_pm_debugStatOutput("MOCA_ENET incomingOctets_low\n  ",
              localStatRec.incomingOctets_low,
              baseStatPtr->incomingOctets_low,
              activeStatPtr->incomingOctets_low);
            omci_pm_debugStatOutput("MOCA_ENET outgoingUnicastPackets\n  ",
              localStatRec.outgoingUnicastPackets,
              baseStatPtr->outgoingUnicastPackets,
              activeStatPtr->outgoingUnicastPackets);
            omci_pm_debugStatOutput("MOCA_ENET outgoingDiscardedPackets\n  ",
              localStatRec.outgoingDiscardedPackets,
              baseStatPtr->outgoingDiscardedPackets,
              activeStatPtr->outgoingDiscardedPackets);
            omci_pm_debugStatOutput("MOCA_ENET outgoingErroredPackets\n  ",
              localStatRec.outgoingErroredPackets,
              baseStatPtr->outgoingErroredPackets,
              activeStatPtr->outgoingErroredPackets);
            omci_pm_debugStatOutput("MOCA_ENET outgoingUnknownPackets\n  ",
              localStatRec.outgoingUnknownPackets,
              baseStatPtr->outgoingUnknownPackets,
              activeStatPtr->outgoingUnknownPackets);
            omci_pm_debugStatOutput("MOCA_ENET outgoingMulticastPackets\n  ",
              localStatRec.outgoingMulticastPackets,
              baseStatPtr->outgoingMulticastPackets,
              activeStatPtr->outgoingMulticastPackets);
            omci_pm_debugStatOutput("MOCA_ENET outgoingBroadcastPackets\n  ",
              localStatRec.outgoingBroadcastPackets,
              baseStatPtr->outgoingBroadcastPackets,
              activeStatPtr->outgoingBroadcastPackets);
            omci_pm_debugStatOutput("MOCA_ENET outgoingOctets_hi\n  ",
              localStatRec.outgoingOctets_hi,
              baseStatPtr->outgoingOctets_hi,
              activeStatPtr->outgoingOctets_hi);
            omci_pm_debugStatOutput("MOCA_ENET outgoingOctets_low\n  ",
              localStatRec.outgoingOctets_low,
              baseStatPtr->outgoingOctets_low,
              activeStatPtr->outgoingOctets_low);

            omci_pm_debugStatOutput_64("MOCA_ENET incomingOctets       ",
              inStat64, inBase64, inDelta64);
            omci_pm_debugStatOutput_64("MOCA_ENET outgoingOctets       ",
              outStat64, outBase64, outDelta64);
        }

        // Test for MOCA ENET counters that cross over threshold.
        omci_th_check(omcipmEntry, activeStatPtr);
    }
    else
    {
        // Signal omcipmEntry stats initialization has occurred.
        omcipmEntry->initBaseFlag = 1;
    }

    // Reset (or init) omcipmEntry Base stats rec.
    memcpy(baseStatPtr, &localStatRec,
      sizeof(BCM_OMCI_PM_MOCA_ETHERNET_COUNTER));
}

/*****************************************************************************
*  FUNCTION:  pm_poll_moca_intf
*  PURPOSE:   Poll the counters.
*  PARAMETERS:
*      omcipmEntry - pointer to pm entry.
*      intervalCounter - PM interval counter.
*  RETURNS:
*      None.
*  NOTES:
*      None.
*****************************************************************************/
static void pm_poll_moca_intf(BCM_OMCIPM_ENTRY *omcipmEntry,
  UINT8 intervalCounter)
{
    BCM_OMCI_PM_MOCA_INTERFACE_COUNTER *activeStatPtr = NULL;
    BCM_OMCI_PM_MOCA_INTERFACE_COUNTER *baseStatPtr = NULL;
    BCM_OMCI_PM_MOCA_INTERFACE_COUNTER localStatRec = {0};
    BCM_OMCI_PM_STATUS pmRet = OMCI_PM_STATUS_SUCCESS;

    // Setup current stat buffer pointer.
    activeStatPtr = (BCM_OMCI_PM_MOCA_INTERFACE_COUNTER*)
      omcipmEntry->pm[intervalCounter & 1];

    // Read current MOCA INTF stats into local stats rec.
    pmRet = bcm_omcipm_getCounters(BCM_OMCI_PM_CLASS_MOCA_INTF,
      omcipmEntry->omcipm.portID, &localStatRec);
    if (pmRet != OMCI_PM_STATUS_SUCCESS)
    {
        omciLog_error("bcm_omcipm_getCounters error:%d, portId:%d",
          pmRet, omcipmEntry->omcipm.portID);
        return;
    }

    // Setup base stats buffer pointer.
    baseStatPtr = (BCM_OMCI_PM_MOCA_INTERFACE_COUNTER*)
      omcipmEntry->pm[OMCIPM_COUNTER_TYPE_BASE];

    // Test for operational PM object.
    if (omcipmEntry->initBaseFlag != 0)
    {
        // Inc MOCA INTF stats (ceiling on overflow) with delta
        // between base value and current value.
        omci_pm_incStatWithCeiling(&activeStatPtr->erroredMissedRxPackets,
          omci_pm_calcStatDelta(baseStatPtr->erroredMissedRxPackets,
          localStatRec.erroredMissedRxPackets));
        omci_pm_incStatWithCeiling(&activeStatPtr->erroredRxPackets,
          omci_pm_calcStatDelta(baseStatPtr->erroredRxPackets,
          localStatRec.erroredRxPackets));

        // Test for debug.
        if (omcipmEntry->debugFlag != FALSE)
        {
            // Output latest MOCA_INTF stats.
            omci_pm_debugStatOutput("MOCA_INTF phyTxBroadcastRate\n  ",
              localStatRec.phyTxBroadcastRate,
              baseStatPtr->phyTxBroadcastRate,
              activeStatPtr->phyTxBroadcastRate);
            omci_pm_debugStatOutput("MOCA_INTF phyTxRate\n  ",
              localStatRec.phyTxRate,
              baseStatPtr->phyTxRate,
              activeStatPtr->phyTxRate);
            omci_pm_debugStatOutput("MOCA_INTF txPowerControlReduction\n  ",
              localStatRec.txPowerControlReduction,
              baseStatPtr->txPowerControlReduction,
              activeStatPtr->txPowerControlReduction);
            omci_pm_debugStatOutput("MOCA_INTF phyRxRate\n  ",
              localStatRec.phyRxRate,
              baseStatPtr->phyRxRate,
              activeStatPtr->phyRxRate);
            omci_pm_debugStatOutput("MOCA_INTF rxPowerLevel\n  ",
              localStatRec.rxPowerLevel,
              baseStatPtr->rxPowerLevel,
              activeStatPtr->rxPowerLevel);
            omci_pm_debugStatOutput("MOCA_INTF phyRxBroadcastRate\n  ",
              localStatRec.phyRxBroadcastRate,
              baseStatPtr->phyRxBroadcastRate,
              activeStatPtr->phyRxBroadcastRate);
            omci_pm_debugStatOutput("MOCA_INTF rxBroadcastPowerLevel\n  ",
              localStatRec.rxBroadcastPowerLevel,
              baseStatPtr->rxBroadcastPowerLevel,
              activeStatPtr->rxBroadcastPowerLevel);
            omci_pm_debugStatOutput("MOCA_INTF txPackets\n  ",
              localStatRec.txPackets,
              baseStatPtr->txPackets,
              activeStatPtr->txPackets);
            omci_pm_debugStatOutput("MOCA_INTF rxPackets\n  ",
              localStatRec.rxPackets,
              baseStatPtr->rxPackets,
              activeStatPtr->rxPackets);
            omci_pm_debugOutput_MAC("MOCA_INTF mac\n  ",
              activeStatPtr->mac,
              localStatRec.mac);
        }

        // Copy MOCA INTF current values.
        activeStatPtr->phyTxBroadcastRate = localStatRec.phyTxBroadcastRate;
        activeStatPtr->phyTxRate = localStatRec.phyTxRate;
        activeStatPtr->txPowerControlReduction =
          localStatRec.txPowerControlReduction;
        activeStatPtr->phyRxRate = localStatRec.phyRxRate;
        activeStatPtr->rxPowerLevel = localStatRec.rxPowerLevel;
        activeStatPtr->phyRxBroadcastRate = localStatRec.phyRxBroadcastRate;
        activeStatPtr->rxBroadcastPowerLevel = localStatRec.rxBroadcastPowerLevel;
        activeStatPtr->txPackets = localStatRec.txPackets;
        activeStatPtr->rxPackets = localStatRec.rxPackets;
        memcpy(&activeStatPtr->mac, localStatRec.mac, BCM_OMCI_MAC_STR_SIZE);

        // Test for MOCA INTF counters that cross over threshold.
        omci_th_check(omcipmEntry, activeStatPtr);
    }
    else
    {
        // Signal omcipmEntry stats initialization has occurred.
        omcipmEntry->initBaseFlag = 1;
    }

    // Reset (or init) omcipmEntry Base stats rec.
    baseStatPtr->erroredMissedRxPackets = localStatRec.erroredMissedRxPackets;
    baseStatPtr->erroredRxPackets = localStatRec.erroredRxPackets;
}

/*****************************************************************************
*  FUNCTION:  pm_poll_gal_enet
*  PURPOSE:   Poll the counters.
*  PARAMETERS:
*      omcipmEntry - pointer to pm entry.
*      intervalCounter - PM interval counter.
*  RETURNS:
*      None.
*  NOTES:
*      None.
*****************************************************************************/
static void pm_poll_gal_enet(BCM_OMCIPM_ENTRY *omcipmEntry,
  UINT8 intervalCounter)
{
    BCM_OMCI_PM_GAL_ETHERNET_COUNTER *activeStatPtr = NULL;
    BCM_OMCI_PM_GAL_ETHERNET_COUNTER *baseStatPtr = NULL;
    BCM_OMCI_PM_GAL_ETHERNET_COUNTER localStatRec = {0};
    BCM_OMCI_PM_STATUS pmRet = OMCI_PM_STATUS_SUCCESS;

    if (omcipmEntry->omcipm.portID >= GPON_PORT_MAX)
    {
        return;
    }

    // Setup current stat buffer pointer.
    activeStatPtr = (BCM_OMCI_PM_GAL_ETHERNET_COUNTER*)
      omcipmEntry->pm[intervalCounter & 1];

    // Read current GAL_ENET stats into local stats rec.
    pmRet = bcm_omcipm_getCounters(BCM_OMCI_PM_CLASS_GAL_ENET,
      omcipmEntry->omcipm.portID, &localStatRec);
    if (pmRet != OMCI_PM_STATUS_SUCCESS)
    {
        omciLog_error("bcm_omcipm_getCounters error:%d, portId:%d",
          pmRet, omcipmEntry->omcipm.portID);
        return;
    }

    // Setup pointer to base stats.
    baseStatPtr = (BCM_OMCI_PM_GAL_ETHERNET_COUNTER*)
      omcipmEntry->pm[OMCIPM_COUNTER_TYPE_BASE];

    // Test for operational PM object.
    if (omcipmEntry->initBaseFlag != 0)
    {
        // Inc GAL_ENET stats (ceiling on overflow) with delta
        // between base value and current value.
        omci_pm_incStatWithCeiling(&activeStatPtr->discardedFrames,
          omci_pm_calcStatDelta(baseStatPtr->discardedFrames,
          localStatRec.discardedFrames));
        omci_pm_incStatWithCeiling(&activeStatPtr->transmittedFrames,
          omci_pm_calcStatDelta(baseStatPtr->transmittedFrames,
          localStatRec.transmittedFrames));
        omci_pm_incStatWithCeiling(&activeStatPtr->receivedFrames,
          omci_pm_calcStatDelta(baseStatPtr->receivedFrames,
          localStatRec.receivedFrames));

        // Test for debug.
        if (omcipmEntry->debugFlag != FALSE)
        {
            // Output latest GAL_ENET stats.
            omci_pm_debugStatOutput("GAL_ENET discardedFrames\n  ",
              localStatRec.discardedFrames,
              baseStatPtr->discardedFrames,
              activeStatPtr->discardedFrames);
            omci_pm_debugStatOutput("GAL_ENET transmittedFrames\n  ",
              localStatRec.transmittedFrames,
              baseStatPtr->transmittedFrames,
              activeStatPtr->transmittedFrames);
            omci_pm_debugStatOutput("GAL_ENET receivedFrames\n  ",
              localStatRec.receivedFrames,
              baseStatPtr->receivedFrames,
              activeStatPtr->receivedFrames);
        }

        // Test for GAL_ENET counters that cross over threshold.
        omci_th_check(omcipmEntry, activeStatPtr);
    }
    else
    {
        // Signal omcipmEntry stats initialization has occurred.
        omcipmEntry->initBaseFlag = 1;
    }

    // Reset (or init) omcipmEntry Base stats rec.
    memcpy(baseStatPtr, &localStatRec,
      sizeof(BCM_OMCI_PM_GAL_ETHERNET_COUNTER));
}

#ifdef DMP_X_ITU_ORG_VOICE_1

/*****************************************************************************
*  FUNCTION:  pm_poll_rtp
*  PURPOSE:   Poll the counters.
*  PARAMETERS:
*      omcipmEntry - pointer to pm entry.
*      intervalCounter - PM interval counter.
*  RETURNS:
*      None.
*  NOTES:
*      None.
*****************************************************************************/
static void pm_poll_rtp(BCM_OMCIPM_ENTRY *omcipmEntry,
  UINT8 intervalCounter)
{
    BCM_OMCI_PM_RTP_COUNTER *activeStatPtr = NULL;
    BCM_OMCI_PM_RTP_COUNTER *baseStatPtr = NULL;
    BCM_OMCI_PM_RTP_COUNTER localStatRec = {0};
    BCM_OMCI_PM_STATUS pmRet = OMCI_PM_STATUS_SUCCESS;

    // Test for valid port number.
    if (omcipmEntry->omcipm.portID >= VOIP_PORT_MAX)
    {
        // Attempt to find valid port.
        omcipmEntry->omcipm.portID =
          omci_pm_findVoipPort(omcipmEntry->omcipm.objID);
    }

    // Test for valid port number.
    if (omcipmEntry->omcipm.portID >= VOIP_PORT_MAX)
    {
        return;
    }

    // Setup current stat buffer pointer.
    activeStatPtr = (BCM_OMCI_PM_RTP_COUNTER*)
      omcipmEntry->pm[intervalCounter & 1];

    // Read current RTP_PM stats into local stats rec & test for success.
    pmRet = bcm_omcipm_getCounters(BCM_OMCI_PM_CLASS_RTP,
      omcipmEntry->omcipm.portID, &localStatRec);
    if (pmRet != OMCI_PM_STATUS_SUCCESS)
    {
        omciLog_error("bcm_omcipm_getCounters error:%d, portId:%d",
          pmRet, omcipmEntry->omcipm.portID);
        return;
    }

    // Setup base stats buffer pointer.
    baseStatPtr = (BCM_OMCI_PM_RTP_COUNTER*)
      omcipmEntry->pm[OMCIPM_COUNTER_TYPE_BASE];

    // Test if base stats have been initialized.
    if (omcipmEntry->initBaseFlag != 0)
    {
        // Inc RTP_PM stats (ceiling on overflow) with delta
        // between base value and current value.
        omci_pm_incStatWithCeiling(&activeStatPtr->rtpErrors,
          omci_pm_calcStatDelta(baseStatPtr->rtpErrors,
          localStatRec.rtpErrors));
        omci_pm_incStatWithCeiling(&activeStatPtr->maxJitter,
           omci_pm_calcStatDelta(baseStatPtr->maxJitter,
           localStatRec.maxJitter));
        omci_pm_incStatWithCeiling(&activeStatPtr->maxTimeBetweenRtcpPackets,
           omci_pm_calcStatDelta(baseStatPtr->maxTimeBetweenRtcpPackets,
           localStatRec.maxTimeBetweenRtcpPackets));
        omci_pm_incStatWithCeiling(&activeStatPtr->bufferUnderflows,
           omci_pm_calcStatDelta(baseStatPtr->bufferUnderflows,
           localStatRec.bufferUnderflows));
        omci_pm_incStatWithCeiling(&activeStatPtr->bufferOverflows,
           omci_pm_calcStatDelta(baseStatPtr->bufferOverflows,
           localStatRec.bufferOverflows));

        // Test for interval end.
        if (pmIntervalFlag == TRUE)
        {
            // Calc RTP packet loss at end of interval only.
            activeStatPtr->packetLoss = 123456; /* CalcRtpPacketLoss(); */
        }
        else
        {
            // Clear RTP packet loss until end of interval.
            activeStatPtr->packetLoss = 0;
        }

        // Test for debug.
        if (omcipmEntry->debugFlag != FALSE)
        {
            // Output latest RTP_PM stats.
            omci_pm_debugStatOutput("RTP_PM rtpErrors\n  ",
              localStatRec.rtpErrors,
              baseStatPtr->rtpErrors,
              activeStatPtr->rtpErrors);
            omci_pm_debugStatOutput("RTP_PM maxJitter\n  ",
              localStatRec.maxJitter,
              baseStatPtr->maxJitter,
              activeStatPtr->maxJitter);
            omci_pm_debugStatOutput("RTP_PM maxTimeBetweenRtcpPackets\n  ",
              localStatRec.maxTimeBetweenRtcpPackets,
              baseStatPtr->maxTimeBetweenRtcpPackets,
              activeStatPtr->maxTimeBetweenRtcpPackets);
            omci_pm_debugStatOutput("RTP_PM bufferUnderflows\n  ",
              localStatRec.bufferUnderflows,
              baseStatPtr->bufferUnderflows,
              activeStatPtr->bufferUnderflows);
            omci_pm_debugStatOutput("RTP_PM bufferOverflows\n  ",
              localStatRec.bufferOverflows,
              baseStatPtr->bufferOverflows,
              activeStatPtr->bufferOverflows);
        }

        // Test for RTP_PM counters that cross over threshold.
        omci_th_check(omcipmEntry, activeStatPtr);
    }
    else
    {
        // Signal base stats initialization has occurred.
        omcipmEntry->initBaseFlag = 1;
    }

    // Reset base stats rec.
    memcpy(baseStatPtr, &localStatRec, sizeof(BCM_OMCI_PM_RTP_COUNTER));
}

#endif // DMP_X_ITU_ORG_VOICE_1

/*****************************************************************************
*  FUNCTION:  pm_poll_ipHost
*  PURPOSE:   Poll the counters.
*  PARAMETERS:
*      omcipmEntry - pointer to pm entry.
*      intervalCounter - PM interval counter.
*  RETURNS:
*      None.
*  NOTES:
*      None.
*****************************************************************************/
static void pm_poll_ipHost(BCM_OMCIPM_ENTRY *omcipmEntry,
  UINT8 intervalCounter)
{
    BCM_OMCI_PM_IP_HOST_COUNTER *activeStatPtr = NULL;
    BCM_OMCI_PM_IP_HOST_COUNTER *baseStatPtr = NULL;
    BCM_OMCI_PM_IP_HOST_COUNTER localStatRec = {0};
    BCM_OMCI_PM_STATUS pmRet = OMCI_PM_STATUS_SUCCESS;

    // Setup current stat buffer pointer.
    activeStatPtr = (BCM_OMCI_PM_IP_HOST_COUNTER*)
      omcipmEntry->pm[intervalCounter & 1];

    // Read current stats into local stats rec.
    pmRet = bcm_omcipm_getCounters(BCM_OMCI_PM_CLASS_IPHOST,
      omcipmEntry->omcipm.portID, &localStatRec);
    if (pmRet != OMCI_PM_STATUS_SUCCESS)
    {
        omciLog_error("bcm_omcipm_getCounters error:%d, portId:%d",
          pmRet, omcipmEntry->omcipm.portID);
        return;
    }

    // Setup pointer to base stats.
    baseStatPtr = (BCM_OMCI_PM_IP_HOST_COUNTER*)
      omcipmEntry->pm[OMCIPM_COUNTER_TYPE_BASE];

    // Test for operational PM object.
    if (omcipmEntry->initBaseFlag != 0)
    {
        // Inc ipHost stats (ceiling on overflow) with delta between
        // base value and current value.
        omci_pm_incStatWithCeiling(&activeStatPtr->icmpErrors,
          omci_pm_calcStatDelta(baseStatPtr->icmpErrors,
          localStatRec.icmpErrors));
        omci_pm_incStatWithCeiling(&activeStatPtr->dnsErrors,
          omci_pm_calcStatDelta(baseStatPtr->dnsErrors,
          localStatRec.dnsErrors));

        // Test for debug.
        if (omcipmEntry->debugFlag != FALSE)
        {
            // Output latest stats.
            omci_pm_debugStatOutput("ICMP errors         ",
              localStatRec.icmpErrors,
              baseStatPtr->icmpErrors,
              activeStatPtr->icmpErrors);
            omci_pm_debugStatOutput("DNS errors          ",
              localStatRec.dnsErrors,
              baseStatPtr->dnsErrors,
              activeStatPtr->dnsErrors);
        }

        // Test for ipHost counters that cross over threshold.
        omci_th_check(omcipmEntry, activeStatPtr);
    }
    else
    {
        // Signal omcipmEntry stats initialization has occurred.
        omcipmEntry->initBaseFlag = 1;
    }

    // Reset (or init) omcipmEntry Base stats rec.
    memcpy(baseStatPtr, &localStatRec,
      sizeof(BCM_OMCI_PM_IP_HOST_COUNTER));
}

/*****************************************************************************
*  FUNCTION:  omci_pm_validateExtPmPort
*  PURPOSE:   Verify whether the PM entry information is valid.
*  PARAMETERS:
*      omcipmEntry - pointer to pm entry.
*  RETURNS:
*      UBOOL8.
*  NOTES:
*      None.
*****************************************************************************/
UBOOL8 omci_pm_validateExtPmPort(BCM_OMCI_PM *omcipmP)
{
    UBOOL8 validPort = TRUE;

    /* Test for valid port number. */
    switch (omcipmP->tpType)
    {
        case OMCI_BP_TP_PPTP_ETH:
            if ((omcipmP->portID >= ETHERNET_PORT_MAX) &&
              (omcipmP->portID != PORT_VEIP))
            {
                validPort = FALSE;
            }
            break;
        case OMCI_BP_TP_MAPPER_SERVICE:
            if (omcipmP->portID == 0)
            {
                validPort = FALSE;
            }
            break;
        case OMCI_BP_TP_GEM_INTERWORKING:
        case OMCI_BP_TP_MCAST_GEM_INTERWORKING:
            if (omcipmP->portID >= GPON_PORT_MAX)
            {
                validPort = FALSE;
            }
            break;
        case OMCI_BP_TP_VEIP:
        case OMCI_BP_TP_PPTP_MOCA:
            break;
        default:
            validPort = FALSE;
            break;
    }

    return validPort;
}

/*****************************************************************************
*  FUNCTION:  setUpdnCounter32
*  PURPOSE:   Convert Ethernet frame counters from 64bit to 32bit.
*  PARAMETERS:
*      d32P - pointer to 32bit counters.
*      s64P - pointer to 64bit counters.
*  RETURNS:
*      None.
*  NOTES:
*      None.
*****************************************************************************/
static void setUpdnCounter32(BCM_OMCI_PM_ETHERNET_UPDN_COUNTER *d32P,
  BCM_OMCI_PM_ETHERNET_UPDN_COUNTER64 *s64P)
{
#define setVal(d32, s64, param)  d32->param = (UINT32)s64->param
    setVal(d32P, s64P, dropEvents);
    setVal(d32P, s64P, octets);
    setVal(d32P, s64P, packets);
    setVal(d32P, s64P, broadcastPackets);
    setVal(d32P, s64P, multicastPackets);
    setVal(d32P, s64P, crcErroredPackets);
    setVal(d32P, s64P, undersizePackets);
    setVal(d32P, s64P, oversizePackets);
    setVal(d32P, s64P, packets64Octets);
    setVal(d32P, s64P, packets127Octets);
    setVal(d32P, s64P, packets255Octets);
    setVal(d32P, s64P, packets511Octets);
    setVal(d32P, s64P, packets1023Octets);
    setVal(d32P, s64P, packets1518Octets);
}

/*****************************************************************************
*  FUNCTION:  pm_getCountersExtPm
*  PURPOSE:   Poll the counters related to EXT PM and EXT PM 64bit.
*  PARAMETERS:
*      omcipmEntry - pointer to pm entry.
*      counterP - pointer to counter entry.
*  RETURNS:
*      BCM_OMCI_PM_STATUS.
*  NOTES:
*      To simplify the implementation, always read 64bit counters from
*      driver, then convert to 32bit or 64bit OMCI counters.
*****************************************************************************/
static BCM_OMCI_PM_STATUS pm_getCountersExtPm(BCM_OMCI_PM *omcipmP,
  void *counterP)
{
    BCM_OMCI_PM_ETHERNET_UPDN_COUNTER64 localStat64 = {0};
    BCM_OMCI_PM_STATUS pmRet = OMCI_PM_STATUS_SUCCESS;
    int i;
    UBOOL8 isDs = isExtPmDsDir(omcipmP->controlFields);
    UBOOL8 isFilterSet = isLLExtPmFilterNeeded(omcipmP->controlFields,
      omcipmP->tpType);
    BCM_OMCI_EXTPM_CTRL ctl = {.counters = NULL};
    UBOOL8 is64BitPm;

    /* Check global disable. */
    if (omcipmP->accumulationDisable & EXTPM_GLOBAL_DISABLE)
    {
        return OMCI_PM_STATUS_SUCCESS;
    }

    /* Test for valid port number. */
    if (omci_pm_validateExtPmPort(omcipmP) != TRUE)
    {
        omciLog_notice("poll extPM: not a valid port, "
          "instance=%d parentClass=%d tpType=%d, parentInst=%d, portId=%d",
          omcipmP->objID,
          omcipmP->parentMeClass,
          omcipmP->tpType,
          omcipmP->parentMeInstance,
          omcipmP->portID);
        return OMCI_PM_STATUS_PARAMETER_ERROR;
    }

    memset(&localStat64, 0, sizeof(localStat64));

    /* Read current stats into local stats rec. */
    switch (omcipmP->tpType)
    {
        case OMCI_BP_TP_PPTP_ETH:
        case OMCI_BP_TP_VEIP:
            if (isFilterSet == TRUE)
            {
                setExtPmCtlData(ctl, omcipmP);
                ctl.counters = &localStat64;
                pmRet = bcm_omcipm_getCountersEthFrameExt(&ctl);
            }
            else
            {
                getLocalEthCounter(omcipmP->portID, isDs, &localStat64,
                  pmRet);
            }
            break;
        case OMCI_BP_TP_MAPPER_SERVICE:
            /* Refer mibUtil_getGemIndexFromMapper() for the limitation. */
            for (i = 0; i < GEM_PORTIDX_MAPPER_MAX; i++)
            {
                if (omcipmP->portID & (1 << i))
                {
                    incLocalGemCounter(i, isDs, &localStat64, pmRet);
                }
            }
            break;
        case OMCI_BP_TP_GEM_INTERWORKING:
        case OMCI_BP_TP_MCAST_GEM_INTERWORKING:
            if (isFilterSet == TRUE)
            {
                setExtPmCtlData(ctl, omcipmP);
                ctl.counters = &localStat64;
                pmRet = bcm_omcipm_getCountersEthFrameExt(&ctl);
            }
            else
            {
                incLocalGemCounter(omcipmP->portID, isDs, &localStat64,
                  pmRet);
            }
            break;
        case OMCI_BP_TP_PPTP_MOCA:
            incLocalMocaCounter(omcipmP->portID, isDs, &localStat64, pmRet);
            break;
        default:
            pmRet = OMCI_PM_STATUS_NOT_SUPPORTED;
    }

    is64BitPm = (omcipmP->objType == MDMOID_ETHERNET_FRAME_EXTENDED_PM64_BIT) ?
     TRUE : FALSE;

    if (pmRet == OMCI_PM_STATUS_SUCCESS)
    {
        if (is64BitPm == TRUE)
        {
            setUpdnCounter64((BCM_OMCI_PM_ETHERNET_UPDN_COUNTER64*)counterP,
              &localStat64);
        }
        else
        {
            setUpdnCounter32((BCM_OMCI_PM_ETHERNET_UPDN_COUNTER*)counterP,
              &localStat64);
        }
    }
    else
    {
        omciLog_error("bcm_omcipm_getCounters error:%d, portId:%d",
          pmRet, omcipmP->portID);
    }

    return pmRet;
}

/*****************************************************************************
*  FUNCTION:  omci_pm_poll
*  PURPOSE:   Poll the counters.
*  PARAMETERS:
*      omcipmEntry - pointer to pm entry.
*  RETURNS:
*      None.
*  NOTES:
*      None.
*****************************************************************************/
void omci_pm_poll(BCM_OMCIPM_ENTRY *omcipmEntry)
{
    UINT8 interval = 0;

    pmPollTrace("meOid=%u\n", omcipmEntry->omcipm.objType);

    // Poll current counters for specific OMCI PM entry.
    switch (omcipmEntry->omcipm.objType)
    {
        case MDMOID_GEM_PORT_PM_HISTORY_DATA:
#ifdef ENABLE_ME_GEM_PMHD_9844
        case MDMOID_GEM_PORT_PM_HISTORY_DATA9844:
#endif /* ENABLE_ME_GEM_PMHD_9844 */
            pm_poll_gem_port(omcipmEntry, pmIntervalCounter);
            break;
        case MDMOID_FEC_PM_HISTORY_DATA:
            pm_poll_generic(BCM_OMCI_PM_CLASS_FEC, omcipmEntry,
              sizeof(BCM_OMCI_PM_FEC_COUNTER),
              (BCM_OMCI_PM_SCHEMA*)&omciPmFecSchema,
              omciPmStatSize[BCM_OMCI_PM_CLASS_FEC],
              NULL,
              pmIntervalCounter);
            break;
        case MDMOID_ENHANCED_FEC_PM_HD:
            pm_poll_generic(BCM_OMCI_PM_CLASS_EFEC, omcipmEntry,
              sizeof(BCM_OMCI_PM_EFEC_COUNTER),
              (BCM_OMCI_PM_SCHEMA*)&omciPmEFecSchema,
              omciPmStatSize[BCM_OMCI_PM_CLASS_EFEC],
              NULL,
              pmIntervalCounter);
            break;
        case MDMOID_X_GPON_TC_PM_HISTORY_DATA:
            pm_poll_generic(BCM_OMCI_PM_CLASS_XGTC, omcipmEntry,
              sizeof(BCM_OMCI_PM_XGTC_COUNTER),
              (BCM_OMCI_PM_SCHEMA*)&omciPmXgtcSchema,
              omciPmStatSize[BCM_OMCI_PM_CLASS_XGTC],
              NULL,
              pmIntervalCounter);
            break;
        case MDMOID_ENHANCED_TC_PM_HD:
            pm_poll_generic(BCM_OMCI_PM_CLASS_ETC, omcipmEntry,
              sizeof(BCM_OMCI_PM_ETC_COUNTER),
              (BCM_OMCI_PM_SCHEMA*)&omciPmETcSchema,
              omciPmStatSize[BCM_OMCI_PM_CLASS_ETC],
              NULL,
              pmIntervalCounter);
            break;
        case MDMOID_X_GPON_DS_MGMT_PM_HISTORY_DATA:
            pm_poll_generic(BCM_OMCI_PM_CLASS_XGDS, omcipmEntry,
              sizeof(BCM_OMCI_PM_XG_DSMGMT_COUNTER),
              (BCM_OMCI_PM_SCHEMA*)&omciPmXgDsMgmtSchema,
              omciPmStatSize[BCM_OMCI_PM_CLASS_XGDS],
              NULL,
              pmIntervalCounter);
            break;
        case MDMOID_X_GPON_US_MGMT_PM_HISTORY_DATA:
            pm_poll_generic(BCM_OMCI_PM_CLASS_XGUS, omcipmEntry,
              sizeof(BCM_OMCI_PM_XG_USMGMT_COUNTER),
              (BCM_OMCI_PM_SCHEMA*)&omciPmXgUsMgmtSchema,
              omciPmStatSize[BCM_OMCI_PM_CLASS_XGUS],
              NULL,
              pmIntervalCounter);
            break;
        case MDMOID_ETHERNET_PM_HISTORY_DATA:
            pm_poll_enet(omcipmEntry, pmIntervalCounter);
            break;
        case MDMOID_ETHERNET_PM_HISTORY_DATA2:
            pm_poll_enet2(omcipmEntry, pmIntervalCounter);
            break;
        case MDMOID_ETHERNET_PM_HISTORY_DATA3:
            pm_poll_enet3(omcipmEntry, pmIntervalCounter);
            break;
        case MDMOID_DOWNSTREAM_ETHERNET_FRAME_PM_HISTORY_DATA:
            pm_poll_enetdn(omcipmEntry, pmIntervalCounter);
            break;
        case MDMOID_UPSTREAM_ETHERNET_FRAME_PM_HISTORY_DATA:
            pm_poll_enetup(omcipmEntry, pmIntervalCounter);
            break;
        case MDMOID_MOCA_ETHERNET_PM_HISTORY_DATA:
            pm_poll_moca_enet(omcipmEntry, pmIntervalCounter);
            break;
        case MDMOID_MOCA_INTERFACE_PM_HISTORY_DATA:
            pm_poll_moca_intf(omcipmEntry, pmIntervalCounter);
            break;
        case MDMOID_GAL_ETHERNET_PM_HISTORY_DATA:
            pm_poll_gal_enet(omcipmEntry, pmIntervalCounter);
            break;
        case MDMOID_RTP_PM_HISTORY_DATA:
#ifdef DMP_X_ITU_ORG_VOICE_1
            pm_poll_rtp(omcipmEntry, pmIntervalCounter);
#endif // DMP_X_ITU_ORG_VOICE_1
            break;
        case MDMOID_IP_HOST_PM_HISTORY_DATA:
            pm_poll_ipHost(omcipmEntry, pmIntervalCounter);
            break;
        case MDMOID_MAC_BRIDGE_PM_HISTORY_DATA:
            pm_poll_mac_bridge(omcipmEntry, pmIntervalCounter);
            break;
        case MDMOID_MAC_BRIDGE_PORT_PM_HISTORY_DATA:
            pm_poll_mac_bridge_port(omcipmEntry, pmIntervalCounter);
            break;
        case MDMOID_ETHERNET_FRAME_EXTENDED_PM:
            interval = getExtPmInterval(omcipmEntry, pmIntervalCounter);
            pm_poll_generic(BCM_OMCI_PM_CLASS_ETHEXTPM, omcipmEntry,
              sizeof(BCM_OMCI_PM_ETHERNET_UPDN_COUNTER),
              (BCM_OMCI_PM_SCHEMA*)&omciPmEthExtPmSchema,
              omciPmStatSize[BCM_OMCI_PM_CLASS_ETHEXTPM],
              pm_getCountersExtPm,
              interval);
            break;
        case MDMOID_ETHERNET_FRAME_EXTENDED_PM64_BIT:
            interval = getExtPmInterval(omcipmEntry, pmIntervalCounter);
            pm_poll_generic(BCM_OMCI_PM_CLASS_ETHEXTPM64, omcipmEntry,
              sizeof(BCM_OMCI_PM_ETHERNET_UPDN_COUNTER64),
              (BCM_OMCI_PM_SCHEMA*)&omciPmEthExtPm64Schema,
              omciPmStatSize[BCM_OMCI_PM_CLASS_ETHEXTPM64],
              pm_getCountersExtPm,
              interval);
            break;
        case MDMOID_ENERGY_CONSUMPTION_PM_HISTORY_DATA:
            pm_poll_generic(BCM_OMCI_PM_CLASS_ENERGY, omcipmEntry,
              sizeof(BCM_OMCI_PM_ENERGY_COUNTER),
              (BCM_OMCI_PM_SCHEMA*)&omciPmEnergySchema,
              omciPmStatSize[BCM_OMCI_PM_CLASS_ENERGY],
              NULL,
              pmIntervalCounter);
            break;
        default:
            omciLog_error("omci_pm_poll: Invalid objType: %d",
              omcipmEntry->omcipm.objType);
        break;
    }
}

/*****************************************************************************
*  FUNCTION:  omci_pm_pollByObjectType
*  PURPOSE:   Poll the counters.
*  PARAMETERS:
*      objType - object type.
*  RETURNS:
*      None.
*  NOTES:
*      None.
*****************************************************************************/
void omci_pm_pollByObjectType(UINT16 objType)
{
    BCM_OMCIPM_ENTRY *omcipmEntry = NULL;
    BCM_COMMON_LLIST *pHead = omci_pm_getListPtr();

    if (pHead == NULL)
    {
        omciLog_error("Invalid Head of PM link-list");
        return;
    }

    // Get omcipmEntry linked-list 1st item.
    omcipmEntry = BCM_COMMON_LL_GET_HEAD(*pHead);

    // Loop until every linked-list item examined.
    while (omcipmEntry != NULL)
    {
        // Poll current counters for specific object class.
        if ((objType == PM_OBJTYPE_ANY) ||
          (omcipmEntry->omcipm.objType == objType) ||
          isPmEntryMatchPollType(omcipmEntry->omcipm.objType, objType)
          == TRUE)
        {
            omci_pm_poll(omcipmEntry);
        }

        // Get next linked-list item (if any).
        omcipmEntry = BCM_COMMON_LL_GET_NEXT(omcipmEntry);
    }
}

/*****************************************************************************
*  FUNCTION:  omci_pm_increaseIntervalCounter
*  PURPOSE:   Increase the interval counter.
*  PARAMETERS:
*      None.
*  RETURNS:
*      None.
*  NOTES:
*      None.
*****************************************************************************/
void omci_pm_increaseIntervalCounter(void)
{
    pmIntervalCounter++;
}

/*****************************************************************************
*  FUNCTION:  omci_pm_resetIntervalCounter
*  PURPOSE:   Reset the interval counter.
*  PARAMETERS:
*      None.
*  RETURNS:
*      None.
*  NOTES:
*      None.
*****************************************************************************/
void omci_pm_resetIntervalCounter(void)
{
    pmIntervalCounter = 0;
}

/*****************************************************************************
*  FUNCTION:  omci_pm_getIntervalCounter
*  PURPOSE:   Get the interval counter.
*  PARAMETERS:
*      None.
*  RETURNS:
*      Counter.
*  NOTES:
*      None.
*****************************************************************************/
UINT8 omci_pm_getIntervalCounter(void)
{
    return pmIntervalCounter;
}

/*****************************************************************************
*  FUNCTION:  omci_pm_setIntervalFlag
*  PURPOSE:   Set interval end flag.
*  PARAMETERS:
*      intervalEndFlag - flag.
*  RETURNS:
*      None.
*  NOTES:
*      None.
*****************************************************************************/
void omci_pm_setIntervalFlag(UBOOL8 intervalEndFlag)
{
    pmIntervalFlag = intervalEndFlag;
}

/*****************************************************************************
*  FUNCTION:  omci_pm_getIntervalFlag
*  PURPOSE:   Get interval flag.
*  PARAMETERS:
*      None.
*  RETURNS:
*      Interval flag.
*  NOTES:
*      None.
*****************************************************************************/
UBOOL8 omci_pm_getIntervalFlag(void)
{
    return pmIntervalFlag;
}

