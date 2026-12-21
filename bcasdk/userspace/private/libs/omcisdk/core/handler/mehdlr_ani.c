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
*      CRUD handlers for ANI & TM related OMCI MEs.
*
*****************************************************************************/

/* ---- Include Files ----------------------------------------------------- */

#include "owsvc_api.h"
#include "me_handlers.h"
#include "omci_pm_api.h"


/* ---- Private Constants and Types --------------------------------------- */


/* ---- Macro API definitions --------------------------------------------- */


/* ---- Private Function Prototypes --------------------------------------- */


/* ---- Private Variables ------------------------------------------------- */


/* ---- Functions --------------------------------------------------------- */

CmsRet aniGObject_set(
  AniGObject *newObjP,
  AniGObject *currObjP)
{
    AniGObjectAttr attrExecFlags = {._anyData = 0};
    AniGObjectAttr attrFailFlags = {._anyData = 0};
    OmciMwObjInfo iObjInfo = {0};
    OmciGenUpdateContext ctx = {0};
    CmsRet ret = CMSRET_SUCCESS;

    initIObjInfo(iObjInfo, newObjP, currObjP,
      &attrExecFlags, &attrFailFlags);

    /* Step: Construct ExecAttrFlags. */
    cmpIntAttrSetExecFlag(attrExecFlags, newObjP, currObjP, arc);
    cmpIntAttrSetExecFlag(attrExecFlags, newObjP, currObjP, arcInterval);
    cmpIntAttrSetExecFlag(attrExecFlags, newObjP, currObjP, sfThr);
    cmpIntAttrSetExecFlag(attrExecFlags, newObjP, currObjP, sdThr);
    cmpIntAttrSetExecFlag(attrExecFlags, newObjP, currObjP, lowerOpticalThr);
    cmpIntAttrSetExecFlag(attrExecFlags, newObjP, currObjP, upperOpticalThr);
    cmpIntAttrSetExecFlag(attrExecFlags, newObjP, currObjP, lowerTxPowerThr);
    cmpIntAttrSetExecFlag(attrExecFlags, newObjP, currObjP, upperTxPowerThr);

    /* Step: Actions. */
    if (isAnyExecAttrFlagSet(attrExecFlags) == TRUE)
    {
        ctx.currObjP = currObjP;

        ret = (CmsRet)mwLL_aniGObj_set(&iObjInfo, &ctx);
        omciLogMeIdMsgOnErr("mwLL failed", MEID(newObjP), ret);

        ret = getRetFromAttrFailFlags(ret, attrFailFlags);
    }

    /* Step: Log/Trace. */
    omciMibMeExecTrace(newObjP, attrExecFlags._anyData,
      attrFailFlags._anyData, ret);
    omciLogMeIdOnErr(MEID(newObjP), ret);

    return ret;
}

CmsRet aniGObject_get(
  AniGObject *objP)
{
    AniGObjectAttr attrExecFlags = {._anyData = 0};
    AniGObjectAttr attrFailFlags = {._anyData = 0};
    OmciMwObjInfo iObjInfo = {0};
    CmsRet ret = CMSRET_SUCCESS_OBJECT_UNCHANGED;

    initIObjInfo(iObjInfo, objP, NULL,
      &attrExecFlags, &attrFailFlags);

    /* Step: Construct ExecAttrFlags. */
    setExecAttrFlag(attrExecFlags, srIndication);
    setExecAttrFlag(attrExecFlags, opticalSignalLevel);
    setExecAttrFlag(attrExecFlags, txOpticalLevel);

    /* Step: Actions. */
    if (isAnyExecAttrFlagSet(attrExecFlags) == TRUE)
    {
        ret = (CmsRet)mwLL_aniGObj_get(&iObjInfo, NULL);
        omciLogMeIdMsgOnErr("mwLL failed", MEID(objP), ret);

        ret = getRetFromAttrFailFlags(ret, attrFailFlags);
    }

    /* Log/Trace. */
    omciMibMeExecTrace(objP, attrExecFlags._anyData,
      attrFailFlags._anyData, ret);
    omciLogMeIdOnErr(MEID(objP), ret);

    return ret;
}

