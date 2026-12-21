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

/* ---- Include Files ----------------------------------------------------- */

#include "omcimwll_util.h"


/* ---- Private Constants and Types --------------------------------------- */


/* ---- Macro API definitions --------------------------------------------- */

/* Find ETH port index from oidMeId, and validate. */
#define ethUniOidMeId2PortIdx(_oid, _meId, _portIdx, _actionName, _ret, _out) \
do { \
    if ((_oid) != MDMOID_PPTP_ETHERNET_UNI) \
    { \
        (_ret) = BCMRET_INVALID_ARGUMENTS; \
        omciLog_error("Invalid input, oidMeId(%u,%u)", (_oid), (_meId)); \
        goto _out; \
    } \
 \
    (_ret) = (BcmRet)mibUtil_getEnetIndex((_meId), &(_portIdx)); \
    gotoOutOnErrMeKey("mibUtil_getEnetIndex() failed", \
      (_oid), (_meId), (_ret), _out); \
    if ((_portIdx) == PORT_VEIP) \
    { \
        omciLog_debug("%s not applied on VEIP", (_actionName)); \
        goto _out; \
    } \
} while (0)


/* ---- Private Function Prototypes --------------------------------------- */

static BcmRet configVeipUniAdminState(OmciObjKey *rObjKeyP,
  OmciPptpEthUniUpdateContext *ctxP);
static BcmRet configPptpEthUniAdminState(OmciObjKey *rObjKeyP,
  OmciPptpEthUniUpdateContext *ctxP);


/* ---- Private Variables ------------------------------------------------- */


/* ---- Functions --------------------------------------------------------- */

/*****************************************************************************
*  FUNCTION:  configVeipUniAdminState
*  PURPOSE:   Configure admin state for a VEIP UNI (true VEIP or PPTP ETH UNI
*             operating in VEIP mode, VeipPptpUni0=1).
*             Only restore the interface UP if the parent ME (OnuG / UniG) is
*             also unlocked (relatedAdminState == ME_ADMIN_STATE_UNLOCKED).
*  PARAMETERS:
*      rObjKeyP - reference OMCI object key pointer.
*      ctxP - configuration context pointer.
*  RETURNS:
*      BcmRet.
*  NOTES:
*      None.
*****************************************************************************/
static BcmRet configVeipUniAdminState(OmciObjKey *rObjKeyP,
  OmciPptpEthUniUpdateContext *ctxP)
{
    OwPalResourceId rcId;
    OwPalUpdateIfParams puiParams = {.adminMode = FALSE};
    UBOOL8 applied = FALSE;
    BcmRet ret = BCMRET_SUCCESS;

    /* Support single VEIP. */
    rcId.ifNameP = GPON_WAN_IF_NAME;

    if (ctxP->adminState == ME_ADMIN_STATE_LOCKED)
    {
        puiParams.adminMode = FALSE;
        ret = _owpal_updateIf(OWPAL_UPDTIF_ADMINMODE, &rcId, &puiParams);
        gotoOutOnErrMeKey("_owpal_updateIf(ADMINMODE) failed",
          rObjKeyP->oid, rObjKeyP->meId, ret, out);
        mwLL_publishVeipOperStatus(FALSE);
        applied = TRUE;
    }
    else if ((ctxP->adminState == ME_ADMIN_STATE_UNLOCKED)
      && (ME_ADMIN_STATE_UNLOCKED == ctxP->relatedAdminState))
    {
        /* Intentional: do not bring UP if the parent ME is still locked. */
        puiParams.adminMode = TRUE;
        ret = _owpal_updateIf(OWPAL_UPDTIF_ADMINMODE, &rcId, &puiParams);
        gotoOutOnErrMeKey("_owpal_updateIf(ADMINMODE) failed",
          rObjKeyP->oid, rObjKeyP->meId, ret, out);
        mwLL_publishVeipOperStatus(TRUE);
        applied = TRUE;
    }

out:
    omciMwLLTrace("oidMeId(%u,%u), ctx={adminState=%u, "
      "relatedAdminState=%u}, "
      "applied=%d, ret=%d\n",
      rObjKeyP->oid, rObjKeyP->meId,
      ctxP->adminState, ctxP->relatedAdminState,
      applied, ret);

    return ret;
}

