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
#include "rut_mib_lkup.h" /* For rutMib_getMacBpTpOid(). TODO: to remove. */
#include "omcipal_l2data.h"


/* ---- Private Constants and Types --------------------------------------- */

typedef struct
{
    UBOOL8 learningMode;
    UINT32 learningDepth;
    UINT32 mbspMeId;
    UBOOL8 reset;
} OmciMacLearningUpdateContext;


/* ---- Macro API definitions --------------------------------------------- */

#define setUniMacLearningCfgCtx(_c, _mode, _depth, _brgId, _reset) \
{ \
    (_c).learningMode = (_mode); \
    (_c).learningDepth = (_depth); \
    (_c).mbspMeId = (_brgId); \
    (_c).reset = (_reset); \
}


/* ---- Private Function Prototypes --------------------------------------- */

static void configMacLearningOnBrg(MacBridgeServiceProfileObject *objP,
  UBOOL8 reset);
static BcmRet configMacLearningOnUni(UINT16 uniOid, UINT16 uniMeId,
  OmciMacLearningUpdateContext *ctxP);


/* ---- Private Variables ------------------------------------------------- */


/* ---- Functions --------------------------------------------------------- */

/*****************************************************************************
*  FUNCTION:  configMacLearningOnBrg
*  PURPOSE:   Configure MAC learning on a MAC bridge.
*  PARAMETERS:
*      objP - pointer to MacBridgeServiceProfileObject.
*      reset - reset flag, true: set MAC learning related configuration
*        to default.
*  RETURNS:
*      None.
*  NOTES:
*      None.
*****************************************************************************/
static void configMacLearningOnBrg(MacBridgeServiceProfileObject *objP,
  UBOOL8 reset)
{
    OwPalResourceId rcId = {0};
    OwPalUpdateL2dataParams pulParams = {0};

    /* Configure MAC learning. */
    rcId.brgId.id = MEID(objP);

    if (mibUtil_getBridgeNameFromBrgMapperMeId(OID(objP), MEID(objP),
      rcId.brgId.name, NULL) == CMSRET_SUCCESS)
    {
       /* Use internal default. */
        pulParams.brg.ageingTime =
          (objP->dynamicFilteringAgeingTime == 0) ?
          OMCI_BRIDGE_AGEING_TIME_DEFAULT :
          objP->dynamicFilteringAgeingTime;
        pulParams.brg.learningMode = objP->learning;
        pulParams.brg.depth = (reset == TRUE) ? 0 :
          objP->macLearningDepth;

        if (reset != TRUE)
        {
            (void)_owpal_updateL2data(OWPAL_UPDTL2_BRGLEARNMODE,
              &rcId, &pulParams);
        }

        (void)_owpal_updateL2data(OWPAL_UPDTL2_BRGLEARNDEPTH,
          &rcId, &pulParams);
    }

    omciMwLLTrace("oidMeId(%u,%u), dynamicFilteringAgeingTime=%u, "
      "learning=%d, macLearningDepth=%u, reset=%d\n",
      OID(objP), MEID(objP), objP->dynamicFilteringAgeingTime,
      objP->learning, objP->macLearningDepth, reset);
}

