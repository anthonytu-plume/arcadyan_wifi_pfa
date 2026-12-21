/***********************************************************************
 *
 *  Copyright (c) 2022 Broadcom
 *  All Rights Reserved
 *
<:label-BRCM:2022:proprietary:omcid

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
*      OMCI MiddleWare implementation.
*
*****************************************************************************/

/* ---- Include Files ----------------------------------------------------- */

#include "owsvc_api.h"
#include "omcimw_defs.h"
#include "omcimwll_pmutil.h"


/* ---- Private Constants and Types --------------------------------------- */


/* ---- Macro API definitions --------------------------------------------- */

#define gemBytes2Block(bytes64) (UINT32)((bytes64 / \
  OMCI_GEM_BLOCK_LEN_DFLT) & 0xffffffffff)


/* ---- Private Function Prototypes --------------------------------------- */


/* ---- Private Variables ------------------------------------------------- */


/* ---- Functions --------------------------------------------------------- */

/*****************************************************************************
*  FUNCTION:  readPmFec (and others)
*  PURPOSE:   MWLL util function.
*  PARAMETERS:
*      obj - PM OMCI object.
*      pData - PM counter read from pm_drv.
*  RETURNS:
*      None.
*  NOTES:
*      None.
*****************************************************************************/

static void readPmFec(_FecPmHistoryDataObject *obj,
  BCM_OMCI_PM_FEC_COUNTER *pData)
{
#define X(T, A, R, M) obj->M = pData->M;
    PM_FEC
#undef X
}

static void readPmEfec(_EnhancedFecPmHdObject *obj,
  BCM_OMCI_PM_EFEC_COUNTER *pData)
{
#define X(T, A, R, M) obj->M = pData->M;
    PM_EFEC
#undef X
}

static void readPmXgTc(_XGponTcPmHistoryDataObject *obj,
  BCM_OMCI_PM_XGTC_COUNTER *pData)
{
#define X(T, A, R, M) obj->M = pData->M;
    PM_XGTC
#undef X
}

static void readPmEtc(_EnhancedTcPmHdObject *obj,
  BCM_OMCI_PM_ETC_COUNTER *pData)
{
#define X(T, A, R, M) obj->M = pData->M;
    PM_ETC
#undef X
}

static void readPmXgDsMgmt(_XGponDsMgmtPmHistoryDataObject *obj,
  BCM_OMCI_PM_XG_DSMGMT_COUNTER *pData)
{
#define X(T, A, R, M) obj->M = pData->M;
    PM_XG_DSMGMT
#undef X
}

static void readPmXgUsMgmt(_XGponUsMgmtPmHistoryDataObject *obj,
  BCM_OMCI_PM_XG_USMGMT_COUNTER *pData)
{
#define X(T, A, R, M) obj->M = pData->M;
    PM_XG_USMGMT
#undef X
}

static void readPmEnergyConsumption(_EnergyConsumptionPmHistoryDataObject *obj,
  BCM_OMCI_PM_ENERGY_COUNTER *pData)
{
#define X(T, A, R, M) obj->M = pData->M;
    PM_ENERGY
#undef X
}

/*****************************************************************************
*  FUNCTION:  mwLL_gemPortPmHdObj_get
*  PURPOSE:   MWLL PM function.
*  PARAMETERS:
*      iObjInfoP - OMCI object pointer.
*      ctxP - configuration context pointer.
*  RETURNS:
*      BcmRet.
*  NOTES:
*      None.
*****************************************************************************/
BcmRet mwLL_gemPortPmHdObj_get(
  OmciMwObjInfo *iObjInfoP,
  OmciGenUpdateContext *ctxP __attribute__((unused)))
{
    GemPortPmHistoryDataObject *objP =
      (GemPortPmHistoryDataObject*)iObjInfoP->objP;
    UINT16 dataLen = 0;
    BCM_OMCI_PM_GEM_PORT_COUNTER_64 *pData = NULL;
    BcmRet ret = BCMRET_SUCCESS_OBJECT_UNCHANGED;

    getPmObject(MDMOID_GEM_PORT_PM_HISTORY_DATA, objP, &pData, &dataLen);

    if ((dataLen != 0) && (pData != NULL))
    {
        // Setup reply interval value.
        objP->intervalEndTime = pmapi_pm_getIntervalCounter();

        // Setup 64-bit reply stats first.
        objP->receivedPayloadBytes = pData->receivedPayloadBytes_64;
        objP->transmittedPayloadBytes = pData->transmittedPayloadBytes_64;

        // Setup 32-bit reply stats last.
        objP->transmittedGEMFrames = pData->transmittedGEMFrames;
        objP->receivedGEMFrames = pData->receivedGEMFrames;

        ret = BCMRET_SUCCESS;
    }

    pmapi_freePmData(pData);

    omciMwLLTrace("oidMeId(%u,%u), ret=%d\n", OID(objP), MEID(objP), ret);

    return ret;
}