/*****************************************************************************
*  FUNCTION:  configPptpEthUniAdminState
*  PURPOSE:   Configure admin state for a physical PPTP ETH UNI port.
*             Only restore the port UP if the parent ME (OnuG / UniG) is also
*             unlocked (relatedAdminState == ME_ADMIN_STATE_UNLOCKED).
*  PARAMETERS:
*      rObjKeyP - reference OMCI object key pointer.
*      ctxP - configuration context pointer.
*  RETURNS:
*      BcmRet.
*  NOTES:
*      None.
*****************************************************************************/
static BcmRet configPptpEthUniAdminState(OmciObjKey *rObjKeyP,
  OmciPptpEthUniUpdateContext *ctxP)
{
    UINT32 portIdx = 0;
    OwPalResourceId rcId = {0};
    OwPalUpdateEthParams pueParams = {0};
    UBOOL8 applied = FALSE;
    BcmRet ret = BCMRET_SUCCESS;

    ethUniOidMeId2PortIdx(rObjKeyP->oid, rObjKeyP->meId, portIdx,
      "AdminState", ret, out1);

    setEthRcId(rcId, portIdx);

    pueParams.adminState = ctxP->adminState;

    /*
     * For pmapi_pm_admin_set(), refer to G.988 Clause A.1.6:
     * "... administrative lock is to suppress notifications from the
     * locked entity and any dependent entities. This avoids unnecessary
     * alarms during maintenance and repair, ...".
     */
    if (ctxP->adminState == ME_ADMIN_STATE_LOCKED)
    {
        (void)pmapi_pm_admin_set(rObjKeyP->oid, rObjKeyP->meId,
          ME_ADMIN_STATE_LOCKED);
        ret = _owpal_updateEth(OWPAL_UPDTETH_ADMINMODE,
          &rcId, &pueParams);
    }
    else if ((ctxP->adminState == ME_ADMIN_STATE_UNLOCKED)
      && (ME_ADMIN_STATE_UNLOCKED == ctxP->relatedAdminState))
    {
        /* Intentional: do not bring UP if the parent ME is still locked. */
        (void)pmapi_pm_admin_set(rObjKeyP->oid, rObjKeyP->meId,
          ME_ADMIN_STATE_UNLOCKED);
        ret = _owpal_updateEth(OWPAL_UPDTETH_ADMINMODE,
          &rcId, &pueParams);
    }

    gotoOutOnErrMeKey("_owpal_updateEth(ADMINMODE) failed",
      rObjKeyP->oid, rObjKeyP->meId, ret, out1);

    applied = TRUE;

out1:
    omciMwLLTrace("oidMeId(%u,%u), ctx={adminState=%u, "
      "relatedAdminState=%u}, "
      "portIdx=%u, applied=%d, ret=%d\n",
      rObjKeyP->oid, rObjKeyP->meId,
      ctxP->adminState, ctxP->relatedAdminState,
      portIdx, applied, ret);

    return ret;
}

/*****************************************************************************
*  FUNCTION:  mwLL_configPptpEthUniAdminState
*  PURPOSE:   Configure admin state for a physical PPTP ETH UNI, a true VEIP,
*             or a PPTP ETH UNI operating in VEIP mode (VeipPptpUni0=1).
*             This function may be invoked when other linked MEs, such as
*             OnuG or UniG, are updated.
*  PARAMETERS:
*      rObjKeyP - reference OMCI object key pointer.
*      ctxP - configuration context pointer.
*  RETURNS:
*      BcmRet.
*  NOTES:
*      None.
*****************************************************************************/
BcmRet mwLL_configPptpEthUniAdminState(OmciObjKey *rObjKeyP,
  OmciPptpEthUniUpdateContext *ctxP)
{
    if (isUniVeip(rObjKeyP->oid, rObjKeyP->meId))
    {
        return configVeipUniAdminState(rObjKeyP, ctxP);
    }
    else
    {
        return configPptpEthUniAdminState(rObjKeyP, ctxP);
    }
}

