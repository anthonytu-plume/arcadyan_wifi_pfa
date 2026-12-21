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
*      CRUD handlers for voice related OMCI MEs.
*
*****************************************************************************/

#ifdef DMP_X_ITU_ORG_VOICE_1

#include "owsvc_api.h"
#include "omcimwhl_voiceapi.h"
#include "omcimwll_voiceapi.h"
#include "rut_mib_lkup.h"
#include "omci_dm_util.h"
#include "rut_gpon_voice.h"
#include "omci_crud_api.h"


CmsRet pptpPotsUniObject_set(
  PptpPotsUniObject *newObjP,
  PptpPotsUniObject *currObjP __attribute__((unused)))
{
    PptpPotsUniObjectAttr attrExecFlags = {._anyData = 0};
    PptpPotsUniObjectAttr attrFailFlags = {._anyData = 0};
    OmciMwObjInfo iObjInfo = {0};
    CmsRet ret = CMSRET_SUCCESS;

    initIObjInfo(iObjInfo, newObjP, currObjP,
      &attrExecFlags, &attrFailFlags);

    /* Step: Construct ExecAttrFlags. */
    cmpIntAttrSetExecFlag(attrExecFlags, newObjP, currObjP, adminState);
    cmpIntAttrSetExecFlag(attrExecFlags, newObjP, currObjP, impedance);
    cmpIntAttrSetExecFlag(attrExecFlags, newObjP, currObjP, rxGain);
    cmpIntAttrSetExecFlag(attrExecFlags, newObjP, currObjP, txGain);

    /* Step: Actions. */
    ret = (CmsRet)mwLL_pptpPotsUniObj_set(&iObjInfo, NULL);
    omciLogMeIdMsgOnErr("mwLL failed", MEID(newObjP), ret);
    /* ret = getRetFromAttrFailFlags(ret, attrFailFlags); */

    /* Step: Log/Trace. */
    omciMibMeExecTrace(newObjP, attrExecFlags._anyData,
      attrFailFlags._anyData, ret);
    omciLogMeIdOnErr(MEID(newObjP), ret);

    return ret;
}

CmsRet voIpMediaProfileObject_create(
  VoIpMediaProfileObject *objP)
{
    CmsRet ret = CMSRET_SUCCESS;

    /* Reuse the Set handler. */
    ret = voIpMediaProfileObject_set(objP, NULL);

    return ret;
}

CmsRet voIpMediaProfileObject_set(
  VoIpMediaProfileObject *newObjP,
  VoIpMediaProfileObject *currObjP __attribute__((unused)))
{
    VoIpMediaProfileObjectAttr attrExecFlags = {._anyData = 0};
    VoIpMediaProfileObjectAttr attrFailFlags = {._anyData = 0};
    OmciMwObjInfo iObjInfo = {0};
    CmsRet ret = CMSRET_SUCCESS;

    initIObjInfo(iObjInfo, newObjP, currObjP,
      &attrExecFlags, &attrFailFlags);

    /* Step: Construct ExecAttrFlags. TBA. */

    /* Step: Actions. */
    ret = (CmsRet)mwHL_voIpMediaProfileObj_set(&iObjInfo);
    omciLogMeIdMsgOnErr("mwLL failed", MEID(newObjP), ret);
    /* ret = getRetFromAttrFailFlags(ret, attrFailFlags); */

    /* Step: Log/Trace. */
    omciMibMeExecTrace(newObjP, attrExecFlags._anyData,
      attrFailFlags._anyData, ret);
    omciLogMeIdOnErr(MEID(newObjP), ret);

    return ret;
}

