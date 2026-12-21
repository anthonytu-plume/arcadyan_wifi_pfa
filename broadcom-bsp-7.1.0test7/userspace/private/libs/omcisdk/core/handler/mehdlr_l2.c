/***********************************************************************
 *
 *  Copyright (c) 2017 Broadcom
 *  All Rights Reserved
 *
<:label-BRCM:2017:proprietary:omcid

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
*      CRUD handlers for Layer2 related OMCI MEs.
*
*****************************************************************************/

/* ---- Include Files ----------------------------------------------------- */

#include "owsvc_api.h"
#include "me_handlers.h"
#include "omci_pm_api.h"
#include "omci_crud_api.h"


/* ---- Private Constants and Types --------------------------------------- */


/* ---- Macro API definitions --------------------------------------------- */

#define isSimpleVlanObjUpdated(_n, _c) \
  (((_n)->usVlanTagOperMode != (_c)->usVlanTagOperMode) || \
  ((_n)->usVlanTagTciValue != (_c)->usVlanTagTciValue) || \
  ((_n)->dsVlanTagOperMode != (_c)->dsVlanTagOperMode) || \
  ((_n)->assocType != (_c)->assocType) || \
  ((_n)->assocMePtr != (_c)->assocMePtr))

#define isExtVlanObjUpdated(_n, _c) \
  (((_n)->assocType != (_c)->assocType) || \
  ((_n)->inputTpid != (_c)->inputTpid) || \
  ((_n)->outputTpid != (_c)->outputTpid) || \
  ((_n)->downstreamMode != (_c)->downstreamMode) || \
  ((_n)->assocMePtr != (_c)->assocMePtr) || \
  (isHexStrParamEqual((_n)->dscpToPBitMapping, \
  (_c)->dscpToPBitMapping) != TRUE) || \
  (isHexStrParamEqual((_n)->rxFrameVlanTagOperTable, \
  (_c)->rxFrameVlanTagOperTable) != TRUE))

#define isMapperObjUpdated(_n, _c) \
  (((_n)->tpPointer != (_c)->tpPointer) || \
  ((_n)->iwTpPtrPri0 != (_c)->iwTpPtrPri0) || \
  ((_n)->iwTpPtrPri1 != (_c)->iwTpPtrPri1) || \
  ((_n)->iwTpPtrPri2 != (_c)->iwTpPtrPri2) || \
  ((_n)->iwTpPtrPri3 != (_c)->iwTpPtrPri3) || \
  ((_n)->iwTpPtrPri4 != (_c)->iwTpPtrPri4) || \
  ((_n)->iwTpPtrPri5 != (_c)->iwTpPtrPri5) || \
  ((_n)->iwTpPtrPri6 != (_c)->iwTpPtrPri6) || \
  ((_n)->iwTpPtrPri7 != (_c)->iwTpPtrPri7) || \
  ((_n)->unmarkedFrameOption != (_c)->unmarkedFrameOption) || \
  ((_n)->defaultPBitMarking != (_c)->defaultPBitMarking) || \
  ((_n)->tpType != (_c)->tpType) || \
  (isHexStrParamEqual((_n)->dscpToPBitMapping, \
  (_c)->dscpToPBitMapping) != TRUE))


/* ---- Private Function Prototypes --------------------------------------- */


/* ---- Private Variables ------------------------------------------------- */


/* ---- Functions --------------------------------------------------------- */

#if (defined(DMP_X_BROADCOM_COM_GPONRG_OMCI_FULL_1) && \
  defined(OMCIWA_AUTO_CREATE_MBPCDME))

static void createMissedMbpcdObjOnVeip(MacBridgeServiceProfileObject *mbspObjP)
{
    MacBridgePortConfigDataObject *mbpcdObjP = NULL;
    UINT16 oid = MDMOID_MAC_BRIDGE_PORT_CONFIG_DATA;
    UINT16 uniOid;
    UINT16 uniMeId;
    CmsRet ret = CMSRET_SUCCESS;

    ret = mibUtil_getVirtIntfMeId(&uniOid, &uniMeId);
    if (ret != CMSRET_SUCCESS)
    {
        omciLog_error("getVirtIntfMeId() failed, meId=%u, ret=%d",
          MEID(mbspObjP), ret);
        goto out1;
    }

    ret = (CmsRet)omciObj_initObj(oid, (void**)&mbpcdObjP);
    gotoOutOnErrMeKey("MacBridgePortConfigDataObj", oid, uniMeId, ret, out1);

    /* Set MEID and attribute values. */
    setObjMeId(mbpcdObjP, uniMeId);

    mbpcdObjP->bridgeId = MEID(mbspObjP);
    mbpcdObjP->portNum = 0xFF;
    mbpcdObjP->tpType = (uniOid == MDMOID_VIRTUAL_ETHERNET_INTERFACE_POINT) ?
      OMCI_BP_TP_VEIP : OMCI_BP_TP_PPTP_ETH;
    mbpcdObjP->tpPointer = uniMeId;

    /* Add object to the OMCI MIB. */
    ret = mibWrapper_addObjCb(oid, (void*)mbpcdObjP);
    mibWrapper_checkAndFreeObj(mbpcdObjP);

out1:
    omciLog_debug("meId=%u, ret=%d", MEID(mbspObjP), ret);
}

static void deleteMissedMbpcdObjOnVeip(MacBridgeServiceProfileObject *mbspObjP)
{
    UINT16 uniOid;
    UINT16 uniMeId;
    MacBridgePortConfigDataObject *mbpcdObjP = NULL;
    UBOOL8 found = FALSE;
    CmsRet ret = CMSRET_SUCCESS;

    ret = mibUtil_getVirtIntfMeId(&uniOid, &uniMeId);
    if (ret != CMSRET_SUCCESS)
    {
        omciLog_error("getVirtIntfMeId() failed, meId=%u, ret=%d",
          MEID(mbspObjP), ret);
        goto out1;
    }

    found = mibWrapper_getObjByOidMeId(MDMOID_MAC_BRIDGE_PORT_CONFIG_DATA,
      uniMeId, (void**)&mbpcdObjP, NULL);
    if (found == TRUE)
    {
        mibWrapper_deleteObjByOidMeId(MDMOID_MAC_BRIDGE_PORT_CONFIG_DATA,
          uniMeId);
        mibWrapper_checkAndFreeObj(mbpcdObjP);
    }
out1:
    omciLog_debug("meId=%u, ret=%d", MEID(mbspObjP), ret);
}