/*****************************************************************************
*  FUNCTION:  configMacLearningOnUni
*  PURPOSE:   Configure MAC learning on a UNI.
*  PARAMETERS:
*      uniOid - UNI oid.
*      uniMeId - UNI ME id.
*      ctxP - configuration context pointer.
*  RETURNS:
*      BcmRet.
*  NOTES:
*      None.
*****************************************************************************/
static BcmRet configMacLearningOnUni(UINT16 uniOid, UINT16 uniMeId,
  OmciMacLearningUpdateContext *ctxP)
{
    OwPalResourceId rcId = {0};
    OwPalUpdateL2dataParams pulParams = {0};
    BcmRet ret = BCMRET_SUCCESS;

    omciMwRetOnInvalidArg(ctxP);

    /* Init rcId. */
    ret = (BcmRet)mibUtil_getUniPhyInfo(uniOid, uniMeId,
      &(rcId.brgPort.phyPort));
    if ((ret != BCMRET_SUCCESS) ||
      (isPhyUniRealDev(rcId.brgPort.phyPort.phyType) != TRUE))
    {
        omciLog_debug("mibUtil_getUniPhyInfo() oidMeId(%u,%u), ret=%d",
          uniOid, uniMeId, ret);
        return ret;
    }

    memset(rcId.brgPort.brgId.name, 0, sizeof(rcId.brgPort.brgId.name));
    rcId.brgPort.brgId.id = ctxP->mbspMeId;
    ret = (BcmRet)mibUtil_getBridgeNameFromBrgMapperMeId(
      MDMOID_MAC_BRIDGE_SERVICE_PROFILE, rcId.brgPort.brgId.id,
      rcId.brgPort.brgId.name, NULL);
    pulParams.brgPort.learningMode = ctxP->learningMode;
    pulParams.brgPort.depth = (ctxP->reset == TRUE) ?
      0 : ctxP->learningDepth;

    /* Configure the learning mode. */
    ret = _owpal_updateL2data(OWPAL_UPDTL2_UNILEARNMODE,
      &rcId, &pulParams);
    omciLogOnErr("_owpal_updateL2data(UNILEARNMODE) failed", ret);

    /* Configure the MAC limit. */
    ret = (ret != BCMRET_SUCCESS) ? ret :
      _owpal_updateL2data(OWPAL_UPDTL2_UNILEARNDEPTH,
      &rcId, &pulParams);
    omciLogOnErr("_owpal_updateL2data(UNILEARNDEPTH) failed", ret);

    omciMwLLTrace("oidMeId(%u,%u), {mbspMeId=%u, learningMode=%u, "
      "learningDepth=%u, reset=%d}, ret=%d\n",
      uniOid, uniMeId, ctxP->mbspMeId, ctxP->learningMode,
      ctxP->learningDepth, ctxP->reset, ret);

    return ret;
}

/*****************************************************************************
*  FUNCTION:  mwLL_configUniMacLearning
*  PURPOSE:   MWLL utility function. Configure MAC learning on a UNI port.
*  PARAMETERS:
*      rObjKeyP - reference OMCI object key pointer.
*      ctxP - configuration context pointer.
*  RETURNS:
*      BcmRet.
*  NOTES:
*      None.
*****************************************************************************/
BcmRet mwLL_configUniMacLearning(OmciObjKey *rObjKeyP,
  OmciMacBrgUpdateContext *ctxP)
{
    OmciMacLearningUpdateContext uniCtx = {0};
    BcmRet ret = BCMRET_SUCCESS;

    omciMwRetOnInvalidArg(ctxP);
    omciMwRetOnInvalidArg(ctxP->mbspObjP);
    omciMwRetOnInvalidArg(ctxP->bpcdObjP);

    setUniMacLearningCfgCtx(uniCtx, ctxP->mbspObjP->learning,
      ctxP->bpcdObjP->macLearningDepth, MEID(ctxP->mbspObjP), FALSE);
    ret = configMacLearningOnUni(rObjKeyP->oid, rObjKeyP->meId, &uniCtx);

    omciMwLLTrace("oidMeId(%u,%u), ret=%d\n",
      rObjKeyP->oid, rObjKeyP->meId, ret);

    return ret;
}

/*****************************************************************************
*  FUNCTION:  mwLL_mapperServiceProfileObj_create
*  PURPOSE:   MWLL service function.
*  PARAMETERS:
*      iObjInfoP - OMCI object pointer.
*      ctxP - configuration context pointer.
*  RETURNS:
*      BcmRet.
*  NOTES:
*      None.
*****************************************************************************/
BcmRet mwLL_mapperServiceProfileObj_create(OmciMwObjInfo *iObjInfoP,
  OmciGenUpdateContext *ctxP __attribute__((unused)))
{
    MapperServiceProfileObject *objP =
      (MapperServiceProfileObject*)iObjInfoP->objP;
    char brgName[OMCI_IFNAME_LEN] = {0};
    SINT32 brgIdx;
    BcmRet ret = BCMRET_SUCCESS;

    brgIdx = omciDm_allocBrgIdx();
    if (brgIdx < 0)
    {
        ret = BCMRET_RESOURCE_EXCEEDED;
        omciLog_error("omciDm_allocBrgIdx() failed, oidMeId(%u,%u)",
          OID(objP), MEID(objP));
        goto out1;
    }

    /*
     * No need to call mwLL_addBridgeInterface() here for mapper ME
     * (different from mbsp ME).
     */
    snprintf(brgName, sizeof(brgName), OMCI_BRGNAME_MAPPER, MEID(objP));
    omciDm_addBrgEntry(OID(objP), MEID(objP), brgIdx, brgName);

out1:
    omciMwLLTrace("oidMeId(%u,%u), ret=%d\n", OID(objP), MEID(objP), ret);

    return ret;
}

