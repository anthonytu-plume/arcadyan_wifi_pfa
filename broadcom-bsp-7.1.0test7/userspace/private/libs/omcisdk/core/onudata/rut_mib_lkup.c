/***********************************************************************
 *
 *  Copyright (c) 2012 Broadcom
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
*      OMCI MIB look up functions.
*      Notes:
*      - A function in this file only looks up the OMCI MIB, it does not
*        derive the flow information or invoke any control layer APIs.
*      - A generic OMCI MIB traverse function for the given ME class or
*        instance may be implemented in this file, with optional callback
*        function. If the callback function is not MIB related, it should be
*        implemented in a separate file.
*      - Some functions in this file may have performance implications when
*        the number of ME instances are increased. Need to switch to
*        approaches with better performance in case the lookup latency
*        affects service provisioning.
*
*****************************************************************************/

/* ---- Include Files ----------------------------------------------------- */

#include "owsvc_api.h"
#include "rut_mib_lkup.h"
#include "me_handlers.h"


/* ---- Private Constants and Types --------------------------------------- */

typedef struct
{
    UINT32 slotId;
    UINT32 adminState;
} OmciCircuitPackScratchPad;

typedef struct
{
    UINT16 inputMeId;
    UINT32 curPort;
    UINT32 lastPort;
    UINT16 firstQMeIdCurPort;
    UBOOL8 finishCurPort;
    UBOOL8 foundPrioQ;
    UINT16 tmpQid;
    UINT16 foundQMeId;
    UINT16 outputQid;
} OmciPQScratchPad;

#ifdef VEIP_UNI_ENABLED
#define toCheckUniG(_oid) TRUE
#else /* VEIP_UNI_ENABLED */
#define toCheckUniG(_oid) \
  (((_oid) == MDMOID_VIRTUAL_ETHERNET_INTERFACE_POINT) ? FALSE : TRUE)
#endif /* VEIP_UNI_ENABLED */


/* ---- Macro API definitions --------------------------------------------- */


/* ---- Private Function Prototypes --------------------------------------- */

static UBOOL8 mcastGemIwtpCmpFunc(void *objP, void *ctxP);
static UBOOL8 circuitPackSlotCmpFunc(void *objP, void *ctxP);
static UBOOL8 priQCmpFunc(void *objP, void *ctxP);
static UBOOL8 getUniGRelatedUni(UINT32 uniGMeId, UINT16 uniOid, UINT32 *meIdP);


/* ---- Private Variables ------------------------------------------------- */


/* ---- Functions --------------------------------------------------------- */

/*****************************************************************************
*  FUNCTION:  rutMib_getMacBpTpOid
*  PURPOSE:   Get the termination point OID from the MAC bridge port TP type.
*  PARAMETERS:
*      tpType - TP type defined in MAC bridge port config data ME.
*  RETURNS:
*      TP oid.
*  NOTES:
*      None.
*****************************************************************************/
UINT16 rutMib_getMacBpTpOid(UINT8 tpType)
{
    UINT16 tpOid = 0;

    switch (tpType)
    {
        case OMCI_BP_TP_PPTP_ETH:
            tpOid = MDMOID_PPTP_ETHERNET_UNI;
            break;
        case OMCI_BP_TP_MAPPER_SERVICE:
            tpOid = MDMOID_MAPPER_SERVICE_PROFILE;
            break;
        case OMCI_BP_TP_IP_HOST:
            /* MDMOID_IP_HOST_CONFIG_DATA or MDMOID_IPV6_HOST_CONFIG_DATA. */
            tpOid = MDMOID_IP_HOST_CONFIG_DATA;
            break;
        case OMCI_BP_TP_GEM_INTERWORKING:
            tpOid = MDMOID_GEM_INTERWORKING_TP;
            break;
        case OMCI_BP_TP_MCAST_GEM_INTERWORKING:
            tpOid = MDMOID_MULTICAST_GEM_INTERWORKING_TP;
            break;
        case OMCI_BP_TP_VEIP:
            tpOid = MDMOID_VIRTUAL_ETHERNET_INTERFACE_POINT;
            break;
        case OMCI_BP_TP_PPTP_MOCA:
            tpOid = MDMOID_PPTP_MOCA_UNI;
            break;
        default:
            omciLog_error("Unsupported TP type %u", tpType);
            break;
    }

    return tpOid;
}