#endif /* DMP_X_BROADCOM_COM_GPONRG_OMCI_FULL_1 && OMCIWA_AUTO_CREATE_MBPCDME */

CmsRet mapperServiceProfileObject_create(
  MapperServiceProfileObject *objP)
{
    OmciMwObjInfo iObjInfo = {0};
    UINT16 iwtpMeId = INVALID_MEID;
    UINT16 tpType = 0;
    UINT16 tpOid = 0;
    UINT32 i;
    CmsRet ret = CMSRET_SUCCESS;

    /*
     * Clause 9.3.10: If the optional TP type attribute is not supported,
     * ..., the TP pointer may also point to a PPTP Ethernet UNI.
     */
    tpType = ((objP->tpType == 0) && isValidMeId(objP->tpPointer)) ?
      OMCI_MS_TP_PPTP_ETH : objP->tpType;

    tpOid = rutMib_getMapperTpOid(tpType);
    if (!((isSupportedUniType(tpOid) == TRUE && isValidMeId(objP->tpPointer)) ||
      (!isValidMeId(objP->tpPointer) && objP->tpType == 0)))
    {
        ret = CMSRET_INVALID_PARAM_VALUE;
        omciLog_error("Unsupported tpType=%u, tpPointer=%u",
          objP->tpType, objP->tpPointer);
        goto out1;
    }

    /* Step: Actions. */
    initIObjInfo(iObjInfo, objP, NULL, NULL, NULL);
    ret = (CmsRet)mwLL_mapperServiceProfileObj_create(&iObjInfo, NULL);
    gotoOutOnErrMeKey("mwLL failed", OID(objP), MEID(objP), ret, out1);

    /* Step: Data model update after actions. */

    omciDm_addLinkerMeEntry(OID(objP), MEID(objP), OMCI_LINKED_ME_NUM_4);

    if ((isSupportedUniType(tpOid) == TRUE) && (isValidMeId(objP->tpPointer)))
    {
        /* Set the UNI configState when the ME instance is updated. */
        omciDm_setUniEntryNewOmciConfigState(tpOid, objP->tpPointer, TRUE);

        /* Add mapper as linked ME for UNI. */
        omciDm_addLinkedMe(tpOid, objP->tpPointer,
          OID(objP), MEID(objP));
    }
    else
    {
        omciLog_debug("Bridging mapping");
    }

    /* Add mapper as linked ME for GEM IWTP. */
    for (i = OMCI_FILTER_PRIO_MIN; i <= OMCI_FILTER_PRIO_MAX; i++)
    {
        if ((iwtpMeId = mibUtil_getMapperIwtpEntry(objP, i))
          != INVALID_MEID)
        {
            omciDm_addLinkedMe(MDMOID_GEM_INTERWORKING_TP, iwtpMeId,
              OID(objP), MEID(objP));
        }
    }

    /* Refer to notes in rutGpon_checkObjActionInModelPath(). */
    rutGpon_checkObjActionInModelPath(OID(objP),
      MEID(objP), OMCI_ACTION_EDIT);

out1:
    /* Step: Log/Trace. */
    omciMibMeTrace(objP, ret);
    omciLogMeIdOnErr(MEID(objP), ret);

    return ret;
}

CmsRet mapperServiceProfileObject_set(
  MapperServiceProfileObject *newObjP,
  MapperServiceProfileObject *currObjP)
{
    OmciObjKey linkerObjKey = {0};
    OmciObjKey bridgeObjKey = {0};
    UINT16 iwtpMeId = INVALID_MEID;
    UINT32 i;
    CmsRet ret = CMSRET_SUCCESS;

    /* Step: Data model update before actions. */

    if (isMapperObjUpdated(newObjP, currObjP) != TRUE)
    {
        omciLog_debug("Obj attributes not updated");
        goto out1;
    }

    if (newObjP->tpType == OMCI_MS_TP_BRIDGE)
    {
        linkerObjKey.oid = OID(newObjP);
        linkerObjKey.meId = MEID(newObjP);
        bridgeObjKey.oid = MDMOID_MAC_BRIDGE_SERVICE_PROFILE;
        if (mibUtil_findLinkedMe(&linkerObjKey, &bridgeObjKey)
          == CMSRET_SUCCESS)
        {
            omciDm_setBrgEntryConfigState(
              MDMOID_MAC_BRIDGE_SERVICE_PROFILE,
              bridgeObjKey.meId, TRUE);
        }
    }
    else if (newObjP->tpType == OMCI_MS_TP_PPTP_ETH)
    {
        /* Set the UNI configState when the ME instance is updated. */
        omciDm_setUniEntryNewOmciConfigState(MDMOID_PPTP_ETHERNET_UNI,
         newObjP->tpPointer, TRUE);
    }

    /*
     * Update mapper as linked ME for GEM IWTP. Must first check all
     * iwTpPtrPri values in currObjP then newObjP.
     */
    for (i = OMCI_FILTER_PRIO_MIN; i <= OMCI_FILTER_PRIO_MAX; i++)
    {
        if ((iwtpMeId = mibUtil_getMapperIwtpEntry(currObjP, i))
          != INVALID_MEID)
        {
            omciDm_removeLinkedMe(MDMOID_GEM_INTERWORKING_TP, iwtpMeId,
              OID(currObjP), MEID(currObjP));
        }
    }

    for (i = OMCI_FILTER_PRIO_MIN; i <= OMCI_FILTER_PRIO_MAX; i++)
    {
        if ((iwtpMeId = mibUtil_getMapperIwtpEntry(newObjP, i))
          != INVALID_MEID)
        {
            omciDm_addLinkedMe(MDMOID_GEM_INTERWORKING_TP, iwtpMeId,
              OID(newObjP), MEID(newObjP));
        }
    }

#ifdef OMCIWA_IGNORE_MAPPERME_SET_IWTPPTR_NULL
    {
        /*
         * Setting interworkTPPointer in 802.1p mapper to 0xffff (null) may
         * break the model path before rutGpon_checkObjActionInModelPath()
         * is invoked. Ignore the setting.
         */

        UINT32 i;
        UINT16 newIwtpMeId, oldIwtpMeId;

        for (i = OMCI_FILTER_PRIO_MIN; i <= OMCI_FILTER_PRIO_MAX; i++)
        {
            newIwtpMeId = mibUtil_getMapperIwtpEntry(newObjP, i);
            oldIwtpMeId = mibUtil_getMapperIwtpEntry(currObjP, i);
            if ((newIwtpMeId == INVALID_MEID) && (newIwtpMeId != oldIwtpMeId))
            {
                mibUtil_setMapperIwtpEntry(newObjP, i, oldIwtpMeId);
            }
        }
    }
#endif /* OMCIWA_IGNORE_MAPPERME_SET_IWTPPTR_NULL */

    /* Step: Actions. */

    /* Refer to notes in rutGpon_checkObjActionInModelPath(). */
    rutGpon_checkObjActionInModelPath(OID(newObjP),
      MEID(newObjP), OMCI_ACTION_EDIT);

    /* Step: Data model update after actions. */

out1:
    /* Step: Log/Trace. */
    omciMibMeTrace(newObjP, ret);
    omciLogMeIdOnErr(MEID(newObjP), ret);

    return ret;
}

