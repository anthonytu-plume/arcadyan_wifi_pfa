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

#ifdef DMP_X_ITU_ORG_VOICE_1

/* ---- Include Files ----------------------------------------------------- */

#include "omcimwll_util.h"


/* ---- Private Constants and Types --------------------------------------- */


/* ---- Macro API definitions --------------------------------------------- */

/* Find POTS line index from oidMeId, and validate. */
#define potsUniOidMeId2LineIdx(_oid, _meId, _lineIdx, _ret, _out) \
{ \
    if (((_lineIdx) = omciInv_getPotsPortOamIdxFromOmciMeId((_meId))) \
      >= OMCI_PHY_POTS_PORT_MAX) \
    { \
        (_ret) = BCMRET_INVALID_ARGUMENTS; \
        omciLog_error("No matched lineIdx, oidMeId(%u,%u), ret=%d", \
          (_oid), (_meId), (_ret)); \
        goto _out; \
    } \
}


/* ---- Private Function Prototypes --------------------------------------- */

#ifdef DMP_X_ITU_ORG_VOICE_SIP_1
static void updateAuthSecMethod(UINT16 lineIdx,
  AuthenticationSecurityMethodObject *authObjP);
#endif /* DMP_X_ITU_ORG_VOICE_SIP_1 */


/* ---- Private Variables ------------------------------------------------- */


/* ---- Functions --------------------------------------------------------- */

/*****************************************************************************
*  FUNCTION:  mwLL_pptpPotsUniObj_set
*  PURPOSE:   MWLL service function.
*  PARAMETERS:
*      iObjInfoP - OMCI object pointer.
*      ctxP - configuration context pointer.
*  RETURNS:
*      BcmRet.
*  NOTES:
*      None.
*****************************************************************************/
BcmRet mwLL_pptpPotsUniObj_set(OmciMwObjInfo *iObjInfoP,
  OmciGenUpdateContext *ctxP __attribute__((unused)))
{
    PptpPotsUniObject *objP =
      (PptpPotsUniObject*)iObjInfoP->objP;
    UINT16 lineIdx = 0;
    BcmRet ret = BCMRET_SUCCESS;

    potsUniOidMeId2LineIdx(OID(objP), MEID(objP), lineIdx, ret, out1);

    salUpdateVoiceObjLine(OWSAL_UPDTVOICE_POTSUNI, lineIdx, objP);

out1:
    omciMwLLTrace("oidMeId(%u,%u), ret=%d\n", OID(objP), MEID(objP), ret);

    return ret;
}

/*****************************************************************************
*  FUNCTION:  mwLL_voIpConfigDataObj_set
*  PURPOSE:   MWLL service function.
*  PARAMETERS:
*      iObjInfoP - OMCI object pointer.
*      ctxP - configuration context pointer.
*  RETURNS:
*      BcmRet.
*  NOTES:
*      None.
*****************************************************************************/
BcmRet mwLL_voIpConfigDataObj_set(OmciMwObjInfo *iObjInfoP,
  OmciGenUpdateContext *ctxP __attribute__((unused)))
{
    VoIpConfigDataObject *objP =
      (VoIpConfigDataObject*)iObjInfoP->objP;
    BcmRet ret = BCMRET_SUCCESS;

    salUpdateVoiceObj(OWSAL_UPDTVOICE_VOIPCFGDATA, objP);

    omciMwLLTrace("oidMeId(%u,%u), ret=%d\n", OID(objP), MEID(objP), ret);

    return ret;
}

/*****************************************************************************
*  FUNCTION:  mwLL_configPptpPotsUniAdminState
*  PURPOSE:   Configure PPTP POTS UNI admin state.
*  PARAMETERS:
*      rObjKeyP - reference OMCI object key pointer.
*      ctxP - configuration context pointer.
*  RETURNS:
*      BcmRet.
*  NOTES:
*      None.
*****************************************************************************/
BcmRet mwLL_configPptpPotsUniAdminState(OmciObjKey *rObjKeyP,
  OmciPptpPotsUniUpdateContext *ctxP)
{
    UINT32 lineIdx = 0;
    OwSalResourceId rcId = {0};
    OwSalUpdateVoiceParams salParams = {0};
    BcmRet ret = BCMRET_SUCCESS;

    potsUniOidMeId2LineIdx(rObjKeyP->oid, rObjKeyP->meId, lineIdx, ret, out1);

    setPotsRcId(rcId, lineIdx);
    salParams.adminMode.enable = ctxP->adminState;
    ret = _owsal_updateVoice(OWSAL_UPDTVOICE_POTSUNI_ADMINMODE,
      &rcId, &salParams);
    omciLogOnErr("_owsal_updateVoice(ADMINMODE) failed", ret);

out1:
    omciMwLLTrace("oidMeId(%u,%u), ctx={adminState=%u, "
      "relatedAdminState=%u}, "
      "lineIdx=%u, ret=%d\n",
      rObjKeyP->oid, rObjKeyP->meId,
      ctxP->adminState, ctxP->relatedAdminState,
      lineIdx, ret);

    return ret;
}

