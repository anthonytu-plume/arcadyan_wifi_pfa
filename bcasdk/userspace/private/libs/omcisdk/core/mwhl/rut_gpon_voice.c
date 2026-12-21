/***********************************************************************
 *
 *  Copyright (c) 2011 Broadcom
 *  All Rights Reserved
 *
<:label-BRCM:2011:proprietary:omcid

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
*      OMCI RUT utility: voice related.
*
*****************************************************************************/

/* ---- Include Files ----------------------------------------------------- */

#ifdef DMP_X_ITU_ORG_VOICE_1

#include "owsvc_api.h"
#include "me_handlers.h"
#include "omciattr_defs.h"


/* ---- Private Constants and Types --------------------------------------- */

typedef struct
{
    UINT16 oid;
    UINT16 meId;
    UBOOL8 result;
    UBOOL8 voiceLineArray[MAX_VOICE_LINES];
} OmciVoiceScratchPad;

typedef struct
{
    OmciTravBuf pad;
    UBOOL8 overflowB;
} OmciDialPlanTravCtx;


/* ---- Private Function Prototypes --------------------------------------- */

static CmsRet Process_VoIpMediaProfileObject(VoIpMediaProfileObject
  *mediaProfilePtr, int lineIdx);
static CmsRet Process_VoiceCtpObject(VoIpVoiceCtpObject *voiceCtpPtr,
  int lineIdx);
static UBOOL8 TestVoiceObjectID_PptpPots(UINT16 pptpPotsID, UINT16 oid,
  UINT16 meId);
static UBOOL8 TestVoiceObjectID_VoipMediaProfile(UINT16 mediaProfileID,
  UINT16 oid, UINT16 meId);
static UBOOL8 setupSinglePotsUni(void *objP, void *ctxP);
static UBOOL8 testSingleVoipVoiceCtp(void *objP, void *ctxP);

#ifdef DMP_X_ITU_ORG_VOICE_SIP_1
static CmsRet getDnsInfo(SipAgentConfigDataObject *sipAgentPtr,
  char dns1[], char dns2[], UINT32 dnsLen);
static CmsRet Process_TcpUdpConfigDataObject(TcpUdpConfigDataObject
  *tcpUdpPtr, int lineIdx);
static CmsRet Process_SipAgentConfigDataObject(SipAgentConfigDataObject
  *sipAgentPtr, int lineIdx);
static CmsRet Process_SipUserDataObject(SipUserDataObject *sipUserDataPtr,
  int lineIdx);
static UBOOL8 TestVoiceObjectID_SipAgentConfigData(UINT16 sipAgentConfigDataID,
  UINT16 oid, UINT16 meId);
static UBOOL8 TestVoiceObjectID_VoipAppServiceProfile(
  UINT16 voipAppServiceProfileId, UINT16 oid, UINT16 meId);
static UBOOL8 TestVoiceObjectID_SipUserData(UINT16 sipUserDataID, UINT16 oid,
  UINT16 meId);
static UBOOL8 testSingleSipUserData(void *objP, void *ctxP);
static UBOOL8 TestVoiceObjectID_SipUserData_Root(UINT16 oid, UINT16 meId,
  UBOOL8 voiceLineArray[]);

static UINT32 getTokenLength(UINT8 *bufP, UINT32 maxLen);
static UBOOL8 getDialPlan(void *objP, void *ctxP);
static UBOOL8 GetNetDialPlan(UINT16 meId, UINT8 dialPlanStrArray[]);
#endif /* DMP_X_ITU_ORG_VOICE_SIP_1 */


/* ---- Private Variables ------------------------------------------------- */


/* ---- Functions --------------------------------------------------------- */

/*****************************************************************************
*  FUNCTION:  Process_VoIpMediaProfileObject
*  PURPOSE:   Find OMCI ME instances related to VoIpMediaProfileObject,
*             and invoke MWLL action API.
*  PARAMETERS:
*      mediaProfilePtr - OMCI object pointer.
*      lineIdx - voice line id.
*  RETURNS:
*      CmsRet.
*  NOTES:
*      None.
*****************************************************************************/
static CmsRet Process_VoIpMediaProfileObject(VoIpMediaProfileObject
  *mediaProfilePtr, int lineIdx)
{
    VoiceServiceProfileObject *voiceServiceObjP = NULL;
    RtpProfileDataObject *rtpObjP = NULL;
    OmciVoIpMediaProfileUpdateContext vmpCtx = {0};
    CmsRet setupResult = CMSRET_OBJECT_NOT_FOUND;
    CmsRet retLL = CMSRET_SUCCESS;

    vmpCtx.mediaProfileObjP = mediaProfilePtr;

    if (rutMib_getObjByOidMeId(MDMOID_VOICE_SERVICE_PROFILE,
      mediaProfilePtr->voiceServiceProfilePointer,
      (void**)&voiceServiceObjP) == TRUE)
    {
        vmpCtx.voiceServiceObjP = voiceServiceObjP;
        setupResult = CMSRET_SUCCESS;
    }

    if (rutMib_getObjByOidMeId(MDMOID_RTP_PROFILE_DATA,
      mediaProfilePtr->rtpProfilePointer,
      (void**)&rtpObjP) == TRUE)
    {
        vmpCtx.rtpObjP = rtpObjP;
        setupResult = CMSRET_SUCCESS;
    }

    /* Action execution. */
    vmpCtx.lineIdx = lineIdx;
    retLL = mwLL_configPptpPotsUniVoIpMediaProfile(NULL, &vmpCtx);
    omciLogMeIdMsgOnErr("mwLL failed", MEID(mediaProfilePtr), retLL);

    omciDebugPrint(OMCI_DEBUG_MODULE_VOICE,
      "===> Process_VoIpMediaProfileObject, lineIdx=%d, "
      "voiceServiceProfilePointer=%d, rtpProfilePointer=%d, "
      "setupResult=%d, retLL=%d\n",
      lineIdx,
      mediaProfilePtr->voiceServiceProfilePointer,
      mediaProfilePtr->rtpProfilePointer,
      setupResult, retLL);

    mibWrapper_checkAndFreeObj(voiceServiceObjP);
    mibWrapper_checkAndFreeObj(rtpObjP);

    return setupResult;
}

