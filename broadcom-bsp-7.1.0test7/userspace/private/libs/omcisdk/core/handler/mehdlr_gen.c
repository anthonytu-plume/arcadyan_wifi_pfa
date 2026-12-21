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
*      CRUD handlers for general purpose and PM OMCI MEs.
*
*****************************************************************************/

/* ---- Include Files ----------------------------------------------------- */

#include "owsvc_api.h"
#include "me_handlers.h"
#include "omci_pm_api.h"


/* ---- Private Constants and Types --------------------------------------- */


/* ---- Macro API definitions --------------------------------------------- */

#define isTodUpdated(_n, _c) \
  (omciUtl_strcmp((_n)->timeInfo, (_c)->timeInfo) != 0)

/* Clear Accumulation Disable bit 16, the action bit. */
#define clearGlobalClearActionBit(_obj, _buf) \
{ \
    char tmp[3] = {0}; \
    char *newCbP = omciMem_strdup((_obj)->controlBlock); \
 \
    if (newCbP != NULL) \
    { \
        if (strlen(newCbP) >= 14) \
        { \
            snprintf(tmp, sizeof(tmp), "%02x", (_buf)[6] & 0x7F); \
            newCbP[12] = tmp[0]; \
            newCbP[13] = tmp[1]; \
            omciMem_strrep((_obj)->controlBlock, newCbP); \
        } \
        omciMem_free(newCbP); \
    } \
}


/* ---- Private Function Prototypes --------------------------------------- */


/* ---- Private Variables ------------------------------------------------- */


/* ---- Functions --------------------------------------------------------- */

CmsRet uniGObject_set(
  UniGObject *newObjP,
  UniGObject *currObjP)
{
    UniGObjectAttr attrExecFlags = {._anyData = 0};
    UniGObjectAttr attrFailFlags = {._anyData = 0};
    OmciMwObjInfo iObjInfo = {0};
    CmsRet ret = CMSRET_SUCCESS;

    initIObjInfo(iObjInfo, newObjP, currObjP,
      &attrExecFlags, &attrFailFlags);

    /* Step: Construct ExecAttrFlags. */
    cmpIntAttrSetExecFlag(attrExecFlags, newObjP, currObjP, adminState);

    /* Step: Actions. */
    if (isAnyExecAttrFlagSet(attrExecFlags) == TRUE)
    {
        ret = (CmsRet)mwHL_uniGObj_set(&iObjInfo);
        omciLogMeIdMsgOnErr("mwHL failed", MEID(newObjP), ret);

        ret = getRetFromAttrFailFlags(ret, attrFailFlags);
    }

    /* Step: Log/Trace. */
    omciMibMeExecTrace(newObjP, attrExecFlags._anyData,
      attrFailFlags._anyData, ret);
    omciLogMeIdOnErr(MEID(newObjP), ret);

    return ret;
}

CmsRet oltGObject_set(
  OltGObject *newObjP,
  OltGObject *currObjP)
{
    OltGObjectAttr attrExecFlags = {._anyData = 0};
    OltGObjectAttr attrFailFlags = {._anyData = 0};
    OmciMwObjInfo iObjInfo = {0};
    CmsRet ret = CMSRET_SUCCESS;

    initIObjInfo(iObjInfo, newObjP, currObjP,
      &attrExecFlags, &attrFailFlags);

    /* Step: Construct ExecAttrFlags. */
    if (isTodUpdated(newObjP, currObjP))
    {
        setExecAttrFlag(attrExecFlags, timeInfo);
    }

    /* Step: Actions. */
    if (isAnyExecAttrFlagSet(attrExecFlags) == TRUE)
    {
        ret = (CmsRet)mwLL_oltGObj_set(&iObjInfo, NULL);
        omciLogMeIdMsgOnErr("mwLL failed", MEID(newObjP), ret);

        ret = getRetFromAttrFailFlags(ret, attrFailFlags);
    }

    /* Step: Log/Trace. */
    omciMibMeExecTrace(newObjP, attrExecFlags._anyData,
      attrFailFlags._anyData, ret);
    omciLogMeIdOnErr(MEID(newObjP), ret);

    return ret;
}

CmsRet OnuRemoteDebugObject_set(
  OnuRemoteDebugObject *newObjP,
  OnuRemoteDebugObject *currObjP __attribute__((unused)))
{
    OnuRemoteDebugObjectAttr attrExecFlags = {._anyData = 0};
    OnuRemoteDebugObjectAttr attrFailFlags = {._anyData = 0};
    OmciMwObjInfo iObjInfo = {0};
    CmsRet ret = CMSRET_SUCCESS;

    initIObjInfo(iObjInfo, newObjP, currObjP,
      &attrExecFlags, &attrFailFlags);

    /* Step: Construct ExecAttrFlags. TBA. */
    setExecAttrFlag(attrExecFlags, command);

    /* Step: Actions. */
    if (isAnyExecAttrFlagSet(attrExecFlags) == TRUE)
    {
        ret = (CmsRet)mwLL_onuRemoteDebugObj_set(&iObjInfo, NULL);
        omciLogMeIdMsgOnErr("mwLL failed", MEID(newObjP), ret);

        ret = getRetFromAttrFailFlags(ret, attrFailFlags);
    }

    /* Step: Log/Trace. */
    omciMibMeExecTrace(newObjP, attrExecFlags._anyData,
      attrFailFlags._anyData, ret);
    omciLogMeIdOnErr(MEID(newObjP), ret);

    return ret;
}

