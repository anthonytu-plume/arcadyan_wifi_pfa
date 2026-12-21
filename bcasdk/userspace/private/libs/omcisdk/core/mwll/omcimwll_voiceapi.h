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
*      OMCI MiddleWare Lower Layer API (MWLL) header file for Voice.
*
*****************************************************************************/

#ifndef _OMCIMWLL_VOICEAPI_H
#define _OMCIMWLL_VOICEAPI_H


/* ---- Include Files ----------------------------------------------------- */

#include "owsvc_api.h"
#include "owrut_api.h"
#include "omci_dm_util.h"
#include "omcimw_defs.h"


/* ---- Constants and Types ----------------------------------------------- */

typedef BcmRet (*VoiceMwLLUtilFunc)(OmciObjKey *rObjKeyP, void *ctxP);


/* ---- Macro API definitions --------------------------------------------- */

#define setPotsRcId(_rcId, _phyId) \
{ \
    (_rcId).uniPort.phyType = OMCI_PHY_POTS; \
    (_rcId).uniPort.phyId = (_phyId); \
}

#define setAllPotsUniAdminMode(_enable) \
{ \
    OwSalUpdateVoiceParams salParams = {0}; \
    salParams.adminMode.enable = (_enable); \
 \
    (void)_owsal_updateVoice(OWSAL_UPDTVOICE_ALLPOTSUNI_ADMINMODE, \
      NULL, &salParams); \
}

#define salUpdateVoiceObjLine(_type, _lineIdx, _objP) \
{ \
    OwSalResourceId rcId = {0}; \
    OwSalUpdateVoiceParams salParams = {0}; \
 \
    setPotsRcId(rcId, (_lineIdx)); \
    salParams.omciObj.omciObjP = (_objP); \
    (void)_owsal_updateVoice((_type), &rcId, &salParams); \
}

#define salUpdateVoiceStrLine(_type, _lineIdx, _strP) \
{ \
    OwSalResourceId rcId = {0}; \
    OwSalUpdateVoiceParams salParams = {0}; \
 \
    setPotsRcId(rcId, (_lineIdx)); \
    salParams.genStrP = (_strP); \
    (void)_owsal_updateVoice((_type), &rcId, &salParams); \
}

#define salUpdateVoiceIntLine(_type, _lineIdx, _intVal) \
{ \
    OwSalResourceId rcId = {0}; \
    OwSalUpdateVoiceParams salParams = {0}; \
 \
    setPotsRcId(rcId, (_lineIdx)); \
    salParams.genIntVal = (_intVal); \
    (void)_owsal_updateVoice((_type), &rcId, &salParams); \
}

#define salUpdateVoiceObj(_type, _objP) \
{ \
    OwSalUpdateVoiceParams salParams = {0}; \
 \
    salParams.omciObj.omciObjP = (_objP); \
    (void)_owsal_updateVoice((_type), NULL, &salParams); \
}

#define mwLL_setVoiceConfigComplete() \
{ \
    (void)_owsal_updateVoice(OWSAL_UPDTVOICE_COMPLETE, NULL, NULL); \
}


/* ---- Variable Externs -------------------------------------------------- */


/* ---- Function Prototypes ----------------------------------------------- */

/* Voice utility. */

BcmRet mwLL_configPptpPotsUniAdminState(OmciObjKey *rObjKeyP,
  OmciPptpPotsUniUpdateContext *ctxP);
BcmRet mwLL_configSipAgentConfigDataIpHostAddr(OmciObjKey *rObjKeyP,
  OmciTcpUdpUpdateContext *ctxP);
BcmRet mwLL_configPptpPotsUniNetworkDialPlanTable(OmciObjKey *rObjKeyP,
  OmciDialPlanUpdateContext *ctxP);
BcmRet mwLL_configPptpPotsUniVoIpMediaProfile(OmciObjKey *rObjKeyP,
  OmciVoIpMediaProfileUpdateContext *ctxP);

BcmRet mwLL_clearPptpPotsUniSipAgentConfigData(OmciObjKey *rObjKeyP,
  OmciSipAgentConfigDataUpdateContext *ctxP);
BcmRet mwLL_configPptpPotsUniSipAgentConfigData(OmciObjKey *rObjKeyP,
  OmciSipAgentConfigDataUpdateContext *ctxP);
BcmRet mwLL_configPptpPotsUniHostPartUri(OmciObjKey *rObjKeyP,
  OmciVoiceGenUpdateContext *ctxP);

BcmRet mwLL_clearPptpPotsUniSipUserData(OmciObjKey *rObjKeyP,
  OmciSipUserDataUpdateContext *ctxP);
BcmRet mwLL_configPptpPotsUniSipUserData(OmciObjKey *rObjKeyP,
  OmciSipUserDataUpdateContext *ctxP);

BcmRet mwLL_configPptpPotsUniVoIpMediaProfile(OmciObjKey *rObjKeyP,
  OmciVoIpMediaProfileUpdateContext *ctxP);
BcmRet mwLL_configPptpPotsUniVoiceService(OmciObjKey *rObjKeyP,
  OmciVoiceGenUpdateContext *ctxP);
BcmRet mwLL_configPptpPotsUniRtpProfileData(OmciObjKey *rObjKeyP,
  OmciVoiceGenUpdateContext *ctxP);
BcmRet mwLL_configPptpPotsUniVoIpAppServiceProfile(OmciObjKey *rObjKeyP,
  OmciVoiceGenUpdateContext *ctxP);

/* Voice service. */

BcmRet mwLL_pptpPotsUniObj_set(OmciMwObjInfo *iObjInfoP,
  OmciGenUpdateContext *ctxP);
BcmRet mwLL_voIpConfigDataObj_set(OmciMwObjInfo *iObjInfoP,
  OmciGenUpdateContext *ctxP);
BcmRet mwLL_rtpPmHistoryDataObj_get(OmciMwObjInfo *iObjInfoP,
  OmciGenGetContext *ctxP);


#endif /* _OMCIMWLL_VOICEAPI_H */