/*****************************************************************************
*  FUNCTION:  mwLL_configSipAgentConfigDataIpHostAddr
*  PURPOSE:   Configure SIP Agent to use IP address from IpHostConfigData ME.
*  PARAMETERS:
*      rObjKeyP - reference OMCI object key pointer (SIP Agent).
*      ctxP - configuration context pointer.
*  RETURNS:
*      BcmRet.
*  NOTES:
*      rObjKeyP is currently unused. To update once the calling function
*      provides the info.
*****************************************************************************/
BcmRet mwLL_configSipAgentConfigDataIpHostAddr(
  OmciObjKey *rObjKeyP __attribute__((unused)),
  OmciTcpUdpUpdateContext *ctxP)
{
    struct in_addr inAddr;
    OwSalUpdateVoiceParams salParams = {0};
    BcmRet ret = BCMRET_SUCCESS;

    omciMwRetOnInvalidArg(ctxP);
    omciMwRetOnInvalidArg(ctxP->ipHostP);

    inAddr.s_addr = htonl(ctxP->ipHostP->currentAddress);
    salParams.boundIfAddr.ipHostMeId = MEID(ctxP->ipHostP);
    salParams.boundIfAddr.ipAddr = inet_ntoa(inAddr);
    ret = _owsal_updateVoice(OWSAL_UPDTVOICE_BOUNDIFADDR,
      NULL, &salParams);

    omciMwLLTrace("ret=%d\n", ret);

    return ret;
}

/*****************************************************************************
*  FUNCTION:  mwLL_configPptpPotsUniNetworkDialPlanTable
*  PURPOSE:   Configure network dial plan table.
*  PARAMETERS:
*      rObjKeyP - reference OMCI object key pointer.
*      ctxP - configuration context pointer.
*  RETURNS:
*      BcmRet.
*  NOTES:
*      rObjKeyP is currently unused. To update once the calling function
*      provides the info.
*****************************************************************************/
BcmRet mwLL_configPptpPotsUniNetworkDialPlanTable(
  OmciObjKey *rObjKeyP __attribute__((unused)),
  OmciDialPlanUpdateContext *ctxP)
{
    OwSalUpdateVoiceParams salParams = {0};
    BcmRet ret = BCMRET_SUCCESS;

    omciMwRetOnInvalidArg(ctxP);
    omciMwRetOnInvalidArg(ctxP->dialPlanObjP);

    /* lineIdx is not used here. This is OK when the dial plan is global. */
    memcpy(&salParams.dialPlan.digitMap, ctxP->digitMap,
      sizeof(salParams.dialPlan.digitMap));
    salParams.dialPlan.critDigitTimer = ctxP->dialPlanObjP->criticalDialTimeout;
    salParams.dialPlan.partDigitTimer = ctxP->dialPlanObjP->partialDialTimeout;
    ret = _owsal_updateVoice(OWSAL_UPDTVOICE_NETWORK_DIALPLAN, NULL, &salParams);

    omciMwLLTrace("ret=%d\n", ret);

    return ret;
}

