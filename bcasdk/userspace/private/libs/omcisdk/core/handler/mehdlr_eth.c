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
*      CRUD handlers for Ethernet related OMCI MEs.
*
*****************************************************************************/

/* ---- Include Files ----------------------------------------------------- */

#include "owsvc_api.h"
#include "omcimwhl_api.h"
#include "omcimwll_api.h"
#include "omci_dm_util.h"


/* ---- Private Constants and Types --------------------------------------- */


/* ---- Macro API definitions --------------------------------------------- */


/* ---- Private Function Prototypes --------------------------------------- */


/* ---- Private Variables ------------------------------------------------- */


/* ---- Functions --------------------------------------------------------- */

/* Triggered internally when re-creating the default OMCI MIB. */
CmsRet virtualEthernetInterfacePointObject_create(
  VirtualEthernetInterfacePointObject *objP)
{
    OmciMwObjInfo iObjInfo = {0};
    CmsRet ret = CMSRET_SUCCESS;

    /* Skip if dummy VEIP. */
    if (omciCfg_isDummyVeipMeInst(MEID(objP)) == TRUE)
    {
        omciLog_debug("Skip dummy uni(%u,%u)", OID(objP), MEID(objP));
        return CMSRET_SUCCESS;
    }

    initIObjInfo(iObjInfo, objP, NULL, NULL, NULL);

    /* Step: Actions. */
    ret = (CmsRet)mwLL_veipObj_create(&iObjInfo, NULL);

    /* Step: Log/Trace. */
    omciMibMeTrace(objP, ret);
    omciLogMeIdOnErr(MEID(objP), ret);

    return ret;
}

CmsRet virtualEthernetInterfacePointObject_set(
  VirtualEthernetInterfacePointObject *newObjP,
  VirtualEthernetInterfacePointObject *currObjP)
{
    VirtualEthernetInterfacePointObjectAttr attrExecFlags = {._anyData = 0};
    VirtualEthernetInterfacePointObjectAttr attrFailFlags = {._anyData = 0};
    OmciMwObjInfo iObjInfo = {0};
    CmsRet ret = CMSRET_SUCCESS;

    /* Skip if dummy VEIP. */
    if (omciCfg_isDummyVeipMeInst(MEID(newObjP)) == TRUE)
    {
        omciLog_debug("Skip dummy uni(%u,%u)", OID(newObjP), MEID(newObjP));
        return CMSRET_SUCCESS;
    }

    initIObjInfo(iObjInfo, newObjP, currObjP,
      &attrExecFlags, &attrFailFlags);

    /* Step: Construct ExecAttrFlags. */
    cmpIntAttrSetExecFlag(attrExecFlags, newObjP, currObjP, adminState);

    /* Step: Data model update before actions. */
    if (attrExecFlags.adminState != 0)
    {
        omciDm_setUniEntryNewOmciConfigState(OID(newObjP),
          MEID(newObjP), TRUE);
    }

    /* Step: Actions. */
    ret = (CmsRet)mwLL_veipObj_set(&iObjInfo, NULL);
    omciLogMeIdMsgOnErr("mwLL failed", MEID(newObjP), ret);
    ret = getRetFromAttrFailFlags(ret, attrFailFlags);

    /* Step: Log/Trace. */
    omciMibMeExecTrace(newObjP, attrExecFlags._anyData,
      attrFailFlags._anyData, ret);
    omciLogMeIdOnErr(MEID(newObjP), ret);

    return ret;
}

/* Triggered internally when re-creating the default OMCI MIB. */
CmsRet virtualEthernetInterfacePointObject_delete(
  VirtualEthernetInterfacePointObject *objP)
{
    OmciMwObjInfo iObjInfo = {0};
    CmsRet ret = CMSRET_SUCCESS;

    /* Skip if dummy VEIP. */
    if (omciCfg_isDummyVeipMeInst(MEID(objP)) == TRUE)
    {
        omciLog_debug("Skip dummy uni(%u,%u)", OID(objP), MEID(objP));
        return CMSRET_SUCCESS;
    }

    initIObjInfo(iObjInfo, objP, NULL, NULL, NULL);

    /* Step: Actions. */
    ret = (CmsRet)mwLL_veipObj_delete(&iObjInfo, NULL);

    /* Step: Log/Trace. */
    omciMibMeTrace(objP, ret);
    omciLogMeIdOnErr(MEID(objP), ret);

    return ret;
}