/*****************************************************************************
*  FUNCTION:  mwLL_gemPortPmHd9844Obj_get
*  PURPOSE:   MWLL PM function.
*  PARAMETERS:
*      iObjInfoP - OMCI object pointer.
*      ctxP - configuration context pointer.
*  RETURNS:
*      BcmRet.
*  NOTES:
*      None.
*****************************************************************************/
BcmRet mwLL_gemPortPmHd9844Obj_get(
  OmciMwObjInfo *iObjInfoP,
  OmciGenUpdateContext *ctxP __attribute__((unused)))
{
    GemPortPmHistoryData9844Object *objP =
      (GemPortPmHistoryData9844Object*)iObjInfoP->objP;
    UINT16 dataLen = 0;
    BCM_OMCI_PM_GEM_PORT_COUNTER_64 *pData = NULL;
    BcmRet ret = BCMRET_SUCCESS_OBJECT_UNCHANGED;

    getPmObject(MDMOID_GEM_PORT_PM_HISTORY_DATA9844, objP, &pData, &dataLen);

    if ((dataLen != 0) && (pData != NULL))
    {
        // Setup reply interval value.
        objP->intervalEndTime = pmapi_pm_getIntervalCounter();

        // Setup 64-bit reply stats first.
        objP->receivedPackets = pData->receivedGEMFrames;
        objP->receivedBlocks = gemBytes2Block(pData->receivedPayloadBytes_64);
        objP->transmittedBlocks = gemBytes2Block(pData->transmittedPayloadBytes_64);

        // Setup 32-bit reply stats last.
        objP->lostPackets = 0;
        objP->misinsertedPackets = 0;
        objP->impairedBlock = 0;

        ret = BCMRET_SUCCESS;
    }

    pmapi_freePmData(pData);

    omciMwLLTrace("oidMeId(%u,%u), ret=%d\n", OID(objP), MEID(objP), ret);

    return ret;
}

/*****************************************************************************
*  FUNCTION:  mwLL_galEthernetPmHdObj_get
*  PURPOSE:   MWLL PM function.
*  PARAMETERS:
*      iObjInfoP - OMCI object pointer.
*      ctxP - configuration context pointer.
*  RETURNS:
*      BcmRet.
*  NOTES:
*      None.
*****************************************************************************/
BcmRet mwLL_galEthernetPmHdObj_get(
  OmciMwObjInfo *iObjInfoP,
  OmciGenUpdateContext *ctxP __attribute__((unused)))
{
    GalEthernetPmHistoryDataObject *objP =
      (GalEthernetPmHistoryDataObject*)iObjInfoP->objP;
    UINT16 dataLen = 0;
    BCM_OMCI_PM_GAL_ETHERNET_COUNTER *pData = NULL;
    BcmRet ret = BCMRET_SUCCESS_OBJECT_UNCHANGED;

    getPmObject(MDMOID_GAL_ETHERNET_PM_HISTORY_DATA, objP, &pData, &dataLen);

    if ((dataLen != 0) && (pData != NULL))
    {
        // Setup reply interval value.
        objP->intervalEndTime = pmapi_pm_getIntervalCounter();

        // Setup reply stats.
        objP->discardedFrames = pData->discardedFrames;

        ret = BCMRET_SUCCESS;
    }

    pmapi_freePmData(pData);

    omciMwLLTrace("oidMeId(%u,%u), ret=%d\n", OID(objP), MEID(objP), ret);

    return ret;
}

/*****************************************************************************
*  FUNCTION:  mwLL_fecPmHdObj_get
*  PURPOSE:   MWLL PM function.
*  PARAMETERS:
*      iObjInfoP - OMCI object pointer.
*      ctxP - configuration context pointer.
*  RETURNS:
*      BcmRet.
*  NOTES:
*      None.
*****************************************************************************/
BcmRet mwLL_fecPmHdObj_get(
  OmciMwObjInfo *iObjInfoP,
  OmciGenUpdateContext *ctxP __attribute__((unused)))
{
   FecPmHistoryDataObject *objP =
     (FecPmHistoryDataObject*)iObjInfoP->objP;
   BcmRet ret = BCMRET_SUCCESS_OBJECT_UNCHANGED;

   genericPmStlHandler(BCM_OMCI_PM_FEC_COUNTER,
      MDMOID_FEC_PM_HISTORY_DATA, readPmFec, objP, &ret);

    omciMwLLTrace("oidMeId(%u,%u), ret=%d\n", OID(objP), MEID(objP), ret);

    return ret;
}