/*****************************************************************************
*  FUNCTION:  mwLL_clearPptpPotsUniSipAgentConfigData
*  PURPOSE:   Clear SipAgentConfigData configuration on the given UNI.
*  PARAMETERS:
*      rObjKeyP - reference OMCI object key pointer.
*      ctxP - configuration context pointer.
*  RETURNS:
*      BcmRet.
*  NOTES:
*      rObjKeyP is currently unused. To update once the calling function
*      provides the info.
*****************************************************************************/
BcmRet mwLL_clearPptpPotsUniSipAgentConfigData(
  OmciObjKey *rObjKeyP __attribute__((unused)),
  OmciSipAgentConfigDataUpdateContext *ctxP)
{
    UINT16 lineIdx = 0;

    omciMwRetOnInvalidArg(ctxP);

    lineIdx = ctxP->lineIdx;

    /* Future improvement: default values can be obtained from the OMCI schema. */
    salUpdateVoiceIntLine(OWSAL_UPDTVOICE_SIP_REG_EXPTIME,
      lineIdx, 3600);
    salUpdateVoiceIntLine(OWSAL_UPDTVOICE_SIP_REG_HSTIME,
      lineIdx, 360);

    salUpdateVoiceStrLine(OWSAL_UPDTVOICE_SIP_PROXYSERVER_ADDR,
      lineIdx, VOIP_STOP_ADDR_STRING);
    salUpdateVoiceStrLine(OWSAL_UPDTVOICE_SIP_OBPROXY_ADDR,
      lineIdx, VOIP_STOP_ADDR_STRING);
    salUpdateVoiceStrLine(OWSAL_UPDTVOICE_SIP_REGISTRAR_ADDR,
      lineIdx, VOIP_STOP_ADDR_STRING);

    /* Clear SIP DNS. TBA. */

    /* Clear hostPartUri. */
    {
        OwSalResourceId rcId = {0};
        OwSalUpdateVoiceParams suvParams = {0};

        setPotsRcId(rcId, lineIdx);
        suvParams.sipAgent.strP = "";
        (void)_owsal_updateVoice(OWSAL_UPDTVOICE_SIP_AGT_CFGDATA,
          &rcId, &suvParams);
    }

    omciMwLLTrace("lineIdx=%u, ret=%d\n", lineIdx, BCMRET_SUCCESS);

    return BCMRET_SUCCESS;
}

/*****************************************************************************
*  FUNCTION:  mwLL_configPptpPotsUniHostPartUri
*  PURPOSE:   Apply HostPartUri configuration on the given UNI.
*  PARAMETERS:
*      rObjKeyP - reference OMCI object key pointer.
*      ctxP - configuration context pointer.
*  RETURNS:
*      BcmRet.
*  NOTES:
*      rObjKeyP is currently unused. To update once the calling function
*      provides the info.
*****************************************************************************/
BcmRet mwLL_configPptpPotsUniHostPartUri(
  OmciObjKey *rObjKeyP __attribute__((unused)),
  OmciVoiceGenUpdateContext *ctxP)
{
    OwSalResourceId rcId = {0};
    OwSalUpdateVoiceParams suvParams = {0};
    UINT16 lineIdx = 0;
    BcmRet ret = BCMRET_SUCCESS;

    omciMwRetOnInvalidArg(ctxP);
    omciMwRetOnInvalidArg(ctxP->objP);

    setPotsRcId(rcId, ctxP->lineIdx);
    suvParams.sipAgent.omciObjP = ctxP->objP;
    suvParams.sipAgent.strP = (char*)ctxP->paramP;
    (void)_owsal_updateVoice(OWSAL_UPDTVOICE_SIP_AGT_CFGDATA,
      &rcId, &suvParams);

    omciMwLLTrace("lineIdx=%u, ret=%d\n", lineIdx, ret);

    return ret;
}

