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
#include "bcm_optrx.h"


/* ---- Private Constants and Types --------------------------------------- */


/* ---- Macro API definitions --------------------------------------------- */

#define setOpticalThr(_n, _c, _thr, _param, _defVal) \
  ((_thr) = ((_n)->_param != (_c)->_param) ? (_n)->_param : (_defVal))

#define setOpticalThrAndClearAlarm(_n, _c, _thr, param, _defVal, _alarm) \
do { \
  if ((_n)->param != (_c)->param) \
  { \
      (_thr) = (_n)->param; \
      if ((_thr) == (_defVal)) \
      { \
          pmapi_alarm_clear((_alarm)); \
      } \
  } \
  else \
  { \
      (_thr) = (_c)->param; \
  } \
} while (0)

#define setGemCfgData(_g, _c, _t, _m) \
do { \
    (_g).portId = (_c)->portIdValue; \
    (_g).allocId = (_t); \
    (_g).dir = (_c)->direction; \
    (_g).isMcast = (_m); \
    (_g).encRing = (_c)->encryptionKeyRing; \
} while (0)

#define isGemTypeMcast(_t) (((_t) == OMCI_SERVICE_MULTICAST) ? TRUE : FALSE)

/* Except G.984, OMCI_INIT_ALLOCID_GPON(0xff) is valid Alloc_Id. */
#define getPalAllocId(_a) \
  (((omciCfg_getOmciAppType() == OMCI_PON_APP_TYPE_984) && \
  ((_a) == OMCI_INIT_ALLOCID_GPON)) ? OMCI_INIT_ALLOCID : (_a))

#define salUpdateGem(_portId, _portType, _dir, _action) \
do { \
    OwSalResourceId _rcId = {0}; \
    OwSalUpdateParams _salParams = {0}; \
 \
    _rcId.gemKey.omciOid = MDMOID_GEM_PORT_NETWORK_CTP; \
    _rcId.gemKey.gemPortId = (_portId); \
    _salParams.gemCfg.action = (_action); \
    _salParams.gemCfg.dir = (_dir); \
    _salParams.gemCfg.gemPortType = (_portType); \
    (void)_owsal_updateGen(OWSAL_UPDT_OMCICFG, &_rcId, &_salParams); \
} while (0)


/* ---- Private Function Prototypes --------------------------------------- */

static void deconfigAniInterfacesByGem(UBOOL8 isMcast,
  OmciBrgInfoList *brgListP);


/* ---- Private Variables ------------------------------------------------- */


/* ---- Functions --------------------------------------------------------- */

/*****************************************************************************
*  FUNCTION:  deconfigAniInterfacesByGem
*  PURPOSE:   De-config ANI interfaces when a GEM port is deleted.
*  PARAMETERS:
*      isMcast - whether the GEM port is a multicast GEM.
*      brgListP - pointer to the bridge list associated with the GEM.
*  RETURNS:
*      None.
*  NOTES:
*      None.
*****************************************************************************/
static void deconfigAniInterfacesByGem(UBOOL8 isMcast, OmciBrgInfoList *brgListP)
{
    UINT32 idx;
    OmciObjKey brgObjKey = {0};
    OmciBrgInfo *infoP = NULL;
    UBOOL8 ifUpdated = FALSE;

    for (idx = 0; idx < brgListP->brgCnt; idx++)
    {
        OwPalUpdateFlowParams pufParams = {0};

        infoP = &brgListP->info[idx];

        brgObjKey.oid = infoP->objKey.oid;
        brgObjKey.meId = infoP->objKey.meId;
        if (mibUtil_isBrgLinkedWithAnyGem(&brgObjKey) == FALSE)
        {
            /* The bridge is no longer linked with any GEM. Safe to tear down
             * the ANI. */
            ifUpdated = TRUE;

            pufParams.action = OWPAL_FLOWACTION_DELETE;
            pufParams.flowData.aniIfNames = &(infoP->aniVlanIfNames);
            (void)_owpal_updateFlow(OWPAL_UPDTFLOW_ANIIF,
              NULL, &pufParams);
        }
    }

    if (isMcast == TRUE)
    {
        OwSalUpdateMcastParams salParams = {0};

        salParams.mcastIfNamesP = "";

        (void)_owsal_updateMcast(OWSAL_UPDTMCAST_MCASTINTF, NULL, &salParams);
        ifUpdated = TRUE;
    }

    /* Mark mcast control needs reconfiguration. */
    if (ifUpdated == TRUE)
    {
        omciDm_setMcastCtrlUpdateFlag(TRUE);
    }
}