CmsRet mapperServiceProfileObject_delete(
  MapperServiceProfileObject *objP)
{
    OmciMwObjInfo iObjInfo = {0};
    OmciObjKey linkerObjKey = {0};
    OmciObjKey bridgeObjKey = {0};
    CmsRet ret = CMSRET_SUCCESS;

    /* Step: Data model update before actions. */

    if (objP->tpType == OMCI_MS_TP_BRIDGE)
    {
        linkerObjKey.oid = OID(objP);
        linkerObjKey.meId = MEID(objP);
        bridgeObjKey.oid = MDMOID_MAC_BRIDGE_SERVICE_PROFILE;
        ret = mibUtil_findLinkedMe(&linkerObjKey, &bridgeObjKey);
        if (ret == CMSRET_SUCCESS)
        {
            omciDm_setBrgEntryConfigState(MDMOID_MAC_BRIDGE_SERVICE_PROFILE,
              bridgeObjKey.meId, TRUE);
        }
    }
    else if (objP->tpType == OMCI_MS_TP_PPTP_ETH)
    {
        /* Set the UNI configState when the ME instance is updated. */
        omciDm_setUniEntryNewOmciConfigState(MDMOID_PPTP_ETHERNET_UNI,
          objP->tpPointer, TRUE);
    }

    /* Step: Actions. */

    /* Refer to notes in rutGpon_checkObjActionInModelPath(). */
    rutGpon_checkObjActionInModelPath(OID(objP),
      MEID(objP), OMCI_ACTION_DELETE);

    initIObjInfo(iObjInfo, objP, NULL, NULL, NULL);
    ret = (CmsRet)mwLL_mapperServiceProfileObj_delete(&iObjInfo, NULL);
    omciLogMeIdMsgOnErr("mwLL failed", MEID(objP), ret);

    /* Step: Data model update after actions. */

    if (ret == CMSRET_SUCCESS)
    {
        UINT16 iwtpMeId = INVALID_MEID;
        UINT32 i;

        omciDm_removeLinkerMeEntry(OID(objP),
          MEID(objP));
        if (objP->tpType == OMCI_MS_TP_PPTP_ETH)
        {
            // Treat the mapper in 1:M model as bridge
            omciDm_removeLinkedMe(MDMOID_PPTP_ETHERNET_UNI,
              objP->tpPointer, OID(objP),
              MEID(objP));
        }
        /* Remove mapper as linked ME for GEM IWTP. */
        for (i = OMCI_FILTER_PRIO_MIN; i <= OMCI_FILTER_PRIO_MAX; i++)
        {
            if ((iwtpMeId = mibUtil_getMapperIwtpEntry(objP, i))
              != INVALID_MEID)
            {
                omciDm_removeLinkedMe(MDMOID_GEM_INTERWORKING_TP, iwtpMeId,
                  OID(objP), MEID(objP));
            }
        }
    }

    /* Step: Log/Trace. */
    omciMibMeTrace(objP, ret);
    omciLogMeIdOnErr(MEID(objP), ret);

    return ret;
}

CmsRet macBridgeServiceProfileObject_create(
  MacBridgeServiceProfileObject *objP)
{
    OmciMwObjInfo iObjInfo = {0};
    CmsRet ret = CMSRET_SUCCESS;

    initIObjInfo(iObjInfo, objP, NULL, NULL, NULL);

    ret = (CmsRet)mwHL_macBridgeServiceProfileObj_create(&iObjInfo);
    omciLogMeIdMsgOnErr("mwHL failed", MEID(objP), ret);

#if (defined(DMP_X_BROADCOM_COM_GPONRG_OMCI_FULL_1) && \
  defined(OMCIWA_AUTO_CREATE_MBPCDME))
    createMissedMbpcdObjOnVeip(objP);
#endif /* DMP_X_BROADCOM_COM_GPONRG_OMCI_FULL_1 && OMCIWA_AUTO_CREATE_MBPCDME */

    /* Step: Log/Trace. */
    omciMibMeTrace(objP, ret);
    omciLogMeIdOnErr(MEID(objP), ret);

    return ret;
}

CmsRet macBridgeServiceProfileObject_set(
  MacBridgeServiceProfileObject *newObjP,
  MacBridgeServiceProfileObject *currObjP __attribute__((unused)))
{
    MacBridgeServiceProfileObjectAttr attrExecFlags = {._anyData = 0};
    MacBridgeServiceProfileObjectAttr attrFailFlags = {._anyData = 0};
    OmciMwObjInfo iObjInfo = {0};
    CmsRet ret = CMSRET_SUCCESS;

    initIObjInfo(iObjInfo, newObjP, currObjP,
      &attrExecFlags, &attrFailFlags);

    /* Step: Construct ExecAttrFlags. */
    cmpIntAttrSetExecFlag(attrExecFlags, newObjP, currObjP,
      learning);
    cmpIntAttrSetExecFlag(attrExecFlags, newObjP, currObjP,
      dynamicFilteringAgeingTime);
    cmpIntAttrSetExecFlag(attrExecFlags, newObjP, currObjP,
      macLearningDepth);

    /* Step: Actions. */
    if (isAnyExecAttrFlagSet(attrExecFlags) == TRUE)
    {
        ret = (CmsRet)mwHL_macBridgeServiceProfileObj_set(&iObjInfo);
        omciLogMeIdMsgOnErr("mwHL failed", MEID(newObjP), ret);

        ret = getRetFromAttrFailFlags(ret, attrFailFlags);
    }

    /* Step: Log/Trace. */
    omciMibMeExecTrace(newObjP, attrExecFlags._anyData,
      attrFailFlags._anyData, ret);
    omciLogMeIdOnErr(MEID(newObjP), ret);

    return ret;
}