/*****************************************************************************
*  FUNCTION:  mwLL_configPptpEthUniShaping
*  PURPOSE:   Configure PPTP ETH UNI upstream/downstream QoS shaping, based
*             on a linked Traffic Descriptor ME instance.
*             The PptpEthUni ME itself does not have shaping related
*             attributes. This function is triggered when other linked MEs
*             updated.
*  PARAMETERS:
*      rObjKeyP - reference OMCI object key pointer.
*      ctxP - configuration context pointer.
*  RETURNS:
*      BcmRet.
*  NOTES:
*      None.
*****************************************************************************/
BcmRet mwLL_configPptpEthUniShaping(OmciObjKey *rObjKeyP,
  OmciTdUpdateContext *ctxP)
{
    UINT32 portIdx = 0;
    OwPalResourceId rcId = {0};
    OwPalUpdateTmParams putParams = {0};
    UBOOL8 applied = FALSE;
    BcmRet ret = BCMRET_SUCCESS;

    ethUniOidMeId2PortIdx(rObjKeyP->oid, rObjKeyP->meId, portIdx,
      "Shaping", ret, out1);

    setEthUniTmEndPtInfo(portIdx, &(rcId.endPt));

    putParams.shaping.dir = ctxP->dir;
    putParams.shaping.tdCfg.reset = ctxP->reset;
    if (ctxP->tdObjP != NULL)
    {
        putParams.shaping.tdCfg.cir = ctxP->tdObjP->CIR;
        putParams.shaping.tdCfg.pir = ctxP->tdObjP->PIR;
        putParams.shaping.tdCfg.cbs = ctxP->tdObjP->CBS;
        putParams.shaping.tdCfg.pbs = ctxP->tdObjP->PBS;
    }

    ret = _owpal_updateTm(OWPAL_UPDTTM_PORTSHAPING, &rcId, &putParams);
    gotoOutOnErrMeKey("_owpal_updateTm(PORTSHAPING) failed",
      rObjKeyP->oid, rObjKeyP->meId, ret, out1);

    applied = TRUE;

out1:
    omciMwLLTrace("oidMeId(%u,%u), dir=%d, reset=%d, "
      "portIdx=%u, applied=%d, ret=%d\n",
      rObjKeyP->oid, rObjKeyP->meId,
      ctxP->dir, ctxP->reset, portIdx, applied, ret);

    return ret;
}