/*****************************************************************************
*  FUNCTION:  Process_VoiceCtpObject
*  PURPOSE:   Find OMCI ME instances related to VoIpVoiceCtpObject,
*             and invoke MWLL action API.
*  PARAMETERS:
*      voiceCtpPtr - OMCI object pointer.
*      lineIdx - voice line id.
*  RETURNS:
*      CmsRet.
*  NOTES:
*      None.
*****************************************************************************/
static CmsRet Process_VoiceCtpObject(VoIpVoiceCtpObject *voiceCtpPtr,
  int lineIdx)
{
    UBOOL8 found = FALSE;
    VoIpMediaProfileObject *mediaProfilePtr = NULL;
    CmsRet setupResult = CMSRET_OBJECT_NOT_FOUND;

    found = rutMib_getObjByOidMeId(MDMOID_VO_IP_MEDIA_PROFILE,
      voiceCtpPtr->voIpMediaProfilePointer, (void**)&mediaProfilePtr);
    if (found == TRUE)
    {
        Process_VoIpMediaProfileObject(mediaProfilePtr, lineIdx);
        mibWrapper_checkAndFreeObj(mediaProfilePtr);
        setupResult = CMSRET_SUCCESS;
    }

    omciDebugPrint(OMCI_DEBUG_MODULE_VOICE,
      "===> Process_VoiceCtpObject, lineIdx=%d, "
      "voIpMediaProfilePointer=%d, found=%d, setupResult=%d\n",
      lineIdx, voiceCtpPtr->voIpMediaProfilePointer,
      found, setupResult);

    return setupResult;
}

/*****************************************************************************
*  FUNCTION:  setupSinglePotsUni
*  PURPOSE:   Check whether a PptpPotsUniObject has associated configurations
*             from other voice ME instances.
*  PARAMETERS:
*      objP - pointer to the object.
*      ctxP - pointer to the input data.
*  RETURNS:
*      TRUE: continue the traversing.
*  NOTES:
*      None.
*****************************************************************************/
static UBOOL8 setupSinglePotsUni(void *objP, void *ctxP)
{
    PptpPotsUniObject *potsObjP = (PptpPotsUniObject*)objP;
    int lineIdx;
    OmciObjKey linkedMes[OMCI_LINKED_ME_NUM_4] = {0};
    UINT32 count;
    UINT32 idx;
    VoIpVoiceCtpObject *voiceCtpPtr = NULL;
#ifdef DMP_X_ITU_ORG_VOICE_SIP_1
    UBOOL8 *voiceLineFlagArrayP = (UBOOL8*)ctxP;
    SipUserDataObject *sipUserDataPtr = NULL;
#endif

    lineIdx = omciInv_getPotsPortOamIdxFromOmciMeId(MEID(potsObjP));
    if (lineIdx >= MAX_VOICE_LINES)
    {
        omciLog_error("Invalid voice line index %d for POTS ME ID %u",
          lineIdx, MEID(potsObjP));
        return FALSE;
    }

    // Find VoIpVoiceCtpObject and SipUserDataObject associated with POTS UNI
    count = omciDm_getLinkedMeList(MDMOID_PPTP_POTS_UNI, MEID(potsObjP),
      &linkedMes[0], OMCI_LINKED_ME_NUM_4);
    for (idx = 0; idx < count; idx++)
    {
        if (linkedMes[idx].oid == MDMOID_VO_IP_VOICE_CTP)
        {
            (void)rutMib_getObjByOidMeId(MDMOID_VO_IP_VOICE_CTP,
              linkedMes[idx].meId, (void**)&voiceCtpPtr);
        }
#ifdef DMP_X_ITU_ORG_VOICE_SIP_1
        else if (linkedMes[idx].oid == MDMOID_SIP_USER_DATA)
        {
            (void)rutMib_getObjByOidMeId(MDMOID_SIP_USER_DATA,
              linkedMes[idx].meId, (void**)&sipUserDataPtr);
        }
#endif /* DMP_X_ITU_ORG_VOICE_SIP_1 */
    }

    if (voiceCtpPtr != NULL)
    {
        Process_VoiceCtpObject(voiceCtpPtr, lineIdx);
    }

#ifdef DMP_X_ITU_ORG_VOICE_SIP_1
    if (sipUserDataPtr != NULL)
    {
        if (Process_SipUserDataObject(sipUserDataPtr, lineIdx)
          == CMSRET_SUCCESS)
        {
            // Signal that this voice line is configured.
            voiceLineFlagArrayP[lineIdx] = TRUE;
        }
    }
    else
    {
        OmciSipUserDataUpdateContext sudCtx = {.lineIdx = lineIdx};
        mwLL_clearPptpPotsUniSipUserData(NULL, &sudCtx);
    }

    mibWrapper_checkAndFreeObj(sipUserDataPtr);
#endif /* DMP_X_ITU_ORG_VOICE_SIP_1 */

    mibWrapper_checkAndFreeObj(voiceCtpPtr);

    /* Continue the traversing. */
    return TRUE;
}

/*****************************************************************************
*  FUNCTION:  rutGpon_setupOmciVoipObjects
*  PURPOSE:   Parse Voice related MEs in the OMCI MIB. In case there are
*             configurations associated with a voice line and to be applied,
*             invoke MWLL action API.
*  PARAMETERS:
*      None.
*  RETURNS:
*      CmsRet.
*  NOTES:
*      None.
*****************************************************************************/
CmsRet rutGpon_setupOmciVoipObjects(void)
{
    UBOOL8 voiceLineFlagArray[MAX_VOICE_LINES] = {0};
    int lineIdx = 0;
    CmsRet setupResult = CMSRET_OBJECT_NOT_FOUND;

    mibWrapper_traverseObj(MDMOID_PPTP_POTS_UNI, NULL,
      setupSinglePotsUni, &voiceLineFlagArray);

    // Loop through voice line setup flags to see if any have been configured.
    for (lineIdx = 0; lineIdx < MAX_VOICE_LINES; lineIdx++)
    {
        // Test for success configuring at least one voice line.
        if (voiceLineFlagArray[lineIdx] == TRUE)
        {
            // Done, success configuring this voice line.
            setupResult = CMSRET_SUCCESS;

            mwLL_setVoiceConfigComplete();
            omciLog_notice("OMCI Voice config complete, line index=%u",
              lineIdx);

            // Done, no need to examine other lines.
            break;
        }
    }

    omciDebugPrint(OMCI_DEBUG_MODULE_VOICE,
      "===> rutGpon_setupOmciVoipObjects, setupResult=%d\n",
      setupResult);

    // Signal CMSRET_SUCCESS if at least one voice line has been configured.
    return setupResult;
}