CmsRet voIpVoiceCtpObject_create(
  VoIpVoiceCtpObject *objP)
{
    CmsRet ret = CMSRET_SUCCESS;

    /* Step: Data model update. */

    if (rutMib_isObjectExisted(MDMOID_PPTP_POTS_UNI,
      objP->pptpPointer) == TRUE)
    {
        omciDm_addLinkedMe(MDMOID_PPTP_POTS_UNI, objP->pptpPointer,
          MDMOID_VO_IP_VOICE_CTP, MEID(objP));
    }
    else
    {
        ret = CMSRET_INVALID_ARGUMENTS;
        omciLog_error("ME pointer not exist, oidMeId(%u,%u)",
          MDMOID_PPTP_POTS_UNI, objP->pptpPointer);
    }

    /* Step: Log/Trace. */
    omciMibMeTrace(objP, ret);
    omciLogMeIdOnErr(MEID(objP), ret);

    return ret;
}

CmsRet voIpVoiceCtpObject_set(
  VoIpVoiceCtpObject *newObjP,
  VoIpVoiceCtpObject *currObjP __attribute__((unused)))
{
    CmsRet ret = CMSRET_SUCCESS;

    if (newObjP->signallingCode != VOIP_VOICE_CTP_LOOP_START)
    {
        ret = CMSRET_REQUEST_DENIED;
    }

    /* Step: Log/Trace. */
    omciMibMeTrace(newObjP, ret);
    omciLogMeIdOnErr(MEID(newObjP), ret);

    return ret;
}

CmsRet voIpVoiceCtpObject_delete(
  VoIpVoiceCtpObject *objP)
{
    CmsRet ret = CMSRET_SUCCESS;

    /* Step: Data model update. */

    if (rutMib_isObjectExisted(MDMOID_PPTP_POTS_UNI,
      objP->pptpPointer) == TRUE)
    {
        omciDm_removeLinkedMe(MDMOID_PPTP_POTS_UNI, objP->pptpPointer,
          MDMOID_VO_IP_VOICE_CTP, MEID(objP));
    }

    /* Step: Log/Trace. */
    omciMibMeTrace(objP, ret);
    omciLogMeIdOnErr(MEID(objP), ret);

    return ret;
}

CmsRet voiceServiceObject_create(
  VoiceServiceProfileObject *objP)
{
    CmsRet ret = CMSRET_SUCCESS;

    /* Reuse the Set handler. */
    ret = voiceServiceObject_set(objP, NULL);

    return ret;
}

CmsRet voiceServiceObject_set(
  VoiceServiceProfileObject *newObjP,
  VoiceServiceProfileObject *currObjP __attribute__((unused)))
{
    VoiceServiceProfileObjectAttr attrExecFlags = {._anyData = 0};
    VoiceServiceProfileObjectAttr attrFailFlags = {._anyData = 0};
    OmciMwObjInfo iObjInfo = {0};
    CmsRet ret = CMSRET_SUCCESS;

    initIObjInfo(iObjInfo, newObjP, currObjP,
      &attrExecFlags, &attrFailFlags);

    /* Step: Construct ExecAttrFlags. TBA. */

    /* Step: Actions. */
    ret = (CmsRet)mwHL_voiceServiceObj_set(&iObjInfo);
    omciLogMeIdMsgOnErr("mwHL failed", MEID(newObjP), ret);
    /* ret = getRetFromAttrFailFlags(ret, attrFailFlags); */

    /* Step: Log/Trace. */
    omciMibMeExecTrace(newObjP, attrExecFlags._anyData,
      attrFailFlags._anyData, ret);
    omciLogMeIdOnErr(MEID(newObjP), ret);

    return ret;
}

CmsRet rtpProfileDataObject_create(
  RtpProfileDataObject *objP)
{
    CmsRet ret = CMSRET_SUCCESS;

    /* Reuse the Set handler. */
    ret = rtpProfileDataObject_set(objP, NULL);

    return ret;
}