/*****************************************************************************
*  FUNCTION:  rutMib_getMapperTpOid
*  PURPOSE:   Get the termination point OID from the 802.1p mapper TP type.
*  PARAMETERS:
*      tpType - TP type defined in 802.1p mapper service profile ME.
*  RETURNS:
*      TP oid.
*  NOTES:
*      None.
*****************************************************************************/
UINT16 rutMib_getMapperTpOid(UINT8 tpType)
{
    UINT16 tpOid = 0;

    switch (tpType)
    {
        case OMCI_MS_TP_BRIDGE:
            tpOid = MDMOID_MAC_BRIDGE_SERVICE_PROFILE;
            break;
        case OMCI_MS_TP_PPTP_ETH:
            tpOid = MDMOID_PPTP_ETHERNET_UNI;
            break;
        case OMCI_MS_TP_IP_HOST:
            /* MDMOID_IP_HOST_CONFIG_DATA or MDMOID_IPV6_HOST_CONFIG_DATA. */
            tpOid = MDMOID_IP_HOST_CONFIG_DATA;
            break;
        case OMCI_MS_TP_PPTP_MOCA:
            tpOid = MDMOID_PPTP_MOCA_UNI;
            break;
        case OMCI_MS_TP_VEIP:
            tpOid = MDMOID_VIRTUAL_ETHERNET_INTERFACE_POINT;
            break;
        default:
            omciLog_error("Unsupported TP type %u", tpType);
            break;
    }

    return tpOid;
}

/*****************************************************************************
*  FUNCTION:  rutMib_getVlanTpOid
*  PURPOSE:   Get the termination point OID from the VLAN ME TP type.
*  PARAMETERS:
*      tpType - TP type defined in VLAN tagging operation data ME.
*  RETURNS:
*      TP oid.
*  NOTES:
*      None.
*****************************************************************************/
UINT16 rutMib_getVlanTpOid(UINT8 tpType)
{
    UINT16 tpOid = 0;

    switch (tpType)
    {
        case OMCI_VLAN_TP_IP_HOST:
            tpOid = MDMOID_IP_HOST_CONFIG_DATA;
            break;
        case OMCI_VLAN_TP_MAPPER_SERVICE:
            tpOid = MDMOID_MAPPER_SERVICE_PROFILE;
            break;
        case OMCI_VLAN_TP_MAC_BRIDGE_PORT:
            tpOid = MDMOID_MAC_BRIDGE_PORT_CONFIG_DATA;
            break;
        case OMCI_VLAN_TP_GEM_INTERWORKING:
            tpOid = MDMOID_GEM_INTERWORKING_TP;
            break;
        case OMCI_VLAN_TP_PPTP_MOCA:
            tpOid = MDMOID_PPTP_MOCA_UNI;
            break;
        case OMCI_VLAN_TP_PPTP_ETH:
        case OMCI_VLAN_TP_DEFAULT:
            tpOid = MDMOID_PPTP_ETHERNET_UNI;
            break;
        default:
            omciLog_error("Unsupported TP type %u", tpType);
            break;
    }

    return tpOid;
}