/*****************************************************************************
*  FUNCTION:  TestVoiceObjectID_PptpPots
*  PURPOSE:   Check whether the OMCI ME instance (and other underlying
*             ME instances through its pointer attributes) matches the
*             given oidMeId.
*  PARAMETERS:
*      pptpPotsID - OMCI ME id in question.
*      oid - OMCI object id.
*      meId - OMCI ME id.
*  RETURNS:
*      UBOOL8.
*  NOTES:
*      None.
*****************************************************************************/
static UBOOL8 TestVoiceObjectID_PptpPots(UINT16 pptpPotsID, UINT16 oid,
  UINT16 meId)
{
    // Test if this MDMOID_PPTP_POTS_UNI object is object in question.
    if ((oid == MDMOID_PPTP_POTS_UNI) && (meId == pptpPotsID))
    {
        // Found MDMOID_PPTP_POTS_UNI object that is searched for.
        return TRUE;
    }

    return FALSE;
}

/*****************************************************************************
*  FUNCTION:  TestVoiceObjectID_VoipMediaProfile
*  PURPOSE:   Check whether the OMCI ME instance (and other underlying
*             ME instances through its pointer attributes) matches the
*             given oidMeId.
*  PARAMETERS:
*      mediaProfileID - OMCI ME id in question.
*      oid - OMCI object id.
*      meId - OMCI ME id.
*  RETURNS:
*      UBOOL8.
*  NOTES:
*      None.
*****************************************************************************/
static UBOOL8 TestVoiceObjectID_VoipMediaProfile(UINT16 mediaProfileID,
  UINT16 oid, UINT16 meId)
{
    VoIpMediaProfileObject *objPtr = NULL;
    UBOOL8 found = FALSE;
    UBOOL8 result = FALSE;

    // Test if this MDMOID_VO_IP_MEDIA_PROFILE object is object in question.
    if ((oid == MDMOID_VO_IP_MEDIA_PROFILE) && (meId == mediaProfileID))
    {
        omciLog_debug("oidMeId(%u,%u), mediaProfileId=%u, result=%d",
          oid, meId, mediaProfileID, TRUE);
        return TRUE;
    }

    found = rutMib_getObjByOidMeId(MDMOID_VO_IP_MEDIA_PROFILE,
      mediaProfileID, (void**)&objPtr);
    if (found == TRUE)
    {
        // TRUE if VoIpMediaProfileObject has matching MEs
        if (((oid == MDMOID_RTP_PROFILE_DATA) &&
          (meId == objPtr->rtpProfilePointer)) ||
          ((oid == MDMOID_VOICE_SERVICE_PROFILE) &&
          (meId == objPtr->voiceServiceProfilePointer)))
        {
            result = TRUE;
        }

        mibWrapper_checkAndFreeObj(objPtr);
    }

    omciLog_debug("oidMeId(%u,%u), mediaProfileId=%u, result=%d",
      oid, meId, mediaProfileID, result);

    return result;
}

/*****************************************************************************
*  FUNCTION:  testSingleVoipVoiceCtp
*  PURPOSE:   Check whether the given oidMeId is associated with a voice
*             line, on a single VoIpVoiceCtpObject.
*  PARAMETERS:
*      objP - pointer to the object.
*      ctxP - pointer to the input data.
*  RETURNS:
*      TRUE: continue the traversing.
*  NOTES:
*      None.
*****************************************************************************/
static UBOOL8 testSingleVoipVoiceCtp(void *objP, void *ctxP)
{
    VoIpVoiceCtpObject *objPtr = (VoIpVoiceCtpObject*)objP;
    OmciVoiceScratchPad *padP = (OmciVoiceScratchPad*)ctxP;
    int lineIdx;
    UINT16 oid = padP->oid;
    UINT16 meId = padP->meId;
    UBOOL8 isDone = FALSE;

    // Find voice line index associated with this MDMOID_VO_IP_VOICE_CTP.
    lineIdx = omciInv_getPotsPortOamIdxFromOmciMeId(objPtr->pptpPointer);
    if (lineIdx >= MAX_VOICE_LINES)
    {
        omciLog_error("Invalid voice line index %d for POTS ME ID %u",
          lineIdx, objPtr->pptpPointer);
        /* To continue traversing. */
        return TRUE;
    }

    // Test if MDMOID_PPTP_POTS_UNI (or objects under) is object in question.
    if (TestVoiceObjectID_PptpPots(objPtr->pptpPointer, oid, meId) == TRUE)
    {
        // Signal which line is affected.
        padP->voiceLineArray[lineIdx] = TRUE;
        padP->result = TRUE;

        // Done: MDMOID_PPTP_POTS_UNI object can only affect a single line.
        isDone = TRUE;
    }

    // Test if VoIP Media Profile (or objects under) is object in question.
    if (TestVoiceObjectID_VoipMediaProfile(objPtr->voIpMediaProfilePointer,
      oid, meId) == TRUE)
    {
        // Signal which voice line is affected (maybe more than one).
        padP->voiceLineArray[lineIdx] = TRUE;
        padP->result = TRUE;
    }
    else
    {
#ifdef DMP_X_ITU_ORG_VOICE_SIP_1
        // Test if SIP User Data (or objects under) is object in question.
        if (TestVoiceObjectID_SipUserData(objPtr->userProtocolPointer,
          oid, meId) == TRUE)
        {
            // Signal which voice line is affected (maybe more than one).
            padP->voiceLineArray[lineIdx] = TRUE;
            padP->result = TRUE;
        }
#endif // DMP_X_ITU_ORG_VOICE_SIP_1
    }

    omciLog_debug("oidMeId(%u,%u), result=%d", oid, meId, padP->result);

    // Stop traversing if matched entry is found
    return (isDone == TRUE) ? FALSE : TRUE;
}