CmsRet tr069ManagementServerObject_create(
  Tr069ManagementServerObject *objP)
{
    OmciMwObjInfo iObjInfo = {0};
    CmsRet ret = CMSRET_SUCCESS;

    initIObjInfo(iObjInfo, objP, NULL, NULL, NULL);

    /* Step: Actions. */
    ret = (CmsRet)mwLL_tr069MgmtServerObj_create(&iObjInfo, NULL);
    omciLogMeIdMsgOnErr("mwLL failed", MEID(objP), ret);

    /* Step: Log/Trace. */
    omciMibMeTrace(objP, ret);
    omciLogMeIdOnErr(MEID(objP), ret);

    return ret;
}

CmsRet tr069ManagementServerObject_set(
  Tr069ManagementServerObject *newObjP,
  Tr069ManagementServerObject *currObjP __attribute__((unused)))
{
    Tr069ManagementServerObjectAttr attrExecFlags = {._anyData = 0};
    Tr069ManagementServerObjectAttr attrFailFlags = {._anyData = 0};
    OmciMwObjInfo iObjInfo = {0};
    CmsRet ret = CMSRET_SUCCESS;

    initIObjInfo(iObjInfo, newObjP, currObjP,
      &attrExecFlags, &attrFailFlags);

    /* Step: Construct ExecAttrFlags. TBA. */

    /* Step: Actions. */
    ret = (CmsRet)mwLL_tr069MgmtServerObj_set(&iObjInfo, NULL);
    omciLogMeIdMsgOnErr("mwLL failed", MEID(newObjP), ret);
    ret = getRetFromAttrFailFlags(ret, attrFailFlags);

    /* Step: Log/Trace. */
    omciMibMeExecTrace(newObjP, attrExecFlags._anyData,
      attrFailFlags._anyData, ret);
    omciLogMeIdOnErr(MEID(newObjP), ret);

    return ret;
}

CmsRet tr069ManagementServerObject_delete(
  Tr069ManagementServerObject *objP)
{
    OmciMwObjInfo iObjInfo = {0};
    CmsRet ret = CMSRET_SUCCESS;

    initIObjInfo(iObjInfo, objP, NULL, NULL, NULL);

    /* Step: Actions. */
    ret = (CmsRet)mwLL_tr069MgmtServerObj_delete(&iObjInfo, NULL);
    omciLogMeIdMsgOnErr("mwLL failed", MEID(objP), ret);

    /* Step: Log/Trace. */
    omciMibMeTrace(objP, ret);
    omciLogMeIdOnErr(MEID(objP), ret);

    return ret;
}

CmsRet classicPmHdObject_create(PmHdObjCmnHdr_t *objP)
{
    CmsRet ret = CMSRET_SUCCESS;

    /* Attribute validation. */

    if ((OID(objP) == MDMOID_ENERGY_CONSUMPTION_PM_HISTORY_DATA) &&
      (MEID(objP) != 0))
    {
        /* The ME ID must be 0. */
        ret = CMSRET_INVALID_ARGUMENTS;
        omciLog_error("Invalid meId=%u", MEID(objP));
        goto out1;
    }

    /* Step: Actions. */
    ret = pmapi_pm_createObject(objP->_oid, MEID(objP), 0, objP->thrDataId);

out1:
    /* Step: Log/Trace. */
    omciMibMeTrace(objP, ret);
    omciLogMeIdOnErr(MEID(objP), ret);

    return ret;
}

CmsRet classicPmHdObject_set(PmHdObjCmnHdr_t *newObjP,
  PmHdObjCmnHdr_t *currObjP __attribute__((unused)))
{
    CmsRet ret = CMSRET_SUCCESS;

    /* Step: Actions. */
    pmapi_pm_setObject(newObjP->_oid, MEID(newObjP), newObjP->thrDataId);

    /* Step: Log/Trace. */
    omciMibMeTrace(newObjP, ret);
    omciLogMeIdOnErr(MEID(newObjP), ret);

    return ret;
}

CmsRet classicPmHdObject_delete(PmHdObjCmnHdr_t *objP)
{
    CmsRet ret = CMSRET_SUCCESS;

    /* Step: Actions. */
    pmapi_pm_deleteObject(objP->_oid, MEID(objP));

    /* Step: Log/Trace. */
    omciMibMeTrace(objP, ret);
    omciLogMeIdOnErr(MEID(objP), ret);

    return ret;
}