/*****************************************************************************
*  FUNCTION:  rutMib_getXVlanTpOid
*  PURPOSE:   Get the termination point OID from the Extended VLAN ME TP type.
*  PARAMETERS:
*      tpType - TP type defined in Extended VLAN ME.
*  RETURNS:
*      TP oid.
*  NOTES:
*      None.
*****************************************************************************/
UINT16 rutMib_getXVlanTpOid(UINT8 tpType)
{
    UINT16 tpOid = 0;

    switch (tpType)
    {
        case OMCI_XVLAN_TP_IP_HOST:
            tpOid = MDMOID_IP_HOST_CONFIG_DATA;
            break;
        case OMCI_XVLAN_TP_MAC_BRIDGE_PORT:
            tpOid = MDMOID_MAC_BRIDGE_PORT_CONFIG_DATA;
            break;
        case OMCI_XVLAN_TP_MAPPER_SERVICE:
            tpOid = MDMOID_MAPPER_SERVICE_PROFILE;
            break;
        case OMCI_XVLAN_TP_PPTP_ETH:
            tpOid = MDMOID_PPTP_ETHERNET_UNI;
            break;
        case OMCI_XVLAN_TP_GEM_INTERWORKING:
            tpOid = MDMOID_GEM_INTERWORKING_TP;
            break;
        case OMCI_XVLAN_TP_PPTP_MOCA:
            tpOid = MDMOID_PPTP_MOCA_UNI;
            break;
        case OMCI_XVLAN_TP_VEIP:
            tpOid = MDMOID_VIRTUAL_ETHERNET_INTERFACE_POINT;
            break;
        default:
            omciLog_error("Unsupported TP type %u", tpType);
            break;
    }

    return tpOid;
}

/*****************************************************************************
*  FUNCTION:  mcastGemIwtpCmpFunc
*  PURPOSE:   Check whether the GEM IWTP object match with the given GEM CTP.
*  PARAMETERS:
*      objP - pointer to the object.
*      ctxP - pointer to the input data.
*  RETURNS:
*      TRUE on match, FALSE otherwise.
*  NOTES:
*      None.
*****************************************************************************/
static UBOOL8 mcastGemIwtpCmpFunc(void *objP, void *ctxP)
{
    MulticastGemInterworkingTpObject *entryP =
      (MulticastGemInterworkingTpObject*)objP;
    OmciGenObject *dataP = (OmciGenObject*)ctxP;
    UBOOL8 found = FALSE;

    found = (entryP->gemPortNetCtpConnPtr == MEID(dataP));
    return found;
}

/*****************************************************************************
*  FUNCTION:  rutMib_isGemPortMulticast
*  PURPOSE:   Check whether the GEM port is a multicast GEM.
*  PARAMETERS:
*      gemMeId - GEM port ME instance.
*  RETURNS:
*      TRUE if the given GEM port is connected to MulticastGemInterworkingTp.
*  NOTES:
*      None.
*****************************************************************************/
UBOOL8 rutMib_isGemPortMulticast(UINT32 gemMeId)
{
    UBOOL8 found = FALSE;
    OmciGenObject genData = {0};

    genData._oid = gemMeId;
    genData.managedEntityId = gemMeId;
    found = mibWrapper_getObjByTravComp(MDMOID_MULTICAST_GEM_INTERWORKING_TP,
      mcastGemIwtpCmpFunc, (void*)&genData, NULL, NULL);

    return found;
}