CmsRet rtpProfileDataObject_set(
  RtpProfileDataObject *newObjP,
  RtpProfileDataObject *currObjP __attribute__((unused)))
{
    RtpProfileDataObjectAttr attrExecFlags = {._anyData = 0};
    RtpProfileDataObjectAttr attrFailFlags = {._anyData = 0};
    OmciMwObjInfo iObjInfo = {0};
    CmsRet ret = CMSRET_SUCCESS;

    initIObjInfo(iObjInfo, newObjP, currObjP,
      &attrExecFlags, &attrFailFlags);

    /* Step: Construct ExecAttrFlags. TBA. */

    /* Step: Actions. */
    ret = (CmsRet)mwHL_rtpProfileDataObj_set(&iObjInfo);
    omciLogMeIdMsgOnErr("mwHL failed", MEID(newObjP), ret);
    /* ret = getRetFromAttrFailFlags(ret, attrFailFlags); */

    /* Step: Log/Trace. */
    omciMibMeExecTrace(newObjP, attrExecFlags._anyData,
      attrFailFlags._anyData, ret);
    omciLogMeIdOnErr(MEID(newObjP), ret);

    return ret;
}

CmsRet rtpPmHistoryDataObject_get(
  RtpPmHistoryDataObject *objP)
{
    OmciMwObjInfo iObjInfo = {0};
    CmsRet ret = CMSRET_SUCCESS_OBJECT_UNCHANGED;

    initIObjInfo(iObjInfo, objP, NULL, NULL, NULL);

    ret = (CmsRet)mwLL_rtpPmHistoryDataObj_get(&iObjInfo, NULL);
    omciLogMeIdMsgOnErr("mwLL failed", MEID(objP), ret);

    /* Log/Trace. */
    omciMibMeTrace(objP, ret);
    omciLogMeIdOnErr(MEID(objP), ret);

    return ret;
}

CmsRet voIpConfigDataObject_set(
  VoIpConfigDataObject *newObjP,
  VoIpConfigDataObject *currObjP __attribute__((unused)))
{
    OmciMwObjInfo iObjInfo = {0};
    CmsRet ret = CMSRET_SUCCESS;

    initIObjInfo(iObjInfo, newObjP, currObjP, NULL, NULL);

    /* Step: Actions. */
    ret = (CmsRet)mwLL_voIpConfigDataObj_set(&iObjInfo, NULL);
    omciLogMeIdMsgOnErr("mwLL failed", MEID(newObjP), ret);

    /* Step: Log/Trace. */
    omciMibMeTrace(newObjP, ret);
    omciLogMeIdOnErr(MEID(newObjP), ret);

    return ret;
}

#ifdef DMP_X_ITU_ORG_VOICE_SIP_1

CmsRet sipUserDataObject_create(SipUserDataObject *objP)
{
    CmsRet ret = CMSRET_SUCCESS;

    /* Step: Data model update. */

    if (rutMib_isObjectExisted(MDMOID_PPTP_POTS_UNI,
      objP->pptpPointer) == TRUE)
    {
        omciDm_addLinkedMe(MDMOID_PPTP_POTS_UNI, objP->pptpPointer,
          MDMOID_SIP_USER_DATA, MEID(objP));
    }
    else
    {
        ret = CMSRET_INVALID_ARGUMENTS;
        omciLog_error("ME pointer not exist, oidMeId(%u,%u)",
          MDMOID_PPTP_POTS_UNI, objP->pptpPointer);
    }

    /* Step: Log/Trace. */
    omciMibMeTrace(objP, ret);
    omciLogMeIdOnErr(MEID(objP), ret);

    return ret;
}

CmsRet sipUserDataObject_set(SipUserDataObject *newObjP,
  SipUserDataObject *currObjP __attribute__((unused)))
{
    CmsRet ret = CMSRET_SUCCESS;

    /* Step: Log/Trace. */
    omciMibMeTrace(newObjP, ret);
    omciLogMeIdOnErr(MEID(newObjP), ret);

    return ret;
}

CmsRet sipUserDataObject_delete(SipUserDataObject *objP)
{
    CmsRet ret = CMSRET_SUCCESS;

    /* Step: Data model update. */

    if (rutMib_isObjectExisted(MDMOID_PPTP_POTS_UNI,
      objP->pptpPointer) == TRUE)
    {
        omciDm_removeLinkedMe(MDMOID_PPTP_POTS_UNI, objP->pptpPointer,
          MDMOID_SIP_USER_DATA, MEID(objP));
    }

    /* Step: Log/Trace. */
    omciMibMeTrace(objP, ret);
    omciLogMeIdOnErr(MEID(objP), ret);

    return ret;
}