/*****************************************************************************
*  FUNCTION:  mwLL_configPptpPotsUniSipAgentConfigData
*  PURPOSE:   Apply SipAgentConfigData configuration on the given UNI.
*  PARAMETERS:
*      rObjKeyP - reference OMCI object key pointer.
*      ctxP - configuration context pointer.
*  RETURNS:
*      BcmRet.
*  NOTES:
*      rObjKeyP is currently unused. To update once the calling function
*      provides the info.
*****************************************************************************/
BcmRet mwLL_configPptpPotsUniSipAgentConfigData(
  OmciObjKey *rObjKeyP __attribute__((unused)),
  OmciSipAgentConfigDataUpdateContext *ctxP)
{
    SipAgentConfigDataObject *objP = NULL;
    OwSalResourceId rcId = {0};
    UINT16 lineIdx = 0;
    BcmRet ret = BCMRET_SUCCESS;

    omciMwRetOnInvalidArg(ctxP);
    omciMwRetOnInvalidArg(ctxP->sipAgentObjP);

    lineIdx = ctxP->lineIdx;
    objP = ctxP->sipAgentObjP;

    /* Update SIP registration times. */
    salUpdateVoiceIntLine(OWSAL_UPDTVOICE_SIP_REG_HSTIME,
      lineIdx, objP->sipRegRegHeadStartTime);
    salUpdateVoiceIntLine(OWSAL_UPDTVOICE_SIP_REG_EXPTIME,
      lineIdx, objP->sipRegExpTime);

    /* Update SIP DNS. */
    if ((strlen(ctxP->dns1) != 0) || (strlen(ctxP->dns2) != 0))
    {
        OwSalUpdateVoiceParams suvParams = {0};

        suvParams.sipDns.dns1 = ctxP->dns1;
        suvParams.sipDns.dns2 = ctxP->dns2;
        ret = _owsal_updateVoice(OWSAL_UPDTVOICE_SIPDNS, NULL, &suvParams);
        omciLogOnErr("_owsal_updateVoice(SIPDNS) failed", ret);
    }

    /* Update SIP Proxy Server address. */
    if (ctxP->proxyServerAddressP != NULL)
    {
        salUpdateVoiceStrLine(OWSAL_UPDTVOICE_SIP_PROXYSERVER_ADDR,
          lineIdx, ctxP->proxyServerAddressP);
    }
    else
    {
        salUpdateVoiceStrLine(OWSAL_UPDTVOICE_SIP_PROXYSERVER_ADDR,
          lineIdx, VOIP_STOP_ADDR_STRING);
    }

    /* Update outbound Proxy Server address. */
    if (ctxP->outboundProxyAddressP != NULL)
    {
        salUpdateVoiceStrLine(OWSAL_UPDTVOICE_SIP_OBPROXY_ADDR,
          lineIdx, ctxP->outboundProxyAddressP);
    }
    else
    {
        salUpdateVoiceStrLine(OWSAL_UPDTVOICE_SIP_OBPROXY_ADDR,
          lineIdx, VOIP_STOP_ADDR_STRING);
    }

    /* Update SIP Registrar. */
    if (ctxP->sipRegistrarP != NULL)
    {
        salUpdateVoiceStrLine(OWSAL_UPDTVOICE_SIP_REGISTRAR_ADDR,
          lineIdx, ctxP->sipRegistrarP);
    }
    else
    {
        salUpdateVoiceStrLine(OWSAL_UPDTVOICE_SIP_REGISTRAR_ADDR,
          lineIdx, VOIP_STOP_ADDR_STRING);
    }

    /* Update hostPartUri. */
    if (ctxP->hostPartUriP != NULL)
    {
        OwSalUpdateVoiceParams suvParams = {0};

        setPotsRcId(rcId, lineIdx);
        suvParams.sipAgent.omciObjP = objP;
        suvParams.sipAgent.strP = ctxP->hostPartUriP;
        (void)_owsal_updateVoice(OWSAL_UPDTVOICE_SIP_AGT_CFGDATA,
          &rcId, &suvParams);
    }

    omciMwLLTrace("lineIdx=%u, ret=%d\n", lineIdx, ret);

    return ret;
}

/*****************************************************************************
*  FUNCTION:  mwLL_configPptpPotsUniVoIpMediaProfile
*  PURPOSE:   MWLL utility function.
*  PARAMETERS:
*      rObjKeyP - reference OMCI object key pointer.
*      ctxP - configuration context pointer.
*  RETURNS:
*      BcmRet.
*  NOTES:
*      rObjKeyP is currently unused. To update once the calling function
*      provides the info.
*****************************************************************************/
BcmRet mwLL_configPptpPotsUniVoIpMediaProfile(
  OmciObjKey *rObjKeyP __attribute__((unused)),
  OmciVoIpMediaProfileUpdateContext *ctxP)
{
    VoIpMediaProfileObject *objP = NULL;
    UINT16 lineIdx = 0;
    BcmRet ret = BCMRET_SUCCESS;

    omciMwRetOnInvalidArg(ctxP);
    omciMwRetOnInvalidArg(ctxP->mediaProfileObjP);

    lineIdx = ctxP->lineIdx;
    objP = ctxP->mediaProfileObjP;
    salUpdateVoiceObjLine(OWSAL_UPDTVOICE_MEDIAPROF, lineIdx, objP);

    if (ctxP->voiceServiceObjP != NULL)
    {
        salUpdateVoiceObjLine(OWSAL_UPDTVOICE_VOIPSVCPROF,
          lineIdx, ctxP->voiceServiceObjP);
    }

    if (ctxP->rtpObjP != NULL)
    {
        salUpdateVoiceObj(OWSAL_UPDTVOICE_RTPPROF, ctxP->rtpObjP);
    }

    omciMwLLTrace("lineIdx=%u, ret=%d\n", lineIdx, ret);

    return ret;
}