CmsRet macBridgeServiceProfileObject_delete(
  MacBridgeServiceProfileObject *objP)
{
    OmciMwObjInfo iObjInfo = {0};
    CmsRet ret = CMSRET_SUCCESS;

#if (defined(DMP_X_BROADCOM_COM_GPONRG_OMCI_FULL_1) && \
  defined(OMCIWA_AUTO_CREATE_MBPCDME))
    deleteMissedMbpcdObjOnVeip(objP);
#endif /* DMP_X_BROADCOM_COM_GPONRG_OMCI_FULL_1 && OMCIWA_AUTO_CREATE_MBPCDME */

    initIObjInfo(iObjInfo, objP, NULL, NULL, NULL);

    ret = (CmsRet)mwHL_macBridgeServiceProfileObj_delete(&iObjInfo);
    omciLogMeIdMsgOnErr("mwHL failed", MEID(objP), ret);

    /* Step: Log/Trace. */
    omciMibMeTrace(objP, ret);
    omciLogMeIdOnErr(MEID(objP), ret);

    return ret;
}

CmsRet macBridgePmHistoryDataObject_get(
  MacBridgePmHistoryDataObject *objP)
{
    OmciMwObjInfo iObjInfo = {0};
    CmsRet ret = CMSRET_SUCCESS;

    initIObjInfo(iObjInfo, objP, NULL, NULL, NULL);

    /* Step: Actions. */
    ret = (CmsRet)mwLL_macBridgePmHdObj_get(&iObjInfo, NULL);

    /* Log/Trace. */
    omciMibMeTrace(objP, ret);
    omciLogMeIdOnErr(MEID(objP), ret);

    return ret;
}

CmsRet macBridgePortConfigDataObject_create(
  MacBridgePortConfigDataObject *objP)
{
    OmciMwObjInfo iObjInfo = {0};
    CmsRet ret = CMSRET_SUCCESS;

    initIObjInfo(iObjInfo, objP, NULL, NULL, NULL);

    ret = (CmsRet)mwHL_macBridgePortConfigDataObj_create(&iObjInfo);
    omciLogMeIdMsgOnErr("mwHL failed", MEID(objP), ret);

    /* Step: Log/Trace. */
    omciMibMeTrace(objP, ret);
    omciLogMeIdOnErr(MEID(objP), ret);

    return ret;
}

CmsRet macBridgePortConfigDataObject_set(
  MacBridgePortConfigDataObject *newObjP,
  MacBridgePortConfigDataObject *currObjP)
{
    MacBridgePortConfigDataObjectAttr attrExecFlags = {._anyData = 0};
    MacBridgePortConfigDataObjectAttr attrFailFlags = {._anyData = 0};
    OmciMwObjInfo iObjInfo = {0};
    CmsRet ret = CMSRET_SUCCESS;

    initIObjInfo(iObjInfo, newObjP, currObjP,
      &attrExecFlags, &attrFailFlags);

    /* Step: Construct ExecAttrFlags. */
    cmpIntAttrSetExecFlag(attrExecFlags, newObjP, currObjP,
      outTdPointer);
    cmpIntAttrSetExecFlag(attrExecFlags, newObjP, currObjP,
      inTdPointer);
    cmpIntAttrSetExecFlag(attrExecFlags, newObjP, currObjP,
      macLearningDepth);

    /* Step: Actions. */
    if (isAnyExecAttrFlagSet(attrExecFlags) == TRUE)
    {
        ret = (CmsRet)mwHL_macBridgePortConfigDataObj_set(&iObjInfo);
        omciLogMeIdMsgOnErr("mwHL failed", MEID(newObjP), ret);

        ret = getRetFromAttrFailFlags(ret, attrFailFlags);
    }

    /* Step: Log/Trace. */
    omciMibMeExecTrace(newObjP, attrExecFlags._anyData,
      attrFailFlags._anyData, ret);
    omciLogMeIdOnErr(MEID(newObjP), ret);

    return ret;
}

CmsRet macBridgePortConfigDataObject_delete(
  MacBridgePortConfigDataObject *objP)
{
    OmciMwObjInfo iObjInfo = {0};
    CmsRet ret = CMSRET_SUCCESS;

    initIObjInfo(iObjInfo, objP, NULL, NULL, NULL);

    ret = (CmsRet)mwHL_macBridgePortConfigDataObj_delete(&iObjInfo);
    omciLogMeIdMsgOnErr("mwHL failed", MEID(objP), ret);

    /* Step: Log/Trace. */
    omciMibMeTrace(objP, ret);
    omciLogMeIdOnErr(MEID(objP), ret);

    return ret;
}

CmsRet macBridgePortPmHistoryDataObject_get(
  MacBridgePortPmHistoryDataObject *objP)
{
    OmciMwObjInfo iObjInfo = {0};
    CmsRet ret = CMSRET_SUCCESS;

    initIObjInfo(iObjInfo, objP, NULL, NULL, NULL);

    /* Step: Actions. */
    ret = (CmsRet)mwLL_macBridgePortPmHdObj_get(&iObjInfo, NULL);

    /* Log/Trace. */
    omciMibMeTrace(objP, ret);
    omciLogMeIdOnErr(MEID(objP), ret);

    return ret;
}

/*
 * VlanTaggingFilterDataObject is implicitly linked to
 * MacBridgePortConfigDataObject, they have the same managedEntityId.
 *
 * Since VlanTaggingFilterDataObject is implicitly linked and optional,
 * its existence does not affect the completeness of the path from ANI
 * to UNI, but may affect the number of flows and the flow
 * classification details. In other words, the path might be completed
 * even before this object is created or after the object is deleted.
 * So whenever this object is created, deleted or updated, it is
 * necessary to first delete the old flows, then create the new flows.
 */