/*****************************************************************************
*  FUNCTION:  mwLL_enhancedFecPmHdObj_get
*  PURPOSE:   MWLL PM function.
*  PARAMETERS:
*      iObjInfoP - OMCI object pointer.
*      ctxP - configuration context pointer.
*  RETURNS:
*      BcmRet.
*  NOTES:
*      None.
*****************************************************************************/
BcmRet mwLL_enhancedFecPmHdObj_get(
  OmciMwObjInfo *iObjInfoP,
  OmciGenUpdateContext *ctxP __attribute__((unused)))
{
    EnhancedFecPmHdObject *objP =
      (EnhancedFecPmHdObject*)iObjInfoP->objP;
    BcmRet ret = BCMRET_SUCCESS_OBJECT_UNCHANGED;

   genericPmStlHandler(BCM_OMCI_PM_EFEC_COUNTER,
      MDMOID_ENHANCED_FEC_PM_HD, readPmEfec, objP, &ret);

    omciMwLLTrace("oidMeId(%u,%u), ret=%d\n", OID(objP), MEID(objP), ret);

    return ret;
}

/*****************************************************************************
*  FUNCTION:  mwLL_xGponTcPmHdObj_get
*  PURPOSE:   MWLL PM function.
*  PARAMETERS:
*      iObjInfoP - OMCI object pointer.
*      ctxP - configuration context pointer.
*  RETURNS:
*      BcmRet.
*  NOTES:
*      None.
*****************************************************************************/
BcmRet mwLL_xGponTcPmHdObj_get(
  OmciMwObjInfo *iObjInfoP,
  OmciGenUpdateContext *ctxP __attribute__((unused)))
{
    XGponTcPmHistoryDataObject *objP =
      (XGponTcPmHistoryDataObject*)iObjInfoP->objP;
    BcmRet ret = BCMRET_SUCCESS_OBJECT_UNCHANGED;

    genericPmStlHandler(BCM_OMCI_PM_XGTC_COUNTER,
      MDMOID_X_GPON_TC_PM_HISTORY_DATA, readPmXgTc, objP, &ret);

    omciMwLLTrace("oidMeId(%u,%u), ret=%d\n", OID(objP), MEID(objP), ret);

    return ret;
}

/*****************************************************************************
*  FUNCTION:  mwLL_enhancedTcPmHdObj_get
*  PURPOSE:   MWLL PM function.
*  PARAMETERS:
*      iObjInfoP - OMCI object pointer.
*      ctxP - configuration context pointer.
*  RETURNS:
*      BcmRet.
*  NOTES:
*      None.
*****************************************************************************/
BcmRet mwLL_enhancedTcPmHdObj_get(
  OmciMwObjInfo *iObjInfoP,
  OmciGenUpdateContext *ctxP __attribute__((unused)))
{
    EnhancedTcPmHdObject *objP =
      (EnhancedTcPmHdObject*)iObjInfoP->objP;
    BcmRet ret = BCMRET_SUCCESS_OBJECT_UNCHANGED;

    genericPmStlHandler(BCM_OMCI_PM_ETC_COUNTER,
      MDMOID_ENHANCED_TC_PM_HD, readPmEtc, objP, &ret);

    omciMwLLTrace("oidMeId(%u,%u), ret=%d\n", OID(objP), MEID(objP), ret);

    return ret;
}

/*****************************************************************************
*  FUNCTION:  mwLL_xGponUsMgmtPmHdObj_get
*  PURPOSE:   MWLL PM function.
*  PARAMETERS:
*      iObjInfoP - OMCI object pointer.
*      ctxP - configuration context pointer.
*  RETURNS:
*      BcmRet.
*  NOTES:
*      None.
*****************************************************************************/
BcmRet mwLL_xGponUsMgmtPmHdObj_get(
  OmciMwObjInfo *iObjInfoP,
  OmciGenUpdateContext *ctxP __attribute__((unused)))
{
    XGponUsMgmtPmHistoryDataObject *objP =
      (XGponUsMgmtPmHistoryDataObject*)iObjInfoP->objP;
    BcmRet ret = BCMRET_SUCCESS_OBJECT_UNCHANGED;

    genericPmStlHandler(BCM_OMCI_PM_XG_USMGMT_COUNTER,
      MDMOID_X_GPON_US_MGMT_PM_HISTORY_DATA, readPmXgUsMgmt, objP, &ret);

    omciMwLLTrace("oidMeId(%u,%u), ret=%d\n", OID(objP), MEID(objP), ret);

    return ret;
}