/*****************************************************************************
*  FUNCTION:  mwLL_configPptpPotsUniVoiceService
*  PURPOSE:   MWLL utility function.
*  PARAMETERS:
*      rObjKeyP - reference OMCI object key pointer.
*      ctxP - configuration context pointer.
*  RETURNS:
*      BcmRet.
*  NOTES:
*      rObjKeyP is currently unused. To update once the calling function
*      provides the info.
*****************************************************************************/
BcmRet mwLL_configPptpPotsUniVoiceService(
  OmciObjKey *rObjKeyP __attribute__((unused)),
  OmciVoiceGenUpdateContext *ctxP)
{
    VoiceServiceProfileObject *objP = NULL;
    UINT16 lineIdx = 0;
    BcmRet ret = BCMRET_SUCCESS;

    omciMwRetOnInvalidArg(ctxP);
    omciMwRetOnInvalidArg(ctxP->objP);

    lineIdx = ctxP->lineIdx;
    objP = (VoiceServiceProfileObject*)ctxP->objP;

    salUpdateVoiceObjLine(OWSAL_UPDTVOICE_VOIPSVCPROF, lineIdx, objP);

    omciMwLLTrace("lineIdx=%u, ret=%d\n", lineIdx, ret);

    return ret;
}

/*****************************************************************************
*  FUNCTION:  mwLL_configPptpPotsUniRtpProfileData
*  PURPOSE:   MWLL utility function.
*  PARAMETERS:
*      iObjInfoP - OMCI object pointer.
*      ctxP - configuration context pointer.
*  RETURNS:
*      BcmRet.
*  NOTES:
*      rObjKeyP is currently unused. To update once the calling function
*      provides the info.
*****************************************************************************/
BcmRet mwLL_configPptpPotsUniRtpProfileData(
  OmciObjKey *rObjKeyP __attribute__((unused)),
  OmciVoiceGenUpdateContext *ctxP)
{
    RtpProfileDataObject *objP = NULL;
    UINT16 lineIdx = 0;
    BcmRet ret = BCMRET_SUCCESS;

    omciMwRetOnInvalidArg(ctxP);
    omciMwRetOnInvalidArg(ctxP->objP);

    lineIdx = ctxP->lineIdx;
    objP = (RtpProfileDataObject*)ctxP->objP;

    salUpdateVoiceObjLine(OWSAL_UPDTVOICE_RTPPROF, lineIdx, objP);

    omciMwLLTrace("lineIdx=%u, ret=%d\n", lineIdx, ret);

    return ret;
}

/*****************************************************************************
*  FUNCTION:  mwLL_rtpPmHistoryDataObj_get
*  PURPOSE:   MWLL service function.
*  PARAMETERS:
*      iObjInfoP - OMCI object pointer.
*      ctxP - configuration context pointer.
*  RETURNS:
*      BcmRet.
*  NOTES:
*      None.
*****************************************************************************/
BcmRet mwLL_rtpPmHistoryDataObj_get(OmciMwObjInfo *iObjInfoP,
  OmciGenGetContext *ctxP __attribute__((unused)))
{
    RtpPmHistoryDataObject *objP =
      (RtpPmHistoryDataObject*)iObjInfoP->objP;
    UINT16 dataLen = 0;
    BCM_OMCI_PM_RTP_COUNTER *pData = NULL;
    BcmRet ret = BCMRET_SUCCESS_OBJECT_UNCHANGED;

    getPmObject(MDMOID_RTP_PM_HISTORY_DATA, objP, (void **)&pData, &dataLen);

    if ((dataLen != 0) && (pData != NULL))
    {
        /* Setup interval end time value. */
        objP->intervalEndTime = pmapi_pm_getIntervalCounter();

        /* Setup stats. */
        objP->rtpErrors = pData->rtpErrors;
        objP->packetLoss = pData->packetLoss;
        objP->maxJitter = pData->maxJitter;
        objP->maxTimeBetweenRtcpPackets = pData->maxTimeBetweenRtcpPackets;
        objP->bufferUnderflows = pData->bufferUnderflows;
        objP->bufferOverflows = pData->bufferOverflows;

        ret = BCMRET_SUCCESS;
    }

    pmapi_freePmData(pData);

    omciMwLLTrace("oidMeId(%u,%u), ret=%d\n", OID(objP), MEID(objP), ret);

    return ret;
}