/*****************************************************************************
*  FUNCTION:  mwLL_mapperServiceProfileObj_delete
*  PURPOSE:   MWLL service function.
*  PARAMETERS:
*      iObjInfoP - OMCI object pointer.
*      ctxP - configuration context pointer.
*  RETURNS:
*      BcmRet.
*  NOTES:
*      None.
*****************************************************************************/
BcmRet mwLL_mapperServiceProfileObj_delete(OmciMwObjInfo *iObjInfoP,
  OmciGenUpdateContext *ctxP __attribute__((unused)))
{
    MapperServiceProfileObject *objP =
      (MapperServiceProfileObject*)iObjInfoP->objP;
    char brgName[OMCI_IFNAME_LEN] = {0};
    SINT32 brgIdx = 0;
    BcmRet ret = BCMRET_SUCCESS;

    if (mibUtil_getBridgeNameFromBrgMapperMeId(OID(objP), MEID(objP),
      brgName, &brgIdx) == CMSRET_SUCCESS)
    {
        if (mwLL_isInterfaceExisted(brgName) == TRUE)
        {
            /* Actions: remove the curent bridge interface. */
            mwLL_deleteBridgeInterface(brgName);
        }

        if (brgIdx >= 0)
        {
            omciDm_freeBrgIdx(brgIdx);
        }

        omciDm_removeBrgEntry(OID(objP), MEID(objP));
    }
    else
    {
        omciLog_error("omciDm_getBrgEntryIdxName() failed, oidMeId(%u,%u)",
          OID(objP), MEID(objP));
    }

    omciMwLLTrace("oidMeId(%u,%u), ret=%d\n", OID(objP), MEID(objP), ret);

    return ret;
}

/*****************************************************************************
*  FUNCTION:  mwLL_macBridgeServiceProfileObj_create
*  PURPOSE:   MWLL service function.
*  PARAMETERS:
*      iObjInfoP - OMCI object pointer.
*      ctxP - configuration context pointer.
*  RETURNS:
*      BcmRet.
*  NOTES:
*      None.
*****************************************************************************/
BcmRet mwLL_macBridgeServiceProfileObj_create(OmciMwObjInfo *iObjInfoP,
  OmciGenUpdateContext *ctxP __attribute__((unused)))
{
    MacBridgeServiceProfileObject *objP =
      (MacBridgeServiceProfileObject*)iObjInfoP->objP;
    char brgName[OMCI_IFNAME_LEN] = {0};
    SINT32 brgIdx;
    BcmRet ret = BCMRET_SUCCESS;

    brgIdx = omciDm_allocBrgIdx();
    if (brgIdx < 0)
    {
        ret = BCMRET_RESOURCE_EXCEEDED;
        omciLog_error("omciDm_allocBrgIdx() failed, oidMeId(%u,%u)",
          OID(objP), MEID(objP));
        goto out1;
    }

    snprintf(brgName, sizeof(brgName), OMCI_BRGNAME_BRIDGE, MEID(objP));
    ret = (BcmRet)mwLL_addBridgeInterface(brgName);
    if (ret == BCMRET_SUCCESS)
    {
        omciDm_addBrgEntry(OID(objP), MEID(objP), brgIdx, brgName);
    }
    else
    {
        omciDm_freeBrgIdx(brgIdx);
        omciLog_error("omciDm_allocBrgIdx() failed, oidMeId(%u,%u)",
          OID(objP), MEID(objP));
        goto out1;
    }

    /* Actions. */
    configMacLearningOnBrg(objP, FALSE);

out1:
    omciMwLLTrace("oidMeId(%u,%u), ret=%d\n", OID(objP), MEID(objP), ret);

    return ret;
}