CmsRet pptpEthernetUniObject_set(
  PptpEthernetUniObject *newObjP,
  PptpEthernetUniObject *currObjP)
{
    PptpEthernetUniObjectAttr attrExecFlags = {._anyData = 0};
    PptpEthernetUniObjectAttr attrFailFlags = {._anyData = 0};
    OmciMwObjInfo iObjInfo = {0};
    CmsRet ret = CMSRET_SUCCESS;

    initIObjInfo(iObjInfo, newObjP, currObjP,
      &attrExecFlags, &attrFailFlags);

    /* Step: Construct ExecAttrFlags. */
    cmpIntAttrSetExecFlag(attrExecFlags, newObjP, currObjP, arc);
    cmpIntAttrSetExecFlag(attrExecFlags, newObjP, currObjP, arcInterval);
    cmpIntAttrSetExecFlag(attrExecFlags, newObjP, currObjP, adminState);
    cmpIntAttrSetExecFlag(attrExecFlags, newObjP, currObjP, autoDetectConfig);
    cmpIntAttrSetExecFlag(attrExecFlags, newObjP, currObjP, loopbackConfig);
    cmpIntAttrSetExecFlag(attrExecFlags, newObjP, currObjP, maxFrameSize);

    /* Step: Data model update before actions. */
    if (attrExecFlags.adminState != 0)
    {
        omciDm_setUniEntryNewOmciConfigState(OID(newObjP),
          MEID(newObjP), TRUE);
    }

    /* Step: Actions. */
    if (isAnyExecAttrFlagSet(attrExecFlags) == TRUE)
    {
        ret = (CmsRet)mwHL_pptpEthernetUniObj_set(&iObjInfo);
        omciLogMeIdMsgOnErr("mwHL failed", MEID(newObjP), ret);

        ret = getRetFromAttrFailFlags(ret, attrFailFlags);
    }

    /* Step: Log/Trace. */
    omciMibMeExecTrace(newObjP, attrExecFlags._anyData,
      attrFailFlags._anyData, ret);
    omciLogMeIdOnErr(MEID(newObjP), ret);

    return ret;
}

/* Triggered internally when re-creating the default OMCI MIB. */
CmsRet pptpEthernetUniObject_delete(
  PptpEthernetUniObject *objP)
{
    OmciMwObjInfo iObjInfo = {0};
    CmsRet ret = CMSRET_SUCCESS;

    initIObjInfo(iObjInfo, objP, NULL, NULL, NULL);

    /* Step: Actions. */
    ret = (CmsRet)mwLL_pptpEthernetUniObj_delete(&iObjInfo, NULL);

    /* Step: Log/Trace. */
    omciMibMeTrace(objP, ret);
    omciLogMeIdOnErr(MEID(objP), ret);

    return ret;
}

CmsRet pptpEthernetUniObject_get(
  PptpEthernetUniObject *objP)
{
    PptpEthernetUniObjectAttr attrExecFlags = {._anyData = 0};
    PptpEthernetUniObjectAttr attrFailFlags = {._anyData = 0};
    OmciMwObjInfo iObjInfo = {0};
    CmsRet ret = CMSRET_SUCCESS_OBJECT_UNCHANGED;

    initIObjInfo(iObjInfo, objP, NULL,
      &attrExecFlags, &attrFailFlags);

    /* Step: Construct ExecAttrFlags. */
    setExecAttrFlag(attrExecFlags, configInd);

    /* Step: Actions. */
    if (isAnyExecAttrFlagSet(attrExecFlags) == TRUE)
    {
        ret = (CmsRet)mwLL_pptpEthernetUniObj_get(&iObjInfo, NULL);
        omciLogMeIdMsgOnErr("mwLL failed", MEID(objP), ret);

        ret = getRetFromAttrFailFlags(ret, attrFailFlags);
    }

    /* Log/Trace. */
    omciMibMeExecTrace(objP, attrExecFlags._anyData,
      attrFailFlags._anyData, ret);
    omciLogMeIdOnErr(MEID(objP), ret);

    return ret;
}