CmsRet vlanTaggingFilterDataObject_create(
  VlanTaggingFilterDataObject *objP)
{
    CmsRet ret = CMSRET_SUCCESS;

    /* Step: Data model update before actions. */

    mibUtil_updateVlanTaggingFilterData(objP, OMCI_ACTION_CREATE, 0);

    /* Step: Actions. */

    /* Refer to notes in rutGpon_checkObjActionInModelPath(). */
    rutGpon_checkObjActionInModelPath(MDMOID_MAC_BRIDGE_PORT_CONFIG_DATA,
      MEID(objP), OMCI_ACTION_EDIT);

    /* Step: Log/Trace. */
    omciMibMeTrace(objP, ret);
    omciLogMeIdOnErr(MEID(objP), ret);

    return ret;
}

CmsRet vlanTaggingFilterDataObject_set(
  VlanTaggingFilterDataObject *newObjP,
  VlanTaggingFilterDataObject *currObjP __attribute__((unused)))
{
    CmsRet ret = CMSRET_SUCCESS;

    /* Step: Data model update before actions. */

    mibUtil_updateVlanTaggingFilterData(newObjP, OMCI_ACTION_EDIT, 0);

    /* Step: Actions. */

    /* Refer to notes in rutGpon_checkObjActionInModelPath(). */
    rutGpon_checkObjActionInModelPath(MDMOID_MAC_BRIDGE_PORT_CONFIG_DATA,
      MEID(newObjP), OMCI_ACTION_EDIT);

    /* Step: Log/Trace. */
    omciMibMeTrace(newObjP, ret);
    omciLogMeIdOnErr(MEID(newObjP), ret);

    return ret;
}

CmsRet vlanTaggingFilterDataObject_delete(
  VlanTaggingFilterDataObject *objP)
{
    CmsRet ret = CMSRET_SUCCESS;

    /* Step: Data model update before actions. */

    mibUtil_updateVlanTaggingFilterData(objP, OMCI_ACTION_DELETE, 0);

    /* Step: Actions. */

    /* Refer to notes in rutGpon_checkObjActionInModelPath(). */
    rutGpon_checkObjActionInModelPath(MDMOID_MAC_BRIDGE_PORT_CONFIG_DATA,
      MEID(objP), OMCI_ACTION_DELETE);

    /*
     * If path is still completed after this object is deleted, then create
     * new rules or flows.
     * Refer to notes in rutGpon_checkObjActionInModelPath().
     */
    rutGpon_checkObjActionInModelPath(MDMOID_MAC_BRIDGE_PORT_CONFIG_DATA,
      MEID(objP), OMCI_ACTION_CREATE);

    /* Step: Log/Trace. */
    omciMibMeTrace(objP, ret);
    omciLogMeIdOnErr(MEID(objP), ret);

    return ret;
}

CmsRet vlanTaggingOperationConfigurationDataObject_create(
  VlanTaggingOperationConfigurationDataObject *objP)
{
    UINT8 type = objP->assocType;
    UINT32 mePointer = objP->assocMePtr;
    UINT32 meId = MEID(objP);
    UINT16 tpOid = rutMib_getVlanTpOid(type);
    CmsRet ret = CMSRET_SUCCESS;

    /* Step: Data model update before actions. */

    if (type == OMCI_VLAN_TP_PPTP_ETH)
    {
        /* Set the UNI configState when the ME instance is updated. */
        omciDm_setUniEntryNewOmciConfigState(MDMOID_PPTP_ETHERNET_UNI,
          mePointer, TRUE);
    }

    if (type == OMCI_VLAN_TP_DEFAULT)
    {
        mePointer = meId;
    }

    if (isVlanSupportedOnUniType(tpOid))
    {
        omciDm_addLinkedMe(tpOid, mePointer,
          MDMOID_VLAN_TAGGING_OPERATION_CONFIGURATION_DATA, meId);
    }

    /* Step: Actions. */

    /* Refer to notes in rutGpon_checkObjActionInModelPath(). */
    rutGpon_checkObjActionInModelPath(tpOid, mePointer,
      OMCI_ACTION_EDIT);

    /* Step: Log/Trace. */
    omciMibMeTrace(objP, ret);
    omciLogMeIdOnErr(MEID(objP), ret);

    return ret;
}

CmsRet vlanTaggingOperationConfigurationDataObject_set(
  VlanTaggingOperationConfigurationDataObject *newObjP,
  VlanTaggingOperationConfigurationDataObject *currObjP __attribute__((unused)))
{
    UINT8 type = newObjP->assocType;
    UINT32 mePointer = newObjP->assocMePtr;
    UINT32 meId = MEID(newObjP);
    UINT16 tpOid = rutMib_getVlanTpOid(type);
    CmsRet ret = CMSRET_SUCCESS;

    /* Step: Data model update before actions. */

    if (isSimpleVlanObjUpdated(newObjP, currObjP) != TRUE)
    {
        omciLog_debug("Obj attributes not updated");
        goto out1;
    }

    if (type == OMCI_VLAN_TP_PPTP_ETH)
    {
        /* Set the UNI configState when the ME instance is updated. */
        omciDm_setUniEntryNewOmciConfigState(MDMOID_PPTP_ETHERNET_UNI,
          mePointer, TRUE);
    }

    /* Step: Actions. */

    if (type == OMCI_VLAN_TP_DEFAULT)
    {
        mePointer = meId;
    }

    /* Refer to notes in rutGpon_checkObjActionInModelPath(). */
    rutGpon_checkObjActionInModelPath(tpOid, mePointer,
      OMCI_ACTION_EDIT);

out1:
    /* Step: Log/Trace. */
    omciMibMeTrace(newObjP, ret);
    omciLogMeIdOnErr(MEID(newObjP), ret);

    return ret;
}