/*****************************************************************************
*  FUNCTION:  mwLL_xGponDsMgmtPmHdObj_get
*  PURPOSE:   MWLL PM function.
*  PARAMETERS:
*      iObjInfoP - OMCI object pointer.
*      ctxP - configuration context pointer.
*  RETURNS:
*      BcmRet.
*  NOTES:
*      None.
*****************************************************************************/
BcmRet mwLL_xGponDsMgmtPmHdObj_get(
  OmciMwObjInfo *iObjInfoP,
  OmciGenUpdateContext *ctxP __attribute__((unused)))
{
    XGponDsMgmtPmHistoryDataObject *objP =
      (XGponDsMgmtPmHistoryDataObject*)iObjInfoP->objP;
    BcmRet ret = BCMRET_SUCCESS_OBJECT_UNCHANGED;

    genericPmStlHandler(BCM_OMCI_PM_XG_DSMGMT_COUNTER,
      MDMOID_X_GPON_DS_MGMT_PM_HISTORY_DATA, readPmXgDsMgmt, objP, &ret);

    omciMwLLTrace("oidMeId(%u,%u), ret=%d\n", OID(objP), MEID(objP), ret);

    return ret;
}

/*****************************************************************************
*  FUNCTION:  mwLL_macBridgePmHdObj_get
*  PURPOSE:   MWLL PM function.
*  PARAMETERS:
*      iObjInfoP - OMCI object pointer.
*      ctxP - configuration context pointer.
*  RETURNS:
*      BcmRet.
*  NOTES:
*      None.
*****************************************************************************/
BcmRet mwLL_macBridgePmHdObj_get(
  OmciMwObjInfo *iObjInfoP,
  OmciGenUpdateContext *ctxP __attribute__((unused)))
{
    MacBridgePmHistoryDataObject *objP =
      (MacBridgePmHistoryDataObject*)iObjInfoP->objP;
    UINT16 dataLen = 0;
    BCM_OMCI_PM_MAC_BRIDGE_COUNTER *pData = NULL;
    BcmRet ret = BCMRET_SUCCESS_OBJECT_UNCHANGED;

    getPmObject(MDMOID_MAC_BRIDGE_PM_HISTORY_DATA, objP, &pData, &dataLen);

    if ((dataLen != 0) && (pData != NULL))
    {
        // Setup reply interval value.
        objP->intervalEndTime = pmapi_pm_getIntervalCounter();

        // Setup reply stats.
        objP->learningEntryDiscardCounter = pData->learningDiscaredEntries;

        ret = BCMRET_SUCCESS;
    }

    pmapi_freePmData(pData);

    omciMwLLTrace("oidMeId(%u,%u), ret=%d\n", OID(objP), MEID(objP), ret);

    return ret;
}

/*****************************************************************************
*  FUNCTION:  mwLL_macBridgePortPmHdObj_get
*  PURPOSE:   MWLL PM function.
*  PARAMETERS:
*      iObjInfoP - OMCI object pointer.
*      ctxP - configuration context pointer.
*  RETURNS:
*      BcmRet.
*  NOTES:
*      None.
*****************************************************************************/
BcmRet mwLL_macBridgePortPmHdObj_get(
  OmciMwObjInfo *iObjInfoP,
  OmciGenUpdateContext *ctxP __attribute__((unused)))
{
    MacBridgePortPmHistoryDataObject *objP =
      (MacBridgePortPmHistoryDataObject*)iObjInfoP->objP;
    UINT16 dataLen = 0;
    BCM_OMCI_PM_MAC_BRIDGE_PORT_COUNTER *pData = NULL;
    BcmRet ret = BCMRET_SUCCESS_OBJECT_UNCHANGED;

    getPmObject(MDMOID_MAC_BRIDGE_PORT_PM_HISTORY_DATA, objP, &pData, &dataLen);

    if ((dataLen != 0) && (pData != NULL))
    {
        // Setup reply interval value.
        objP->intervalEndTime = pmapi_pm_getIntervalCounter();

        // Setup reply stats.
        objP->delayDiscardCounter = pData->delayDiscardedFrames;
        objP->forwardFrameCounter = pData->forwardedFrames;
        objP->mtuDiscardCounter = pData->mtuDiscardedFrames;
        objP->receiveDiscardCounter = pData->receivedDiscardedFrames;
        objP->receiveFrameCounter = pData->receivedFrames;

        ret = BCMRET_SUCCESS;
    }

    pmapi_freePmData(pData);

    omciMwLLTrace("oidMeId(%u,%u), ret=%d\n", OID(objP), MEID(objP), ret);

    return ret;
}