/*****************************************************************************
*  FUNCTION:  rutGpon_findVoiceMe
*  PURPOSE:   Check whether the given oidMeId is associated with a voice
*             line, by traversing VoIpVoiceCtpObject and SipUserDataObject
*             ME instances as the searching root, respectively.
*  PARAMETERS:
*      oid - OMCI object id.
*      meId - OMCI ME id.
*      voiceLineArray[] - TRUE: oidMeId is associated with the voice line.
*  RETURNS:
*      UBOOL8.
*  NOTES:
*      None.
*****************************************************************************/
UBOOL8 rutGpon_findVoiceMe(UINT16 oid, UINT16 meId, UBOOL8 voiceLineArray[])
{
    OmciVoiceScratchPad pad = {0};
    UBOOL8 result = FALSE;
    UINT8 idx;

    /* Init voice line array so we know which line(s) affected. */
    for (idx = 0; idx < MAX_VOICE_LINES; idx++)
    {
        voiceLineArray[idx] = FALSE;
    }

    pad.oid= oid;
    pad.meId= meId;
    mibWrapper_traverseObj(MDMOID_VO_IP_VOICE_CTP, NULL,
      testSingleVoipVoiceCtp, &pad);

    result = pad.result;

    if (result == TRUE)
    {
        (void)memcpy_s(voiceLineArray, sizeof(pad.voiceLineArray),
          &pad.voiceLineArray, sizeof(pad.voiceLineArray));
    }

    omciLog_debug("oidMeId(%u,%u), result=%d", oid, meId, result);

#ifdef DMP_X_ITU_ORG_VOICE_SIP_1
    if (result == FALSE)
    {
        /*
         * Test SIP_USER_DATA objects since VoIP Voice CTP objects
         * are not used.
         */
        result = TestVoiceObjectID_SipUserData_Root(oid, meId,
          voiceLineArray);
    }
#endif // DMP_X_ITU_ORG_VOICE_SIP_1

    omciLog_debug("oidMeId(%u,%u), result=%d", oid, meId, result);

    return result;
}

#ifdef DMP_X_ITU_ORG_VOICE_SIP_1

/*****************************************************************************
*  FUNCTION:  getDnsInfo
*  PURPOSE:   Get DNS info in a SipAgentConfigDataObject pointer attributes.
*  PARAMETERS:
*      sipAgentPtr - OMCI object pointer.
*      dns1[] - returned DNS info.
*      dns2[] - returned DNS info.
*      dnsLen - input dns[] len.
*  RETURNS:
*      CmsRet.
*  NOTES:
*      None.
*****************************************************************************/
static CmsRet getDnsInfo(SipAgentConfigDataObject *sipAgentPtr,
  char dns1[], char dns2[], UINT32 dnsLen)
{
    CmsRet ret = CMSRET_OBJECT_NOT_FOUND;
    UBOOL8 foundPrimaryDns = FALSE, foundSecondaryDns = FALSE;
    struct in_addr inAddr;
    char *buf = NULL;

    // if the first 2 bytes of primarySipDns are 0 (0.0.xxx.xxx) then
    // it's pointer to LargeStringObject that represents IPv6 primary DNS address.
    if ((sipAgentPtr->primarySipDns & 0xFFFF0000) == 0)
    {
        if ((buf = rutMib_getLargeString(sipAgentPtr->primarySipDns)) != NULL)
        {
            snprintf(dns1, dnsLen, "%s", buf);
            omciMem_freeAndNullPtr(buf);
            foundPrimaryDns = TRUE;
        }
    }
    else
    {
        // primarySipDns represents IPv4 primary DNS address
        inAddr.s_addr = htonl(sipAgentPtr->primarySipDns);
        snprintf(dns1, dnsLen, "%s", inet_ntoa(inAddr));

        // Signal primary DNS Address found.
        foundPrimaryDns = TRUE;
    }

    // if the first 2 bytes of secondarySipDns are 0 (0.0.xxx.xxx) then
    // it's pointer to LargeStringObject that represents IPv6 secondary DNS address.
    if ((sipAgentPtr->secondarySipDns & 0xFFFF0000) == 0)
    {
        if ((buf = rutMib_getLargeString(sipAgentPtr->secondarySipDns)) != NULL)
        {
            snprintf(dns2, dnsLen, "%s", buf);
            omciMem_freeAndNullPtr(buf);
            foundSecondaryDns = TRUE;
        }
    }
    else
    {
        // secondarySipDns represents IPv4 secondary DNS address
        inAddr.s_addr = htonl(sipAgentPtr->secondarySipDns);
        snprintf(dns2, dnsLen, "%s", inet_ntoa(inAddr));

        // Signal secondary DNS Address found.
        foundSecondaryDns = TRUE;
    }

    if (foundPrimaryDns == TRUE || foundSecondaryDns == TRUE)
    {
        ret = CMSRET_SUCCESS;
    }

    return ret;
}

/*****************************************************************************
*  FUNCTION:  Process_TcpUdpConfigDataObject
*  PURPOSE:   Find OMCI ME instances related to TcpUdpConfigDataObject,
*             and invoke MWLL action API.
*  PARAMETERS:
*      tcpUdpPtr - OMCI object pointer.
*      lineIdx - voice line id.
*  RETURNS:
*      CmsRet.
*  NOTES:
*      None.
*****************************************************************************/
static CmsRet Process_TcpUdpConfigDataObject(TcpUdpConfigDataObject
  *tcpUdpPtr, int lineIdx)
{
    UBOOL8 found = FALSE;
    IpHostConfigDataObject *ipHostPtr = NULL;
    OmciTcpUdpUpdateContext ctx = {0};
    CmsRet setupResult = CMSRET_OBJECT_NOT_FOUND;

    found = rutMib_getObjByOidMeId(MDMOID_IP_HOST_CONFIG_DATA,
      tcpUdpPtr->ipHostPtr, (void**)&ipHostPtr);
    if (found == TRUE)
    {
        // Process IpHostConfigDataObject configuration.

        ctx.ipHostP = ipHostPtr;
        ctx.tcpUdpObjP = tcpUdpPtr;
        setupResult = (CmsRet)mwLL_configSipAgentConfigDataIpHostAddr(
          NULL, &ctx);
        mibWrapper_checkAndFreeObj(ipHostPtr);
    }

    omciDebugPrint(OMCI_DEBUG_MODULE_VOICE,
      "===> Process_TcpUdpConfigDataObject, ipHostPtr=%d, lineIdx=%d, "
      "found=%d, setupResult=%d\n",
      tcpUdpPtr->ipHostPtr, lineIdx, found, setupResult);

    return setupResult;
}