/*****************************************************************************
*  FUNCTION:  rutMib_getUniMeIdFromMsciMeId
*  PURPOSE:   Get object id and ME id of the related UNI object from
*             the given MulticastSubscriberConfigInfoObject ME id.
*  PARAMETERS:
*      msciMeId - ME id of MulticastSubscriberConfigInfoObject.
*      meType - meType of MulticastSubscriberConfigInfoObject.
*      uniOidP - pointer to the returned UNI oid.
*      uniMeIdP - pointer to the returned ME id.
*  RETURNS:
*      CmsRet.
*  NOTES:
*      None.
*****************************************************************************/
CmsRet rutMib_getUniMeIdFromMsciMeId(UINT32 msciMeId, UINT32 meType,
  UINT32 *uniOidP, UINT32 *uniMeIdP)
{
    UBOOL8 found = FALSE;
    UINT16 oid;
    CmsRet ret = CMSRET_OBJECT_NOT_FOUND;

    if (meType == OMCI_MCAST_METYPE_MAC_BPCD)
    {
        MacBridgePortConfigDataObject *bpcdObjP = NULL;

        found = mibWrapper_getObjByOidMeId(MDMOID_MAC_BRIDGE_PORT_CONFIG_DATA,
          msciMeId, (void**)&bpcdObjP, NULL);
        if (found == TRUE)
        {
            oid = rutMib_getMacBpTpOid(bpcdObjP->tpType);
            if (isMcastSupportedOnUniType(oid) == TRUE)
            {
                *uniOidP = oid;
                *uniMeIdP = bpcdObjP->tpPointer;
                ret = CMSRET_SUCCESS;
            }
            mibWrapper_checkAndFreeObj(bpcdObjP);
        }
    }
    else if (meType == OMCI_MCAST_METYPE_MAPPER_SVC)
    {
        MapperServiceProfileObject *mapper = NULL;

        found = mibWrapper_getObjByOidMeId(MDMOID_MAPPER_SERVICE_PROFILE,
          msciMeId, (void**)&mapper, NULL);
        if (found == TRUE)
        {
            oid = rutMib_getMapperTpOid(mapper->tpType);
            if (isMcastSupportedOnUniType(oid) == TRUE)
            {
                *uniOidP = oid;
                *uniMeIdP = mapper->tpPointer;
                ret = CMSRET_SUCCESS;
            }
            mibWrapper_checkAndFreeObj(mapper);
        }
    }

    /* Check if the UNI port exists. */
    if (found)
    {
        ret = (rutMib_isObjectExisted(*uniOidP, *uniMeIdP) == TRUE) ?
          CMSRET_SUCCESS : CMSRET_OBJECT_NOT_FOUND;
    }

    omciLog_debug("msciMeId=%u, meType=%u, uniOid=%u, uniMeId=%u, ret=%d",
      msciMeId, meType, *uniOidP, *uniMeIdP, ret);

    return ret;
}

/*****************************************************************************
*  FUNCTION:  priQCmpFunc
*  PURPOSE:   Check and compare the PQ object.
*  PARAMETERS:
*      objP - pointer to the object.
*      ctxP - pointer to the input data.
*  RETURNS:
*      TRUE on found or give up, FALSE otherwise.
*  NOTES:
*      None.
*****************************************************************************/
static UBOOL8 priQCmpFunc(void *objP, void *ctxP)
{
    PriorityQueueObject *pqObjP = (PriorityQueueObject*)objP;
    OmciPQScratchPad *dataP = (OmciPQScratchPad*)ctxP;

    /* Find out the first Q Meid for curr port. */
    dataP->curPort = pqObjP->relatedPort;
    if ((dataP->curPort & 0xFFFF0000) == (dataP->lastPort & 0xFFFF0000))
    {
        dataP->finishCurPort = FALSE;
        if (MEID(pqObjP) < dataP->firstQMeIdCurPort)
        {
            dataP->firstQMeIdCurPort = MEID(pqObjP);
        }
    }
    else
    {
        /* Iterate on a new port, means last port is finished. */
        if (dataP->lastPort != 0 && dataP->foundPrioQ)
        {
            dataP->finishCurPort = TRUE;
            dataP->tmpQid = dataP->foundQMeId - dataP->firstQMeIdCurPort;
        }
        dataP->lastPort = dataP->curPort;
        dataP->firstQMeIdCurPort = MEID(pqObjP);
    }

    if (dataP->foundPrioQ != TRUE)
    {
        dataP->foundPrioQ = (MEID(pqObjP) == dataP->inputMeId);

        if (dataP->foundPrioQ)
        {
            dataP->foundQMeId = MEID(pqObjP);
        }
    }

    if (dataP->foundPrioQ == TRUE)
    {
        if (!dataP->finishCurPort)
        {
            dataP->tmpQid = dataP->foundQMeId - dataP->firstQMeIdCurPort;
        }
        dataP->outputQid = dataP->tmpQid;
    }

    return (dataP->foundPrioQ || dataP->finishCurPort);
}