/*****************************************************************************
*  FUNCTION:  mwLL_ipHostPmHdObj_get
*  PURPOSE:   MWLL PM function.
*  PARAMETERS:
*      iObjInfoP - OMCI object pointer.
*      ctxP - configuration context pointer.
*  RETURNS:
*      BcmRet.
*  NOTES:
*      None.
*****************************************************************************/
BcmRet mwLL_ipHostPmHdObj_get(
  OmciMwObjInfo *iObjInfoP,
  OmciGenUpdateContext *ctxP __attribute__((unused)))
{
    IpHostPmHistoryDataObject *objP =
      (IpHostPmHistoryDataObject*)iObjInfoP->objP;
    UINT16 dataLen = 0;
    BCM_OMCI_PM_IP_HOST_COUNTER *pData = NULL;
    BcmRet ret = BCMRET_SUCCESS_OBJECT_UNCHANGED;

    getPmObject(MDMOID_IP_HOST_PM_HISTORY_DATA, objP, &pData, &dataLen);

    if ((dataLen != 0) && (pData != NULL))
    {
        // Setup reply interval value.
        objP->intervalEndTime = pmapi_pm_getIntervalCounter();

        // Setup reply stats.
        objP->icmpErrors = pData->icmpErrors;
        objP->dnsErrors = pData->dnsErrors;

        ret = BCMRET_SUCCESS;
    }

    pmapi_freePmData(pData);

    omciMwLLTrace("oidMeId(%u,%u), ret=%d\n", OID(objP), MEID(objP), ret);

    return ret;
}

/*****************************************************************************
*  FUNCTION:  readExtPm
*  PURPOSE:   MWLL util function.
*  PARAMETERS:
*      obj - PM OMCI object.
*      pData - PM counter read from pm_drv.
*  RETURNS:
*      None.
*  NOTES:
*      None.
*****************************************************************************/
static void readExtPm(_EthernetFrameExtendedPMObject *obj,
  BCM_OMCI_PM_ETHERNET_UPDN_COUNTER *pData)
{
    obj->dropEvents = pData->dropEvents;
    obj->octets = pData->octets;
    obj->frames = pData->packets;
    obj->broadcastFrames = pData->broadcastPackets;
    obj->multicastFrames = pData->multicastPackets;
    obj->crcErroredFrames = pData->crcErroredPackets;
    obj->undersizeFrames = pData->undersizePackets;
    obj->oversizeFrames = pData->oversizePackets;
    obj->frames64Octets = pData->packets64Octets;
    obj->frames127Octets = pData->packets127Octets;
    obj->frames255Octets = pData->packets255Octets;
    obj->frames511Octets = pData->packets511Octets;
    obj->frames1023Octets = pData->packets1023Octets;
    obj->frames1518Octets = pData->packets1518Octets;
}

/*****************************************************************************
*  FUNCTION:  readExtPm64
*  PURPOSE:   MWLL util function.
*  PARAMETERS:
*      obj - PM OMCI object.
*      pData - PM counter read from pm_drv.
*  RETURNS:
*      None.
*  NOTES:
*      None.
*****************************************************************************/
static void readExtPm64(_EthernetFrameExtendedPM64BitObject *obj,
  BCM_OMCI_PM_ETHERNET_UPDN_COUNTER64 *pData)
{
    obj->dropEvents = pData->dropEvents;
    obj->octets = pData->octets;
    obj->frames = pData->packets;
    obj->broadcastFrames = pData->broadcastPackets;
    obj->multicastFrames = pData->multicastPackets;
    obj->crcErroredFrames = pData->crcErroredPackets;
    obj->undersizeFrames = pData->undersizePackets;
    obj->oversizeFrames = pData->oversizePackets;
    obj->frames64Octets = pData->packets64Octets;
    obj->frames127Octets = pData->packets127Octets;
    obj->frames255Octets = pData->packets255Octets;
    obj->frames511Octets = pData->packets511Octets;
    obj->frames1023Octets = pData->packets1023Octets;
    obj->frames1518Octets = pData->packets1518Octets;
}

