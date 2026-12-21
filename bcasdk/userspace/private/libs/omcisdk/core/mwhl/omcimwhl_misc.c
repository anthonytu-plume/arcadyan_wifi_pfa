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
*  FUNCTION:  mwHL_escObj_set
*  PURPOSE:   MWHL function.
*  PARAMETERS:
*      iObjInfoP - OMCI object pointer.
*  RETURNS:
*      BcmRet.
*  NOTES:
*      None.
*****************************************************************************/
BcmRet mwHL_escObj_set(OmciMwObjInfo *iObjInfoP)
{
    OmciEscUpdateContext ctx = {OMCI_ACTION_NONE, NULL, NULL};
    ESCObject *objP =
       (ESCObject*)iObjInfoP->objP;
    ESCObjectAttr *execFlagsP =
      (ESCObjectAttr*)(iObjInfoP->attrExecFlagsP);
    ESCObjectAttr *failFlagsP =
      (ESCObjectAttr*)(iObjInfoP->attrFailFlagsP);
    BcmRet ret = BCMRET_SUCCESS;

    /* Triggers the ONU to process the OLT random challenge table. */
    if ((execFlagsP->OLTChallengeStatus != 0) &&
      (objP->OLTChallengeStatus == TRUE))
    {
        /*
         * G.988 9.13.11 state machine: "Once the OLT initializes a new
         * OMCI authentication cycle, causing a transition from S0 to S1,
         * the ONU changes the value of the ONU authentication status
         * attribute back to 0."
         * Reset to Indeterminate (0) and notify the OLT before generating
         * the step-2 response.
         */
        if (objP->ONUAuthStatus != 0)
        {
            char authStatusBuf[BUFLEN_16] = {0};
            objP->ONUAuthStatus = 0;
            snprintf(authStatusBuf, sizeof(authStatusBuf), "%u",
              objP->ONUAuthStatus);
            rutMib_sendAvc(MDMOID_ESC, 0, 1, "ONUAuthStatus", authStatusBuf);
        }

        /*
         * Refresh ONU nonce before computing the result (G.988 9.13.11,
         * nonce must be unique per ESC session).
         */
        rutMib_regenerateOnuChallengeTable();
        rutMib_computeOnuAuthenticationResult();

        /*
         * When the OLT challenge status is set, the ONU sends AVCs on
         * "ONU random challenge table" and "ONU authentication result table".
         *
         * An AVC message with both table attributes and non-table attributes
         * may cause interoperability issues. The best practice is to send
         * a separate AVC message for a table attribute.
         */
        rutMib_sendAvc(MDMOID_ESC, 0, 1, "ONURandomChallengeTable", "");
        rutMib_sendAvc(MDMOID_ESC, 0, 1, "ONUAuthResultTable", "");
    }

    /* Triggers the ONU to process the OLT authentication result table. */
    if (execFlagsP->OLTResultStatus != 0)
    {
        UINT8 *mskNameP = NULL;
        char *mskNameHexStr = NULL;
        char valBuf[BUFLEN_16] = {0};
        UINT8 *keyP = NULL;
        UBOOL8 isAuthValid = FALSE;

        if (objP->OLTResultStatus == TRUE)
        {
            if (objP->OLTChallengeStatus == TRUE)
            {
                /* Reset challenge status so the OLT challenge cannot be reused. */
                objP->OLTChallengeStatus = FALSE;

                /* Step: Verify OLT authentication result first. */
                isAuthValid = rutMib_verifyOltAuthenticationResult();
            }

            if (isAuthValid == FALSE)
            {
                /*
                 * OLT not authenticated (either OLTResultStatus=TRUE attempted
                 * without prior OLTChallengeStatus=TRUE, or authentication
                 * result verification failed): clear any previously established
                 * MSK so that a stale key cannot remain active, then notify
                 * the OLT via an AVC on ONUAuthStatus.
                 */
                rutMib_clearMasterSessionKey();
                objP->ONUAuthStatus = 4;
                snprintf(valBuf, sizeof(valBuf), "%u", objP->ONUAuthStatus);
                rutMib_sendAvc(MDMOID_ESC, 0, 1, "ONUAuthStatus", valBuf);
            }
            else
            {
                /* Step: Actions — OLT authenticated. */
                rutMib_computeMasterSessionKey();
                rutMib_computeMasterSessionKeyName();

                rutMib_getMasterSessionKey(&keyP);
                ctx.mskP = keyP;
                rutMib_getMasterSessionKeyName(&mskNameP);

                /* Convert to Hex string. */
                ret = (BcmRet)omciUtl_binaryBufToHexString(mskNameP,
                  OMCI_ENTRY_SIZE_16, &mskNameHexStr);
                ret = (ret != BCMRET_SUCCESS) ? ret :
                  mwLL_escObj_set(iObjInfoP, &ctx);
                if (ret != BCMRET_SUCCESS)
                {
                    setAttrFailFlagOnErrMsg(failFlagsP, OLTResultStatus,
                      ret, MEID(objP), "mwLL failed");
                }
                else
                {
                    /* Step: OMCI MIB update after actions. */
                    objP->ONUAuthStatus = 3;

                    /* Update MSK. */
                    omciMem_strrep(objP->masterSessionKeyName,
                      mskNameHexStr);

                    /*
                     * When the OLT result status is set, the ONU sends AVCs on
                     * "ONU authentication status".
                     */
                    snprintf(valBuf, sizeof(valBuf), "%u", objP->ONUAuthStatus);
                    rutMib_sendAvc(MDMOID_ESC, 0, 1, "ONUAuthStatus", valBuf);
                }

                if (mskNameHexStr != NULL)
                {
                    omciMem_free(mskNameHexStr);
                }
            }
        }
        else if (objP->OLTResultStatus == FALSE)
        {
            /* Step: Actions. */

            /* Invalidate OMCI-controlled MSK in the GPON driver. */
            ctx.mskP = NULL;
            ret = mwLL_escObj_set(iObjInfoP, &ctx);
        }
    }

    omciLogMeIdMsgOnErr("mwHL failed", MEID(objP), ret);

    omciMwHLTrace("oidMeId(%u,%u), ret=%d\n", OID(objP), MEID(objP), ret);

    return ret;
}