/*****************************************************************************
*  FUNCTION:  rutMib_getQidFromPriorityQueue
*  PURPOSE:   Look up both PQ ID and PQ information for better efficiency.
*             Get queue index from a given OMCI ME instance.
*  PARAMETERS:
*      prioQMeId - PQ ME id.
*      pQIdP - pointer to the returned queue index.
*      pqObjPP - pointer to the returned priority queue object.
*  RETURNS:
*      CmsRet.
*  NOTES:
*      None.
*****************************************************************************/
CmsRet rutMib_getQidFromPriorityQueue(UINT16 prioQMeId, UINT16 *pQIdP,
  PriorityQueueObject **pqObjPP)
{
    UBOOL8 found = FALSE;
    OmciPQScratchPad pad = {0};
    PriorityQueueObject *pqObjP = NULL;
    UBOOL8 freeObj = TRUE;
    CmsRet ret = CMSRET_OBJECT_NOT_FOUND;

    /* When pqObjPP is NULL, caller just needs the pQId. */
    retOnCondLogErrMsgRc((pQIdP == NULL), "pQIdP is NULL",
      CMSRET_INVALID_ARGUMENTS);

    *pQIdP = OMCI_QID_NOT_EXIST;

#ifdef SUPPORT_QOS_CAR
    UINT32 tmOption = omciCfg_getOmciTmOption();

    if (tmOption == OMCI_TRAFFIC_MANAGEMENT_RATE)
    {
        *pQIdP = 0;
        ret = CMSRET_SUCCESS;
        return ret;
    }
#endif /* SUPPORT_QOS_CAR */

    pad.inputMeId = prioQMeId;
    pad.outputQid = OMCI_QID_NOT_EXIST;
    pad.foundPrioQ = FALSE;
    pad.firstQMeIdCurPort = 0xFFFF;

    found = mibWrapper_getObjByTravComp(MDMOID_PRIORITY_QUEUE,
      priQCmpFunc, (void*)&pad, (void**)&pqObjP, NULL);

    /*
     * priQCmpFunc() may give up traversal and return early.
     * Use pad.outputQid to check.
     */
    if ((found == TRUE) && (pad.outputQid != OMCI_QID_NOT_EXIST))
    {
        ret = CMSRET_SUCCESS;
        *pQIdP = pad.outputQid;
        if (pqObjPP != NULL)
        {
            *pqObjPP = pqObjP;
            freeObj = FALSE;
        }
    }

    if (freeObj == TRUE)
    {
        mibWrapper_checkAndFreeObj(pqObjP);
    }

    omciLog_debug("Pad info: (inputMeId=%u, curPort=0x%x, lastPort=0x%x,\n"
      "firstQMeIdCurPort=%u, finishCurPort=%u, foundPrioQ=%u, "
      "tmpQid=%u, foundQMeId=%u, outputQid=%u), found=%u",
      pad.inputMeId, pad.curPort, pad.lastPort,
      pad.firstQMeIdCurPort, pad.finishCurPort, pad.foundPrioQ,
      pad.tmpQid, pad.foundQMeId, pad.outputQid, found);

    return ret;
}

/*****************************************************************************
*  FUNCTION:  circuitPackSlotCmpFunc
*  PURPOSE:   Check whether the circuit pack object match with the given slot id.
*  PARAMETERS:
*      objP - pointer to the object.
*      ctxP - pointer to the input data.
*  RETURNS:
*      TRUE on match, FALSE otherwise.
*  NOTES:
*      None.
*****************************************************************************/
static UBOOL8 circuitPackSlotCmpFunc(void *objP, void *ctxP)
{
    CircuitPackObject *entryP = (CircuitPackObject*)objP;
    OmciCircuitPackScratchPad *dataP = (OmciCircuitPackScratchPad*)ctxP;
    UBOOL8 found = FALSE;

    if (GetCircuitPackSlotId(MEID(entryP)) == dataP->slotId)
    {
        found = TRUE;
    }

    return found;
}