/*****************************************************************************
*  FUNCTION:  Process_SipAgentConfigDataObject
*  PURPOSE:   Find OMCI ME instances related to SipAgentConfigDataObject,
*             and invoke MWLL action API.
*  PARAMETERS:
*      sipAgentPtr - OMCI object pointer.
*      lineIdx - voice line id.
*  RETURNS:
*      CmsRet.
*  NOTES:
*      None.
*****************************************************************************/
static CmsRet Process_SipAgentConfigDataObject(SipAgentConfigDataObject
  *sipAgentPtr, int lineIdx)
{
    OmciSipAgentConfigDataUpdateContext sacCtx = {0};
    char *buf = NULL;
    NetworkAddressObject *netAddrPtr = NULL;
    TcpUdpConfigDataObject *tcpUdpPtr = NULL;
    CmsRet setupResult = CMSRET_OBJECT_NOT_FOUND;
    CmsRet retLL = CMSRET_SUCCESS;

    sacCtx.sipAgentObjP = sipAgentPtr;

    // Setup SIP DNS.
    getDnsInfo(sipAgentPtr, sacCtx.dns1, sacCtx.dns2, OMCI_IPADDR_STR_LEN);

    // Setup SIP host part URI.
    buf = rutMib_getLargeString(sipAgentPtr->hostPartUri);
    if (buf != NULL)
    {
        sacCtx.hostPartUriP = buf;
    }

    // Setup SIP Proxy.
    buf = rutMib_getLargeString(sipAgentPtr->proxyServerAddressPointer);
    if (buf != NULL)
    {
        sacCtx.proxyServerAddressP = buf;
    }

    buf = rutMib_getLargeString(sipAgentPtr->outboundProxyAddressPointer);
    if (buf != NULL)
    {
        sacCtx.outboundProxyAddressP = buf;
    }

    // Setup SIP Registrar.
    if ((sacCtx.proxyServerAddressP != NULL) ||
      (sacCtx.outboundProxyAddressP != NULL))
    {
        if (rutMib_getObjByOidMeId(MDMOID_NETWORK_ADDRESS,
          sipAgentPtr->sipRegistrar, (void**)&netAddrPtr) == TRUE)
        {
            if ((buf = rutMib_getLargeString(netAddrPtr->addressPointer)) != NULL)
            {
                sacCtx.sipRegistrarP = buf;
            }
        }
    }

    // Test for success finding MDMOID_NETWORK_ADDRESS.
    if (netAddrPtr != NULL)
    {
        if (rutMib_getObjByOidMeId(MDMOID_TCP_UDP_CONFIG_DATA,
          sipAgentPtr->tcpUdpPointer, (void**)&tcpUdpPtr) == TRUE)
        {
            // Process TcpUdpConfigDataObject.
            setupResult = Process_TcpUdpConfigDataObject(tcpUdpPtr,
              lineIdx);
        }
    }

    sacCtx.lineIdx = lineIdx;
    retLL = (CmsRet)mwLL_configPptpPotsUniSipAgentConfigData(NULL, &sacCtx);

    omciDebugPrint(OMCI_DEBUG_MODULE_VOICE,
      "===> Process_SipAgentConfigDataObject, vlineIdx=%d, \n"
      "sipProxyServerAddrFound=%d, outboundProxyServerAddrFound=%d, "
      "netAddrFound=%d, tcpUdpFound=%d, setupResult=%d, retLL=%d\n",
      lineIdx,
      (sacCtx.proxyServerAddressP != NULL),
      (sacCtx.outboundProxyAddressP != NULL),
      (netAddrPtr != NULL),
      (tcpUdpPtr != NULL), setupResult, retLL);

    mibWrapper_checkAndFreeObj(netAddrPtr);
    mibWrapper_checkAndFreeObj(tcpUdpPtr);

    omciMem_freeAndNullPtr(sacCtx.hostPartUriP);
    omciMem_freeAndNullPtr(sacCtx.proxyServerAddressP);
    omciMem_freeAndNullPtr(sacCtx.outboundProxyAddressP);
    omciMem_freeAndNullPtr(sacCtx.sipRegistrarP);

    return setupResult;
}

/*****************************************************************************
*  FUNCTION:  Process_SipUserDataObject
*  PURPOSE:   Find OMCI ME instances related to SipUserDataObject,
*             and invoke MWLL action API.
*  PARAMETERS:
*      sipUserDataPtr - OMCI object pointer.
*      lineIdx - voice line id.
*  RETURNS:
*      CmsRet.
*  NOTES:
*      None.
*****************************************************************************/
static CmsRet Process_SipUserDataObject(SipUserDataObject *sipUserDataPtr,
  int lineIdx)
{
    OmciSipUserDataUpdateContext sudCtx = {0};
    char *buf = NULL;
    UBOOL8 found = FALSE;
    NetworkDialPlanTableObject *dialPlanObjP = NULL;
    VoIpAppServiceProfileObject *vaspObjP = NULL;
    AuthenticationSecurityMethodObject *authObjP = NULL;
    SipAgentConfigDataObject *sipAgentObjP = NULL;
    CmsRet setupResult = CMSRET_OBJECT_NOT_FOUND;
    CmsRet retLL = CMSRET_SUCCESS;

    found = rutMib_getObjByOidMeId(MDMOID_NETWORK_DIAL_PLAN_TABLE,
      sipUserDataPtr->networkDialPlanPointer, (void**)&dialPlanObjP);
    if (found == TRUE)
    {
        sudCtx.dialPlanCtx.dialPlanObjP = dialPlanObjP;
        if (GetNetDialPlan(MEID(dialPlanObjP),
          sudCtx.dialPlanCtx.digitMap) != TRUE)
        {
            /* Not a real error. */
            omciLog_debug("Failed to get valid dialplan string");
        }
    }

    found = rutMib_getObjByOidMeId(MDMOID_VO_IP_APP_SERVICE_PROFILE,
      sipUserDataPtr->appServiceProfilePointer, (void**)&vaspObjP);
    if (found == TRUE)
    {
        sudCtx.vaspObjP = vaspObjP;
    }

    found = rutMib_getObjByOidMeId(MDMOID_AUTHENTICATION_SECURITY_METHOD,
      sipUserDataPtr->usernamePassword, (void**)&authObjP);
    if (found == TRUE)
    {
        sudCtx.authObjP = authObjP;
        // Find LargeStringObjects that represent UserPartAor.
        buf = rutMib_getLargeString(sipUserDataPtr->userPartAor);
        sudCtx.userPartAorP = buf;
    }

    found = rutMib_getObjByOidMeId(MDMOID_SIP_AGENT_CONFIG_DATA,
      sipUserDataPtr->sipAgentPointer, (void**)&sipAgentObjP);
    if (found == TRUE)
    {
        // Process the SipAgentConfigDataObject since it is
        // associated with this voice line.
        setupResult = Process_SipAgentConfigDataObject(sipAgentObjP,
          lineIdx);
    }
    else
    {
        OmciSipAgentConfigDataUpdateContext ctx = {.lineIdx = lineIdx};

        retLL = mwLL_clearPptpPotsUniSipAgentConfigData(NULL, &ctx);
    }

    /* Action execution. */
    sudCtx.lineIdx = lineIdx;
    retLL = mwLL_configPptpPotsUniSipUserData(NULL, &sudCtx);
    omciLogMeIdMsgOnErr("mwLL failed", MEID(sipUserDataPtr), retLL);

    mibWrapper_checkAndFreeObj(dialPlanObjP);
    mibWrapper_checkAndFreeObj(vaspObjP);
    mibWrapper_checkAndFreeObj(authObjP);
    mibWrapper_checkAndFreeObj(sipAgentObjP);

    omciMem_freeAndNullPtr(sudCtx.userPartAorP);

    omciDebugPrint(OMCI_DEBUG_MODULE_VOICE,
      "===> Process_SipUserDataObject, usernamePassword=%d, "
      "lineIdx=%d, setupResult=%d, retLL=%d\n",
      sipUserDataPtr->usernamePassword, lineIdx,
      setupResult, retLL);

    return setupResult;
}