CmsRet vlanTaggingOperationConfigurationDataObject_delete(
  VlanTaggingOperationConfigurationDataObject *objP)
{
    UINT8 type = objP->assocType;
    UINT32 mePointer = objP->assocMePtr;
    UINT32 meId = MEID(objP);
    UINT16 tpOid = rutMib_getVlanTpOid(type);
    CmsRet ret = CMSRET_SUCCESS;

    /* Step: Data model update before actions. */

    if (type == OMCI_VLAN_TP_PPTP_ETH)
    {
        /* Set the UNI configState when the ME instance is updated. */
        omciDm_setUniEntryNewOmciConfigState(MDMOID_PPTP_ETHERNET_UNI,
          mePointer, TRUE);
    }

    /* Step: Actions. */

    if (type == OMCI_VLAN_TP_DEFAULT)
    {
        mePointer = meId;
    }

    /* Refer to notes in rutGpon_checkObjActionInModelPath(). */
    rutGpon_checkObjActionInModelPath(tpOid, mePointer,
      OMCI_ACTION_DELETE);

    if (isVlanSupportedOnUniType(tpOid))
    {
        omciDm_removeLinkedMe(tpOid, mePointer,
          MDMOID_VLAN_TAGGING_OPERATION_CONFIGURATION_DATA, meId);
    }

    /* Refer to notes in rutGpon_checkObjActionInModelPath(). */
    rutGpon_checkObjActionInModelPath(tpOid, mePointer,
      OMCI_ACTION_CREATE);

    /* Step: Log/Trace. */
    omciMibMeTrace(objP, ret);
    omciLogMeIdOnErr(MEID(objP), ret);

    return ret;
}

/*
 * Since ExtendedVlanTaggingOperationConfigurationDataObject is implicitly
 * linked with other objects, its existence does not effect the completeness
 * of the path from ANI to UNI. In other words, the path might be completed
 * even when this object object is created or deleted. So it's necessary to
 * delete the old flows when this object is created before creating the new
 * flows. Also when this object is deleted the new flows also need to be
 * created after deleting the old flows.
 */
CmsRet extendedVlanTaggingOperationConfigurationDataObject_create(
  ExtendedVlanTaggingOperationConfigurationDataObject *objP)
{
    UINT8 tpType = objP->assocType;
    UINT32 mePointer = objP->assocMePtr;
    UINT32 meId = MEID(objP);
    UINT16 tpOid = rutMib_getXVlanTpOid(tpType);
    CmsRet ret = CMSRET_SUCCESS;

    /* Step: OMCI MIB update before actions. */

    rutMib_addExtVlanMeRfvtoTableDefaultEntries(meId);

    /* Set the UNI configState when the ME instance is updated. */
    mibUtil_extVlanSetUniConfigState(tpType, mePointer);

    if (isVlanSupportedOnUniType(tpOid))
    {
        omciDm_addLinkedMe(tpOid, mePointer,
          MDMOID_EXTENDED_VLAN_TAGGING_OPERATION_CONFIGURATION_DATA,
          meId);
    }

    /* Step: Actions. */

    /* Refer to notes in rutGpon_checkObjActionInModelPath(). */
    rutGpon_checkObjActionInModelPath(tpOid, mePointer,
      OMCI_ACTION_CREATE);

    /* Step: Log/Trace. */
    omciMibMeTrace(objP, ret);
    omciLogMeIdOnErr(MEID(objP), ret);

    return ret;
}

CmsRet extendedVlanTaggingOperationConfigurationDataObject_set(
  ExtendedVlanTaggingOperationConfigurationDataObject *newObjP,
  ExtendedVlanTaggingOperationConfigurationDataObject *currObjP
  __attribute__((unused)))
{
    UINT8 tpType = newObjP->assocType;
    UINT32 mePointer = newObjP->assocMePtr;
    UINT16 tpOid = rutMib_getXVlanTpOid(tpType);
    CmsRet ret = CMSRET_SUCCESS;

    /* Step: Data model update before actions. */

    if (isExtVlanObjUpdated(newObjP, currObjP) != TRUE)
    {
        omciLog_debug("Obj attributes not updated");
        goto out1;
    }

    /* Set the UNI configState when the ME instance is updated. */
    mibUtil_extVlanSetUniConfigState(tpType, mePointer);

    /* Step: Actions. */

    /* Refer to notes in rutGpon_checkObjActionInModelPath(). */
    rutGpon_checkObjActionInModelPath(tpOid, mePointer,
      OMCI_ACTION_EDIT);

    /* Step: Log/Trace. */
out1:
    omciMibMeTrace(newObjP, ret);
    omciLogMeIdOnErr(MEID(newObjP), ret);

    return ret;
}

CmsRet extendedVlanTaggingOperationConfigurationDataObject_delete(
  ExtendedVlanTaggingOperationConfigurationDataObject *objP)
{
    UINT8 tpType = objP->assocType;
    UINT32 mePointer = objP->assocMePtr;
    UINT32 meId = MEID(objP);
    UINT16 tpOid = rutMib_getXVlanTpOid(tpType);
    CmsRet ret = CMSRET_SUCCESS;

    /* Step: Data model update before actions. */

    /* Set the UNI configState when the ME instance is updated. */
    mibUtil_extVlanSetUniConfigState(tpType, mePointer);

    /* Step: Actions. */

    /* Refer to notes in rutGpon_checkObjActionInModelPath(). */
    rutGpon_checkObjActionInModelPath(tpOid, mePointer,
      OMCI_ACTION_DELETE);

    /*
     * If path is still completed after this object is deleted, then create
     * new rules or flows.
     */
    if (isVlanSupportedOnUniType(tpOid))
    {
        omciDm_removeLinkedMe(tpOid, mePointer,
          MDMOID_EXTENDED_VLAN_TAGGING_OPERATION_CONFIGURATION_DATA, meId);
    }

    /* Refer to notes in rutGpon_checkObjActionInModelPath(). */
    rutGpon_checkObjActionInModelPath(tpOid, mePointer,
      OMCI_ACTION_CREATE);

    /* Step: Log/Trace. */
    omciMibMeTrace(objP, ret);
    omciLogMeIdOnErr(MEID(objP), ret);

    return ret;
}

#ifdef ENABLE_ME_8021X_PORT_AUTH