/*****************************************************************************
*  FUNCTION:  rutMib_getCircuitPackAdminState
*  PURPOSE:   Check the admin state of the specified circuit pack slot id.
*  PARAMETERS:
*      slotId - circuit pack slot id.
*  RETURNS:
*      Admin state.
*  NOTES:
*      None.
*****************************************************************************/
UINT32 rutMib_getCircuitPackAdminState(UINT8 slotId)
{
    UINT32 lock = ME_ADMIN_STATE_UNLOCKED;
    UBOOL8 found = FALSE;
    OmciCircuitPackScratchPad pad = {0};

    pad.slotId = slotId;
    found = mibWrapper_getObjByTravComp(MDMOID_CIRCUIT_PACK,
      circuitPackSlotCmpFunc, (void*)&pad, NULL, NULL);

    if (found == TRUE)
    {
        lock = pad.adminState;
    }

    return lock;
}

/*****************************************************************************
*  FUNCTION:  getUniGRelatedUni
*  PURPOSE:   Find related PPTP UNI object of the specified UNI-G.
*  PARAMETERS:
*      uniGMeId - UNI-G ME id.
*      uniOid - object id.
*      meIdP - pointer to meId.
*  RETURNS:
*      UBOOL8.
*  NOTES:
*      None.
*****************************************************************************/
static UBOOL8 getUniGRelatedUni(UINT32 uniGMeId, UINT16 uniOid, UINT32 *meIdP)
{
    UBOOL8 found = FALSE;

    found = rutMib_getObjByOidMeId(uniOid, uniGMeId, NULL);
    if (found == TRUE)
    {
        *meIdP = uniGMeId;
    }

    return found;
}

/*****************************************************************************
*  FUNCTION:  rutMib_getUniGRelatedUni
*  PURPOSE:   Find related PPTP UNI object of the specified UNI-G.
*  PARAMETERS:
*      uniGMeId - UNI-G ME id.
*      oidP - pointer to object id.
*      meIdP - pointer to meId.
*  RETURNS:
*      TRUE if the UNI is found, FALSE otherwise.
*  NOTES:
*      UNI-G is for PPTP UNI, VEIP not included by default.
*****************************************************************************/
UBOOL8 rutMib_getUniGRelatedUni(UINT32 uniGMeId, UINT16 *oidP, UINT32 *meIdP)
{
    UBOOL8 found = FALSE;

    found = getUniGRelatedUni(uniGMeId, MDMOID_PPTP_ETHERNET_UNI, meIdP);
    if (found == TRUE)
    {
        *oidP = MDMOID_PPTP_ETHERNET_UNI;
        return found;
    }

#ifdef VEIP_UNI_ENABLED
    found = getUniGRelatedUni(uniGMeId,
      MDMOID_VIRTUAL_ETHERNET_INTERFACE_POINT, meIdP);
    if (found == TRUE)
    {
        *oidP = MDMOID_VIRTUAL_ETHERNET_INTERFACE_POINT;
        return found;
    }
#endif /* VEIP_UNI_ENABLED */

#ifdef DMP_X_ITU_ORG_VOICE_1
    found = getUniGRelatedUni(uniGMeId, MDMOID_PPTP_POTS_UNI, meIdP);
    if (found == TRUE)
    {
        *oidP = MDMOID_PPTP_POTS_UNI;
    }
#endif

    return found;
}