/*****************************************************************************
*  FUNCTION:  mwLL_handleAniGLinkStatusUpdate
*  PURPOSE:   Handler when the GPON link status is changed.
*             Note this function is not triggered by OMCI operations, but by
*             the events from the GPON MAC.
*  PARAMETERS:
*      rObjKeyP - reference OMCI object key pointer.
*      ctxP - configuration context pointer.
*  RETURNS:
*      BcmRet.
*  NOTES:
*      rObjKeyP is unused, this is OK for ONUs with single PON MAC.
*      It can be utilized for ONUs with multi PON MACs.
*****************************************************************************/
BcmRet mwLL_handleAniGLinkStatusUpdate(
  OmciObjKey *rObjKeyP __attribute__((unused)),
  OmciAniGLinkStatusContext *ctxP)
{
    UBOOL8 ponLinkStatusUp = ctxP->curPonLinkUp;
    OwSalUpdateParams salParams = {0};
    OwPalGetGponParams palParams = {0};
    BcmRet ret = BCMRET_SUCCESS;

    ret = _owpal_getGpon(OWPAL_GETGPON_OPERSTATE, NULL, &palParams);
    if (ret != BCMRET_SUCCESS)
    {
        omciLog_error("_owpal_getGpon(OPERSTATE) failed, ret=%d", ret);
        goto out1;
    }

    if ((palParams.opState == OWPAL_GPON_OSTATE_OPERATION_O5) ||
      (palParams.opState == OWPAL_GPON_OSTATE_POPUP_O6))
    {
        ponLinkStatusUp = TRUE;
    }
    else if ((palParams.opState < OWPAL_GPON_OSTATE_OPERATION_O5) ||
      (palParams.opState == OWPAL_GPON_OSTATE_EMERGENCY_STOP_O7))
    {
        if (ponLinkStatusUp == TRUE)
        {
            /* ONU transits from O5. */
            ponLinkStatusUp = FALSE;
        }
    }

    salParams.tcLayerStatus.status.onuState = palParams.opState;
    salParams.tcLayerStatus.status.ifStatus = (ponLinkStatusUp == TRUE) ?
      GPONIF_STATUS_UP : GPONIF_STATUS_DOWN;

    ret = _owpal_getGpon(OWPAL_GETGPON_ONUID, NULL, &palParams);
    if (ret == BCMRET_SUCCESS)
    {
        salParams.tcLayerStatus.status.onuId = palParams.onuId;
    }
    else
    {
        omciLog_error("_owpal_getGpon(ONUID) failed");
        salParams.tcLayerStatus.status.onuId = OWPAL_GPON_ONU_ID_UNASSIGNED;
    }

    (void)_owsal_updateGen(OWSAL_UPDT_TCSTATUS, NULL, &salParams);

    /* Update the new state. */
    ctxP->newPonLinkUp = ponLinkStatusUp;

out1:
    omciMwLLTrace("currState=%d, newState=%d, ret=%d\n",
      ctxP->curPonLinkUp, ctxP->newPonLinkUp, ret);

    return ret;
}