/*****************************************************************************
*  FUNCTION:  TestVoiceObjectID_SipAgentConfigData
*  PURPOSE:   Check whether the OMCI ME instance (and other underlying
*             ME instances through its pointer attributes) matches the
*             given oidMeId.
*  PARAMETERS:
*      sipAgentConfigDataID - OMCI ME id in question.
*      oid - OMCI object id.
*      meId - OMCI ME id.
*  RETURNS:
*      UBOOL8.
*  NOTES:
*      None.
*****************************************************************************/
static UBOOL8 TestVoiceObjectID_SipAgentConfigData(UINT16 sipAgentConfigDataID,
  UINT16 oid, UINT16 meId)
{
    SipAgentConfigDataObject *objPtr = NULL;
    UBOOL8 found = FALSE;
    UBOOL8 result = FALSE;

    if ((oid == MDMOID_SIP_AGENT_CONFIG_DATA) && (meId == sipAgentConfigDataID))
    {
        omciLog_debug("oidMeId(%u,%u), sipAgentConfigDataId=%u, result=%d",
          oid, meId, sipAgentConfigDataID, TRUE);
        return TRUE;
    }

    found = rutMib_getObjByOidMeId(MDMOID_SIP_AGENT_CONFIG_DATA,
      sipAgentConfigDataID, (void**)&objPtr);
    if (found == TRUE)
    {
        // Test if SipAgentConfigDataObject has matching MEs
        if (oid == MDMOID_LARGE_STRING)
        {
            if ((meId == objPtr->proxyServerAddressPointer) ||
              (meId == objPtr->outboundProxyAddressPointer) ||
              (meId == objPtr->hostPartUri))
            {
                result = TRUE;
            }
        }
        else if ((oid == MDMOID_NETWORK_ADDRESS) &&
          (meId == objPtr->sipRegistrar))
        {
            result = TRUE;
        }
        else if ((oid == MDMOID_TCP_UDP_CONFIG_DATA) &&
          (meId == objPtr->tcpUdpPointer))
        {
            result = TRUE;
        }

        mibWrapper_checkAndFreeObj(objPtr);
    }

    omciLog_debug("oidMeId(%u,%u), sipAgentConfigDataId=%u, result=%d",
      oid, meId, sipAgentConfigDataID, result);

    return result;
}

/*****************************************************************************
*  FUNCTION:  TestVoiceObjectID_VoipAppServiceProfile
*  PURPOSE:   Check whether the OMCI ME instance (and other underlying
*             ME instances through its pointer attributes) matches the
*             given oidMeId.
*  PARAMETERS:
*      voipAppServiceProfileId - OMCI ME id in question.
*      oid - OMCI object id.
*      meId - OMCI ME id.
*  RETURNS:
*      UBOOL8.
*  NOTES:
*      None.
*****************************************************************************/
static UBOOL8 TestVoiceObjectID_VoipAppServiceProfile(
  UINT16 voipAppServiceProfileId, UINT16 oid, UINT16 meId)
{
    VoIpAppServiceProfileObject *objPtr = NULL;
    UBOOL8 found = FALSE;
    UBOOL8 result = FALSE;

    if ((oid == MDMOID_VO_IP_APP_SERVICE_PROFILE) &&
      (meId == voipAppServiceProfileId))
    {
        omciLog_debug("oidMeId(%u,%u), vaspId=%u, result=%d",
          oid, meId, voipAppServiceProfileId, TRUE);
        return TRUE;
    }

    found = rutMib_getObjByOidMeId(MDMOID_VO_IP_APP_SERVICE_PROFILE,
      voipAppServiceProfileId, (void**)&objPtr);
    if (found == TRUE)
    {
        // Test if VoIpAppServiceProfileObject has matching MEs
        if (oid == MDMOID_NETWORK_ADDRESS)
        {
            if ((meId == objPtr->directConnectUriPointer) ||
              (meId == objPtr->bridgedLineAgentUriPointer) ||
              (meId == objPtr->conferenceFactoryUriPointer))
            {
                result = TRUE;
            }
        }
        mibWrapper_checkAndFreeObj(objPtr);
    }

    omciLog_debug("oidMeId(%u,%u), vaspId=%u, result=%d",
      oid, meId, voipAppServiceProfileId, result);

    return result;
}