CmsRet sipAgentConfigDataObject_create(
  SipAgentConfigDataObject *objP)
{
    CmsRet ret = CMSRET_SUCCESS;

    /* Reuse the Set handler. */
    ret = sipAgentConfigDataObject_set(objP, NULL);

    return ret;
}

CmsRet sipAgentConfigDataObject_set(
  SipAgentConfigDataObject *newObjP,
  SipAgentConfigDataObject *currObjP __attribute__((unused)))
{
    SipAgentConfigDataObjectAttr attrExecFlags = {._anyData = 0};
    SipAgentConfigDataObjectAttr attrFailFlags = {._anyData = 0};
    OmciMwObjInfo iObjInfo = {0};
    CmsRet ret = CMSRET_SUCCESS;

    initIObjInfo(iObjInfo, newObjP, currObjP,
      &attrExecFlags, &attrFailFlags);

    /* Step: Construct ExecAttrFlags. TBA. */

    /* Step: Actions. */
    ret = (CmsRet)mwHL_sipAgentConfigDataObj_set(&iObjInfo);
    omciLogMeIdMsgOnErr("mwHL failed", MEID(newObjP), ret);
    /* ret = getRetFromAttrFailFlags(ret, attrFailFlags); */

    /* Step: Log/Trace. */
    omciMibMeExecTrace(newObjP, attrExecFlags._anyData,
      attrFailFlags._anyData, ret);
    omciLogMeIdOnErr(MEID(newObjP), ret);

    return ret;
}

CmsRet voIpAppServiceProfileObject_create(
  VoIpAppServiceProfileObject *objP)
{
    CmsRet ret = CMSRET_SUCCESS;

    /* Reuse the Set handler. */
    ret = voIpAppServiceProfileObject_set(objP, NULL);

    return ret;
}

CmsRet voIpAppServiceProfileObject_set(
  VoIpAppServiceProfileObject *newObjP,
  VoIpAppServiceProfileObject *currObjP __attribute__((unused)))
{
    VoIpAppServiceProfileObjectAttr attrExecFlags = {._anyData = 0};
    VoIpAppServiceProfileObjectAttr attrFailFlags = {._anyData = 0};
    OmciMwObjInfo iObjInfo = {0};
    CmsRet ret = CMSRET_SUCCESS;

    initIObjInfo(iObjInfo, newObjP, currObjP,
      &attrExecFlags, &attrFailFlags);

    /* Step: Construct ExecAttrFlags. TBA. */

    /* Step: Actions. */
    ret = (CmsRet)mwHL_voIpAppServiceProfileObj_set(&iObjInfo);
    omciLogMeIdMsgOnErr("mwHL failed", MEID(newObjP), ret);
    /* ret = getRetFromAttrFailFlags(ret, attrFailFlags); */

    /* Step: Log/Trace. */
    omciMibMeExecTrace(newObjP, attrExecFlags._anyData,
      attrFailFlags._anyData, ret);
    omciLogMeIdOnErr(MEID(newObjP), ret);

    return ret;
}

CmsRet networkDialPlanTableObject_create(
  NetworkDialPlanTableObject *objP)
{
    CmsRet ret = CMSRET_SUCCESS;

    /* Reuse the Set handler. */
    ret = networkDialPlanTableObject_set(objP, NULL);

    return ret;
}

CmsRet networkDialPlanTableObject_set(
  NetworkDialPlanTableObject *newObjP,
  NetworkDialPlanTableObject *currObjP __attribute__((unused)))
{
    CmsRet ret = CMSRET_SUCCESS;

    ret = rutGpon_SetDialPlan(newObjP);

    /* Step: Log/Trace. */
    omciMibMeTrace(newObjP, ret);
    omciLogMeIdOnErr(MEID(newObjP), ret);

    return ret;
}

#endif /* DMP_X_ITU_ORG_VOICE_SIP_1 */

#endif /* DMP_X_ITU_ORG_VOICE_1 */