/*****************************************************************************
*  FUNCTION:  mwLL_aniGObj_set
*  PURPOSE:   MWLL service function.
*  PARAMETERS:
*      iObjInfoP - OMCI object pointer.
*      ctxP - configuration context pointer.
*  RETURNS:
*      BcmRet.
*  NOTES:
*      None.
*****************************************************************************/
BcmRet mwLL_aniGObj_set(OmciMwObjInfo *iObjInfoP,
  OmciGenUpdateContext *ctxP)
{
    AniGObject *objP =
      (AniGObject*)iObjInfoP->objP;
    AniGObject *currObjP =
      (AniGObject*)ctxP->currObjP;
    AniGObjectAttr *execFlagsP =
      (AniGObjectAttr*)(iObjInfoP->attrExecFlagsP);
    AniGObjectAttr *failFlagsP =
      (AniGObjectAttr*)(iObjInfoP->attrFailFlagsP);
    BcmRet ret = BCMRET_SUCCESS;

    if ((execFlagsP->arc != 0) || (execFlagsP->arcInterval != 0))
    {
        ret = (BcmRet)rutPm_configPmArc(OID(objP), MEID(objP),
          objP->arc, objP->arcInterval,
          (execFlagsP->arcInterval != 0) ? TRUE : FALSE);
        setAttrFailFlagOnErrMsg(failFlagsP, arc, ret,
          MEID(objP), "rutPm_configPmArc() failed");
    }

    if ((execFlagsP->sfThr != 0) || (execFlagsP->sdThr != 0))
    {
        OwSalResourceId rcId = {0};
        OwSalUpdateParams salParams = {0};
        OwPalUpdateGponParams pugParams = {0};

        /* Setup SF & SD configuration params. */
        pugParams.sfsdCfg.sfThr = objP->sfThr;
        pugParams.sfsdCfg.sdThr = objP->sdThr;
        ret = _owpal_updateGpon(OWPAL_UPDTGPON_SFSDTHR, NULL, &pugParams);
        setAttrFailFlagOnErrMsg(failFlagsP, sfThr, ret,
          MEID(objP), "setSfSdThr() failed");

        /* Populate the update to the GPON data model. */
        setOidMeIdKey(rcId.oidMeId, OID(objP), MEID(objP));
        salParams.aniCfg.sfThr = objP->sfThr;
        salParams.aniCfg.sdThr = objP->sdThr;
        (void)_owsal_updateGen(OWSAL_UPDT_OMCICFG, &rcId, &salParams);
    }

    if ((execFlagsP->lowerOpticalThr != 0) ||
      (execFlagsP->upperOpticalThr != 0) ||
      (execFlagsP->lowerTxPowerThr != 0) ||
      (execFlagsP->upperTxPowerThr != 0))
    {
        UBOOL8 existed;
        ThresholdData1Object data = {0};

        existed = pmapi_th_isObjectExisted(MDMOID_THRESHOLD_DATA1,
          OID(objP));
        if (existed == FALSE)
        {
            pmapi_th_createObject(MDMOID_THRESHOLD_DATA1,
              OID(objP), (void *)NULL);

            data.managedEntityId = OID(objP);

            setOpticalThr(objP, currObjP, data.thresholdValue1,
              lowerOpticalThr, DEFAULT_RX_THRESHOLD_VAL_NP);

            setOpticalThr(objP, currObjP, data.thresholdValue2,
              upperOpticalThr, DEFAULT_RX_THRESHOLD_VAL_NP);

            setOpticalThr(objP, currObjP, data.thresholdValue3,
              lowerTxPowerThr, DEFAULT_TX_THRESHOLD_VAL_NP);

            setOpticalThr(objP, currObjP, data.thresholdValue4,
              upperTxPowerThr, DEFAULT_TX_THRESHOLD_VAL_NP);

            pmapi_th_setObject(MDMOID_THRESHOLD_DATA1,
              OID(objP), (void*)&data);
        }
        else
        {
            setOpticalThrAndClearAlarm(objP, currObjP,
              data.thresholdValue1, lowerOpticalThr,
              DEFAULT_RX_THRESHOLD_VAL_NP, ALARM_SOAK_ANIG_LO_RX_PWR);

            setOpticalThrAndClearAlarm(objP, currObjP,
              data.thresholdValue2, upperOpticalThr,
              DEFAULT_RX_THRESHOLD_VAL_NP, ALARM_SOAK_ANIG_HI_RX_PWR);

            setOpticalThrAndClearAlarm(objP, currObjP,
              data.thresholdValue3, lowerTxPowerThr,
              DEFAULT_TX_THRESHOLD_VAL_NP, ALARM_SOAK_ANIG_LO_TX_PWR);

            setOpticalThrAndClearAlarm(objP, currObjP,
              data.thresholdValue4, upperTxPowerThr,
              DEFAULT_TX_THRESHOLD_VAL_NP, ALARM_SOAK_ANIG_HI_TX_PWR);

            pmapi_th_setObject(MDMOID_THRESHOLD_DATA1,
              OID(objP), (void*)&data);
        }
    }

    omciMwLLTrace("oidMeId(%u,%u), ret=%d\n", OID(objP), MEID(objP), ret);

    return ret;
}