CmsRet tContObject_set(
  TContObject *newObjP,
  TContObject *currObjP)
{
    TContObjectAttr attrExecFlags = {._anyData = 0};
    TContObjectAttr attrFailFlags = {._anyData = 0};
    OmciMwObjInfo iObjInfo = {0};
    CmsRet ret = CMSRET_SUCCESS;

    initIObjInfo(iObjInfo, newObjP, currObjP,
      &attrExecFlags, &attrFailFlags);

    /* Step: Construct ExecAttrFlags. */
    cmpIntAttrSetExecFlag(attrExecFlags, newObjP, currObjP,
      allocId);

    /* Step: Actions. */
    if (isAnyExecAttrFlagSet(attrExecFlags) == TRUE)
    {
        ret = (CmsRet)mwHL_tContObj_set(&iObjInfo);
        omciLogMeIdMsgOnErr("mwHL failed", MEID(newObjP), ret);
        ret = getRetFromAttrFailFlags(ret, attrFailFlags);
    }

    /* Step: Log/Trace. */
    omciMibMeExecTrace(newObjP, attrExecFlags._anyData,
      attrFailFlags._anyData, ret);
    omciLogMeIdOnErr(MEID(newObjP), ret);

    return ret;
}

CmsRet gemPortNetworkCtpObject_create(
  GemPortNetworkCtpObject *objP)
{
    OmciMwObjInfo iObjInfo = {0};
    CmsRet ret = CMSRET_SUCCESS;

    initIObjInfo(iObjInfo, objP, NULL, NULL, NULL);

    /* Attribute validation. */

    if ((omciCfg_getOmciTmOption() != OMCI_TRAFFIC_MANAGEMENT_RATE) &&
      (objP->direction != OMCI_FLOW_DOWNSTREAM) &&
      (IS_DS_QUEUE(objP->usTrafficMgmtPtr) == TRUE))
    {
        ret = CMSRET_INVALID_ARGUMENTS;
        omciLog_error("meId=%u, invalid usTrafficMgmtPtr=%u",
          MEID(objP), objP->usTrafficMgmtPtr);
        goto out1;
    }

    ret = (CmsRet)mwHL_gemPortNetworkCtpObj_create(&iObjInfo);
    gotoOutOnErrMeKey("mwHL failed", OID(objP), MEID(objP), ret, out1);

    /* Create GEM linker. */
    omciDm_addLinkerMeEntry(MDMOID_GEM_PORT_NETWORK_CTP,
      MEID(objP), OMCI_LINKED_ME_NUM_4);

    /* Add GEM to upstream PQ linker. */
    if ((omciCfg_getOmciTmOption() != OMCI_TRAFFIC_MANAGEMENT_RATE) &&
      (objP->direction != OMCI_FLOW_DOWNSTREAM))
    {
        omciDm_addLinkedMe(MDMOID_PRIORITY_QUEUE,
          objP->usTrafficMgmtPtr,
          OID(objP), MEID(objP));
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

CmsRet gemPortNetworkCtpObject_set(
  GemPortNetworkCtpObject *newObjP,
  GemPortNetworkCtpObject *currObjP)
{
    GemPortNetworkCtpObjectAttr attrExecFlags = {._anyData = 0};
    GemPortNetworkCtpObjectAttr attrFailFlags = {._anyData = 0};
    OmciMwObjInfo iObjInfo = {0};
    CmsRet ret = CMSRET_SUCCESS;

    initIObjInfo(iObjInfo, newObjP, currObjP,
      &attrExecFlags, &attrFailFlags);

    /* Step: Construct ExecAttrFlags. */
    cmpIntAttrSetExecFlag(attrExecFlags, newObjP, currObjP,
      usTrafficDescProfilePtr);
    if (omciCfg_getOmciAppType() != OMCI_PON_APP_TYPE_984)
    {
        cmpIntAttrSetExecFlag(attrExecFlags, newObjP,
          currObjP, encryptionKeyRing);
    }
    else
    {
        cmpIntAttrSetUnSupFlag(attrFailFlags, newObjP,
          currObjP, encryptionKeyRing);
    }

    /* Flag error for setting on unexpected/unsupported attributes. */
    cmpIntAttrSetUnSupFlag(attrFailFlags, newObjP, currObjP, portIdValue);
    cmpIntAttrSetUnSupFlag(attrFailFlags, newObjP, currObjP, direction);
    cmpIntAttrSetUnSupFlag(attrFailFlags, newObjP, currObjP, usTrafficMgmtPtr);

    /* Step: Actions. */
    if (isAnyFailAttrFlagSet(attrFailFlags) != TRUE)
    {
        ret = (CmsRet)mwHL_gemPortNetworkCtpObj_set(&iObjInfo);
        omciLogMeIdMsgOnErr("mwHL failed", MEID(newObjP), ret);
    }
    else
    {
        ret = getRetFromAttrFailFlags(ret, attrFailFlags);
    }

    /* Refer to notes in rutGpon_checkObjActionInModelPath(). */
    rutGpon_checkObjActionInModelPath(OID(newObjP),
      MEID(newObjP), OMCI_ACTION_EDIT);

    /* Step: Log/Trace. */
    omciMibMeTrace(newObjP, ret);
    omciLogMeIdOnErr(MEID(newObjP), ret);

    return ret;
}

CmsRet gemPortNetworkCtpObject_delete(
  GemPortNetworkCtpObject *objP)
{
    OmciMwObjInfo iObjInfo = {0};
    CmsRet ret = CMSRET_SUCCESS;

    initIObjInfo(iObjInfo, objP, NULL, NULL, NULL);

    ret = (CmsRet)mwHL_gemPortNetworkCtpObj_delete(&iObjInfo);
    gotoOutOnErrMeKey("mwLL failed", OID(objP), MEID(objP), ret, out1);

    /* Delete linker. */
    omciDm_removeLinkerMeEntry(OID(objP), MEID(objP));

    /* Remove GEM from upstream PQ linker. */
    if ((omciCfg_getOmciTmOption() != OMCI_TRAFFIC_MANAGEMENT_RATE) &&
      (objP->direction != OMCI_FLOW_DOWNSTREAM))
    {
        /* Remove GEM from upstream PQ linker. */
        omciDm_removeLinkedMe(MDMOID_PRIORITY_QUEUE,
          objP->usTrafficMgmtPtr,
          OID(objP), MEID(objP));
    }

out1:
    /* Step: Log/Trace. */
    omciMibMeTrace(objP, ret);
    omciLogMeIdOnErr(MEID(objP), ret);

    return ret;
}

CmsRet gemInterworkingTpObject_create(
  GemInterworkingTpObject *objP)
{
    CmsRet ret = CMSRET_SUCCESS;

    /* Step: Data model update before actions. */

    /* Step: Actions. */

    /* Refer to notes in rutGpon_checkObjActionInModelPath(). */
    rutGpon_checkObjActionInModelPath(OID(objP),
      MEID(objP), OMCI_ACTION_EDIT);

    /* Step: Data model update after actions. */

    if (ret == CMSRET_SUCCESS)
    {
        /* Create linker. */
        omciDm_addLinkerMeEntry(MDMOID_GEM_INTERWORKING_TP,
          MEID(objP), OMCI_LINKED_ME_NUM_16);
        /* Add GEM IWTP to GEM linked ME list. */
        omciDm_addLinkedMe(MDMOID_GEM_PORT_NETWORK_CTP,
          objP->gemPortNetCtpConnPtr,
          MDMOID_GEM_INTERWORKING_TP, MEID(objP));
    }

    /* Step: Log/Trace. */
    omciMibMeTrace(objP, ret);
    omciLogMeIdOnErr(MEID(objP), ret);

    return ret;
}

CmsRet gemInterworkingTpObject_set(
  GemInterworkingTpObject *newObjP,
  GemInterworkingTpObject *currObjP __attribute__((unused)))
{
    CmsRet ret = CMSRET_SUCCESS;

    /* Step: Log/Trace. */
    omciMibMeTrace(newObjP, ret);
    omciLogMeIdOnErr(MEID(newObjP), ret);

    return ret;
}

CmsRet gemInterworkingTpObject_delete(
  GemInterworkingTpObject *objP)
{
    CmsRet ret = CMSRET_SUCCESS;

    /* Step: Data model update before actions. */

    /* Step: Actions. */

    /* Refer to notes in rutGpon_checkObjActionInModelPath(). */
    rutGpon_checkObjActionInModelPath(OID(objP),
      MEID(objP), OMCI_ACTION_DELETE);

    /* Step: Data model update after actions. */

    if (ret == CMSRET_SUCCESS)
    {
        /* Remove GEM IWTP from GEM linked ME list. */
        omciDm_removeLinkedMe(MDMOID_GEM_PORT_NETWORK_CTP,
          objP->gemPortNetCtpConnPtr,
          MDMOID_GEM_INTERWORKING_TP, MEID(objP));
        /* Delete linker. */
        omciDm_removeLinkerMeEntry(MDMOID_GEM_INTERWORKING_TP,
          MEID(objP));
    }

    /* Step: Log/Trace. */
    omciMibMeTrace(objP, ret);
    omciLogMeIdOnErr(MEID(objP), ret);

    return ret;
}

CmsRet multicastGemInterworkingTpObject_create(
  MulticastGemInterworkingTpObject *objP)
{
    OmciMwObjInfo iObjInfo = {0};
    OmciMBcastGemPortUpdateContext ctx = {0};
    CmsRet ret = CMSRET_SUCCESS;

    initIObjInfo(iObjInfo, objP, NULL, NULL, NULL);

    /*
     * Construct MW context.
     * The ret from the following function also indicates the
     * dependency checking result.
     */
    ret = rutGpon_buildMcastGemUpdateContext(objP, &ctx);
    gotoOutOnErrMeKey("buildMcastGemUpdateContext() failed",
      OID(objP), MEID(objP), ret, out1);

    /* Step: Actions. */
    ret = (CmsRet)mwLL_mcastGemIwtpObj_create(&iObjInfo, &ctx);
    gotoOutOnErrMeKey("mwHL failed", OID(objP), MEID(objP), ret, out1);

    /* Refer to notes in rutGpon_checkObjActionInModelPath(). */
    rutGpon_checkObjActionInModelPath(OID(objP),
      MEID(objP), OMCI_ACTION_EDIT);

    /* Step: Data model update after actions. */

    /* Create linker. */
    omciDm_addLinkerMeEntry(MDMOID_MULTICAST_GEM_INTERWORKING_TP,
      MEID(objP), OMCI_LINKED_ME_NUM_16);
    /* Add GEM IWTP to GEM linked ME list. */
    omciDm_addLinkedMe(MDMOID_GEM_PORT_NETWORK_CTP,
      objP->gemPortNetCtpConnPtr,
      MDMOID_MULTICAST_GEM_INTERWORKING_TP, MEID(objP));

out1:
    /* Free context. */
    mibWrapper_checkAndFreeObj(ctx.gemCtpObjP);

    /* Step: Log/Trace. */
    omciMibMeTrace(objP, ret);
    omciLogMeIdOnErr(MEID(objP), ret);

    return ret;
}

CmsRet multicastGemInterworkingTpObject_set(
  MulticastGemInterworkingTpObject *newObjP,
  MulticastGemInterworkingTpObject *currObjP)
{
    OmciMwObjInfo iObjInfo = {0};
    MulticastGemInterworkingTpObjectAttr attrExecFlags = {._anyData = 0};
    OmciMBcastGemPortUpdateContext ctx = {0};
    CmsRet ret = CMSRET_SUCCESS;

    initIObjInfo(iObjInfo, newObjP, currObjP, &attrExecFlags, NULL);

    /* Step: Construct ExecAttrFlags. */
    cmpIntAttrSetExecFlag(attrExecFlags, newObjP, currObjP,
      gemPortNetCtpConnPtr);

    /* Step: Actions. */

    if (isAnyExecAttrFlagSet(attrExecFlags) == TRUE)
    {
        /* Construct MW context. */
        ret = rutGpon_buildMcastGemUpdateContext(newObjP, &ctx);
        gotoOutOnErrMeKey("buildMcastGemUpdateContext() failed",
          OID(newObjP), MEID(newObjP), ret, out1);

        ret = (CmsRet)mwLL_mcastGemIwtpObj_set(&iObjInfo, &ctx);
        gotoOutOnErrMeKey("mwLL failed",
          OID(newObjP), MEID(newObjP), ret, out1);
    }

    /* Refer to notes in rutGpon_checkObjActionInModelPath(). */
    rutGpon_checkObjActionInModelPath(OID(newObjP),
      MEID(newObjP), OMCI_ACTION_EDIT);

    /* Step: Data model update after actions. */

out1:
    /* Free context. */
    mibWrapper_checkAndFreeObj(ctx.gemCtpObjP);

    /* Step: Log/Trace. */
    omciMibMeTrace(newObjP, ret);
    omciLogMeIdOnErr(MEID(newObjP), ret);

    return ret;
}

CmsRet multicastGemInterworkingTpObject_delete(
  MulticastGemInterworkingTpObject *objP)
{
    OmciMwObjInfo iObjInfo = {0};
    CmsRet ret = CMSRET_SUCCESS;

    initIObjInfo(iObjInfo, objP, NULL, NULL, NULL);

    /* Step: Actions. */

    /* Refer to notes in rutGpon_checkObjActionInModelPath(). */
    rutGpon_checkObjActionInModelPath(OID(objP),
      MEID(objP), OMCI_ACTION_DELETE);

    ret = (CmsRet)mwLL_mcastGemIwtpObj_delete(&iObjInfo, NULL);
    gotoOutOnErrMeKey("mwLL failed", OID(objP), MEID(objP), ret, out1);

    /* Step: Data model update after actions. */

    /* Remove GEM IWTP from GEM linked ME list. */
    omciDm_removeLinkedMe(MDMOID_GEM_PORT_NETWORK_CTP,
      objP->gemPortNetCtpConnPtr,
      MDMOID_MULTICAST_GEM_INTERWORKING_TP, MEID(objP));
    /* Delete linker. */
    omciDm_removeLinkerMeEntry(MDMOID_MULTICAST_GEM_INTERWORKING_TP,
      MEID(objP));

out1:
    /* Step: Log/Trace. */
    omciMibMeTrace(objP, ret);
    omciLogMeIdOnErr(MEID(objP), ret);

    return ret;
}

CmsRet trafficDescriptorObject_create(
  TrafficDescriptorObject *objP)
{
    CmsRet ret = CMSRET_SUCCESS;

    /* Step: Actions. */

    rutGpon_configTD(objP, FALSE);

    /* Step: Log/Trace. */
    omciMibMeTrace(objP, ret);
    omciLogMeIdOnErr(MEID(objP), ret);

    return ret;
}

CmsRet trafficDescriptorObject_set(
  TrafficDescriptorObject *newObjP,
  TrafficDescriptorObject *currObjP)
{
    UINT32 currMax = 0;
    UINT32 newMax = 0;
    CmsRet ret = CMSRET_SUCCESS;

    /* Step: Actions. */

    currMax = (currObjP->PIR > currObjP->CIR) ? currObjP->PIR : currObjP->CIR;
    newMax = (newObjP->PIR > newObjP->CIR) ? newObjP->PIR : newObjP->CIR;
    if (currMax != newMax)
    {
        rutGpon_configTD(newObjP, FALSE);
    }

    /* Step: Log/Trace. */
    omciMibMeTrace(newObjP, ret);
    omciLogMeIdOnErr(MEID(newObjP), ret);

    return ret;
}

CmsRet trafficDescriptorObject_delete(
  TrafficDescriptorObject *objP)
{
    CmsRet ret = CMSRET_SUCCESS;

    rutGpon_configTD(objP, TRUE);

    /* Step: Log/Trace. */
    omciMibMeTrace(objP, ret);
    omciLogMeIdOnErr(MEID(objP), ret);

    return ret;
}

CmsRet priorityQueueObject_set(
  PriorityQueueObject *newObjP,
  PriorityQueueObject *currObjP)
{
    OmciMwObjInfo iObjInfo = {0};
    PriorityQueueObjectAttr attrExecFlags = {._anyData = 0};
    PriorityQueueObjectAttr attrFailFlags = {._anyData = 0};
    OmciPQUpdateContext ctx = {0};
    CmsRet ret = CMSRET_SUCCESS;

    initIObjInfo(iObjInfo, newObjP, currObjP, &attrExecFlags, &attrFailFlags);

    /* Step: Construct ExecAttrFlags. */
    cmpIntAttrSetExecFlag(attrExecFlags, newObjP, currObjP,
      allocatedQueueSize);
    cmpIntAttrSetExecFlag(attrExecFlags, newObjP, currObjP,
      relatedPort);
    cmpIntAttrSetExecFlag(attrExecFlags, newObjP, currObjP,
      trafficSchedulerPtr);
    cmpIntAttrSetExecFlag(attrExecFlags, newObjP, currObjP,
      weight);
    cmpStrAttrSetExecFlag(attrExecFlags, newObjP, currObjP,
      packetDropQueueThr);
    cmpIntAttrSetExecFlag(attrExecFlags, newObjP, currObjP,
      dropPrecedenceColourMarking);

    /* Step: Actions. */
    if (isAnyExecAttrFlagSet(attrExecFlags) == TRUE)
    {
        /*
         * Construct MW context.
         * The ret from the following function also indicates the
         * dependency checking result.
         */
        ret = rutGpon_buildPQUpdateContext(newObjP, &ctx);
        gotoOutOnErrMeKey("buildPQUpdateContext() failed",
          OID(newObjP), MEID(newObjP), ret, out1);

        ret = (CmsRet)mwLL_priorityQueueObj_set(&iObjInfo, &ctx);
        omciLogMeIdMsgOnErr("mwLL failed", MEID(newObjP), ret);
        ret = getRetFromAttrFailFlags(ret, attrFailFlags);
    }

out1:
    /* Free context. */
    mibWrapper_checkAndFreeObj(ctx.us.tcontObjP);
    mibWrapper_checkAndFreeObj(ctx.us.tsObjP);
    mibWrapper_checkAndFreeObj(ctx.us.tdObjP);
    /* Step: Log/Trace. */
    omciMibMeExecTrace(newObjP, attrExecFlags._anyData,
      attrFailFlags._anyData, ret);
    omciLogMeIdOnErr(MEID(newObjP), ret);

    return ret;
}

CmsRet gemPortPmHistoryDataObject_get(
  GemPortPmHistoryDataObject *objP)
{
    OmciMwObjInfo iObjInfo = {0};
    CmsRet ret = CMSRET_SUCCESS_OBJECT_UNCHANGED;

    initIObjInfo(iObjInfo, objP, NULL, NULL, NULL);

    ret = (CmsRet)mwLL_gemPortPmHdObj_get(&iObjInfo, NULL);

    /* Log/Trace. */
    omciMibMeTrace(objP, ret);
    omciLogMeIdOnErr(MEID(objP), ret);

    return ret;
}

CmsRet gemPortPmHistoryData9844Object_get(
  GemPortPmHistoryData9844Object *objP)
{
    OmciMwObjInfo iObjInfo = {0};
    CmsRet ret = CMSRET_SUCCESS_OBJECT_UNCHANGED;

    initIObjInfo(iObjInfo, objP, NULL, NULL, NULL);

    ret = (CmsRet)mwLL_gemPortPmHd9844Obj_get(&iObjInfo, NULL);

    /* Log/Trace. */
    omciMibMeTrace(objP, ret);
    omciLogMeIdOnErr(MEID(objP), ret);

    return ret;
}

CmsRet galEthernetPmHistoryDataObject_get(
  GalEthernetPmHistoryDataObject *objP)
{
    OmciMwObjInfo iObjInfo = {0};
    CmsRet ret = CMSRET_SUCCESS_OBJECT_UNCHANGED;

    initIObjInfo(iObjInfo, objP, NULL, NULL, NULL);

    ret = (CmsRet)mwLL_galEthernetPmHdObj_get(&iObjInfo, NULL);

    /* Log/Trace. */
    omciMibMeTrace(objP, ret);
    omciLogMeIdOnErr(MEID(objP), ret);

    return ret;
}

CmsRet fecPmHistoryDataObject_get(
  FecPmHistoryDataObject *objP)
{
    OmciMwObjInfo iObjInfo = {0};
    CmsRet ret = CMSRET_SUCCESS_OBJECT_UNCHANGED;

    initIObjInfo(iObjInfo, objP, NULL, NULL, NULL);

    ret = (CmsRet)mwLL_fecPmHdObj_get(&iObjInfo, NULL);

    /* Log/Trace. */
    omciMibMeTrace(objP, ret);
    omciLogMeIdOnErr(MEID(objP), ret);

    return ret;
}

CmsRet enhancedFecPmHdObject_get(
  EnhancedFecPmHdObject *objP)
{
    OmciMwObjInfo iObjInfo = {0};
    CmsRet ret = CMSRET_SUCCESS_OBJECT_UNCHANGED;

    initIObjInfo(iObjInfo, objP, NULL, NULL, NULL);

    ret = (CmsRet)mwLL_enhancedFecPmHdObj_get(&iObjInfo, NULL);

    /* Log/Trace. */
    omciMibMeTrace(objP, ret);
    omciLogMeIdOnErr(MEID(objP), ret);

    return ret;
}

CmsRet xGponTcPmHistoryDataObject_get(
  XGponTcPmHistoryDataObject *objP)
{
    OmciMwObjInfo iObjInfo = {0};
    CmsRet ret = CMSRET_SUCCESS_OBJECT_UNCHANGED;

    initIObjInfo(iObjInfo, objP, NULL, NULL, NULL);

    ret = (CmsRet)mwLL_xGponTcPmHdObj_get(&iObjInfo, NULL);

    /* Log/Trace. */
    omciMibMeTrace(objP, ret);
    omciLogMeIdOnErr(MEID(objP), ret);

    return ret;
}

CmsRet enhancedTcPmHdObject_get(
  EnhancedTcPmHdObject *objP)
{
    OmciMwObjInfo iObjInfo = {0};
    CmsRet ret = CMSRET_SUCCESS_OBJECT_UNCHANGED;

    initIObjInfo(iObjInfo, objP, NULL, NULL, NULL);

    ret = (CmsRet)mwLL_enhancedTcPmHdObj_get(&iObjInfo, NULL);

    /* Log/Trace. */
    omciMibMeTrace(objP, ret);
    omciLogMeIdOnErr(MEID(objP), ret);

    return ret;
}

CmsRet xGponUsMgmtPmHistoryDataObject_get(
  XGponUsMgmtPmHistoryDataObject *objP)
{
    OmciMwObjInfo iObjInfo = {0};
    CmsRet ret = CMSRET_SUCCESS_OBJECT_UNCHANGED;

    initIObjInfo(iObjInfo, objP, NULL, NULL, NULL);

    ret = (CmsRet)mwLL_xGponUsMgmtPmHdObj_get(&iObjInfo, NULL);

    /* Log/Trace. */
    omciMibMeTrace(objP, ret);
    omciLogMeIdOnErr(MEID(objP), ret);

    return ret;
}

CmsRet xGponDsMgmtPmHistoryDataObject_get(
  XGponDsMgmtPmHistoryDataObject *objP)
{
    OmciMwObjInfo iObjInfo = {0};
    CmsRet ret = CMSRET_SUCCESS_OBJECT_UNCHANGED;

    initIObjInfo(iObjInfo, objP, NULL, NULL, NULL);

    ret = (CmsRet)mwLL_xGponDsMgmtPmHdObj_get(&iObjInfo, NULL);

    /* Log/Trace. */
    omciMibMeTrace(objP, ret);
    omciLogMeIdOnErr(MEID(objP), ret);

    return ret;
}

CmsRet energyConsumptionPmHistoryDataObject_get(
  EnergyConsumptionPmHistoryDataObject *objP)
{
    OmciMwObjInfo iObjInfo = {0};
    CmsRet ret = CMSRET_SUCCESS_OBJECT_UNCHANGED;

    initIObjInfo(iObjInfo, objP, NULL, NULL, NULL);

    ret = (CmsRet)mwLL_energyConsumptionPmHdObj_get(&iObjInfo, NULL);

    /* Log/Trace. */
    omciMibMeTrace(objP, ret);
    omciLogMeIdOnErr(MEID(objP), ret);

    return ret;
}