#ifdef DMP_X_ITU_ORG_VOICE_SIP_1

/*****************************************************************************
*  FUNCTION:  updateAuthSecMethod
*  PURPOSE:   Apply AuthenticationSecurityMethod.
*  PARAMETERS:
*      lineIdx - voice line id.
*      authObjP - pointer to AuthenticationSecurityMethodObject.
*  RETURNS:
*      BcmRet.
*  NOTES:
*      None.
*****************************************************************************/
static void updateAuthSecMethod(UINT16 lineIdx,
  AuthenticationSecurityMethodObject *authObjP)
{
    UINT8 *username1P = NULL;
    UINT8 *username2P = NULL;
    UINT8 *passwordP = NULL;
    char *passwordStrP = NULL;
    UINT32 size = 0;
    char username[BUFLEN_64] = {0};

    /* Convert OMCI username hexstring to normal ASCII C-string. */
    (void)omciUtl_hexStringToBinaryBuf(authObjP->username1,
      &username1P, &size);
    omciMem_binBufTerminate(username1P, size);
    if (username1P != NULL)
    {
        omciUtl_strncpy(username, (char*)username1P, sizeof(username));
    }

    /*
     * Clause 9.12.4: The total username is the concatenation of
     * the username 1 and username 2 attributes if and only if:
     * a) username 1 comprises 25 non-null characters; ...; and
     * c) username 2 contains a leading non-null character string.
     */
    (void)omciUtl_hexStringToBinaryBuf(authObjP->username2,
      &username2P, &size);
    omciMem_binBufTerminate(username2P, size);
    if ((username2P != NULL) && (strlen((char*)username2P) != 0) &&
      (strlen(username) == OMCI_ENTRY_SIZE_25))
    {
        omciUtl_strncat(username, sizeof(username), (char*)username2P);
    }

    /* Convert OMCI password hexstring to normal ASCII C-string. */
    (void)omciUtl_hexStringToBinaryBuf(authObjP->password,
      &passwordP, &size);
    omciMem_strrepFromBinBuf(passwordStrP, passwordP, size);

    /* Action execution. */

    salUpdateVoiceStrLine(OWSAL_UPDTVOICE_SIP_AUTH_USERNAME,
      lineIdx, (strlen(username) != 0) ? username : "");

    salUpdateVoiceStrLine(OWSAL_UPDTVOICE_SIP_AUTH_PASSWORD,
      lineIdx, (passwordStrP != NULL) ? passwordStrP : "");

    omciMem_free(username1P);
    omciMem_free(username2P);
    omciMem_free(passwordP);
    omciMem_free(passwordStrP);
}

/*****************************************************************************
*  FUNCTION:  mwLL_clearPptpPotsUniSipUserData
*  PURPOSE:   MWLL utility function.
*  PARAMETERS:
*      rObjKeyP - reference OMCI object key pointer.
*      ctxP - configuration context pointer.
*  RETURNS:
*      BcmRet.
*  NOTES:
*      rObjKeyP is currently unused. To update once the calling function
*      provides the info.
*****************************************************************************/
BcmRet mwLL_clearPptpPotsUniSipUserData(
  OmciObjKey *rObjKeyP __attribute__((unused)),
  OmciSipUserDataUpdateContext *ctxP)
{
    UINT16 lineIdx = 0;
    BcmRet ret = BCMRET_SUCCESS;

    omciMwRetOnInvalidArg(ctxP);

    lineIdx = ctxP->lineIdx;

    /* Initialize username and password to empty strings. */
    salUpdateVoiceStrLine(OWSAL_UPDTVOICE_SIP_AUTH_USERNAME,
      lineIdx, "");
    salUpdateVoiceStrLine(OWSAL_UPDTVOICE_SIP_AUTH_PASSWORD,
      lineIdx, "");
    salUpdateVoiceStrLine(OWSAL_UPDTVOICE_SIP_USERPARTAOR,
      lineIdx, "");

    omciMwLLTrace("lineIdx=%u, ret=%d\n", lineIdx, ret);

    return ret;
}

