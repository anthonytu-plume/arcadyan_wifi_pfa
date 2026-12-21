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

/* ---- Include Files ----------------------------------------------------- */

#include "owsvc_api.h"
#include "omci_cfg_lkup.h"
#include "rut_mib_lkup.h"
#include "omci_mib_init.h"
#include "omci_dm_util.h"
#include "me_handlers.h"
#include "omcimwll_api.h"


/* ---- Private Constants and Types --------------------------------------- */


/* ---- Macro API definitions --------------------------------------------- */


/* ---- Private Function Prototypes --------------------------------------- */


/* ---- Private Variables ------------------------------------------------- */


/* ---- Functions --------------------------------------------------------- */

/*****************************************************************************
*  FUNCTION:  mwHL_onuGObj_set
*  PURPOSE:   MWHL function.
*  PARAMETERS:
*      iObjInfoP - OMCI object pointer.
*  RETURNS:
*      BcmRet.
*  NOTES:
*      None.
*****************************************************************************/
BcmRet mwHL_onuGObj_set(OmciMwObjInfo *iObjInfoP)
{
    OnuGObject *objP =
       (OnuGObject*)iObjInfoP->objP;
    OnuGObjectAttr *execFlagsP =
      (OnuGObjectAttr*)(iObjInfoP->attrExecFlagsP);
    BcmRet ret = BCMRET_SUCCESS;

    /* Actions. */
    if (execFlagsP->adminState != 0)
    {
        /* G.988->9.1.1 Administrative state: locks(1), unlocks(0). */
        if (objP->adminState == ME_ADMIN_STATE_LOCKED)
        {
            rutGpon_configPptpEthUniAdminStateAll(ME_ADMIN_STATE_LOCKED);
            rutGpon_configVeipUniAdminStateAll(ME_ADMIN_STATE_LOCKED);
            rutGpon_disableAllGemPortNetworkCtp();
            rutGpon_disableAllTconts();
#ifdef DMP_X_ITU_ORG_VOICE_1
            setAllPotsUniAdminMode(FALSE);
#endif /* DMP_X_ITU_ORG_VOICE_1 */
            rutGpon_syncPmAdminStateAll(FALSE);
        }
        else if (objP->adminState == ME_ADMIN_STATE_UNLOCKED)
        {
            rutGpon_configPptpEthUniAdminStateAll(ME_ADMIN_STATE_UNLOCKED);
            rutGpon_configVeipUniAdminStateAll(ME_ADMIN_STATE_UNLOCKED);
            rutGpon_enableAllGemPortNetworkCtp();
            rutGpon_enableAllTconts();
#ifdef DMP_X_ITU_ORG_VOICE_1
            setAllPotsUniAdminMode(TRUE);
#endif /* DMP_X_ITU_ORG_VOICE_1 */
            rutGpon_syncPmAdminStateAll(FALSE);
        }
        else
        {
            ret = BCMRET_INVALID_PARAM_VALUE;
        }
    }

    omciLogMeIdMsgOnErr("mwHL failed", MEID(objP), ret);

    omciMwHLTrace("oidMeId(%u,%u), ret=%d\n", OID(objP), MEID(objP), ret);

    return ret;
}

/*****************************************************************************
*  FUNCTION:  mwHL_circuitPackObj_set
*  PURPOSE:   MWHL function.
*  PARAMETERS:
*      iObjInfoP - OMCI object pointer.
*  RETURNS:
*      BcmRet.
*  NOTES:
*      None.
*****************************************************************************/
BcmRet mwHL_circuitPackObj_set(OmciMwObjInfo *iObjInfoP)
{
    CircuitPackObject *objP =
       (CircuitPackObject*)iObjInfoP->objP;
    CircuitPackObjectAttr *execFlagsP =
      (CircuitPackObjectAttr*)(iObjInfoP->attrExecFlagsP);
    BcmRet ret = BCMRET_SUCCESS;

    /* Actions. */
    if (execFlagsP->adminState != 0)
    {
        /* G.988->9.1.1 Administrative state: locks(1), unlocks(0) */
        if (objP->adminState == ME_ADMIN_STATE_LOCKED)
        {
            if (isCircuitPackTypeEth(objP->type) != FALSE)
            {
               rutGpon_configPptpEthUniAdminStateBySlotId(
                 GetCircuitPackSlotId(MEID(objP)),
                 ME_ADMIN_STATE_LOCKED);
            }
            else if (isCircuitPackTypeVeip(objP->type) != FALSE)
            {
               rutGpon_configVeipUniAdminStateBySlotId(
                 GetCircuitPackSlotId(MEID(objP)),
                 ME_ADMIN_STATE_LOCKED);
            }
            else if (isCircuitPackTypeGpon(objP->type) != FALSE)
            {
               rutGpon_disableAllGemPortNetworkCtp();
               rutGpon_disableAllTconts();
            }
            else if (objP->type == OMCI_CPTYPE_POTS)
            {
#ifdef DMP_X_ITU_ORG_VOICE_1
            setAllPotsUniAdminMode(FALSE);
#endif /* DMP_X_ITU_ORG_VOICE_1 */
            }
            rutGpon_syncPmAdminStateAll(FALSE);
        }
        else if (objP->adminState == ME_ADMIN_STATE_UNLOCKED)
        {
            if (isCircuitPackTypeEth(objP->type) != FALSE)
            {
               rutGpon_configPptpEthUniAdminStateBySlotId(
                 GetCircuitPackSlotId(MEID(objP)),
                 ME_ADMIN_STATE_UNLOCKED);
            }
            else if (isCircuitPackTypeVeip(objP->type) != FALSE)
            {
               rutGpon_configVeipUniAdminStateBySlotId(
                 GetCircuitPackSlotId(MEID(objP)),
                 ME_ADMIN_STATE_UNLOCKED);
            }
            else if (isCircuitPackTypeGpon(objP->type) != FALSE)
            {
               rutGpon_enableAllGemPortNetworkCtp();
               rutGpon_enableAllTconts();
            }
            else if (objP->type == OMCI_CPTYPE_POTS)
            {
#ifdef DMP_X_ITU_ORG_VOICE_1
                setAllPotsUniAdminMode(TRUE);
#endif /* DMP_X_ITU_ORG_VOICE_1 */
            }
            rutGpon_syncPmAdminStateAll(FALSE);
        }
        else
        {
            ret = BCMRET_INVALID_PARAM_VALUE;
        }
    }

    omciLogMeIdMsgOnErr("mwHL failed", MEID(objP), ret);

    omciMwHLTrace("oidMeId(%u,%u), ret=%d\n", OID(objP), MEID(objP), ret);

    return ret;
}