/*****************************************************************************
*  FUNCTION:  mwLL_aniGObj_get
*  PURPOSE:   MWLL service function.
*  PARAMETERS:
*      iObjInfoP - OMCI object pointer.
*      ctxP - configuration context pointer.
*  RETURNS:
*      BcmRet.
*  NOTES:
*      None.
*****************************************************************************/
BcmRet mwLL_aniGObj_get(OmciMwObjInfo *iObjInfoP,
  OmciGenGetContext *ctxP __attribute__((unused)))
{
    AniGObject *objP =
      (AniGObject*)iObjInfoP->objP;
    AniGObjectAttr *execFlagsP =
      (AniGObjectAttr*)(iObjInfoP->attrExecFlagsP);
    AniGObjectAttr *failFlagsP =
      (AniGObjectAttr*)(iObjInfoP->attrFailFlagsP);
    OwPalGetGponParams palGetParams = {0};
    OpticalTrxData trxData = {0};
    BcmRet ret = BCMRET_SUCCESS_OBJECT_UNCHANGED;

    if (execFlagsP->srIndication != 0)
    {
        if (omciCfg_getOmciAppType() == OMCI_PON_APP_TYPE_984)
        {
            ret = _owpal_getGpon(OWPAL_GETGPON_SRIND, NULL, &palGetParams);
            if (ret != BCMRET_SUCCESS)
            {
                omciLog_error("_owpal_getGpon(SRIND) failed, ret=%d", ret);
            }
            else
            {
                objP->srIndication = palGetParams.srInd;
            }
        }
    }

    if ((execFlagsP->opticalSignalLevel != 0) ||
      (execFlagsP->txOpticalLevel != 0))
    {
        ret = bcmOpTrx_getOpticalTrxInfo(&trxData);

        if (execFlagsP->opticalSignalLevel != 0)
        {
            setAttrFailFlagOnErrMsg(failFlagsP, opticalSignalLevel, ret,
              MEID(objP), "getOpticalTrxInfo failed");
            if (ret == BCMRET_SUCCESS)
            {
                objP->opticalSignalLevel =
                 omciUtl_convertPointOneMicroWattsToOmcidB(
                 "RX", trxData.rxPower, -32768, 32767, 2, 1);
            }
        }

        if (execFlagsP->txOpticalLevel != 0)
        {
            setAttrFailFlagOnErrMsg(failFlagsP, txOpticalLevel, ret,
              MEID(objP), "getOpticalTrxInfo failed");
            if (ret == BCMRET_SUCCESS)
            {
                objP->txOpticalLevel =
                  omciUtl_convertPointOneMicroWattsToOmcidB(
                  "TX", trxData.txPower, -32768, 32767, 2, 1);
            }
        }
    }

    omciMwLLTrace("oidMeId(%u,%u), ret=%d\n", OID(objP), MEID(objP), ret);

    return ret;
}

/*****************************************************************************
*  FUNCTION:  configGemPortNetworkCtp
*  PURPOSE:   Create or update a GEM port.
*  PARAMETERS:
*      iObjInfoP - OMCI object pointer.
*      ctxP - configuration context pointer.
*  RETURNS:
*      BcmRet.
*  NOTES:
*      None.
*****************************************************************************/
static BcmRet configGemPortNetworkCtp(OmciMwObjInfo *iObjInfoP,
  OmciGemPortUpdateContext *ctxP)
{
    GemPortNetworkCtpObject *objP =
      (GemPortNetworkCtpObject*)iObjInfoP->objP;
    UINT32 allocId;
    OwPalResourceId rcId = {0};
    OwPalUpdateGponParams pugParams = {0};
    BcmRet ret = BCMRET_SUCCESS;

    setGemRcId(rcId, objP->portIdValue);

    allocId = (ctxP->tcontObjP != NULL) ?
      getPalAllocId(ctxP->tcontObjP->allocId) : OMCI_INIT_ALLOCID;

    setGemCfgData(pugParams.gemCfg.cfg, objP, allocId,
      isGemTypeMcast(ctxP->gemPortType));

    /* Configure GEM port at TC layer. */
    ret = _owpal_updateGpon(OWPAL_UPDTGPON_GEMCFG, &rcId, &pugParams);
    if (ret != BCMRET_SUCCESS)
    {
        omciLog_error("_owpal_updateGpon(GEMCFG) failed, "
          "oidMeId(%u,%u), portIdValue=%u, ret=%d",
          OID(objP), MEID(objP), objP->portIdValue, ret);
    }
    else
    {
        /*
         * Update the obj encryptionState attribute. This is an
         * exception, as normally a non-Get mwLL API does not
         * update an OMCI object.
         */
        objP->encryptionState = pugParams.gemCfg.info.encryptionState;

        /* Add GEM port index to the default GPON interface. */
        mwLL_addGemToDefaultGponIf(pugParams.gemCfg.info.index);

        /* The GEM port is disabled after config, enable it. */
        setGemPortAdminState(objP->portIdValue, TRUE);

        /* Save the newly created GEM port info for future reference. */
        if (pugParams.gemCfg.dupFlag == FALSE)
        {
            omciDm_addGemEntryWithGemType(MEID(objP),
              pugParams.gemCfg.info.index,
              ctxP->usPQId, ctxP->dsPQId, ctxP->gemPortType);
        }
    }

    return ret;
}

