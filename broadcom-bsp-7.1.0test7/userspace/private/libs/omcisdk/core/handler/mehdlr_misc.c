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
*      CRUD handlers for Miscellaneous OMCI MEs.
*
*****************************************************************************/

/* ---- Include Files ----------------------------------------------------- */

#include "owsvc_api.h"
#include "omcimwhl_api.h"
#include "omcimwll_api.h"
#include "rut_mib_lkup.h"
#include "omci_dm_util.h"
#include "omci_crud_api.h"


/* ---- Private Constants and Types --------------------------------------- */


/* ---- Private Function Prototypes --------------------------------------- */


/* ---- Private Variables ------------------------------------------------- */


/* ---- Functions --------------------------------------------------------- */

CmsRet eSCObject_set(
  ESCObject *newObjP,
  ESCObject *currObjP)
{
    ESCObjectAttr attrExecFlags = {._anyData = 0};
    ESCObjectAttr attrFailFlags = {._anyData = 0};
    OmciMwObjInfo iObjInfo = {0};
    CmsRet ret = CMSRET_SUCCESS;

    initIObjInfo(iObjInfo, newObjP, currObjP,
      &attrExecFlags, &attrFailFlags);

    /*
     * G.988 9.13.11 OLT challenge status: "When the OLT performs the first
     * of possibly several set operations to the OLT crypto capabilities ...
     * a side effect of the set operation is that the ONU sets the OLT
     * challenge status attribute to false."
     * Apply this side-effect BEFORE evaluating the trigger flags so that a
     * combined Set carrying both a new OLTCryptoCapabilities value and
     * OLTChallengeStatus=TRUE cannot trigger challenge processing against
     * unvalidated capabilities.
     */
    if (omciUtl_strcmp(newObjP->OLTCryptoCapabilities,
      currObjP->OLTCryptoCapabilities) != 0)
    {
        newObjP->OLTChallengeStatus = FALSE;
        newObjP->OLTResultStatus = FALSE;
    }

    /* Step: Construct ExecAttrFlags. */
    if (newObjP->OLTChallengeStatus == TRUE &&
      (currObjP->OLTChallengeStatus == FALSE))
    {
        setExecAttrFlag(attrExecFlags, OLTChallengeStatus);
    }

    cmpIntAttrSetExecFlag(attrExecFlags, newObjP, currObjP, OLTResultStatus);

    /* Step: Actions. */
    if (isAnyExecAttrFlagSet(attrExecFlags) == TRUE)
    {
        ret = (CmsRet)mwHL_escObj_set(&iObjInfo);

        omciLogMeIdMsgOnErr("mwHL failed", MEID(newObjP), ret);

        ret = getRetFromAttrFailFlags(ret, attrFailFlags);
    }

    /* Step: Log/Trace. */
    omciMibMeExecTrace(newObjP, attrExecFlags._anyData,
      attrFailFlags._anyData, ret);
    omciLogMeIdOnErr(MEID(newObjP), ret);

    return ret;
}

CmsRet broadcastKeyTableObject_set(
  BroadcastKeyTableObject *newObjP,
  BroadcastKeyTableObject *currObjP __attribute__((unused)))
{
    ESCObject *escObjP = NULL;
    UBOOL8 found = FALSE;
    ESCObjectAttr attrExecFlags = {._anyData = 0};
    ESCObjectAttr attrFailFlags = {._anyData = 0};
    OmciMwObjInfo iObjInfo = {0};
    OmciEscUpdateContext ctx = {OMCI_ACTION_EDIT, newObjP, NULL};
    CmsRet ret = CMSRET_SUCCESS;
    UINT16 meId;

    /* Extract meId from object structure. */
    getObjMeIdUpdateRetOnErr(newObjP, currObjP, meId);

    /*
     * BroadcastKeyTableObject is a table attribute,
     * get the parent ESCObject.
     */
    found = rutMib_getObjByOidMeId(MDMOID_ESC, meId, (void**)&escObjP);
    if (found != TRUE)
    {
        /* Should never happen. */
        omciLog_error("ESC ME oidMeId(%u,%u) not found",
          MDMOID_ESC, meId);
        return CMSRET_INTERNAL_ERROR;
    }

    initIObjInfo(iObjInfo, escObjP, NULL,
      &attrExecFlags, &attrFailFlags);

    setExecAttrFlag(attrExecFlags, broadcastKeyTable);

    /* Step: Actions. */
    ret = (CmsRet)mwLL_escObj_set(&iObjInfo, &ctx);
    omciLogMeIdMsgOnErr("mwLL failed", MEID(escObjP), ret);
    ret = getRetFromAttrFailFlags(ret, attrFailFlags);

    /* Step: Log/Trace. */
    omciMibMeExecTrace(escObjP, attrExecFlags._anyData,
      attrFailFlags._anyData, ret);
    omciLogMeIdOnErr(MEID(escObjP), ret);

    /* Free the ESCObject. */
    mibWrapper_checkAndFreeObj(escObjP);

    return ret;
}

/* Triggered internally when re-creating the default OMCI MIB. */
CmsRet broadcastKeyTableObject_delete(
  BroadcastKeyTableObject *objP)
{
    ESCObject *escObjP = NULL;
    UBOOL8 found = FALSE;
    ESCObjectAttr attrExecFlags = {._anyData = 0};
    ESCObjectAttr attrFailFlags = {._anyData = 0};
    OmciMwObjInfo iObjInfo = {0};
    OmciEscUpdateContext ctx = {OMCI_ACTION_DELETE, NULL, NULL};
    CmsRet ret = CMSRET_SUCCESS;
    UINT16 meId;

    /* Extract meId from object structure. */
    getObjMeIdRetOnErr(objP, meId);

    /*
     * BroadcastKeyTableObject is a table attribute,
     * get the parent ESCObject.
     */
    found = rutMib_getObjByOidMeId(MDMOID_ESC, meId, (void**)&escObjP);
    if (found != TRUE)
    {
        /* Should never happen. */
        omciLog_error("ESC ME oidMeId(%u,%u) not found", MDMOID_ESC, meId);
        return CMSRET_INTERNAL_ERROR;
    }

    initIObjInfo(iObjInfo, escObjP, NULL,
      &attrExecFlags, &attrFailFlags);

    setExecAttrFlag(attrExecFlags, broadcastKeyTable);

    /* Step: Actions. */
    ret = (CmsRet)mwLL_escObj_set(&iObjInfo, &ctx);
    omciLogMeIdMsgOnErr("mwLL failed", MEID(escObjP), ret);
    ret = getRetFromAttrFailFlags(ret, attrFailFlags);

    /* Step: Log/Trace. */
    omciMibMeExecTrace(escObjP, attrExecFlags._anyData,
      attrFailFlags._anyData, ret);
    omciLogMeIdOnErr(MEID(escObjP), ret);

    /* Free the ESCObject. */
    mibWrapper_checkAndFreeObj(escObjP);

    return ret;
}