/*****************************************************************************
*  FUNCTION:  mwLL_macBridgeServiceProfileObj_set
*  PURPOSE:   MWLL service function.
*  PARAMETERS:
*      iObjInfoP - OMCI object pointer.
*      ctxP - configuration context pointer.
*  RETURNS:
*      BcmRet.
*  NOTES:
*      None.
*****************************************************************************/
BcmRet mwLL_macBridgeServiceProfileObj_set(OmciMwObjInfo *iObjInfoP,
  OmciGenUpdateContext *ctxP __attribute__((unused)))
{
    MacBridgeServiceProfileObject *objP =
      (MacBridgeServiceProfileObject*)iObjInfoP->objP;
    MacBridgeServiceProfileObjectAttr *execFlagsP =
      (MacBridgeServiceProfileObjectAttr*)(iObjInfoP->attrExecFlagsP);
    BcmRet ret = BCMRET_SUCCESS;

    if ((execFlagsP->learning != 0) ||
      (execFlagsP->macLearningDepth != 0) ||
      (execFlagsP->dynamicFilteringAgeingTime != 0))
    {
        /* Actions. */
        configMacLearningOnBrg(objP, FALSE);
    }

    omciMwLLTrace("oidMeId(%u,%u), ret=%d\n", OID(objP), MEID(objP), ret);

    return ret;
}

/*****************************************************************************
*  FUNCTION:  mwLL_macBridgeServiceProfileObj_delete
*  PURPOSE:   MWLL service function.
*  PARAMETERS:
*      iObjInfoP - OMCI object pointer.
*      ctxP - configuration context pointer.
*  RETURNS:
*      BcmRet.
*  NOTES:
*      None.
*****************************************************************************/
BcmRet mwLL_macBridgeServiceProfileObj_delete(OmciMwObjInfo *iObjInfoP,
  OmciGenUpdateContext *ctxP __attribute__((unused)))
{
    MacBridgeServiceProfileObject *objP =
      (MacBridgeServiceProfileObject*)iObjInfoP->objP;
    char brgName[OMCI_IFNAME_LEN] = {0};
    SINT32 brgIdx = 0;
    BcmRet ret = BCMRET_SUCCESS;

    configMacLearningOnBrg(objP, TRUE);

    if (mibUtil_getBridgeNameFromBrgMapperMeId(OID(objP), MEID(objP),
      brgName, &brgIdx) == CMSRET_SUCCESS)
    {
        if (mwLL_isInterfaceExisted(brgName) == TRUE)
        {
            /* Actions: remove the curent bridge interface. */
            mwLL_deleteBridgeInterface(brgName);
        }

        if (brgIdx >= 0)
        {
            omciDm_freeBrgIdx(brgIdx);
        }
    }
    else
    {
        omciLog_error("omciDm_getBrgEntryIdxName() failed, oidMeId(%u,%u)",
          OID(objP), MEID(objP));
    }

    omciMwLLTrace("oidMeId(%u,%u), ret=%d\n", OID(objP), MEID(objP), ret);

    return ret;
}

/*****************************************************************************
*  FUNCTION:  mwLL_macBridgePortConfigDataObj_create
*  PURPOSE:   MWLL service function.
*  PARAMETERS:
*      iObjInfoP - OMCI object pointer.
*      ctxP - configuration context pointer.
*  RETURNS:
*      BcmRet.
*  NOTES:
*      None.
*****************************************************************************/
BcmRet mwLL_macBridgePortConfigDataObj_create(OmciMwObjInfo *iObjInfoP,
  OmciMacBrgUpdateContext *ctxP)
{
    MacBridgePortConfigDataObject *objP =
      (MacBridgePortConfigDataObject*)iObjInfoP->objP;
    OmciMacLearningUpdateContext uniCtx = {0};
    BcmRet ret = BCMRET_SUCCESS;

    omciMwRetOnInvalidArg(ctxP);
    omciMwRetOnInvalidArg(ctxP->mbspObjP);

    if (isUniMacBpcd(objP->tpType))
    {
        setUniMacLearningCfgCtx(uniCtx, ctxP->mbspObjP->learning,
          objP->macLearningDepth, MEID(ctxP->mbspObjP), FALSE);

        ret = configMacLearningOnUni(rutMib_getMacBpTpOid(objP->tpType),
          objP->tpPointer, &uniCtx);
    }

    omciMwLLTrace("oidMeId(%u,%u), ret=%d\n", OID(objP), MEID(objP), ret);

    return ret;
}