/*****************************************************************************
*  FUNCTION:  mwLL_gemPortNetworkCtpObj_create
*  PURPOSE:   MWLL service function.
*  PARAMETERS:
*      iObjInfoP - OMCI object pointer.
*      ctxP - configuration context pointer.
*  RETURNS:
*      BcmRet.
*  NOTES:
*      The function is called when a GEM is created. The associated GEM IWTP
*      information may not be available at the moment, therefore the GEM
*      may need reconfiguration (for example switching to multicast)
*      later.
*****************************************************************************/
BcmRet mwLL_gemPortNetworkCtpObj_create(OmciMwObjInfo *iObjInfoP,
  OmciGemPortUpdateContext *ctxP)
{
    GemPortNetworkCtpObject *objP =
      (GemPortNetworkCtpObject*)iObjInfoP->objP;
    BcmRet ret = BCMRET_SUCCESS;

    ret = configGemPortNetworkCtp(iObjInfoP, ctxP);
    omciLogMeIdMsgOnErr("configGemPortNetworkCtp() failed",
      MEID(objP), ret);

    /* Create corresponding GPON DB object. */
    if (ret == BCMRET_SUCCESS)
    {
        salUpdateGem(objP->portIdValue, ctxP->gemPortType,
          objP->direction, OMCI_ACTION_CREATE);
    }

    omciMwLLTrace("oidMeId(%u,%u), ret=%d\n", OID(objP), MEID(objP), ret);

    return ret;
}

/*****************************************************************************
*  FUNCTION:  mwLL_gemPortNetworkCtpObj_set
*  PURPOSE:   MWLL service function.
*  PARAMETERS:
*      iObjInfoP - OMCI object pointer.
*      ctxP - configuration context pointer.
*  RETURNS:
*      BcmRet.
*  NOTES:
*      None.
*****************************************************************************/
BcmRet mwLL_gemPortNetworkCtpObj_set(OmciMwObjInfo *iObjInfoP,
  OmciGemPortUpdateContext *ctxP)
{
    GemPortNetworkCtpObject *objP =
      (GemPortNetworkCtpObject*)iObjInfoP->objP;
   GemPortNetworkCtpObjectAttr *execFlagsP =
      (GemPortNetworkCtpObjectAttr*)(iObjInfoP->attrExecFlagsP);
    BcmRet ret = BCMRET_SUCCESS;

    if (execFlagsP->encryptionKeyRing != 0)
    {
        ret = configGemPortNetworkCtp(iObjInfoP, ctxP);
        omciLogMeIdMsgOnErr("configGemPortNetworkCtp() failed",
          MEID(objP), ret);
    }

    omciMwLLTrace("oidMeId(%u,%u), ret=%d\n", OID(objP), MEID(objP), ret);

    return ret;
}

/*****************************************************************************
*  FUNCTION:  mwLL_gemPortNetworkCtpObj_delete
*  PURPOSE:   MWLL service function.
*  PARAMETERS:
*      iObjInfoP - OMCI object pointer.
*      ctxP - configuration context pointer.
*  RETURNS:
*      BcmRet.
*  NOTES:
*      None.
*****************************************************************************/
BcmRet mwLL_gemPortNetworkCtpObj_delete(OmciMwObjInfo *iObjInfoP,
  OmciGemPortDeleteContext *ctxP)
{
    GemPortNetworkCtpObject *objP =
      (GemPortNetworkCtpObject*)iObjInfoP->objP;
    OwPalResourceId rcId = {0};
    BcmRet ret = BCMRET_SUCCESS;

    if (ctxP->updatePhase == MW_UPDATE_PHASE_0)
    {
        /* Delete GEM port at TC layer. */
        setGemRcId(rcId, objP->portIdValue);
        ret = _owpal_updateGpon(OWPAL_UPDTGPON_GEMDECFG, &rcId, NULL);
        if (ret != BCMRET_SUCCESS)
        {
            omciLog_error("_owpal_updateGpon(GEMDECFG) failed, "
              "GEM port ME id=%d, port=%u, ret=%d",
              MEID(objP), objP->portIdValue, ret);
            return ret;
        }

        /* Find the list of OMCI MAC bridges associated with the given GEM. */
        ctxP->foundBrg = (mibUtil_getGemBrgList(MEID(objP),
          &(ctxP->brgList)) > 0) ? TRUE : FALSE;
    }
    else
    {
        /* Remove GEM entry from DM. */
        omciDm_removeGemEntry(MEID(objP));

        /*
         * deconfigAniInterfacesByGem() checks whether a bridge is linked with
         * any GEM port. It needs to be called after omciDm_removeGemEntry().
         */
        if (ctxP->foundBrg == TRUE)
        {
            deconfigAniInterfacesByGem(ctxP->isMcast, &(ctxP->brgList));
        }

        /*
         * Delete corresponding GPON DB object. Direction and gemPortType
         * are not used for deletion.
         * Skip during MIB reset: owapi_rut_deleteAllGemData() handles this
         * more efficiently via a bulk operation.
         */
        if (mibUtil_getOmciMibResetState() != TRUE)
        {
            salUpdateGem(objP->portIdValue, OMCI_SERVICE_UNICAST,
              OMCI_FLOW_NONE, OMCI_ACTION_DELETE);
        }
    }

    omciMwLLTrace("oidMeId(%u,%u), ret=%d\n", OID(objP), MEID(objP), ret);

    return ret;
}

