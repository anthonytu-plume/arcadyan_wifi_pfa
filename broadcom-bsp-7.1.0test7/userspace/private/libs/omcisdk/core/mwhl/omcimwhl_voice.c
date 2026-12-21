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
*      OMCI MiddleWare Higher Layer (MWHL) implementation.
*
*****************************************************************************/

#ifdef DMP_X_ITU_ORG_VOICE_1

/* ---- Include Files ----------------------------------------------------- */

#include "owsvc_api.h"
#include "omci_cfg_lkup.h"
#include "rut_mib_lkup.h"
#include "omci_mib_init.h"
#include "omci_dm_util.h"
#include "omcimwll_api.h"
#include "rut_gpon_voice.h"


/* ---- Private Constants and Types --------------------------------------- */

typedef struct
{
    VoiceMwLLUtilFunc mwLLFuncP;
    OmciObjKey *rObjKeyP;
    void *ctxP;
} OmciVoiceScratchPad;


/* ---- Macro API definitions --------------------------------------------- */


/* ---- Private Function Prototypes --------------------------------------- */

static BcmRet traverseRelatedVoiceLine(UINT16 oid, UINT16 meId,
  OmciVoiceScratchPad *padP);


/* ---- Private Variables ------------------------------------------------- */


/* ---- Functions --------------------------------------------------------- */

/*****************************************************************************
*  FUNCTION:  traverseRelatedVoiceLine
*  PURPOSE:   For a given object identified by oidMeId, find the related
*             voice line index, and invoke the callback function.
*  PARAMETERS:
*      oid - OMCI object ID (not class ID).
*      meId - OMCI ME ID.
*      padP - pointer to scratch pad.
*  RETURNS:
*      BcmRet.
*  NOTES:
*      None.
*****************************************************************************/
static BcmRet traverseRelatedVoiceLine(UINT16 oid, UINT16 meId,
  OmciVoiceScratchPad *padP)
{
    UINT16 lineIdx;
    UBOOL8 voiceLineArray[MAX_VOICE_LINES] = {0};
    OmciVoiceGenUpdateContext *ctxP = NULL;
    BcmRet ret = BCMRET_SUCCESS;

    if (rutGpon_findVoiceMe(oid, meId, voiceLineArray) == TRUE)
    {
        for (lineIdx = 0; lineIdx < MAX_VOICE_LINES; lineIdx++)
        {
            if (voiceLineArray[lineIdx] == TRUE)
            {
                if (padP->mwLLFuncP != NULL)
                {
                    BcmRet rc;
                    ctxP = (OmciVoiceGenUpdateContext*)padP->ctxP;
                    ctxP->lineIdx = lineIdx;
                    rc = padP->mwLLFuncP(padP->rObjKeyP, padP->ctxP);
                    if ((rc != BCMRET_SUCCESS) && (ret == BCMRET_SUCCESS))
                    {
                        ret = rc;
                    }
                }
            }
        }
    }

    return ret;
}

/*****************************************************************************
*  FUNCTION:  mwHL_sipAgentConfigDataObj_set
*  PURPOSE:   MWHL function.
*  PARAMETERS:
*      iObjInfoP - OMCI object pointer.
*  RETURNS:
*      BcmRet.
*  NOTES:
*      This function only applies hostPartUri. Other attributes in
*      sipAgentConfigDataObj are handled in
*      mwLL_configPptpPotsUniSipAgentConfigData().
*****************************************************************************/
BcmRet mwHL_sipAgentConfigDataObj_set(OmciMwObjInfo *iObjInfoP)
{
    SipAgentConfigDataObject *objP =
       (SipAgentConfigDataObject*)iObjInfoP->objP;
    OmciVoiceGenUpdateContext ctx = {0};
    OmciVoiceScratchPad pad = {0};
    BcmRet ret = BCMRET_SUCCESS;

    ctx.objP = objP;
    ctx.paramP = rutMib_getLargeString(objP->hostPartUri);
    pad.mwLLFuncP = (VoiceMwLLUtilFunc)mwLL_configPptpPotsUniHostPartUri;
    pad.rObjKeyP = NULL;
    pad.ctxP = &ctx;
    (void)traverseRelatedVoiceLine(OID(objP), MEID(objP), &pad);

    omciMem_freeAndNullPtr(ctx.paramP);

    omciMwHLTrace("oidMeId(%u,%u), ret=%d\n", OID(objP), MEID(objP), ret);

    return ret;
}