/*****************************************************************************
*  FUNCTION:  mwLL_ethernetPmHdObj_get
*  PURPOSE:   MWLL PM function.
*  PARAMETERS:
*      iObjInfoP - OMCI object pointer.
*      ctxP - configuration context pointer.
*  RETURNS:
*      BcmRet.
*  NOTES:
*      None.
*****************************************************************************/
BcmRet mwLL_ethernetPmHdObj_get(
  OmciMwObjInfo *iObjInfoP,
  OmciGenUpdateContext *ctxP __attribute__((unused)))
{
    EthernetPmHistoryDataObject *objP =
      (EthernetPmHistoryDataObject*)iObjInfoP->objP;
    UINT16 dataLen = 0;
    BCM_OMCI_PM_ETHERNET_COUNTER *pData = NULL;
    BcmRet ret = BCMRET_SUCCESS_OBJECT_UNCHANGED;

    getPmObject(MDMOID_ETHERNET_PM_HISTORY_DATA, objP, &pData, &dataLen);

    if ((dataLen != 0) && (pData != NULL))
    {
        // Setup reply interval value.
        objP->intervalEndTime = pmapi_pm_getIntervalCounter();

        // Setup reply stats.
        objP->fcsErrors = pData->fcsErrors;
        objP->excessiveCollisionCounter = pData->excessiveCollisionCounter;
        objP->lateCollisionCounter = pData->lateCollisionCounter;
        objP->frameTooLongs = pData->frameTooLongs;
        objP->bufferOverflowsOnReceive = pData->bufferOverflowsOnReceive;
        objP->bufferOverflowsOnTransmit = pData->bufferOverflowsOnTransmit;
        objP->singleCollisionFrameCounter = pData->singleCollisionFrameCounter;
        objP->multipleCollisionsFrameCounter = pData->multipleCollisionsFrameCounter;
        objP->sqeCounter = pData->sqeCounter;
        objP->deferredTransmissionCounter = pData->deferredTransmissionCounter;
        objP->internalMacTransmitErrorCounter = pData->internalMacTransmitErrorCounter;
        objP->carrierSenseErrorCounter = pData->carrierSenseErrorCounter;
        objP->alignmentErrorCounter = pData->alignmentErrorCounter;
        objP->internalMacReceiveErrorCounter = pData->internalMacReceiveErrorCounter;

        ret = BCMRET_SUCCESS;
    }

    pmapi_freePmData(pData);

    omciMwLLTrace("oidMeId(%u,%u), ret=%d\n", OID(objP), MEID(objP), ret);

    return ret;
}

/*****************************************************************************
*  FUNCTION:  mwLL_ethernetPmHd2Obj_get
*  PURPOSE:   MWLL PM function.
*  PARAMETERS:
*      iObjInfoP - OMCI object pointer.
*      ctxP - configuration context pointer.
*  RETURNS:
*      BcmRet.
*  NOTES:
*      None.
*****************************************************************************/
BcmRet mwLL_ethernetPmHd2Obj_get(
  OmciMwObjInfo *iObjInfoP,
  OmciGenUpdateContext *ctxP __attribute__((unused)))
{
    EthernetPmHistoryData2Object *objP =
      (EthernetPmHistoryData2Object*)iObjInfoP->objP;
    UINT16 dataLen = 0;
    BCM_OMCI_PM_ETHERNET_2_COUNTER *pData = NULL;
    BcmRet ret = BCMRET_SUCCESS_OBJECT_UNCHANGED;

    getPmObject(MDMOID_ETHERNET_PM_HISTORY_DATA2, objP, &pData, &dataLen);

    if ((dataLen != 0) && (pData != NULL))
    {
        // Setup reply interval value.
        objP->intervalEndTime = pmapi_pm_getIntervalCounter();

        // Setup reply stats.
        objP->pppoeFilterFrameCounter = pData->pppoeFilterFrameCounter;

        ret = BCMRET_SUCCESS;
    }

    pmapi_freePmData(pData);

    omciMwLLTrace("oidMeId(%u,%u), ret=%d\n", OID(objP), MEID(objP), ret);

    return ret;
}