/*****************************************************************************
*  FUNCTION:  mwLL_gemPortNetworkCtpObj_get
*  PURPOSE:   MWLL service function.
*  PARAMETERS:
*      iObjInfoP - OMCI object pointer.
*      ctxP - configuration context pointer.
*  RETURNS:
*      BcmRet.
*  NOTES:
*      None.
*****************************************************************************/
BcmRet mwLL_gemPortNetworkCtpObj_get(OmciMwObjInfo *iObjInfoP,
  OmciGenGetContext *ctxP __attribute__((unused)))
{
    GemPortNetworkCtpObject *objP =
      (GemPortNetworkCtpObject*)iObjInfoP->objP;
    OwPalResourceId rcId = {0};
    OwPalGetGponParams palGetParams = {0};
    BcmRet ret = BCMRET_SUCCESS;

    setGemRcId(rcId, objP->portIdValue);
    ret = _owpal_getGpon(OWPAL_GETGPON_GEMINFO, &rcId, &palGetParams);
    if (ret != BCMRET_SUCCESS)
    {
        omciLog_error("GEM portIdValue=%u not configured", objP->portIdValue);
    }
    else
    {
        /*
         * Update the obj encryptionState attribute. This is an
         * exception, as normally a non-Get mwLL API does not
         * update an OMCI object.
         */
        objP->encryptionState = palGetParams.gemPortInfo.encryptionState;
    }

    omciMwLLTrace("oidMeId(%u,%u), ret=%d\n", OID(objP), MEID(objP), ret);

    return ret;
}

/*****************************************************************************
*  FUNCTION:  mwLL_configGemPortNetworkCtpTcont
*  PURPOSE:   MWLL utility function.
*             This function may be invoked when TcontObj is updated.
*  PARAMETERS:
*      rObjKeyP - reference OMCI object key pointer.
*      ctxP - configuration context pointer.
*  RETURNS:
*      BcmRet.
*  NOTES:
*      None.
*****************************************************************************/
BcmRet mwLL_configGemPortNetworkCtpTcont(OmciObjKey *rObjKeyP,
  OmciTcontUpdateContext *ctxP)
{
    TContObject *tcontObjP = ctxP->tcontObjP;
    GemPortNetworkCtpObject *gemObjP =
      ctxP->gemCtpObjP;
    OwPalResourceId rcId = {0};
    OwPalGetGponParams palGetParams = {0};
    OwPalUpdateGponParams palUpdateParams = {0};
    BcmRet ret = BCMRET_SUCCESS;

    setGemRcId(rcId, gemObjP->portIdValue);
    ret = _owpal_getGpon(OWPAL_GETGPON_GEMINFO, &rcId, &palGetParams);
    if (ret != BCMRET_SUCCESS)
    {
        omciLog_error("_owpal_getGpon(GEMINFO) failed, "
          "GEM portIdValue=%u, ret=%d",
          gemObjP->portIdValue, ret);
        goto out1;
    }

    if (palGetParams.gemPortInfo.allocId != getPalAllocId(tcontObjP->allocId))
    {
        /* Disable GEM port. */
        setGemPortAdminState(gemObjP->portIdValue, FALSE);

        /* De-configure GEM port. */
        setGemRcId(rcId, gemObjP->portIdValue);
        (void)_owpal_updateGpon(OWPAL_UPDTGPON_GEMDECFG, &rcId, NULL);

        /* Configure GEM port. */
        setGemCfgData(palUpdateParams.gemCfg.cfg, gemObjP,
          getPalAllocId(tcontObjP->allocId),
          isGemTypeMcast(ctxP->gemPortType));
        ret = _owpal_updateGpon(OWPAL_UPDTGPON_GEMCFG,
          &rcId, &palUpdateParams);
        if (ret == BCMRET_SUCCESS)
        {
            /*
             * Update the obj encryptionState attribute. This is an
             * exception, as normally a non-Get mwLL API does not
             * update an OMCI object.
             */
            gemObjP->encryptionState =
              palUpdateParams.gemCfg.info.encryptionState;

            /* Enable GEM port. */
            setGemPortAdminState(gemObjP->portIdValue, TRUE);
        }
        else
        {
            omciLog_error("_owpal_updateGpon(GEMCFG) failed, "
              "GEM portIdValue=%u, ret=%d",
              gemObjP->portIdValue, ret);
        }
    }

out1:
    omciMwLLTrace("oidMeId(%u,%u), ret=%d\n",
      rObjKeyP->oid, rObjKeyP->meId, ret);

    return ret;
}