/*****************************************************************************
*  FUNCTION:  mwLL_pptpEthernetUniObj_set
*  PURPOSE:   MWLL service function.
*  PARAMETERS:
*      iObjInfoP - OMCI object pointer.
*      ctxP - configuration context pointer.
*  RETURNS:
*      BcmRet.
*  NOTES:
*      None.
*****************************************************************************/
BcmRet mwLL_pptpEthernetUniObj_set(OmciMwObjInfo *iObjInfoP,
  OmciPptpEthUniUpdateContext *ctxP)
{
    PptpEthernetUniObject *objP =
      (PptpEthernetUniObject*)iObjInfoP->objP;
    PptpEthernetUniObjectAttr *execFlagsP =
      (PptpEthernetUniObjectAttr*)(iObjInfoP->attrExecFlagsP);
    PptpEthernetUniObjectAttr *failFlagsP =
      (PptpEthernetUniObjectAttr*)(iObjInfoP->attrFailFlagsP);
    UINT32 portIdx = 0;
    OwPalResourceId rcId = {0};
    OwPalUpdateEthParams pueParams = {0};
    BcmRet ret = BCMRET_SUCCESS;

    ethUniOidMeId2PortIdx(OID(objP), MEID(objP), portIdx,
      "SetAction", ret, out1);

    setEthRcId(rcId, portIdx);

    if ((execFlagsP->arc != 0) || (execFlagsP->arcInterval != 0))
    {
        ret = (BcmRet)rutPm_configPmArc(OID(objP), MEID(objP),
          objP->arc, objP->arcInterval,
          (execFlagsP->arcInterval != 0) ? TRUE : FALSE);
        setAttrFailFlagOnErrMsg(failFlagsP, arc, ret,
          MEID(objP), "rutPm_configPmArc() failed");
    }

    if (execFlagsP->adminState != 0)
    {
        pueParams.adminState = objP->adminState;

        if (objP->adminState == ME_ADMIN_STATE_LOCKED)
        {
            (void)pmapi_pm_admin_set(OID(objP), MEID(objP),
              ME_ADMIN_STATE_LOCKED);
            ret = _owpal_updateEth(OWPAL_UPDTETH_ADMINMODE,
              &rcId, &pueParams);
        }
        else if ((objP->adminState == ME_ADMIN_STATE_UNLOCKED)
          && (ME_ADMIN_STATE_UNLOCKED == ctxP->relatedAdminState))
        {
            (void)pmapi_pm_admin_set(OID(objP), MEID(objP),
              ME_ADMIN_STATE_UNLOCKED);
            ret = _owpal_updateEth(OWPAL_UPDTETH_ADMINMODE,
              &rcId, &pueParams);
        }

        setAttrFailFlagOnErrMsg(failFlagsP, adminState, ret,
          MEID(objP), "_owpal_updateEth(ADMINMODE) failed");
    }

    if (execFlagsP->autoDetectConfig != 0)
    {
        pueParams.adc = objP->autoDetectConfig;
        ret = _owpal_updateEth(OWPAL_UPDTETH_ADC,
          &rcId, &pueParams);
        setAttrFailFlagOnErrMsg(failFlagsP, autoDetectConfig, ret,
          MEID(objP), "_owpal_updateEth(ADC) failed");
    }

    if (execFlagsP->loopbackConfig != 0)
    {
        pueParams.lpbkCfg = objP->loopbackConfig;
        ret = _owpal_updateEth(OWPAL_UPDTETH_LOOPBACK,
          &rcId, &pueParams);
        setAttrFailFlagOnErrMsg(failFlagsP, loopbackConfig, ret,
          MEID(objP), "_owpal_updateEth(LOOPBACK) failed");
    }

    if (execFlagsP->maxFrameSize != 0)
    {
        pueParams.mtu = objP->maxFrameSize;
        ret = _owpal_updateEth(OWPAL_UPDTETH_MTU,
          &rcId, &pueParams);
        setAttrFailFlagOnErrMsg(failFlagsP, maxFrameSize, ret,
          MEID(objP), "_owpal_updateEth(MTU) failed");
    }

out1:
    /* "PPTP_ETH_UNI as VEIP" case. */
    if ((ret == BCMRET_SUCCESS) && (portIdx == PORT_VEIP) &&
      (execFlagsP->adminState != 0))
    {
        OmciObjKey rObjKey = {0};

        setOidMeIdKey(rObjKey, OID(objP), MEID(objP));
        ret = configVeipUniAdminState(&rObjKey, ctxP);
        if (ret != BCMRET_SUCCESS)
        {
            setAttrFailFlagOnErrMsg(failFlagsP, adminState, ret,
              MEID(objP), "configVeipUniAdminState() failed");
        }

        /* Update corresponding GPON DB object. */
        mwLL_salUpdateEthUni(objP);
    }

    omciMwLLTrace("oidMeId(%u,%u), ret=%d\n", OID(objP), MEID(objP), ret);

    return ret;
}

/*****************************************************************************
*  FUNCTION:  mwLL_pptpEthernetUniObj_delete
*  PURPOSE:   MWLL service function.
*  PARAMETERS:
*      iObjInfoP - OMCI object pointer.
*      ctxP - configuration context pointer.
*  RETURNS:
*      BcmRet.
*  NOTES:
*      None.
*****************************************************************************/
BcmRet mwLL_pptpEthernetUniObj_delete(OmciMwObjInfo *iObjInfoP,
  OmciGenUpdateContext *ctxP __attribute__((unused)))
{
    PptpEthernetUniObject *objP =
      (PptpEthernetUniObject*)iObjInfoP->objP;
    OmciObjKey objKey = {0};
    BcmRet ret = BCMRET_SUCCESS;

    objKey.oid = OID(objP);
    objKey.meId = MEID(objP);

    ret = mwLL_resetEthUniTm(&objKey);

    omciMwLLTrace("oidMeId(%u,%u), ret=%d\n", OID(objP), MEID(objP), ret);

    return ret;
}