CmsRet dot1XPortExtensionPackageObject_set(
  Dot1XPortExtensionPackageObject *newObjP,
  Dot1XPortExtensionPackageObject *currObjP)
{
    Dot1XPortExtensionPackageObjectAttr attrExecFlags = {._anyData = 0};
    Dot1XPortExtensionPackageObjectAttr attrFailFlags = {._anyData = 0};
    OmciMwObjInfo iObjInfo = {0};
    CmsRet ret = CMSRET_SUCCESS;

    initIObjInfo(iObjInfo, newObjP, currObjP,
      &attrExecFlags, &attrFailFlags);

    /* Step: Construct ExecAttrFlags for all writable attributes. */
    cmpIntAttrSetExecFlag(attrExecFlags, newObjP, currObjP, dot1xEnable);
    cmpIntAttrSetExecFlag(attrExecFlags, newObjP, currObjP, actionRegister);
    cmpIntAttrSetExecFlag(attrExecFlags, newObjP, currObjP,
      adminControlledDirections);
    cmpIntAttrSetExecFlag(attrExecFlags, newObjP, currObjP, quietPeriod);
    cmpIntAttrSetExecFlag(attrExecFlags, newObjP, currObjP,
      serverTimeoutPeriod);
    cmpIntAttrSetExecFlag(attrExecFlags, newObjP, currObjP,
      keyTransmissionEnabled);

    /* Step: Actions. MWHL layer is skipped; delegate directly to MWLL. */
    if (isAnyExecAttrFlagSet(attrExecFlags) == TRUE)
    {
        ret = (CmsRet)mwLL_dot1XPortExtPkgObj_set(&iObjInfo, NULL);
        omciLogMeIdMsgOnErr("mwLL failed", MEID(newObjP), ret);

        ret = getRetFromAttrFailFlags(ret, attrFailFlags);
    }

    /* Step: Log/Trace. */
    omciMibMeExecTrace(newObjP, attrExecFlags._anyData,
      attrFailFlags._anyData, ret);
    omciLogMeIdOnErr(MEID(newObjP), ret);

    return ret;
}

CmsRet dot1XPortExtensionPackageObject_get(
  Dot1XPortExtensionPackageObject *objP)
{
    OmciMwObjInfo iObjInfo = {0};
    CmsRet ret = CMSRET_SUCCESS_OBJECT_UNCHANGED;

    initIObjInfo(iObjInfo, objP, NULL, NULL, NULL);

    /* Step: Actions — query read-only status from platform via MWLL. */
    ret = (CmsRet)mwLL_dot1XPortExtPkgObj_get(&iObjInfo, NULL);
    omciLogMeIdMsgOnErr("mwLL failed", MEID(objP), ret);

    /* Step: Log/Trace. */
    omciMibMeTrace(objP, ret);
    omciLogMeIdOnErr(MEID(objP), ret);

    return ret;
}

#endif /* ENABLE_ME_8021X_PORT_AUTH */

CmsRet multicastOperationsProfileObject_create(
  MulticastOperationsProfileObject *objP)
{
    CmsRet ret = CMSRET_SUCCESS;

    /* Step: Actions. */

    rutGpon_updateMcastCfgInfoByMop(objP);

    /* Step: Log/Trace. */
    omciMibMeTrace(objP, ret);
    omciLogMeIdOnErr(MEID(objP), ret);

    return ret;
}

CmsRet multicastOperationsProfileObject_set(
  MulticastOperationsProfileObject *newObjP,
  MulticastOperationsProfileObject *currObjP)
{
    CmsRet ret = CMSRET_SUCCESS;

    /* Step: Actions. */

    if ((newObjP->usIgmpRate != currObjP->usIgmpRate) ||
      (newObjP->unauthorizedJoinRequestBehaviour !=
       currObjP->unauthorizedJoinRequestBehaviour))
    {
        rutGpon_updateMcastCfgInfoByMop(newObjP);
    }

    /* Step: Log/Trace. */
    omciMibMeTrace(newObjP, ret);
    omciLogMeIdOnErr(MEID(newObjP), ret);

    return ret;
}

CmsRet dynamicAccessControlListTableObject_set(
  DynamicAccessControlListTableObject *newObjP,
  DynamicAccessControlListTableObject *currObjP)
{
    MulticastOperationsProfileObject *mopObjP = NULL;
    MulticastOperationsProfileObjectAttr attrExecFlags = {._anyData = 0};
    MulticastOperationsProfileObjectAttr attrFailFlags = {._anyData = 0};
    OmciMwObjInfo iObjInfo = {0};
    OmciMwTableObjInfo iEntryInfo = {0};
    CmsRet ret = CMSRET_SUCCESS;
    UINT16 meId;

    /* Extract meId from object structure. */
    getObjMeIdUpdateRetOnErr(newObjP, currObjP, meId);

    /* Skip if not in the Host Control mode. */
    if (omciCfg_getMcastHostCtrlMode() != TRUE)
    {
        return CMSRET_SUCCESS;
    }

    /*
     * DynamicAccessControlListTableObject is a table attribute,
     * get the parent MulticastOperationsProfileObject.
     */
    if (rutMib_getObjByOidMeId(MDMOID_MULTICAST_OPERATIONS_PROFILE,
      meId, (void**)&mopObjP) != TRUE)
    {
        /* Should never happen. */
        omciLog_error("MOP ME oidMeId(%u,%u) not found",
          MDMOID_MULTICAST_OPERATIONS_PROFILE, meId);
        return CMSRET_INTERNAL_ERROR;
    }

    initIObjInfo(iObjInfo, mopObjP, NULL,
      &attrExecFlags, &attrFailFlags);

    setExecAttrFlag(attrExecFlags, dynamicAccessControlListTable);

    if ((currObjP != NULL) &&
      (currObjP->dynamicAccessControlEntry != NULL) &&
      (newObjP->dynamicAccessControlEntry != NULL) &&
      (strlen(currObjP->dynamicAccessControlEntry) == OMCI_ENTRY_SIZE_48) &&
      (omciUtl_strncmp(currObjP->dynamicAccessControlEntry,
        newObjP->dynamicAccessControlEntry,
        OMCI_ENTRY_SIZE_48) != 0))
    {
        /*
         * Found an entry need to be overwritten.
         * Delete current entry then apply new entry.
         */
        initITableObjInfo(iEntryInfo, OMCI_ACTION_DELETE, currObjP);
        ret = (CmsRet)mwHL_multicastOperationsProfileObj_updateEntry(
          &iObjInfo, &iEntryInfo);
        omciLogMeIdMsgOnErr("mwHL failed", meId, ret);
    }

    if (ret == CMSRET_SUCCESS)
    {
        initITableObjInfo(iEntryInfo, OMCI_ACTION_CREATE, newObjP);
        ret = (CmsRet)mwHL_multicastOperationsProfileObj_updateEntry(
          &iObjInfo, &iEntryInfo);
        omciLogMeIdMsgOnErr("mwHL failed", meId, ret);
    }

    ret = getRetFromAttrFailFlags(ret, attrFailFlags);

    /* Step: Log/Trace. */
    omciMibMeExecTrace(mopObjP, getAttrFlagVal(attrExecFlags),
      getAttrFlagVal(attrFailFlags), ret);
    omciLogMeIdOnErr(MEID(mopObjP), ret);

    /* Free the MulticastOperationsProfileObject. */
    mibWrapper_checkAndFreeObj(mopObjP);

    return ret;
}