/*****************************************************************************
*  FUNCTION:  mwLL_mcastGemIwtpObj_create
*  PURPOSE:   MWLL service function.
*  PARAMETERS:
*      iObjInfoP - OMCI object pointer.
*      ctxP - configuration context pointer.
*  RETURNS:
*      BcmRet.
*  NOTES:
*      None.
*****************************************************************************/
BcmRet mwLL_mcastGemIwtpObj_create(OmciMwObjInfo *iObjInfoP,
  OmciMBcastGemPortUpdateContext *ctxP)
{
    MulticastGemInterworkingTpObject *objP =
      (MulticastGemInterworkingTpObject*)iObjInfoP->objP;
    GemPortNetworkCtpObject *gemObjP = (GemPortNetworkCtpObject*)ctxP->gemCtpObjP;
    OwPalResourceId rcId = {0};
    OwPalUpdateGponParams pugParams = {0};
    OwPalUpdateTmParams putParams = {0};
    BcmRet ret = BCMRET_SUCCESS;
    BcmRet rcTm = BCMRET_SUCCESS;

    setGemRcId(rcId, gemObjP->portIdValue);

    pugParams.encryptionKeyRing = gemObjP->encryptionKeyRing;
    ret = _owpal_updateGpon(OWPAL_UPDTGPON_MCASTGEMRECFG, &rcId, &pugParams);
    if (ret != BCMRET_SUCCESS)
    {
        omciLog_error("_owpal_updateGpon(MCASTGEMRECFG) failed, ret=%d", ret);
        return ret;
    }

    putParams.qid = (int)ctxP->dsPQId;
    rcTm = _owpal_updateTm(OWPAL_UPDTTM_MCASTQUEUE, &rcId, &putParams);
    if (rcTm != BCMRET_SUCCESS)
    {
        omciLog_error("_owpal_updateTm(MCASTQUEUE) failed, ret=%d", rcTm);
    }

    omciDm_setGemType(MEID(gemObjP), OMCI_SERVICE_MULTICAST);

    /* Update corresponding GPON DB object. */
    salUpdateGem(gemObjP->portIdValue, OMCI_SERVICE_MULTICAST,
      gemObjP->direction, OMCI_ACTION_EDIT);

    omciMwLLTrace("oidMeId(%u,%u), ret=%d\n", OID(objP), MEID(objP), ret);

    return ret;
}

/*****************************************************************************
*  FUNCTION:  mwLL_mcastGemIwtpObj_set
*  PURPOSE:   MWLL service function.
*  PARAMETERS:
*      iObjInfoP - OMCI object pointer.
*      ctxP - configuration context pointer.
*  RETURNS:
*      BcmRet.
*  NOTES:
*      None.
*****************************************************************************/
BcmRet mwLL_mcastGemIwtpObj_set(OmciMwObjInfo *iObjInfoP,
  OmciMBcastGemPortUpdateContext *ctxP)
{
    MulticastGemInterworkingTpObject *objP =
      (MulticastGemInterworkingTpObject*)iObjInfoP->objP;
    GemPortNetworkCtpObject *gemObjP = (GemPortNetworkCtpObject*)ctxP->gemCtpObjP;
    OwPalResourceId rcId = {0};
    OwPalUpdateGponParams pugParams = {0};
    OwPalUpdateTmParams putParams = {0};
    BcmRet ret = BCMRET_SUCCESS;
    BcmRet rcTm = BCMRET_SUCCESS;

    setGemRcId(rcId, gemObjP->portIdValue);

    pugParams.encryptionKeyRing = gemObjP->encryptionKeyRing;
    ret = _owpal_updateGpon(OWPAL_UPDTGPON_MCASTGEMRECFG, &rcId, &pugParams);
    if (ret != BCMRET_SUCCESS)
    {
        omciLog_error("_owpal_updateGpon(MCASTGEMRECFG) failed, ret=%d", ret);
        return ret;
    }

    putParams.qid = (int)ctxP->dsPQId;
    rcTm = _owpal_updateTm(OWPAL_UPDTTM_MCASTQUEUE, &rcId, &putParams);
    if (rcTm != BCMRET_SUCCESS)
    {
        omciLog_error("_owpal_updateTm(MCASTQUEUE) failed, ret=%d", rcTm);
    }

    omciDm_setGemType(MEID(gemObjP), OMCI_SERVICE_MULTICAST);

    /* Update corresponding GPON DB object. */
    salUpdateGem(gemObjP->portIdValue, OMCI_SERVICE_MULTICAST,
      gemObjP->direction, OMCI_ACTION_EDIT);

    omciMwLLTrace("oidMeId(%u,%u), ret=%d\n", OID(objP), MEID(objP), ret);

    return ret;
}