/*****************************************************************************
*  FUNCTION:  mwLL_configPptpPotsUniSipUserData
*  PURPOSE:   MWLL utility function.
*  PARAMETERS:
*      rObjKeyP - reference OMCI object key pointer.
*      ctxP - configuration context pointer.
*  RETURNS:
*      BcmRet.
*  NOTES:
*      rObjKeyP is currently unused. To update once the calling function
*      provides the info.
*****************************************************************************/
BcmRet mwLL_configPptpPotsUniSipUserData(
  OmciObjKey *rObjKeyP __attribute__((unused)),
  OmciSipUserDataUpdateContext *ctxP)
{
    UINT16 lineIdx = 0;
    BcmRet ret = BCMRET_SUCCESS;

    omciMwRetOnInvalidArg(ctxP);

    lineIdx = ctxP->lineIdx;

    /* Update dial plan. */
    if (ctxP->dialPlanCtx.dialPlanObjP != NULL)
    {
        OmciDialPlanUpdateContext *dialPlanCtxP = &(ctxP->dialPlanCtx);

        ret = mwLL_configPptpPotsUniNetworkDialPlanTable(rObjKeyP,
          dialPlanCtxP);
        omciLogOnErr("mwLL failed", ret);
    }

    if (ctxP->vaspObjP != NULL)
    {
        salUpdateVoiceObjLine(OWSAL_UPDTVOICE_APPSVCPROF,
          lineIdx, ctxP->vaspObjP);
    }
    else
    {
        /* TBD: need to (and how to) reset vaspObjP ? */
    }

    /* Update voice line username. */
    if (ctxP->authObjP != NULL)
    {
        updateAuthSecMethod(lineIdx, ctxP->authObjP);
    }
    else
    {
        /* Reset to empty strings. */
        salUpdateVoiceStrLine(OWSAL_UPDTVOICE_SIP_AUTH_USERNAME,
          lineIdx, "");
        salUpdateVoiceStrLine(OWSAL_UPDTVOICE_SIP_AUTH_PASSWORD,
          lineIdx, "");
    }

    if (ctxP->userPartAorP != NULL)
    {
        salUpdateVoiceStrLine(OWSAL_UPDTVOICE_SIP_USERPARTAOR,
          lineIdx, ctxP->userPartAorP);
    }
    else
    {
        salUpdateVoiceStrLine(OWSAL_UPDTVOICE_SIP_USERPARTAOR,
          lineIdx, "");
    }

    omciMwLLTrace("lineIdx=%u, ret=%d\n", lineIdx, ret);

    return ret;
}

/*****************************************************************************
*  FUNCTION:  mwLL_configPptpPotsUniVoIpAppServiceProfile
*  PURPOSE:   MWLL utility function.
*  PARAMETERS:
*      rObjKeyP - reference OMCI object key pointer.
*      ctxP - configuration context pointer.
*  RETURNS:
*      BcmRet.
*  NOTES:
*      rObjKeyP is currently unused. To update once the calling function
*      provides the info.
*****************************************************************************/
BcmRet mwLL_configPptpPotsUniVoIpAppServiceProfile(
  OmciObjKey *rObjKeyP __attribute__((unused)),
  OmciVoiceGenUpdateContext *ctxP)
{
    VoIpAppServiceProfileObject *objP = NULL;
    UINT16 lineIdx = 0;
    BcmRet ret = BCMRET_SUCCESS;

    omciMwRetOnInvalidArg(ctxP);
    omciMwRetOnInvalidArg(ctxP->objP);

    lineIdx = ctxP->lineIdx;
    objP = (VoIpAppServiceProfileObject*)ctxP->objP;

    salUpdateVoiceObjLine(OWSAL_UPDTVOICE_APPSVCPROF, lineIdx, objP);

    omciMwLLTrace("lineIdx=%u, ret=%d\n", lineIdx, ret);

    return ret;
}

#endif /* DMP_X_ITU_ORG_VOICE_SIP_1 */

#endif /* DMP_X_ITU_ORG_VOICE_1 */