CmsRet extPmHdObject_create(
  EthFrameExtPmCmnHdr_t *objP)
{
    UINT32 bufSize = 0;
    UINT8 *buf = NULL;
    CmsRet ret = CMSRET_SUCCESS;

    /* Step: Actions. */
    (void)omciUtl_hexStringToBinaryBuf(objP->controlBlock, &buf, &bufSize);
    if (bufSize != OMCI_EXTPM_CONTROL_BLOCK_SIZE)
    {
        omciLog_error("Invalid bufSize=%u, expecting %u",
          bufSize, OMCI_EXTPM_CONTROL_BLOCK_SIZE);
        ret = CMSRET_INVALID_ARGUMENTS;
        goto out1;
    }

    ret = pmapi_extPm_createObject(objP->_oid, MEID(objP), buf);

    /* Clear Accumulation Disable bit 16, the action bit. */
    if ((buf[6] & 0x80) != 0)
    {
        clearGlobalClearActionBit(objP, buf);
    }

out1:
    omciMem_free(buf);

    /* Step: Log/Trace. */
    omciMibMeTrace(objP, ret);
    omciLogMeIdOnErr(MEID(objP), ret);

    return ret;
}

CmsRet extPmHdObject_set(EthFrameExtPmCmnHdr_t *newObjP,
  EthFrameExtPmCmnHdr_t *currObjP __attribute__((unused)))
{
    EthernetFrameExtendedPMObjectAttr attrFailFlags = {._anyData = 0};
    CmsRet ret = CMSRET_SUCCESS;
    UINT32 bufSize = 0;
    UINT8 *buf = NULL;

    /* Step: Actions. */
    (void)omciUtl_hexStringToBinaryBuf(newObjP->controlBlock, &buf, &bufSize);
    if (bufSize != OMCI_EXTPM_CONTROL_BLOCK_SIZE)
    {
        ret = CMSRET_INVALID_ARGUMENTS;
        setAttrFailFlagOnErrMsg(&attrFailFlags, controlBlock,
          ret, MEID(newObjP), "hexStringToBinaryBuf() failed");
        omciLog_error("Invalid bufSize=%u, expecting %u",
          bufSize, OMCI_EXTPM_CONTROL_BLOCK_SIZE);
        goto out1;
    }

    pmapi_extPm_setObject(newObjP->_oid, MEID(newObjP), buf);

    /* Clear Accumulation Disable bit 16, the action bit. */
    if ((buf[6] & 0x80) != 0)
    {
        clearGlobalClearActionBit(newObjP, buf);
    }

out1:
    omciMem_free(buf);

    ret = getRetFromAttrFailFlags(ret, attrFailFlags);

    /* Step: Log/Trace. */
    omciMibMeTrace(newObjP, ret);
    omciLogMeIdOnErr(MEID(newObjP), ret);

    return ret;
}

CmsRet extPmHdObject_delete(EthFrameExtPmCmnHdr_t *objP)
{
    CmsRet ret = CMSRET_SUCCESS;

    /* Step: Actions. */
    pmapi_pm_deleteObject(objP->_oid, MEID(objP));

    /* Step: Log/Trace. */
    omciMibMeTrace(objP, ret);
    omciLogMeIdOnErr(MEID(objP), ret);

    return ret;
}

CmsRet cmnPmThrObject_create(
  ThrDataCmnHdr_t *objP)
{
    CmsRet ret = CMSRET_SUCCESS;

    /* Step: Actions. */
    pmapi_th_createObject(objP->_oid, MEID(objP), (void*)objP);

    /* Step: Log/Trace. */
    omciMibMeTrace(objP, ret);
    omciLogMeIdOnErr(MEID(objP), ret);

    return ret;
}

CmsRet cmnPmThrObject_set(
  ThrDataCmnHdr_t *newObjP,
  ThrDataCmnHdr_t *currObjP __attribute__((unused)))
{
    CmsRet ret = CMSRET_SUCCESS;

    /* Step: Actions. */
    pmapi_th_setObject(newObjP->_oid, MEID(newObjP), (void*)newObjP);

    /* Step: Log/Trace. */
    omciMibMeTrace(newObjP, ret);
    omciLogMeIdOnErr(MEID(newObjP), ret);

    return ret;
}

CmsRet cmnPmThrObject_delete(
  ThrDataCmnHdr_t *objP)
{
    CmsRet ret = CMSRET_SUCCESS;

    /* Step: Actions. */
    pmapi_th_deleteObject(objP->_oid, MEID(objP));

    /* Step: Log/Trace. */
    omciMibMeTrace(objP, ret);
    omciLogMeIdOnErr(MEID(objP), ret);

    return ret;
}
