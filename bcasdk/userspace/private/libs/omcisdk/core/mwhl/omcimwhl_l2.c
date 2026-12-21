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
#include "rut_mib_cfg.h"
#include "omci_mib_init.h"
#include "omci_dm_util.h"
#include "me_handlers.h"
#include "omcimwll_api.h"
#include "rut_gpon_mcast.h"


/* ---- Private Constants and Types --------------------------------------- */


/* ---- Macro API definitions --------------------------------------------- */


/* ---- Private Function Prototypes --------------------------------------- */


/* ---- Private Variables ------------------------------------------------- */


/* ---- Functions --------------------------------------------------------- */

/*****************************************************************************
*  FUNCTION:  mwHL_macBridgeServiceProfileObj_create
*  PURPOSE:   MWHL function.
*  PARAMETERS:
*      iObjInfoP - OMCI object pointer.
*  RETURNS:
*      BcmRet.
*  NOTES:
*      None.
*****************************************************************************/
BcmRet mwHL_macBridgeServiceProfileObj_create(OmciMwObjInfo *iObjInfoP)
{
    MacBridgeServiceProfileObject *objP =
      (MacBridgeServiceProfileObject*)iObjInfoP->objP;
    CmsRet objRet = CMSRET_SUCCESS;
    BcmRet ret = BCMRET_SUCCESS;

    /* Step: OMCI MIB update before actions. */

    objRet = rutMib_addAutoMacBridgeConfigDataObject(objP);
    omciLogMeIdMsgOnErr("addAutoObject() failed",
      MEID(objP), objRet);

    /* Step: Actions. */
    ret = mwLL_macBridgeServiceProfileObj_create(iObjInfoP, NULL);
    omciLogMeIdMsgOnErr("mwLL failed", MEID(objP), ret);

    /* Refer to notes in rutGpon_checkObjActionInModelPath(). */
    rutGpon_checkObjActionInModelPath(OID(objP),
      MEID(objP), OMCI_ACTION_EDIT);

    omciMwHLTrace("oidMeId(%u,%u), ret=%d\n", OID(objP), MEID(objP), ret);

    return ret;
}

/*****************************************************************************
*  FUNCTION:  mwHL_macBridgeServiceProfileObj_set
*  PURPOSE:   MWHL function.
*  PARAMETERS:
*      iObjInfoP - OMCI object pointer.
*  RETURNS:
*      BcmRet.
*  NOTES:
*      None.
*****************************************************************************/
BcmRet mwHL_macBridgeServiceProfileObj_set(OmciMwObjInfo *iObjInfoP)
{
    MacBridgeServiceProfileObject *objP =
      (MacBridgeServiceProfileObject*)iObjInfoP->objP;
    MacBridgeServiceProfileObjectAttr *execFlagsP =
      (MacBridgeServiceProfileObjectAttr*)(iObjInfoP->attrExecFlagsP);
    CmsRet objRet = CMSRET_SUCCESS;
    BcmRet ret = BCMRET_SUCCESS;

    /* Step: OMCI MIB update before actions. */

    objRet = rutMib_setAutoMacBridgeConfigDataObject(objP);
    omciLogMeIdMsgOnErr("setAutoObject() failed",
      MEID(objP), objRet);

    /* Step: Actions. */

    /* Refer to notes in rutGpon_checkObjActionInModelPath(). */
    rutGpon_checkObjActionInModelPath(OID(objP),
      MEID(objP), OMCI_ACTION_EDIT);

    ret = mwLL_macBridgeServiceProfileObj_set(iObjInfoP, NULL);
    omciLogMeIdMsgOnErr("mwLL failed", MEID(objP), ret);

    if ((execFlagsP->learning != 0) || (execFlagsP->macLearningDepth != 0))
    {
        rutGpon_updateBrgLearningOnBrgPorts(objP);
    }

    omciMwHLTrace("oidMeId(%u,%u), ret=%d\n", OID(objP), MEID(objP), ret);

    return ret;
}