/*****************************************************************************
*  FUNCTION:  mwLL_macBridgePortConfigDataObj_set
*  PURPOSE:   MWLL service function.
*  PARAMETERS:
*      iObjInfoP - OMCI object pointer.
*      ctxP - configuration context pointer.
*  RETURNS:
*      BcmRet.
*  NOTES:
*      None.
*****************************************************************************/
BcmRet mwLL_macBridgePortConfigDataObj_set(OmciMwObjInfo *iObjInfoP,
  OmciMacBrgUpdateContext *ctxP)
{
    MacBridgePortConfigDataObject *objP =
      (MacBridgePortConfigDataObject*)iObjInfoP->objP;
    MacBridgePortConfigDataObjectAttr *execFlagsP =
      (MacBridgePortConfigDataObjectAttr*)(iObjInfoP->attrExecFlagsP);
    OmciMacLearningUpdateContext uniCtx = {0};
    BcmRet ret = BCMRET_SUCCESS;

    omciMwRetOnInvalidArg(ctxP);

    if ((isUniMacBpcd(objP->tpType)) && (execFlagsP->macLearningDepth != 0))
    {
        omciMwRetOnInvalidArg(ctxP->mbspObjP);

        setUniMacLearningCfgCtx(uniCtx, ctxP->mbspObjP->learning,
          objP->macLearningDepth, MEID(ctxP->mbspObjP), FALSE);

        ret = configMacLearningOnUni(rutMib_getMacBpTpOid(objP->tpType),
          objP->tpPointer, &uniCtx);
    }

    omciMwLLTrace("oidMeId(%u,%u), ret=%d\n", OID(objP), MEID(objP), ret);

    return ret;
}

/*****************************************************************************
*  FUNCTION:  mwLL_macBridgePortConfigDataObj_delete
*  PURPOSE:   MWLL service function.
*  PARAMETERS:
*      iObjInfoP - OMCI object pointer.
*      ctxP - configuration context pointer.
*  RETURNS:
*      BcmRet.
*  NOTES:
*      None.
*****************************************************************************/
BcmRet mwLL_macBridgePortConfigDataObj_delete(OmciMwObjInfo *iObjInfoP,
  OmciMacBrgUpdateContext *ctxP)
{
    MacBridgePortConfigDataObject *objP =
      (MacBridgePortConfigDataObject*)iObjInfoP->objP;
    OmciMacLearningUpdateContext uniCtx = {0};
    BcmRet ret = BCMRET_SUCCESS;

    omciMwRetOnInvalidArg(ctxP);

    if (isUniMacBpcd(objP->tpType))
    {
        omciMwRetOnInvalidArg(ctxP->mbspObjP);

        setUniMacLearningCfgCtx(uniCtx, FALSE, 0, MEID(ctxP->mbspObjP), TRUE);

        ret = configMacLearningOnUni(rutMib_getMacBpTpOid(objP->tpType),
          objP->tpPointer, &uniCtx);
    }

    omciMwLLTrace("oidMeId(%u,%u), ret=%d\n", OID(objP), MEID(objP), ret);

    return ret;
}

