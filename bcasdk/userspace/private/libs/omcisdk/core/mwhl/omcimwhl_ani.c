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
*  FUNCTION:  mwHL_gemPortNetworkCtpObj_create
*  PURPOSE:   MWHL function.
*  PARAMETERS:
*      iObjInfoP - OMCI object pointer.
*  RETURNS:
*      BcmRet.
*  NOTES:
*      None.
*****************************************************************************/
BcmRet mwHL_gemPortNetworkCtpObj_create(OmciMwObjInfo *iObjInfoP)
{
    GemPortNetworkCtpObject *objP =
      (GemPortNetworkCtpObject*)iObjInfoP->objP;
    OmciGemPortUpdateContext ctx = {0};
    BcmRet ret = BCMRET_SUCCESS;

    /* Construct MW context. */
    ret = (BcmRet)rutGpon_buildGemPortUpdateContext(objP, &ctx);
    gotoOutOnErrMeKey("buildGemPortUpdateContext() failed",
      OID(objP), MEID(objP), ret, out1);

    /* Step: Actions. */
    ret = mwLL_gemPortNetworkCtpObj_create(iObjInfoP, &ctx);
    gotoOutOnErrMeKey("mwLL failed", OID(objP), MEID(objP), ret, out1);

    /* Configure upstream QoS and shaping. */
    if (objP->direction != OMCI_FLOW_DOWNSTREAM)
    {
        BcmRet rcQ = BCMRET_SUCCESS;

        rcQ = (BcmRet)rutGpon_configUsQueueByGemPort(objP, TRUE);
        omciLogMeIdMsgOnErr("configUsQueueByGemPort() failed",
          MEID(objP), rcQ);
    }

    /* GEM port is created successfully. */

out1:
    /* Free context. */
    mibWrapper_checkAndFreeObj(ctx.tcontObjP);

    omciMwHLTrace("oidMeId(%u,%u), ret=%d\n", OID(objP), MEID(objP), ret);

    return ret;
}

/*****************************************************************************
*  FUNCTION:  mwHL_gemPortNetworkCtpObj_set
*  PURPOSE:   MWHL function.
*  PARAMETERS:
*      iObjInfoP - OMCI object pointer.
*  RETURNS:
*      BcmRet.
*  NOTES:
*      None.
*****************************************************************************/
BcmRet mwHL_gemPortNetworkCtpObj_set(OmciMwObjInfo *iObjInfoP)
{
    GemPortNetworkCtpObject *objP =
      (GemPortNetworkCtpObject*)iObjInfoP->objP;
    GemPortNetworkCtpObjectAttr *execFlagsP =
      (GemPortNetworkCtpObjectAttr*)(iObjInfoP->attrExecFlagsP);
    OmciGemPortUpdateContext ctx = {0};
    BcmRet ret = BCMRET_SUCCESS;

    /* Construct MW context. */
    ret = (BcmRet)rutGpon_buildGemPortUpdateContext(objP, &ctx);
    gotoOutOnErrMeKey("buildGemPortUpdateContext() failed",
      OID(objP), MEID(objP), ret, out1);

    /* Step: Actions. */
    ret = mwLL_gemPortNetworkCtpObj_set(iObjInfoP, &ctx);
    gotoOutOnErrMeKey("mwLL failed", OID(objP), MEID(objP), ret, out1);

    if (execFlagsP->usTrafficDescProfilePtr != 0)
    {
        /* Configure upstream QoS and shaping. */
        if (objP->direction != OMCI_FLOW_DOWNSTREAM)
        {
            BcmRet rcQ = BCMRET_SUCCESS;

            rcQ = (BcmRet)rutGpon_configUsQueueByGemPort(objP, FALSE);
            omciLogMeIdMsgOnErr("configUsQueueByGemPort() failed",
              MEID(objP), rcQ);
        }
    }

    /* GEM port is updated successfully. */

out1:
    /* Free context. */
    mibWrapper_checkAndFreeObj(ctx.tcontObjP);

    omciMwHLTrace("oidMeId(%u,%u), ret=%d\n", OID(objP), MEID(objP), ret);

    return ret;
}