/*****************************************************************************
*  FUNCTION:  mwHL_voIpMediaProfileObj_set
*  PURPOSE:   MWHL function.
*  PARAMETERS:
*      iObjInfoP - OMCI object pointer.
*  RETURNS:
*      BcmRet.
*  NOTES:
*      None.
*****************************************************************************/
BcmRet mwHL_voIpMediaProfileObj_set(OmciMwObjInfo *iObjInfoP)
{
    VoIpMediaProfileObject *objP =
       (VoIpMediaProfileObject*)iObjInfoP->objP;
    OmciVoIpMediaProfileUpdateContext ctx = {0};
    OmciVoiceScratchPad pad = {0};
    BcmRet ret = BCMRET_SUCCESS;

    ctx.mediaProfileObjP = objP;
    pad.mwLLFuncP = (VoiceMwLLUtilFunc)mwLL_configPptpPotsUniVoIpMediaProfile;
    pad.rObjKeyP = NULL;
    pad.ctxP = &ctx;
    (void)traverseRelatedVoiceLine(OID(objP), MEID(objP), &pad);

    omciMwHLTrace("oidMeId(%u,%u), ret=%d\n", OID(objP), MEID(objP), ret);

    return ret;
}

/*****************************************************************************
*  FUNCTION:  mwHL_voiceServiceObj_set
*  PURPOSE:   MWHL function.
*  PARAMETERS:
*      iObjInfoP - OMCI object pointer.
*  RETURNS:
*      BcmRet.
*  NOTES:
*      None.
*****************************************************************************/
BcmRet mwHL_voiceServiceObj_set(OmciMwObjInfo *iObjInfoP)
{
    VoiceServiceProfileObject *objP =
       (VoiceServiceProfileObject*)iObjInfoP->objP;
    OmciVoiceGenUpdateContext ctx = {0};
    OmciVoiceScratchPad pad = {0};
    BcmRet ret = BCMRET_SUCCESS;

    ctx.objP = objP;
    pad.mwLLFuncP = (VoiceMwLLUtilFunc)mwLL_configPptpPotsUniVoiceService;
    pad.rObjKeyP = NULL;
    pad.ctxP = &ctx;
    (void)traverseRelatedVoiceLine(OID(objP), MEID(objP), &pad);

    omciMwHLTrace("oidMeId(%u,%u), ret=%d\n", OID(objP), MEID(objP), ret);

    return ret;
}

/*****************************************************************************
*  FUNCTION:  mwHL_rtpProfileDataObj_set
*  PURPOSE:   MWHL function.
*  PARAMETERS:
*      iObjInfoP - OMCI object pointer.
*  RETURNS:
*      BcmRet.
*  NOTES:
*      None.
*****************************************************************************/
BcmRet mwHL_rtpProfileDataObj_set(OmciMwObjInfo *iObjInfoP)
{
    RtpProfileDataObject *objP =
       (RtpProfileDataObject*)iObjInfoP->objP;
    OmciVoiceGenUpdateContext ctx = {0};
    OmciVoiceScratchPad pad = {0};
    BcmRet ret = BCMRET_SUCCESS;

    ctx.objP = objP;
    pad.mwLLFuncP = (VoiceMwLLUtilFunc)mwLL_configPptpPotsUniRtpProfileData;
    pad.rObjKeyP = NULL;
    pad.ctxP = &ctx;
    (void)traverseRelatedVoiceLine(OID(objP), MEID(objP), &pad);

    omciMwHLTrace("oidMeId(%u,%u), ret=%d\n", OID(objP), MEID(objP), ret);

    return ret;
}

#ifdef DMP_X_ITU_ORG_VOICE_SIP_1

/*****************************************************************************
*  FUNCTION:  mwHL_voIpAppServiceProfileObj_set
*  PURPOSE:   MWHL function.
*  PARAMETERS:
*      iObjInfoP - OMCI object pointer.
*  RETURNS:
*      BcmRet.
*  NOTES:
*      None.
*****************************************************************************/
BcmRet mwHL_voIpAppServiceProfileObj_set(OmciMwObjInfo *iObjInfoP)
{
    VoIpAppServiceProfileObject *objP =
       (VoIpAppServiceProfileObject*)iObjInfoP->objP;
    OmciVoiceGenUpdateContext ctx = {0};
    OmciVoiceScratchPad pad = {0};
    BcmRet ret = BCMRET_SUCCESS;

    ctx.objP = objP;
    pad.mwLLFuncP = (VoiceMwLLUtilFunc)mwLL_configPptpPotsUniVoIpAppServiceProfile;
    pad.rObjKeyP = NULL;
    pad.ctxP = &ctx;
    (void)traverseRelatedVoiceLine(OID(objP), MEID(objP), &pad);

    omciMwHLTrace("oidMeId(%u,%u), ret=%d\n", OID(objP), MEID(objP), ret);

    return ret;
}

#endif /* DMP_X_ITU_ORG_VOICE_SIP_1 */

#endif /* DMP_X_ITU_ORG_VOICE_1 */