CmsRet ethernetPmHistoryDataObject_get(
  EthernetPmHistoryDataObject *objP)
{
    OmciMwObjInfo iObjInfo = {0};
    CmsRet ret = CMSRET_SUCCESS;

    initIObjInfo(iObjInfo, objP, NULL, NULL, NULL);

    /* Step: Actions. */
    ret = (CmsRet)mwLL_ethernetPmHdObj_get(&iObjInfo, NULL);

    /* Log/Trace. */
    omciMibMeTrace(objP, ret);
    omciLogMeIdOnErr(MEID(objP), ret);

    return ret;
}

CmsRet ethernetPmHistoryData2Object_get(
  EthernetPmHistoryData2Object *objP)
{
    OmciMwObjInfo iObjInfo = {0};
    CmsRet ret = CMSRET_SUCCESS;

    initIObjInfo(iObjInfo, objP, NULL, NULL, NULL);

    /* Step: Actions. */
    ret = (CmsRet)mwLL_ethernetPmHd2Obj_get(&iObjInfo, NULL);

    /* Log/Trace. */
    omciMibMeTrace(objP, ret);
    omciLogMeIdOnErr(MEID(objP), ret);

    return ret;
}

CmsRet ethernetPmHistoryData3Object_get(
  EthernetPmHistoryData3Object *objP)
{
    OmciMwObjInfo iObjInfo = {0};
    CmsRet ret = CMSRET_SUCCESS;

    initIObjInfo(iObjInfo, objP, NULL, NULL, NULL);

    /* Step: Actions. */
    ret = (CmsRet)mwLL_ethernetPmHd3Obj_get(&iObjInfo, NULL);

    /* Log/Trace. */
    omciMibMeTrace(objP, ret);
    omciLogMeIdOnErr(MEID(objP), ret);

    return ret;
}

CmsRet upstreamEthernetFramePmHistoryDataObject_get(
  UpstreamEthernetFramePmHistoryDataObject *objP)
{
    OmciMwObjInfo iObjInfo = {0};
    CmsRet ret = CMSRET_SUCCESS;

    initIObjInfo(iObjInfo, objP, NULL, NULL, NULL);

    /* Step: Actions. */
    ret = (CmsRet)mwLL_upstreamEthernetFramePmHdObj_get(&iObjInfo, NULL);

    /* Log/Trace. */
    omciMibMeTrace(objP, ret);
    omciLogMeIdOnErr(MEID(objP), ret);

    return ret;
}

CmsRet downstreamEthernetFramePmHistoryDataObject_get(
  DownstreamEthernetFramePmHistoryDataObject *objP)
{
    OmciMwObjInfo iObjInfo = {0};
    CmsRet ret = CMSRET_SUCCESS;

    initIObjInfo(iObjInfo, objP, NULL, NULL, NULL);

    /* Step: Actions. */
    ret = (CmsRet)mwLL_downstreamEthernetFramePmHdObj_get(&iObjInfo, NULL);

    /* Log/Trace. */
    omciMibMeTrace(objP, ret);
    omciLogMeIdOnErr(MEID(objP), ret);

    return ret;
}

CmsRet ethernetFrameExtendedPMObject_get(
  EthernetFrameExtendedPMObject *objP)
{
    OmciMwObjInfo iObjInfo = {0};
    CmsRet ret = CMSRET_SUCCESS;

    initIObjInfo(iObjInfo, objP, NULL, NULL, NULL);

    /* Step: Actions. */
    ret = (CmsRet)mwLL_ethernetFrameExtendedPMObj_get(&iObjInfo, NULL);

    /* Log/Trace. */
    omciMibMeTrace(objP, ret);
    omciLogMeIdOnErr(MEID(objP), ret);

    return ret;
}

CmsRet ethernetFrameExtendedPM64BitObject_get(
  EthernetFrameExtendedPM64BitObject *objP)
{
    OmciMwObjInfo iObjInfo = {0};
    CmsRet ret = CMSRET_SUCCESS;

    initIObjInfo(iObjInfo, objP, NULL, NULL, NULL);

    /* Step: Actions. */
    ret = (CmsRet)mwLL_ethernetFrameExtendedPM64BitObj_get(&iObjInfo, NULL);

    /* Log/Trace. */
    omciMibMeTrace(objP, ret);
    omciLogMeIdOnErr(MEID(objP), ret);

    return ret;
}