/*****************************************************************************
*  FUNCTION:  mwHL_macBridgeServiceProfileObj_delete
*  PURPOSE:   MWHL function.
*  PARAMETERS:
*      iObjInfoP - OMCI object pointer.
*  RETURNS:
*      BcmRet.
*  NOTES:
*      None.
*****************************************************************************/
BcmRet mwHL_macBridgeServiceProfileObj_delete(OmciMwObjInfo *iObjInfoP)
{
    MacBridgeServiceProfileObject *objP =
      (MacBridgeServiceProfileObject*)iObjInfoP->objP;
    CmsRet objRet = CMSRET_SUCCESS;
    BcmRet ret = BCMRET_SUCCESS;

    /* Step: Actions. */

    ret = mwLL_macBridgeServiceProfileObj_delete(iObjInfoP, NULL);
    omciLogMeIdMsgOnErr("mwLL failed", MEID(objP), ret);

    /* Refer to notes in rutGpon_checkObjActionInModelPath(). */
    rutGpon_checkObjActionInModelPath(OID(objP),
      MEID(objP), OMCI_ACTION_DELETE);

    /* Step: OMCI MIB update after actions. */
    objRet = rutMib_deleteAutoObject(MDMOID_MAC_BRIDGE_CONFIG_DATA,
      MEID(objP));
    omciLogMeIdMsgOnErr("deleteAutoObject() failed",
      MEID(objP), objRet);
    omciDm_removeBrgEntry(MDMOID_MAC_BRIDGE_SERVICE_PROFILE,
      MEID(objP));

    omciMwHLTrace("oidMeId(%u,%u), ret=%d\n", OID(objP), MEID(objP), ret);

    return ret;
}

/*****************************************************************************
*  FUNCTION:  mwHL_macBridgePortConfigDataObj_create
*  PURPOSE:   MWHL function.
*  PARAMETERS:
*      iObjInfoP - OMCI object pointer.
*  RETURNS:
*      BcmRet.
*  NOTES:
*      None.
*****************************************************************************/
BcmRet mwHL_macBridgePortConfigDataObj_create(OmciMwObjInfo *iObjInfoP)
{
    MacBridgePortConfigDataObject *objP =
      (MacBridgePortConfigDataObject*)iObjInfoP->objP;
    CmsRet objRet = CMSRET_SUCCESS;
    BcmRet ret = BCMRET_SUCCESS;

    /* Step: OMCI MIB update before actions. */

    objRet = rutMib_addAutoObjectNoCb("MacBridgePortDesignationData",
      MDMOID_MAC_BRIDGE_PORT_DESIGNATION_DATA,
      MEID(objP));
    omciLogMeIdMsgOnErr("addAutoObject() failed", MEID(objP), objRet);
    objRet = rutMib_addAutoObjectNoCb("MacBridgePortFilterTableData",
      MDMOID_MAC_BRIDGE_PORT_FILTER_TABLE_DATA,
      MEID(objP));
    omciLogMeIdMsgOnErr("addAutoObject() failed", MEID(objP), objRet);
    objRet = rutMib_addAutoObjectNoCb("MacBridgePortFilterPreAssignTable",
      MDMOID_MAC_BRIDGE_PORT_FILTER_PRE_ASSIGN_TABLE,
      MEID(objP));
    omciLogMeIdMsgOnErr("addAutoObject() failed", MEID(objP), objRet);
    objRet = rutMib_addAutoObjectNoCb("MacBridgePortBridgeTableData",
      MDMOID_MAC_BRIDGE_PORT_BRIDGE_TABLE_DATA,
      MEID(objP));
    omciLogMeIdMsgOnErr("addAutoObject() failed", MEID(objP), objRet);
    objRet = rutMib_addAutoObjectNoCb("MacBpIcmpv6ProcessPreassignTable",
      MDMOID_MAC_BRIDGE_PORT_ICMPV6_PROCESS_PREASSIGN_TABLE,
      MEID(objP));
    omciLogMeIdMsgOnErr("addAutoObject() failed", MEID(objP), objRet);

    mibUtil_updateMacBridgePortConfigData(objP, OMCI_ACTION_CREATE, 0);
    mibUtil_updateMacBridgePortConfigData(objP, OMCI_ACTION_EDIT, 0);

    /* Step: Actions. */

    {
        MacBridgeServiceProfileObject *mbspObjP = NULL;
        OmciMacBrgUpdateContext ctx = {0};

        if (rutMib_getObjByOidMeId(MDMOID_MAC_BRIDGE_SERVICE_PROFILE,
          objP->bridgeId, (void**)&mbspObjP) == TRUE)
        {
            ctx.mbspObjP = mbspObjP;
            ctx.reset = FALSE;
            ret = mwLL_macBridgePortConfigDataObj_create(iObjInfoP, &ctx);
            omciLogMeIdMsgOnErr("mwLL failed", MEID(objP), ret);

            mibWrapper_checkAndFreeObj(mbspObjP);
        }
        else
        {
            /* Only log an error. */
            omciLog_error("MBSP ME(%u) not found for BPCD ME(%u)",
              objP->bridgeId, MEID(objP));
        }
    }

    if ((objP->outTdPointer != 0) && (objP->tpType == OMCI_BP_TP_PPTP_ETH))
    {
        ret = (BcmRet)rutGpon_configPptpEthShaping(objP,
          OMCI_FLOW_DOWNSTREAM, FALSE);
        omciLogMeIdMsgOnErr("configPptpEthShaping(DS) failed",
          MEID(objP), ret);
    }

    if ((objP->inTdPointer != 0) && (objP->tpType == OMCI_BP_TP_PPTP_ETH))
    {
        ret = (BcmRet)rutGpon_configPptpEthShaping(objP,
          OMCI_FLOW_UPSTREAM, FALSE);
        omciLogMeIdMsgOnErr("configPptpEthShaping(US) failed",
          MEID(objP), ret);
    }

    /* Refer to notes in rutGpon_checkObjActionInModelPath(). */
    rutGpon_checkObjActionInModelPath(OID(objP),
      MEID(objP), OMCI_ACTION_EDIT);

    omciMwHLTrace("oidMeId(%u,%u), ret=%d\n", OID(objP), MEID(objP), ret);

    return ret;
}