/*****************************************************************************
*  FUNCTION:  mwLL_ethernetPmHd3Obj_get
*  PURPOSE:   MWLL PM function.
*  PARAMETERS:
*      iObjInfoP - OMCI object pointer.
*      ctxP - configuration context pointer.
*  RETURNS:
*      BcmRet.
*  NOTES:
*      None.
*****************************************************************************/
BcmRet mwLL_ethernetPmHd3Obj_get(
  OmciMwObjInfo *iObjInfoP,
  OmciGenUpdateContext *ctxP __attribute__((unused)))
{
    EthernetPmHistoryData3Object *objP =
      (EthernetPmHistoryData3Object*)iObjInfoP->objP;
    UINT16 dataLen = 0;
    BCM_OMCI_PM_ETHERNET_3_COUNTER *pData = NULL;
    BcmRet ret = BCMRET_SUCCESS_OBJECT_UNCHANGED;

    getPmObject(MDMOID_ETHERNET_PM_HISTORY_DATA3, objP, &pData, &dataLen);

    if ((dataLen != 0) && (pData != NULL))
    {
        // Setup reply interval value.
        objP->intervalEndTime = pmapi_pm_getIntervalCounter();

        // Setup reply stats.
        objP->dropEvents = pData->dropEvents;
        objP->octets = pData->octets;
        objP->packets = pData->packets;
        objP->broadcastPackets = pData->broadcastPackets;
        objP->multicastPackets = pData->multicastPackets;
        objP->undersizePackets = pData->undersizePackets;
        objP->fragments = pData->fragments;
        objP->jabbers = pData->jabbers;
        objP->packets64Octets = pData->packets64Octets;
        objP->packets127Octets = pData->packets127Octets;
        objP->packets255Octets = pData->packets255Octets;
        objP->packets511Octets = pData->packets511Octets;
        objP->packets1023Octets = pData->packets1023Octets;
        objP->packets1518Octets = pData->packets1518Octets;
        ret = BCMRET_SUCCESS;
    }

    pmapi_freePmData(pData);

    omciMwLLTrace("oidMeId(%u,%u), ret=%d\n", OID(objP), MEID(objP), ret);

    return ret;
}

/*****************************************************************************
*  FUNCTION:  mwLL_upstreamEthernetFramePmHdObj_get
*  PURPOSE:   MWLL PM function.
*  PARAMETERS:
*      iObjInfoP - OMCI object pointer.
*      ctxP - configuration context pointer.
*  RETURNS:
*      BcmRet.
*  NOTES:
*      None.
*****************************************************************************/
BcmRet mwLL_upstreamEthernetFramePmHdObj_get(
  OmciMwObjInfo *iObjInfoP,
  OmciGenUpdateContext *ctxP __attribute__((unused)))
{
    UpstreamEthernetFramePmHistoryDataObject *objP =
      (UpstreamEthernetFramePmHistoryDataObject*)iObjInfoP->objP;
    UINT16 dataLen = 0;
    BCM_OMCI_PM_ETHERNET_UPDN_COUNTER *pData = NULL;
    BcmRet ret = BCMRET_SUCCESS_OBJECT_UNCHANGED;

    getPmObject(MDMOID_UPSTREAM_ETHERNET_FRAME_PM_HISTORY_DATA,
      objP, &pData, &dataLen);

    if ((dataLen != 0) && (pData != NULL))
    {
        // Setup reply interval value.
        objP->intervalEndTime = pmapi_pm_getIntervalCounter();

        // Setup reply stats.
        objP->dropEvents = pData->dropEvents;
        objP->octets = pData->octets;
        objP->packets = pData->packets;
        objP->broadcastPackets = pData->broadcastPackets;
        objP->multicastPackets = pData->multicastPackets;
        objP->crcErroredPackets = pData->crcErroredPackets;
        objP->undersizePackets = pData->undersizePackets;
        objP->oversizePackets = pData->oversizePackets;
        objP->packets64Octets = pData->packets64Octets;
        objP->packets127Octets = pData->packets127Octets;
        objP->packets255Octets = pData->packets255Octets;
        objP->packets511Octets = pData->packets511Octets;
        objP->packets1023Octets = pData->packets1023Octets;
        objP->packets1518Octets = pData->packets1518Octets;

        ret = BCMRET_SUCCESS;
    }

    pmapi_freePmData(pData);

    omciMwLLTrace("oidMeId(%u,%u), ret=%d\n", OID(objP), MEID(objP), ret);

    return ret;
}

/*****************************************************************************
*  FUNCTION:  mwLL_downstreamEthernetFramePmHdObj_get
*  PURPOSE:   MWLL PM function.
*  PARAMETERS:
*      iObjInfoP - OMCI object pointer.
*      ctxP - configuration context pointer.
*  RETURNS:
*      BcmRet.
*  NOTES:
*      None.
*****************************************************************************/
BcmRet mwLL_downstreamEthernetFramePmHdObj_get(
  OmciMwObjInfo *iObjInfoP,
  OmciGenUpdateContext *ctxP __attribute__((unused)))
{
    DownstreamEthernetFramePmHistoryDataObject *objP =
      (DownstreamEthernetFramePmHistoryDataObject*)iObjInfoP->objP;
    UINT16 dataLen = 0;
    BCM_OMCI_PM_ETHERNET_UPDN_COUNTER *pData = NULL;
    BcmRet ret = BCMRET_SUCCESS_OBJECT_UNCHANGED;

    getPmObject(MDMOID_DOWNSTREAM_ETHERNET_FRAME_PM_HISTORY_DATA,
      objP, &pData, &dataLen);

    if ((dataLen != 0) && (pData != NULL))
    {
        // Setup reply interval value.
        objP->intervalEndTime = pmapi_pm_getIntervalCounter();

        // Setup reply stats.
        objP->dropEvents = pData->dropEvents;
        objP->octets = pData->octets;
        objP->packets = pData->packets;
        objP->broadcastPackets = pData->broadcastPackets;
        objP->multicastPackets = pData->multicastPackets;
        objP->crcErroredPackets = pData->crcErroredPackets;
        objP->undersizePackets = pData->undersizePackets;
        objP->oversizePackets = pData->oversizePackets;
        objP->packets64Octets = pData->packets64Octets;
        objP->packets127Octets = pData->packets127Octets;
        objP->packets255Octets = pData->packets255Octets;
        objP->packets511Octets = pData->packets511Octets;
        objP->packets1023Octets = pData->packets1023Octets;
        objP->packets1518Octets = pData->packets1518Octets;

        ret = BCMRET_SUCCESS;
    }

    pmapi_freePmData(pData);

    omciMwLLTrace("oidMeId(%u,%u), ret=%d\n", OID(objP), MEID(objP), ret);

    return ret;
}