/*****************************************************************************
*  FUNCTION:  mwLL_getUniBridgeTable
*  PURPOSE:   Get bridge table entries for a specific UNI port.
*  PARAMETERS:
*      rObjKeyP - pointer to resource object key.
*      ctxP - pointer to MAC bridge Get context.
*  RETURNS:
*      BcmRet.
*  NOTES:
*      None.
*****************************************************************************/
BcmRet mwLL_getUniBridgeTable(OmciObjKey *rObjKeyP,
  OmciMacBrgGetContext *ctxP)
{
    OmciPhyInfo_t phyPort = {0};
    char brgName[OMCI_BRNAME_LEN] = {0};
    OwPalResourceId rcId = {0};
    OwPalGetL2dataParams palParams = {0};
    BcmRet ret = BCMRET_SUCCESS;

    omciMwRetOnInvalidArg(ctxP);
    omciMwRetOnInvalidArg(ctxP->mbspObjP);
    omciMwRetOnInvalidArg(ctxP->bpcdObjP);
    omciMwRetOnInvalidArg(ctxP->bufP);

    /* Get bridge name from mbsp. */
    ret = (BcmRet)mibUtil_getBridgeNameFromBrgMapperMeId(
      OID(ctxP->mbspObjP), MEID(ctxP->mbspObjP), brgName, NULL);
    if (ret != BCMRET_SUCCESS)
    {
        omciLog_error("mibUtil_getBridgeNameFromBrgMapperMeId() failed "
          "for ME(mbsp,%u), ret=%d",
          MEID(ctxP->mbspObjP), ret);
        return ret;
    }

    ret = (BcmRet)mibUtil_getUniPhyInfo(rObjKeyP->oid, rObjKeyP->meId,
      &phyPort);
    if (ret != BCMRET_SUCCESS)
    {
        omciLog_error("mibUtil_getUniPhyInfo() failed for oidMeId(%u,%u), "
          "ret=%d", rObjKeyP->oid, rObjKeyP->meId, ret);
        return ret;
    }

    /* Set rcId and palParams. */
    rcId.brgPort.brgId.id = MEID(ctxP->mbspObjP);
    snprintf(rcId.brgPort.brgId.name, sizeof(rcId.brgPort.brgId.name),
      "%s", brgName);
    (void)memcpy_s(&(rcId.brgPort.phyPort), sizeof(rcId.brgPort.phyPort),
      &phyPort, sizeof(phyPort));

    palParams.bridgeTable.bufP = ctxP->bufP;
    palParams.bridgeTable.maxBufLen = OMCI_BRIDGE_TABLE_MAX_SIZE;
    palParams.bridgeTable.bufLen = 0;

    /* Call PAL to get bridge table entries. */
    ret = _owpal_getL2data(OWPAL_GETL2_BRIDGETABLE, &rcId, &palParams);
    if (ret == BCMRET_SUCCESS)
    {
        ctxP->bufLen = palParams.bridgeTable.bufLen;
    }
    else
    {
        omciLog_error("_owpal_getL2data() failed, ret=%d", ret);
    }

    omciMwLLTrace("oidMeId(%u,%u), brgName=%s, bufLen=%u\n",
      rObjKeyP->oid, rObjKeyP->meId, brgName, ctxP->bufLen);

    return ret;
}

#ifdef ENABLE_ME_8021X_PORT_AUTH
/*****************************************************************************
*  FUNCTION:  mwLL_dot1XPortExtPkgObj_set
*  PURPOSE:   MWLL service function. Apply Dot1X Port Extension Package
*             writable attributes to the associated UNI port.
*  PARAMETERS:
*      iObjInfoP - OMCI object info pointer.
*      ctxP - unused context pointer.
*  RETURNS:
*      BcmRet.
*  NOTES:
*      The Dot1X Port Extension Package ME shares its ME ID with the
*      corresponding PPTP ETH UNI or VEIP instance. MWHL layer is skipped;
*      PAL is invoked directly.
*****************************************************************************/
BcmRet mwLL_dot1XPortExtPkgObj_set(OmciMwObjInfo *iObjInfoP,
  OmciGenUpdateContext *ctxP __attribute__((unused)))
{
    Dot1XPortExtensionPackageObject *objP =
      (Dot1XPortExtensionPackageObject*)iObjInfoP->objP;
    UINT32 meId = MEID(objP);
    UINT16 uniOid = 0;
    OwPalResourceId rcId = {0};
    OwPalUpdateL2dataParams params = {0};
    BcmRet ret = BCMRET_SUCCESS;

    omciMwRetOnInvalidArg(iObjInfoP->objP);

    /*
     * The Dot1X Port Extension Package ME ID is identical to that of the
     * PPTP ETH UNI or VEIP it was auto-created for. Determine which one
     * is present to resolve the correct physical port.
     */
    if (rutMib_isObjectExisted(MDMOID_PPTP_ETHERNET_UNI, meId) == TRUE)
    {
        uniOid = MDMOID_PPTP_ETHERNET_UNI;
    }
    else if (rutMib_isObjectExisted(MDMOID_VIRTUAL_ETHERNET_INTERFACE_POINT,
      meId) == TRUE)
    {
        uniOid = MDMOID_VIRTUAL_ETHERNET_INTERFACE_POINT;
    }
    else
    {
        omciLog_error("No UNI found for dot1XPortExtPkg meId=%u", meId);
        ret = BCMRET_INTERNAL_ERROR;
        goto out1;
    }

    ret = (BcmRet)mibUtil_getUniPhyInfo(uniOid, meId, &(rcId.phyPort));
    gotoOutOnErrMeKey("mibUtil_getUniPhyInfo() failed",
      uniOid, meId, ret, out1);

    params.dot1xPortExtPkg.dot1xEnable = objP->dot1xEnable;
    params.dot1xPortExtPkg.actionRegister =
      (OmciDot1XPortAction)objP->actionRegister;
    params.dot1xPortExtPkg.adminControlledDirs =
      (OmciDot1XCtrlDir)objP->adminControlledDirections;
    params.dot1xPortExtPkg.quietPeriod = (UINT16)objP->quietPeriod;
    params.dot1xPortExtPkg.serverTimeoutPeriod =
      (UINT16)objP->serverTimeoutPeriod;
    params.dot1xPortExtPkg.keyTransmissionEnabled =
      objP->keyTransmissionEnabled;

    ret = _owpal_updateL2data(OWPAL_UPDTL2_DOT1XPORTEXTPKG, &rcId, &params);
    omciLogOnErr("_owpal_updateL2data(DOT1XPORTEXTPKG) failed", ret);

out1:
    omciMwLLTrace("oidMeId(%u,%u), uniOid=%u, ret=%d\n",
      OID(objP), meId, uniOid, ret);

    return ret;
}