/*****************************************************************************
*  FUNCTION:  mwHL_macBridgePortConfigDataObj_set
*  PURPOSE:   MWHL function.
*  PARAMETERS:
*      iObjInfoP - OMCI object pointer.
*  RETURNS:
*      BcmRet.
*  NOTES:
*      None.
*****************************************************************************/
BcmRet mwHL_macBridgePortConfigDataObj_set(OmciMwObjInfo *iObjInfoP)
{
    MacBridgePortConfigDataObject *objP =
      (MacBridgePortConfigDataObject*)iObjInfoP->objP;
    MacBridgePortConfigDataObjectAttr *execFlagsP =
      (MacBridgePortConfigDataObjectAttr*)(iObjInfoP->attrExecFlagsP);
    MacBridgePortConfigDataObjectAttr *failFlagsP =
      (MacBridgePortConfigDataObjectAttr*)(iObjInfoP->attrFailFlagsP);
    BcmRet ret = BCMRET_SUCCESS;

    /* Step: Data model update before actions. */

    mibUtil_updateMacBridgePortConfigData(objP, OMCI_ACTION_EDIT, 0);

    /* Step: Actions. */

    /* Refer to notes in rutGpon_checkObjActionInModelPath(). */
    rutGpon_checkObjActionInModelPath(OID(objP),
      MEID(objP), OMCI_ACTION_EDIT);

    if (execFlagsP->outTdPointer != 0)
    {
        if ((objP->outTdPointer != 0) && (objP->tpType == OMCI_BP_TP_PPTP_ETH))
        {
            ret = (BcmRet)rutGpon_configPptpEthShaping(objP,
              OMCI_FLOW_DOWNSTREAM, FALSE);
            setAttrFailFlagOnErrMsg(failFlagsP, outTdPointer,
              ret, MEID(objP), "configPptpEthShaping(DS) failed" );
        }
    }

    if (execFlagsP->inTdPointer != 0)
    {
        if ((objP->inTdPointer != 0) && (objP->tpType == OMCI_BP_TP_PPTP_ETH))
        {
            ret = (BcmRet)rutGpon_configPptpEthShaping(objP,
              OMCI_FLOW_UPSTREAM, FALSE);
            setAttrFailFlagOnErrMsg(failFlagsP, inTdPointer,
              ret, MEID(objP), "configPptpEthShaping(US) failed" );
        }
    }

    if (execFlagsP->macLearningDepth != 0)
    {
        MacBridgeServiceProfileObject *mbspObjP = NULL;
        OmciMacBrgUpdateContext ctx = {0};

        if (rutMib_getObjByOidMeId(MDMOID_MAC_BRIDGE_SERVICE_PROFILE,
          objP->bridgeId, (void**)&mbspObjP) == TRUE)
        {
            ctx.mbspObjP = mbspObjP;
            ctx.reset = FALSE;
            ret = mwLL_macBridgePortConfigDataObj_set(iObjInfoP, &ctx);
            omciLogMeIdMsgOnErr("mwLL failed", MEID(objP), ret);

            mibWrapper_checkAndFreeObj(mbspObjP);
        }
    }

    omciMwHLTrace("oidMeId(%u,%u), ret=%d\n", OID(objP), MEID(objP), ret);

    return ret;
}