/*****************************************************************************
*  FUNCTION:  TestVoiceObjectID_SipUserData
*  PURPOSE:   Check whether the OMCI ME instance (and other underlying
*             ME instances through its pointer attributes) matches the
*             given oidMeId.
*  PARAMETERS:
*      sipUserDataID - OMCI ME id in question.
*      oid - OMCI object id.
*      meId - OMCI ME id.
*  RETURNS:
*      UBOOL8.
*  NOTES:
*      None.
*****************************************************************************/
static UBOOL8 TestVoiceObjectID_SipUserData(UINT16 sipUserDataID, UINT16 oid,
  UINT16 meId)
{
    SipUserDataObject *objPtr = NULL;
    UBOOL8 found = FALSE;
    UBOOL8 result = FALSE;

    if ((oid == MDMOID_SIP_USER_DATA) && (meId == sipUserDataID))
    {
        omciLog_debug("oidMeId(%u,%u), sipUserDataId=%u, result=%d",
          oid, meId, sipUserDataID, TRUE);
        return TRUE;
    }

    found = rutMib_getObjByOidMeId(MDMOID_SIP_USER_DATA,
      sipUserDataID, (void**)&objPtr);
    if (found == TRUE)
    {
        // Test if SipUserDataObject has matching MEs
        if (((oid == MDMOID_VOICE_FEATURE_ACCESS_CODES) &&
             (meId == objPtr->featureCodePointer)) ||
            (TestVoiceObjectID_SipAgentConfigData(objPtr->sipAgentPointer,
             oid, meId) == TRUE) ||
            (TestVoiceObjectID_VoipAppServiceProfile(objPtr->appServiceProfilePointer,
             oid, meId) == TRUE) ||
            ((oid == MDMOID_NETWORK_DIAL_PLAN_TABLE) &&
             (meId == objPtr->networkDialPlanPointer)) ||
            ((oid == MDMOID_AUTHENTICATION_SECURITY_METHOD) &&
             (meId == objPtr->usernamePassword)) ||
            ((oid == MDMOID_LARGE_STRING) && (meId == objPtr->userPartAor)) ||
            ((oid == MDMOID_NETWORK_ADDRESS) &&
             (meId == objPtr->voiceMailServerSipUri)))
        {
            result = TRUE;
        }
        mibWrapper_checkAndFreeObj(objPtr);
    }

    omciLog_debug("oidMeId(%u,%u), sipUserDataId=%u, result=%d",
      oid, meId, sipUserDataID, result);

    return result;
}

/*****************************************************************************
*  FUNCTION:  testSingleSipUserData
*  PURPOSE:   Check whether the given oidMeId is associated with a voice
*             line, on a single SipUserDataObject.
*  PARAMETERS:
*      objP - pointer to the object.
*      ctxP - pointer to the input data.
*  RETURNS:
*      TRUE: continue the traversing.
*  NOTES:
*      None.
*****************************************************************************/
static UBOOL8 testSingleSipUserData(void *objP, void *ctxP)
{
    SipUserDataObject *objPtr = (SipUserDataObject*)objP;
    OmciVoiceScratchPad *padP = (OmciVoiceScratchPad*)ctxP;
    int lineIdx;
    UINT16 oid = padP->oid;
    UINT16 meId = padP->meId;

    // Find voice line index associated with this MDMOID_SIP_USER_DATA.
    lineIdx = omciInv_getPotsPortOamIdxFromOmciMeId(objPtr->pptpPointer);
    if (lineIdx >= MAX_VOICE_LINES)
    {
        omciLog_error("Invalid voice line index %d for POTS ME ID %u",
          lineIdx, objPtr->pptpPointer);
        /* To continue traversing. */
        return TRUE;
    }

    // Test if SipUserDataObject has matching MEs
    if (((oid == MDMOID_SIP_USER_DATA) && (MEID(objPtr) == meId)) ||
        (TestVoiceObjectID_PptpPots(objPtr->pptpPointer, oid, meId) == TRUE) ||
        ((oid == MDMOID_VOICE_FEATURE_ACCESS_CODES) &&
         (meId == objPtr->featureCodePointer)) ||
        (TestVoiceObjectID_SipAgentConfigData(objPtr->sipAgentPointer,
          oid, meId) == TRUE) ||
        (TestVoiceObjectID_VoipAppServiceProfile(objPtr->appServiceProfilePointer,
          oid, meId) == TRUE) ||
        ((oid == MDMOID_NETWORK_DIAL_PLAN_TABLE) &&
         (meId == objPtr->networkDialPlanPointer)) ||
        ((oid == MDMOID_AUTHENTICATION_SECURITY_METHOD) &&
         (meId == objPtr->usernamePassword)) ||
        ((oid == MDMOID_LARGE_STRING) && (meId == objPtr->userPartAor)) ||
        ((oid == MDMOID_NETWORK_ADDRESS) &&
         (meId == objPtr->voiceMailServerSipUri)))
    {
        padP->voiceLineArray[lineIdx] = TRUE;
        padP->result = TRUE;
    }

    omciLog_debug("oidMeId(%u,%u), result=%d", oid, meId, padP->result);

    // To continue traversing as multiple-matching is possible
    return TRUE;
}

/*****************************************************************************
*  FUNCTION:  TestVoiceObjectID_SipUserData_Root
*  PURPOSE:   Check whether the given oidMeId is associated with a voice
*             line, by traversing SipUserDataObject ME instances as the
*             searching root.
*  PARAMETERS:
*      oid - OMCI object id.
*      meId - OMCI ME id.
*      voiceLineArray[] - TRUE: oidMeId is associated with the voice line.
*  RETURNS:
*      UBOOL8.
*  NOTES:
*      None.
*****************************************************************************/
static UBOOL8 TestVoiceObjectID_SipUserData_Root(UINT16 oid, UINT16 meId,
  UBOOL8 voiceLineArray[])
{
    OmciVoiceScratchPad pad = {0};

    pad.oid= oid;
    pad.meId= meId;
    mibWrapper_traverseObj(MDMOID_SIP_USER_DATA, NULL,
      testSingleSipUserData, &pad);

    if (pad.result == TRUE)
    {
        (void)memcpy_s(voiceLineArray, sizeof(pad.voiceLineArray),
          &pad.voiceLineArray, sizeof(pad.voiceLineArray));
    }

    omciLog_debug("oidMeId(%u,%u), result=%d", oid, meId, pad.result);

    return pad.result;
}

static UINT32 getTokenLength(UINT8 *bufP, UINT32 maxLen)
{
    UINT32 idx;

    // Loop through buffer characters trying to find last non-NULL,
    // non-space character.
    for (idx = maxLen; idx > 0; --idx)
    {
        // Test for NULL or ASCII space char.
        if ((bufP[idx - 1] != ' ') && (bufP[idx - 1] != 0))
        {
            // Done.
            return idx;
        }
    }

    return 0;
}