/*****************************************************************************
*  FUNCTION:  mwHL_gemPortNetworkCtpObj_delete
*  PURPOSE:   MWHL function.
*  PARAMETERS:
*      iObjInfoP - OMCI object pointer.
*  RETURNS:
*      BcmRet.
*  NOTES:
*      None.
*****************************************************************************/
BcmRet mwHL_gemPortNetworkCtpObj_delete(OmciMwObjInfo *iObjInfoP)
{
    GemPortNetworkCtpObject *objP =
      (GemPortNetworkCtpObject*)iObjInfoP->objP;
    BcmRet ret = BCMRET_SUCCESS;

#ifdef DMP_X_BROADCOM_COM_GPONRG_OMCI_FULL_1
    /*
     * First clean up service rules associated with the given GEM port.
     * The clean up logic invokes owapi_rut_sendServiceInfoMsg() to tear
     * down services/interfaces in the Gateway domain. This is to accommodate
     * the Gateway implementations that create sub-interfaces (veip0.x) on
     * top of veip0 (owned and managed by the OMCI domain).
     * Note rutGpon_checkObjActionInModelPath() below may also invoke
     * owapi_rut_sendServiceInfoMsg() if rutMib_getL2ServiceInfoFromMEs() is
     * successful, however, this is not guaranteed if some MEs (such as
     * GEM IWTP) have been deleted, therefore the ANI-UNI path in the OMCI
     * data model has been broken.
     */
    {
        OmciVeipRgUpdateContext ctx = {0};

        ctx.action = OMCI_ACTION_DELETE;
        ctx.gemCtpObjP = objP;
        mwLL_deleteVeipRgSvcByGemObj(NULL, &ctx);
    }
#endif /* DMP_X_BROADCOM_COM_GPONRG_OMCI_FULL_1 */

    /*
     * In OMCI MIB reset case, flows have been deleted earlier
     * in mwLL_mibreset()/mwLL_deleteAllRules(). Skip the time-consuming
     * rutGpon_checkObjActionInModelPath().
     */
    if (mibUtil_getOmciMibResetState() != TRUE)
    {
        rutGpon_checkObjActionInModelPath(OID(objP),
          MEID(objP), OMCI_ACTION_DELETE);
    }

    ret = (BcmRet)rutGpon_deConfigGemPort(objP);
    omciLogMeIdMsgOnErr("deConfigGemPort() failed",
      MEID(objP), ret);

    omciMwHLTrace("oidMeId(%u,%u), ret=%d\n", OID(objP), MEID(objP), ret);

    return ret;
}

/*****************************************************************************
*  FUNCTION:  mwHL_tContObj_set
*  PURPOSE:   MWHL function.
*  PARAMETERS:
*      iObjInfoP - OMCI object pointer.
*  RETURNS:
*      BcmRet.
*  NOTES:
*      None.
*****************************************************************************/
BcmRet mwHL_tContObj_set(OmciMwObjInfo *iObjInfoP)
{
    TContObject *objP =
      (TContObject*)iObjInfoP->objP;
    TContObject *currObjP =
      (TContObject*)iObjInfoP->currObjP;
    TContObjectAttr *execFlagsP =
      (TContObjectAttr*)(iObjInfoP->attrExecFlagsP);
    BcmRet ret = BCMRET_SUCCESS;

    if (execFlagsP->allocId != 0)
    {
         /* Set alloc-id to initial value. */
        if (mibUtil_isAllocIdInitValue(objP->allocId) == TRUE)
        {
            ret = mwLL_tContObj_set(iObjInfoP, NULL);
        }
        else
        {
            ret = mwLL_tContObj_set(iObjInfoP, NULL);
            (void)rutGpon_configGemPortAllocId(objP);
            /*
             * Create queues if updating alloc-id from initial value
             * to a valid value.
             */
            if (mibUtil_isAllocIdInitValue(currObjP->allocId) == TRUE)
            {
                (void)rutGpon_createPriorityQueuesByTcont(objP);
            }
        }
    }

    omciMwHLTrace("oidMeId(%u,%u), objP{allocId=%u}, "
      "currObjP{allocId=%u}, ret=%d\n",
      OID(objP), MEID(objP),
      objP->allocId, currObjP->allocId, ret);

    return ret;
}