/*****************************************************************************
*  FUNCTION:  mwLL_mcastGemIwtpObj_delete
*  PURPOSE:   MWLL service function.
*  PARAMETERS:
*      iObjInfoP - OMCI object pointer.
*      ctxP - configuration context pointer.
*  RETURNS:
*      BcmRet.
*  NOTES:
*      None.
*****************************************************************************/
BcmRet mwLL_mcastGemIwtpObj_delete(OmciMwObjInfo *iObjInfoP,
  OmciMBcastGemPortUpdateContext *ctxP __attribute__((unused)))
{
    MulticastGemInterworkingTpObject *objP =
      (MulticastGemInterworkingTpObject*)iObjInfoP->objP;
    OwPalResourceId rcId = {0};
    OwPalUpdateTmParams putParams = {0};
    BcmRet ret = BCMRET_SUCCESS;

    setGemRcId(rcId, OMCI_DONT_CARE);
    putParams.qid = -1;

    ret = _owpal_updateTm(OWPAL_UPDTTM_MCASTQUEUE, &rcId, &putParams);
    if (ret != BCMRET_SUCCESS)
    {
        omciLog_error("_owpal_updateTm(MCASTQUEUE) failed, ret=%d", ret);
    }

    omciMwLLTrace("oidMeId(%u,%u), ret=%d\n", OID(objP), MEID(objP), ret);

    return ret;
}

/*****************************************************************************
*  FUNCTION:  mwLL_tContObj_set
*  PURPOSE:   MWLL service function.
*  PARAMETERS:
*      iObjInfoP - OMCI object pointer.
*      ctxP - configuration context pointer.
*  RETURNS:
*      BcmRet.
*  NOTES:
*      None.
*****************************************************************************/
BcmRet mwLL_tContObj_set(OmciMwObjInfo *iObjInfoP,
  OmciGenUpdateContext *ctxP __attribute__((unused)))
{
    TContObject *objP =
      (TContObject*)iObjInfoP->objP;
    TContObjectAttr *execFlagsP =
      (TContObjectAttr*)(iObjInfoP->attrExecFlagsP);
    TContObjectAttr *failFlagsP =
      (TContObjectAttr*)(iObjInfoP->attrFailFlagsP);
    BcmRet ret = BCMRET_SUCCESS;

    if (execFlagsP->allocId != 0)
    {
        int tcontIdx = omciGetTcontIdxFromMeId(MEID(objP));
        OwPalResourceId rcId = {0};
        OwPalUpdateGponParams palParams = {0};

        setTcontRcId(rcId, tcontIdx);

         /* Set alloc-id to initial value. */
        if (mibUtil_isAllocIdInitValue(objP->allocId) == TRUE)
        {
            OmciObjKey tContKey = {0};

            setOidMeIdKey(tContKey, MDMOID_T_CONT, MEID(objP));
            ret = mwLL_deconfigTcontAllocId(&tContKey);
            setAttrFailFlagOnErrMsg(failFlagsP, allocId, ret,
              MEID(objP), "mwLL_deconfigTcontAllocId() failed");
        }
        else
        {
            palParams.tcontCfg.allocId = objP->allocId;
            ret = _owpal_updateGpon(OWPAL_UPDTGPON_TCONTCFG,
              &rcId, &palParams);
            setAttrFailFlagOnErrMsg(failFlagsP, allocId, ret,
              MEID(objP), "_owpal_updateGpon(TCONTCFG) failed");
        }
    }

    if (execFlagsP->policy != 0)
    {
        /*
         * T-CONT policy update case:
         * - If no HW queue is created: not an issue.
         * - T-CONT has created HW queues: if this is required, what can be
         *   done is to remove all existing queues and recreate new queues
         *   with a different scheduling policy.
         */
    }

    omciMwLLTrace("oidMeId(%u,%u), ret=%d\n", OID(objP), MEID(objP), ret);

    return ret;
}