/*****************************************************************************
*  FUNCTION:  rutMib_getRelatedAdminState
*  PURPOSE:   Get the admin state of the specified ME instance.
*  PARAMETERS:
*      oid - object id.
*      meId - OMCI ME id.
*  RETURNS:
*      Admin state.
*  NOTES:
*      None.
*****************************************************************************/
UINT32 rutMib_getRelatedAdminState(UINT16 oid, UINT32 meId)
{
    UINT32 lock = ME_ADMIN_STATE_UNLOCKED;

    lock = rutMib_getAttrValueInt(MDMOID_ONU_G, 0, "adminState");
    if (lock != ME_ADMIN_STATE_UNLOCKED)
    {
        return lock;
    }

    if ((oid == MDMOID_PPTP_ETHERNET_UNI) ||
      (oid == MDMOID_VIRTUAL_ETHERNET_INTERFACE_POINT) ||
      (oid == MDMOID_PPTP_POTS_UNI))
    {
        lock = rutMib_getCircuitPackAdminState(GetUniMeSlotId(meId));
        if (lock != ME_ADMIN_STATE_UNLOCKED)
        {
           return lock;
        }

        if (toCheckUniG(oid) == TRUE)
        {
            lock = rutMib_getAttrValueInt(MDMOID_UNI_G, meId,
              "adminState");
        }

        if (lock != ME_ADMIN_STATE_UNLOCKED)
        {
           return lock;
        }

        lock = rutMib_getAttrValueInt(oid, meId, "adminState");
        if (lock != ME_ADMIN_STATE_UNLOCKED)
        {
            return lock;
        }
    }

    /*
     * The oid check for GEM_IW_TP and M_GEM_IW_TP may not be necessary.
     * It is because the G.988 doesn't define the adminState
     * parameters for these two MEs.
     */
    else if (oid == MDMOID_GEM_INTERWORKING_TP)
    {
       lock = rutMib_getCircuitPackAdminState(
         GetCircuitPackSlotId(OMCI_CARD_HOLDER_GPON_MEID));
       if (lock != ME_ADMIN_STATE_UNLOCKED)
       {
          return lock;
       }

    }
    else if (oid == MDMOID_MULTICAST_GEM_INTERWORKING_TP)
    {
       lock = rutMib_getCircuitPackAdminState(
         GetCircuitPackSlotId(OMCI_CARD_HOLDER_GPON_MEID));
       if (lock != ME_ADMIN_STATE_UNLOCKED)
       {
          return lock;
       }
    }
    else if (oid == MDMOID_ANI_G)
    {
       lock = rutMib_getCircuitPackAdminState(
         GetCircuitPackSlotId(OMCI_CARD_HOLDER_GPON_MEID));
       if (lock != ME_ADMIN_STATE_UNLOCKED)
       {
          return lock;
       }
    }

    return lock;
}

/*****************************************************************************
*  FUNCTION:  FormString
*  PURPOSE:   Find Large string object's total string length.
*  PARAMETERS:
*      largeStrObjPtr - pointer to large string object.
*      outputStr - output buffer for the concatenated string, or NULL for a
*        length-only dry run (no copy performed).
*      outputStrSize - capacity of outputStr in bytes; used to bound strcat
*        and prevent overflow. Ignored when outputStr is NULL.
*  RETURNS:
*      Total string length.
*  NOTES:
*      None.
*****************************************************************************/
static int FormString(LargeStringObject *largeStrObjPtr, char *outputStr,
  int outputStrSize)
{
    int totalStrLen = 0;
    char **strPtrArrayPtr = &largeStrObjPtr->part1;
    int strPartCount = largeStrObjPtr->numberOfParts;
    char *tempCharPtr = NULL;

    /* Loop until all parts are processed. */
    while (strPartCount > 0)
    {
        /* Setup part's string pointer. */
        tempCharPtr = *strPtrArrayPtr++;

        /* Test for valid string. */
        if ((tempCharPtr != NULL) && (isascii(tempCharPtr[0]) != 0))
        {
            /* Find & add part's string length. */
            totalStrLen += strlen(tempCharPtr);

            /* Test for valid output character array. */
            if (outputStr != NULL)
            {
                /* Add part's string to output character array (bounded). */
                if (totalStrLen >= outputStrSize)
                {
                    /* Done due to insufficient output buffer space. */
                    break;
                }
                strcat(outputStr, tempCharPtr);
            }
        }
        else
        {
            /* Done due to invalid pointer or characters. */
            break;
        }

        /* Dec object's string path count. */
        strPartCount--;
    }

    /* Return total string length. */
    return totalStrLen;
}