/*****************************************************************************
*  FUNCTION:  mwHL_macBridgePortConfigDataObj_delete
*  PURPOSE:   MWHL function.
*  PARAMETERS:
*      iObjInfoP - OMCI object pointer.
*  RETURNS:
*      BcmRet.
*  NOTES:
*      None.
*****************************************************************************/
BcmRet mwHL_macBridgePortConfigDataObj_delete(OmciMwObjInfo *iObjInfoP)
{
    MacBridgePortConfigDataObject *objP =
      (MacBridgePortConfigDataObject*)iObjInfoP->objP;
    CmsRet objRet = CMSRET_SUCCESS;
    BcmRet ret = BCMRET_SUCCESS;

    /* Step: Data model update before actions. */

    mibUtil_updateMacBridgePortConfigData(objP, OMCI_ACTION_DELETE, 0);

    objRet = rutMib_deleteAutoObject(MDMOID_MAC_BRIDGE_PORT_DESIGNATION_DATA,
      MEID(objP));
    omciLogMeIdMsgOnErr("deleteAutoObject() failed",
      MEID(objP), objRet);
    objRet = rutMib_deleteAutoObject(MDMOID_MAC_BRIDGE_PORT_FILTER_TABLE_DATA,
      MEID(objP));
    omciLogMeIdMsgOnErr("deleteAutoObject() failed",
      MEID(objP), objRet);
    objRet = rutMib_deleteAutoObject(MDMOID_MAC_BRIDGE_PORT_FILTER_PRE_ASSIGN_TABLE,
      MEID(objP));
    omciLogMeIdMsgOnErr("deleteAutoObject() failed",
      MEID(objP), objRet);
    objRet = rutMib_deleteAutoObject(MDMOID_MAC_BRIDGE_PORT_BRIDGE_TABLE_DATA,
      MEID(objP));
    omciLogMeIdMsgOnErr("deleteAutoObject() failed",
      MEID(objP), objRet);
    objRet = rutMib_deleteAutoObject(
      MDMOID_MAC_BRIDGE_PORT_ICMPV6_PROCESS_PREASSIGN_TABLE,
      MEID(objP));
    omciLogMeIdMsgOnErr("deleteAutoObject() failed",
      MEID(objP), objRet);

    /* Step: Actions. */

    /* Refer to notes in rutGpon_checkObjActionInModelPath(). */
    rutGpon_checkObjActionInModelPath(OID(objP),
      MEID(objP), OMCI_ACTION_DELETE);

    if ((objP->outTdPointer != 0) && (objP->tpType == OMCI_BP_TP_PPTP_ETH))
    {
        ret = (BcmRet)rutGpon_configPptpEthShaping(objP,
          OMCI_FLOW_DOWNSTREAM, TRUE);
        omciLogMeIdMsgOnErr("configPptpEthShaping(DS) failed",
          MEID(objP), ret);
    }

    if ((objP->inTdPointer != 0) && (objP->tpType == OMCI_BP_TP_PPTP_ETH))
    {
        ret = (BcmRet)rutGpon_configPptpEthShaping(objP,
          OMCI_FLOW_UPSTREAM, TRUE);
        omciLogMeIdMsgOnErr("configPptpEthShaping(US) failed",
          MEID(objP), ret);
    }

    {
        MacBridgeServiceProfileObject *mbspObjP = NULL;
        OmciMacBrgUpdateContext ctx = {0};

        /* It is expected mbspObj will be deleted after bpcdObj. */
        if (rutMib_getObjByOidMeId(MDMOID_MAC_BRIDGE_SERVICE_PROFILE,
          objP->bridgeId, (void**)&mbspObjP) == TRUE)
        {
            ctx.mbspObjP = mbspObjP;
            ctx.reset = TRUE;
            ret = mwLL_macBridgePortConfigDataObj_delete(iObjInfoP, &ctx);
            omciLogMeIdMsgOnErr("mwLL failed", MEID(objP), ret);

            mibWrapper_checkAndFreeObj(mbspObjP);
        }
        else
        {
            omciLog_debug("oidMeId(%u,%u) not found",
              MDMOID_MAC_BRIDGE_SERVICE_PROFILE, objP->bridgeId);
        }
    }

    /* Check if the MAC BPCD ME instance is associated with a UNI port. */
    if (isUniMacBpcd(objP->tpType))
    {
        /* Trigger mwLL action when the MAC BPCD is deleted. */
        {
            OmciObjKey rObjKey = {0};
            OmciMcastCfgUpdateContext ctx = {.reset = TRUE};
            setOidMeIdKey(rObjKey, rutMib_getMacBpTpOid(objP->tpType),
              objP->tpPointer);

            ret = mwLL_configUniMcastCfg(&rObjKey, &ctx);
            if (ret != BCMRET_SUCCESS)
            {
                omciLog_error("mwLL failed, ret=%d", ret);
            }
        }
    }

    /* Step: Data model update after actions. */
    mibUtil_updateMacBridgePortConfigData(objP, OMCI_ACTION_DELETE, 1);

    omciMwHLTrace("oidMeId(%u,%u), ret=%d\n", OID(objP), MEID(objP), ret);

    return ret;
}