/*****************************************************************************
*  FUNCTION:  getDialPlan
*  PURPOSE:   Get dial plan digit map from a single table entry, and
*             concatenate.
*  PARAMETERS:
*      objP - pointer to the object.
*      ctxP - pointer to the input data.
*  RETURNS:
*      TRUE: continue the traversing.
*  NOTES:
*      None.
*****************************************************************************/
static UBOOL8 getDialPlan(void *objP, void *ctxP)
{
    UINT8 *entryP = NULL;
    UINT32 entryLen = 0;
    UINT32 tokenLength = 0;
    UINT32 remaining = 0;
    UINT32 hexStrLen = 0;
    DialPlanTableObject *dialPlanEntryPtr = (DialPlanTableObject*)objP;
    char *hexStrP = dialPlanEntryPtr->dialPlan;
    OmciDialPlanTravCtx *travP = (OmciDialPlanTravCtx*)ctxP;
    OmciTravBuf *padP = &travP->pad;
    CmsRet ret = CMSRET_SUCCESS;

    if (hexStrP == NULL)
    {
        return TRUE;
    }

    /* Row width matches setDialPlanTable() in rut_mib_tbl.c (OMCI_ENTRY_SIZE_60). */
    hexStrLen = paramLenHexStrMax(hexStrP, OMCI_ENTRY_SIZE_60);

    /* Need indices [2],[3] and four nibbles of prefix before token hex. */
    if (hexStrLen < 4U)
    {
        omciLog_debug("Dial plan row hex too short: %u", hexStrLen);
        return TRUE;
    }

    /* Only check entries with add action 0x01, ignore remove action. */
    if ((hexStrP[2] == '0') && (hexStrP[3] == '1'))
    {
        /* Move to the token field. */
        hexStrP += 4;
        ret = omciUtl_hexStringToBinaryBuf(hexStrP, &entryP, &entryLen);
        if (ret == CMSRET_SUCCESS)
        {
            /* Add token to dial plan string. */
            tokenLength = getTokenLength(entryP, entryLen);

            /* Need tokenLength bytes plus one for '|' delimiter. */
            if (padP->len >= MAX_DIAL_PLAN_STR_SIZE)
            {
                remaining = 0;
            }
            else
            {
                remaining = MAX_DIAL_PLAN_STR_SIZE - padP->len - 1U;
            }

            if (tokenLength > remaining)
            {
                omciLog_error("Dial plan exceeds buffer: len=%u, token=%u",
                  padP->len, tokenLength);
                memset(padP->bufP, 0, MAX_DIAL_PLAN_STR_SIZE);
                padP->len = 0;
                travP->overflowB = TRUE;
                ret = CMSRET_INTERNAL_ERROR;
            }
            else
            {
                (void)memcpy_s(&(padP->bufP[padP->len]),
                  MAX_DIAL_PLAN_STR_SIZE - padP->len, entryP, tokenLength);
                padP->len += tokenLength;

                /* Add delimeter "|". */
                (void)memcpy_s(&(padP->bufP[padP->len]),
                  MAX_DIAL_PLAN_STR_SIZE - padP->len, "|", 1);
                padP->len++;
            }
        }
        else
        {
            ret = CMSRET_INTERNAL_ERROR;
            omciLog_error("omciUtl_hexStringToBinaryBuf() failed");
        }
        omciMem_freeAndNullPtr(entryP);
    }

    return (ret == CMSRET_SUCCESS) ? TRUE : FALSE;
}

/*****************************************************************************
*  FUNCTION:  GetNetDialPlan
*  PURPOSE:   Get dial plan digit map (in string) from a DialPlanTableObject
*             with given meId. This function traverses all entries in the
*             Dial plan table attribute.
*  PARAMETERS:
*      meId - OMCI ME id.
*      dialPlanStrArray[] - returned buffer for dial plan.
*  RETURNS:
*      TRUE: continue the traversing.
*  NOTES:
*      None.
*****************************************************************************/
static UBOOL8 GetNetDialPlan(UINT16 meId, UINT8 dialPlanStrArray[])
{
    OmciDialPlanTravCtx trav = {0};
    UINT32 totalTokenLen = 0;

    memset(dialPlanStrArray, 0, MAX_DIAL_PLAN_STR_SIZE);

    trav.pad.len = 0;
    trav.pad.bufP = (UINT8*)dialPlanStrArray;
    mibWrapper_traverseTableAttrEntryByOidMeId(
      MDMOID_NETWORK_DIAL_PLAN_TABLE, meId,
      MDMOID_DIAL_PLAN_TABLE, NULL,
      getDialPlan, &trav);

    if (trav.overflowB)
    {
        return FALSE;
    }

    totalTokenLen = trav.pad.len;

    // remove last delimeter "|"
    if (totalTokenLen > 0 && dialPlanStrArray[totalTokenLen - 1] == '|')
    {
        totalTokenLen--;
        dialPlanStrArray[totalTokenLen] = '\0';
    }

    omciLog_debug("Dial plan string %s, len=%u",
      dialPlanStrArray, strlen((char*)dialPlanStrArray));

    return (totalTokenLen > 0);
}

/*****************************************************************************
*  FUNCTION:  rutGpon_SetDialPlan
*  PURPOSE:   Get dial plan digit map (in string) from a DialPlanTableObject,
*             and invoke MWLL action API.
*  PARAMETERS:
*      objP - pointer to the object.
*  RETURNS:
*      CmsRet.
*  NOTES:
*      None.
*****************************************************************************/
CmsRet rutGpon_SetDialPlan(NetworkDialPlanTableObject *dialPlanObjP)
{
    OmciDialPlanUpdateContext ctx = {0};
    CmsRet ret = CMSRET_SUCCESS;

    ctx.dialPlanObjP = dialPlanObjP;
    // Concatenate all tokens into single dial plan string,
    // for valid Dial Plan string.
    if (GetNetDialPlan(MEID(dialPlanObjP), ctx.digitMap) != TRUE)
    {
        /* Not a real error. */
        omciLog_debug("Failed to get valid dialplan string");
    }

    ret = (CmsRet)mwLL_configPptpPotsUniNetworkDialPlanTable(NULL, &ctx);

    return ret;
}
#endif // DMP_X_ITU_ORG_VOICE_SIP_1

#endif // DMP_X_ITU_ORG_VOICE_1