/*****************************************************************************
*  FUNCTION:  mwLL_pptpEthernetUniObj_get
*  PURPOSE:   MWLL service function.
*  PARAMETERS:
*      iObjInfoP - OMCI object pointer.
*      ctxP - configuration context pointer.
*  RETURNS:
*      BcmRet.
*  NOTES:
*      None.
*****************************************************************************/
BcmRet mwLL_pptpEthernetUniObj_get(OmciMwObjInfo *iObjInfoP,
  OmciGenGetContext *ctxP __attribute__((unused)))
{
    PptpEthernetUniObject *objP =
      (PptpEthernetUniObject*)iObjInfoP->objP;
    PptpEthernetUniObjectAttr *execFlagsP =
      (PptpEthernetUniObjectAttr*)(iObjInfoP->attrExecFlagsP);
    PptpEthernetUniObjectAttr *failFlagsP =
      (PptpEthernetUniObjectAttr*)(iObjInfoP->attrFailFlagsP);
    UINT32 portIdx = 0;
    OwPalResourceId rcId = {0};
    OwPalGetEthParams pgeParams = {0};
    BcmRet ret = BCMRET_SUCCESS;

    ethUniOidMeId2PortIdx(OID(objP), MEID(objP), portIdx,
      "GetAction", ret, out1);

    setEthRcId(rcId, portIdx);

    if (execFlagsP->configInd != 0)
    {
        ret = _owpal_getEth(OWPAL_GETETH_STATUS, &rcId, &pgeParams);
        setAttrFailFlagOnErrMsg(failFlagsP, configInd, ret,
          MEID(objP), "_owpal_getEth(STATUS) failed");

        objP->configInd = (ret == BCMRET_SUCCESS) ?
          pgeParams.uniStatus.omci.portState : 0;
    }

out1:
    omciMwLLTrace("oidMeId(%u,%u), ret=%d\n", OID(objP), MEID(objP), ret);

    return ret;
}

/*****************************************************************************
*  FUNCTION:  mwLL_veipObj_create
*  PURPOSE:   MWLL service function.
*  PARAMETERS:
*      iObjInfoP - OMCI object pointer.
*      ctxP - configuration context pointer.
*  RETURNS:
*      BcmRet.
*  NOTES:
*      None.
*****************************************************************************/
BcmRet mwLL_veipObj_create(OmciMwObjInfo *iObjInfoP,
  OmciGenUpdateContext *ctxP __attribute__((unused)))
{
    VirtualEthernetInterfacePointObject *objP =
      (VirtualEthernetInterfacePointObject*)iObjInfoP->objP;
    BcmRet ret = BCMRET_SUCCESS;

    omciMwLLTrace("oidMeId(%u,%u), ret=%d\n", OID(objP), MEID(objP), ret);

    return ret;
}

/*****************************************************************************
*  FUNCTION:  mwLL_veipObj_set
*  PURPOSE:   MWLL service function.
*  PARAMETERS:
*      iObjInfoP - OMCI object pointer.
*      ctxP - configuration context pointer.
*  RETURNS:
*      BcmRet.
*  NOTES:
*      None.
*****************************************************************************/
BcmRet mwLL_veipObj_set(OmciMwObjInfo *iObjInfoP,
  OmciGenUpdateContext *ctxP __attribute__((unused)))
{
    VirtualEthernetInterfacePointObject *objP =
      (VirtualEthernetInterfacePointObject*)iObjInfoP->objP;
    BcmRet ret = BCMRET_SUCCESS;

    /* Update corresponding GPON DB object. */
    mwLL_salUpdateEthUni(objP);

    omciMwLLTrace("oidMeId(%u,%u), ret=%d\n", OID(objP), MEID(objP), ret);

    return ret;
}

/*****************************************************************************
*  FUNCTION:  mwLL_veipObj_delete
*  PURPOSE:   MWLL service function.
*  PARAMETERS:
*      iObjInfoP - OMCI object pointer.
*      ctxP - configuration context pointer.
*  RETURNS:
*      BcmRet.
*  NOTES:
*      None.
*****************************************************************************/
BcmRet mwLL_veipObj_delete(OmciMwObjInfo *iObjInfoP,
  OmciGenUpdateContext *ctxP __attribute__((unused)))
{
    VirtualEthernetInterfacePointObject *objP =
      (VirtualEthernetInterfacePointObject*)iObjInfoP->objP;
    OmciObjKey objKey = {0};
    BcmRet ret = BCMRET_SUCCESS;

    objKey.oid = OID(objP);
    objKey.meId = MEID(objP);

    ret = mwLL_resetEthUniTm(&objKey);

    omciMwLLTrace("oidMeId(%u,%u), ret=%d\n", OID(objP), MEID(objP), ret);

    return ret;
}