/*****************************************************************************
*  FUNCTION:  mwHL_multicastOperationsProfileObj_updateEntry
*  PURPOSE:   MWHL function.
*  PARAMETERS:
*      iObjInfoP - OMCI object pointer.
*      iEntryInfoP - OMCI table attribute info pointer.
*  RETURNS:
*      BcmRet.
*  NOTES:
*      None.
*****************************************************************************/
BcmRet mwHL_multicastOperationsProfileObj_updateEntry(
  OmciMwObjInfo *iObjInfoP, OmciMwTableObjInfo *iEntryInfoP)
{
    MulticastOperationsProfileObject *objP =
      (MulticastOperationsProfileObject*)iObjInfoP->objP;
    MulticastOperationsProfileObjectAttr *execFlagsP =
      (MulticastOperationsProfileObjectAttr*)(iObjInfoP->attrExecFlagsP);
    BcmRet ret = BCMRET_SUCCESS;

    if ((execFlagsP->dynamicAccessControlListTable != 0) &&
      (omciCfg_getMcastHostCtrlMode() == TRUE))
    {
        OmciObjKey rObjKey = {0};
        OmciMcastAclEntryUpdateContext ctx = {0};
        BcmRet ctxRet = BCMRET_SUCCESS;

        /* Construct MW context. */
        ctxRet = (BcmRet)rutGpon_buildMcastAclEntryUpdateContext(MEID(objP),
          &rObjKey, &ctx);
        if (ctxRet == BCMRET_SUCCESS)
        {
            ctx.aclEntryP = iEntryInfoP->entryP;
            if ((iEntryInfoP->action == OMCI_ACTION_CREATE) ||
              (iEntryInfoP->action == OMCI_ACTION_EDIT))
            {
                ret = mwLL_addUniMcastAclEntry(&rObjKey, &ctx);
            }
            else if (iEntryInfoP->action == OMCI_ACTION_DELETE)
            {
                ret = mwLL_deleteUniMcastAclEntry(&rObjKey, &ctx);
            }
        }
        else
        {
            omciLog_debug("buildMcastAclEntryUpdateContext(meId=%u) "
              "failed, ret=%d", MEID(objP), ctxRet);
        }
    }

    omciMwHLTrace("oidMeId(%u,%u), ret=%d\n", OID(objP), MEID(objP), ret);

    return ret;
}