CmsRet dynamicAccessControlListTableObject_delete(
  DynamicAccessControlListTableObject *objP)
{
    MulticastOperationsProfileObject *mopObjP = NULL;
    MulticastOperationsProfileObjectAttr attrExecFlags = {._anyData = 0};
    MulticastOperationsProfileObjectAttr attrFailFlags = {._anyData = 0};
    OmciMwObjInfo iObjInfo = {0};
    OmciMwTableObjInfo iEntryInfo = {0};
    CmsRet ret = CMSRET_SUCCESS;
    UINT16 meId;

    /* Extract meId from object structure. */
    getObjMeIdRetOnErr(objP, meId);

    /* Skip if not in the Host Control mode. */
    if (omciCfg_getMcastHostCtrlMode() != TRUE)
    {
        return CMSRET_SUCCESS;
    }

    /*
     * DynamicAccessControlListTableObject is a table attribute,
     * get the parent MulticastOperationsProfileObject.
     */
    if (rutMib_getObjByOidMeId(MDMOID_MULTICAST_OPERATIONS_PROFILE,
      meId, (void**)&mopObjP) != TRUE)
    {
        /* Should never happen. */
        omciLog_error("MOP ME oidMeId(%u,%u) not found",
          MDMOID_MULTICAST_OPERATIONS_PROFILE, meId);
        return CMSRET_INTERNAL_ERROR;
    }

    initIObjInfo(iObjInfo, mopObjP, NULL,
      &attrExecFlags, &attrFailFlags);

    setExecAttrFlag(attrExecFlags, dynamicAccessControlListTable);

    initITableObjInfo(iEntryInfo, OMCI_ACTION_DELETE, objP);
    ret = (CmsRet)mwHL_multicastOperationsProfileObj_updateEntry(
      &iObjInfo, &iEntryInfo);
    omciLogMeIdMsgOnErr("mwHL failed", meId, ret);
    ret = getRetFromAttrFailFlags(ret, attrFailFlags);

    /* Step: Log/Trace. */
    omciMibMeExecTrace(mopObjP, getAttrFlagVal(attrExecFlags),
      getAttrFlagVal(attrFailFlags), ret);
    omciLogMeIdOnErr(MEID(mopObjP), ret);

    /* Free the MulticastOperationsProfileObject. */
    mibWrapper_checkAndFreeObj(mopObjP);

    return ret;
}

CmsRet multicastSubscriberConfigInfoObject_create(
  MulticastSubscriberConfigInfoObject *objP)
{
    CmsRet ret = CMSRET_SUCCESS;

    ret = rutGpon_updateMcastCfgInfoByMsci(objP);
    omciLogMeIdMsgOnErr("updateMcastCfgInfo() failed",
      MEID(objP), ret);

    /* Step: Log/Trace. */
    omciMibMeTrace(objP, ret);
    omciLogMeIdOnErr(MEID(objP), ret);

    return ret;
}

CmsRet multicastSubscriberConfigInfoObject_set(
  MulticastSubscriberConfigInfoObject *newObjP,
  MulticastSubscriberConfigInfoObject *currObjP)
{
    MulticastSubscriberConfigInfoObjectAttr attrFailFlags = {._anyData = 0};
    CmsRet ret = CMSRET_SUCCESS;

    /* Check if there is an associated MOP ME instance. */
    if (newObjP->multicastOperProfilePtr != currObjP->multicastOperProfilePtr)
    {
        ret = rutGpon_updateMcastCfgInfoByMsci(newObjP);
        setAttrFailFlagOnErrMsg(&attrFailFlags, multicastOperProfilePtr,
          ret, MEID(newObjP), "updateMcastCfgInfo(US) failed");
    }

    ret = getRetFromAttrFailFlags(ret, attrFailFlags);

    /* Step: Log/Trace. */
    omciMibMeTrace(newObjP, ret);
    omciLogMeIdOnErr(MEID(newObjP), ret);

    return ret;
}

CmsRet multicastSubscriberMonitorObject_get(
  MulticastSubscriberMonitorObject *objP)
{
    UINT32 uniOid = 0, uniMeId = 0;
    OmciObjKey rObjKey = {0};
    OmciGenGetContext ctx = {0};
    CmsRet ret = CMSRET_SUCCESS_OBJECT_UNCHANGED;

    /* MSM meId = MSCI meId. */
    ret = rutMib_getUniMeIdFromMsciMeId(MEID(objP), objP->meType,
      &uniOid, &uniMeId);
    if ((ret == CMSRET_SUCCESS) && (isMcastSupportedOnUniType(uniOid)))
    {
        /*
         * The currentMulticastBw estimate needs to be updated when
         * receiving an OMCI Get command.
         */
        setOidMeIdKey(rObjKey, uniOid, uniMeId);
        if (mwLL_getUniCurMcastBw(&rObjKey, &ctx) == BCMRET_SUCCESS)
        {
            objP->currentMulticastBw = ctx.counter32;
            ret = CMSRET_SUCCESS;
        }
    }
    else
    {
        ret = CMSRET_SUCCESS_OBJECT_UNCHANGED;
    }

    /* Log/Trace. */
    omciMibMeTrace(objP, ret);
    omciLogMeIdOnErr(MEID(objP), ret);

    return ret;
}