/*****************************************************************************
*  FUNCTION:  mwLL_dot1XPortExtPkgObj_get
*  PURPOSE:   MWLL service function. Retrieve Dot1X Port Extension Package
*             read-only status attributes from the associated UNI port and
*             update the ME object in the MIB.
*  PARAMETERS:
*      iObjInfoP - OMCI object info pointer.
*      ctxP - unused context pointer.
*  RETURNS:
*      BcmRet.
*  NOTES:
*      None.
*****************************************************************************/
BcmRet mwLL_dot1XPortExtPkgObj_get(OmciMwObjInfo *iObjInfoP,
  OmciGenGetContext *ctxP __attribute__((unused)))
{
    Dot1XPortExtensionPackageObject *objP =
      (Dot1XPortExtensionPackageObject*)iObjInfoP->objP;
    UINT32 meId = MEID(objP);
    UINT16 uniOid = 0;
    OwPalResourceId rcId = {0};
    OwPalGetL2dataParams getParams = {0};
    BcmRet ret = BCMRET_SUCCESS;

    omciMwRetOnInvalidArg(iObjInfoP->objP);

    /* Resolve the UNI OID — same logic as the set path. */
    if (rutMib_isObjectExisted(MDMOID_PPTP_ETHERNET_UNI, meId) == TRUE)
    {
        uniOid = MDMOID_PPTP_ETHERNET_UNI;
    }
    else if (rutMib_isObjectExisted(MDMOID_VIRTUAL_ETHERNET_INTERFACE_POINT,
      meId) == TRUE)
    {
        uniOid = MDMOID_VIRTUAL_ETHERNET_INTERFACE_POINT;
    }
    else
    {
        omciLog_error("No UNI found for dot1XPortExtPkg meId=%u", meId);
        ret = BCMRET_INTERNAL_ERROR;
        goto out1;
    }

    ret = (BcmRet)mibUtil_getUniPhyInfo(uniOid, meId, &(rcId.phyPort));
    gotoOutOnErrMeKey("mibUtil_getUniPhyInfo() failed",
      uniOid, meId, ret, out1);

    ret = _owpal_getL2data(OWPAL_GETL2_DOT1XPORTEXTPKG, &rcId, &getParams);
    gotoOutOnErrMeKey("_owpal_getL2data(DOT1XPORTEXTPKG) failed",
      uniOid, meId, ret, out1);

    /* Propagate the returned status into the ME object. */
    objP->authenticatorPaeState =
      (UINT32)getParams.dot1xPortExtPkg.authenticatorPaeState;
    objP->backendAuthenticationState =
      (UINT32)getParams.dot1xPortExtPkg.backendAuthState;
    objP->operationalControlledDirections =
      (UINT32)getParams.dot1xPortExtPkg.operationalControlledDirs;
    objP->authenticatorControlledPortStatus =
      (UINT32)getParams.dot1xPortExtPkg.authControlledPortStatus;
    objP->reauthenticationPeriod =
      (UINT32)getParams.dot1xPortExtPkg.reauthenticationPeriod;
    objP->reauthenticationEnabled =
      getParams.dot1xPortExtPkg.reauthenticationEnabled;

out1:
    omciMwLLTrace("oidMeId(%u,%u), uniOid=%u, ret=%d\n",
      OID(objP), meId, uniOid, ret);

    return ret;
}
#endif /* ENABLE_ME_8021X_PORT_AUTH */