/*****************************************************************************
*  FUNCTION:  FormStringFromObject
*  PURPOSE:   Convert large string object content to a string.
*  PARAMETERS:
*      largeStrObjPtr - pointer to large string object.
*  RETURNS:
*      A string.
*  NOTES:
*      None.
*****************************************************************************/
static char* FormStringFromObject(LargeStringObject *largeStrObjPtr)
{
    char *strPtr = NULL;
    int totalStrLen;

    /* Test for valid part. */
    if ((largeStrObjPtr->numberOfParts > 0) &&
      (largeStrObjPtr->numberOfParts < MAX_LARGE_STRING_PARTS))
    {
        /* Find Large String object's total string length. */
        totalStrLen = FormString(largeStrObjPtr, NULL, 0);

        /* Test for valid string length. */
        if (totalStrLen > 0)
        {
            /*
             * Allocate output buffer for the concatenated string.
             * Per G.988 9.12.5, a Large String ME has at most 15 parts
             * of 25 bytes each, so totalStrLen <= 375.  The minimum
             * allocation is totalStrLen + 1 (one null terminator appended
             * by strcat). The 10 byte here is just a conservative margin.
             */
            strPtr = (char*)omciMem_alloc(totalStrLen + 10);

            /* Test for valid output character array. */
            if (strPtr != NULL)
            {
                /*
                 * Copy Large String object's string parts into output buffer.
                 * outputStrSize matches the actual allocation so the bounds
                 * check inside FormString reflects the true buffer capacity.
                 */
                FormString(largeStrObjPtr, strPtr, totalStrLen + 10);
            }
        }
    }

    /* Return valid output character array on success, NULL on failure. */
    return strPtr;
}

/*****************************************************************************
*  FUNCTION:  rutMib_getLargeString
*  PURPOSE:   Get large string in string format.
*  PARAMETERS:
*      meId - large string ME id.
*  RETURNS:
*      Large string in string format.
*  NOTES:
*      Caller must free the returned string.
*****************************************************************************/
char* rutMib_getLargeString(UINT32 meId)
{
    LargeStringObject *largeStringObjPtr = NULL;
    char *resultCharPtr = NULL;

    if (mibWrapper_getObjByOidMeId(MDMOID_LARGE_STRING, meId,
      (void**)&largeStringObjPtr, NULL) == TRUE)
    {
        /* Attempt to form string from requested MDMOID_LARGE_STRING object. */
        resultCharPtr = FormStringFromObject(largeStringObjPtr);
        mibWrapper_checkAndFreeObj(largeStringObjPtr);
    }

    /* Return specified string on success, NULL on failure. */
    return resultCharPtr;
}

/*****************************************************************************
*  FUNCTION:  rutMib_getAttrValueInt
*  PURPOSE:   Get value of the given attribute, identified by oidMe, meInst,
*             and attrNameP.
*  PARAMETERS:
*      oidMe - object id for the ME.
*      meInst - OMCI ME id.
*      attrNameP - attribute name.
*  RETURNS:
*      Attribute value.
*  NOTES:
*      None.
*****************************************************************************/
UINT32 rutMib_getAttrValueInt(UINT16 oidMe, UINT32 meInst, char *attrNameP)
{
    UINT32 val = 0;
    CmsRet ret = CMSRET_SUCCESS;

    if ((ret = mibWrapper_getAttrValueInt(oidMe, meInst, attrNameP, &val))
      != CMSRET_SUCCESS)
    {
        omciLog_error("oidMeId(%u,%u), attrNameP=%s failed, ret=%d",
          oidMe, meInst, attrNameP, ret);
    }

    return val;
}