/*****************************************************************************
*  FUNCTION:  mwLL_ethernetFrameExtendedPMObj_get
*  PURPOSE:   MWLL PM function.
*  PARAMETERS:
*      iObjInfoP - OMCI object pointer.
*      ctxP - configuration context pointer.
*  RETURNS:
*      BcmRet.
*  NOTES:
*      None.
*****************************************************************************/
BcmRet mwLL_ethernetFrameExtendedPMObj_get(
  OmciMwObjInfo *iObjInfoP,
  OmciGenUpdateContext *ctxP __attribute__((unused)))
{
    EthernetFrameExtendedPMObject *objP =
      (EthernetFrameExtendedPMObject*)iObjInfoP->objP;
    BcmRet ret = BCMRET_SUCCESS_OBJECT_UNCHANGED;

    genericPmStlHandler(BCM_OMCI_PM_ETHERNET_UPDN_COUNTER,
      MDMOID_ETHERNET_FRAME_EXTENDED_PM, readExtPm, objP, &ret);

    omciMwLLTrace("oidMeId(%u,%u), ret=%d\n", OID(objP), MEID(objP), ret);

    return ret;
}

/*****************************************************************************
*  FUNCTION:  mwLL_ethernetFrameExtendedPM64BitObj_get
*  PURPOSE:   MWLL PM function.
*  PARAMETERS:
*      iObjInfoP - OMCI object pointer.
*      ctxP - configuration context pointer.
*  RETURNS:
*      BcmRet.
*  NOTES:
*      None.
*****************************************************************************/
BcmRet mwLL_ethernetFrameExtendedPM64BitObj_get(
  OmciMwObjInfo *iObjInfoP,
  OmciGenUpdateContext *ctxP __attribute__((unused)))
{
    EthernetFrameExtendedPM64BitObject *objP =
      (EthernetFrameExtendedPM64BitObject*)iObjInfoP->objP;
    BcmRet ret = BCMRET_SUCCESS_OBJECT_UNCHANGED;

    genericPmStlHandler(BCM_OMCI_PM_ETHERNET_UPDN_COUNTER64,
      MDMOID_ETHERNET_FRAME_EXTENDED_PM64_BIT, readExtPm64, objP, &ret);

    omciMwLLTrace("oidMeId(%u,%u), ret=%d\n", OID(objP), MEID(objP), ret);

    return ret;
}

/*****************************************************************************
*  FUNCTION:  mwLL_energyConsumptionPmHdObj_get
*  PURPOSE:   MWLL PM function.
*  PARAMETERS:
*      iObjInfoP - OMCI object pointer.
*      ctxP - configuration context pointer.
*  RETURNS:
*      BcmRet.
*  NOTES:
*      None.
*****************************************************************************/
BcmRet mwLL_energyConsumptionPmHdObj_get(OmciMwObjInfo *iObjInfoP,
  OmciGenUpdateContext *ctxP __attribute__((unused)))
{
    EnergyConsumptionPmHistoryDataObject *objP =
      (EnergyConsumptionPmHistoryDataObject*)iObjInfoP->objP;
    BcmRet ret = BCMRET_SUCCESS_OBJECT_UNCHANGED;

    genericPmStlHandler(BCM_OMCI_PM_ENERGY_COUNTER,
      MDMOID_ENERGY_CONSUMPTION_PM_HISTORY_DATA, readPmEnergyConsumption,
      objP, &ret);

    omciMwLLTrace("oidMeId(%u,%u), ret=%d\n", OID(objP), MEID(objP), ret);

    return ret;
}
