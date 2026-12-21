/***********************************************************************
 *
 *  Copyright (c) 2008 Broadcom
 *  All Rights Reserved
 *
<:label-BRCM:2012:proprietary:omcid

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
*      OMCI RUT utility that configures UNI, bridge, etc.
*
*****************************************************************************/

/* ---- Include Files ----------------------------------------------------- */

#include "owsvc_api.h"
#include "me_handlers.h"
#include "omci_pm_api.h"


/* ---- Private Constants and Types --------------------------------------- */

typedef struct
{
    UINT32 slotId;
    UINT32 adminState;
} OmciEthUniScratchPad;


/* ---- Macro API definitions --------------------------------------------- */

#define syncPmAdminState(oid, initFlag) \
  mibWrapper_traverseObj(oid, NULL, syncSingleAdminState, &initFlag);


/* ---- Private Function Prototypes --------------------------------------- */

static UBOOL8 configSingleEthUniObjAdminState(void *objP, void *ctxP);
static UBOOL8 configSingleVeipUniObjAdminState(void *objP, void *ctxP);
static UBOOL8 syncSingleAdminState(void *obj, void *ctxP);
static UBOOL8 updateSingleMacBpLearning(void *obj, void *ctxP);
static UBOOL8 setSingleMcastCfgInfoByMop(void *objP, void *ctxP);
static UINT32 bridgeTableGet(UINT16 bpcdMeId, UINT8 *bufP);


/* ---- Private Variables ------------------------------------------------- */


/* ---- Functions --------------------------------------------------------- */

/*****************************************************************************
*  FUNCTION:  configSingleEthUniObjAdminState
*  PURPOSE:   Configure admin state on a single ETH UNI.
*  PARAMETERS:
*      objP - pointer to the object.
*      ctxP - pointer to the input data.
*  RETURNS:
*      None.
*  NOTES:
*      None.
*****************************************************************************/
static UBOOL8 configSingleEthUniObjAdminState(void *objP, void *ctxP)
{
    PptpEthernetUniObject *pptpEthUniP = (PptpEthernetUniObject*)objP;
    OmciEthUniScratchPad *padP = (OmciEthUniScratchPad*)ctxP;
    OmciObjKey objKey = {0};
    OmciPptpEthUniUpdateContext ctx = {0};

    /* If slot ID is used as condition. */
    if ((padP->slotId != (UINT32)OMCI_DONT_CARE) &&
      (GetUniMeSlotId(MEID(pptpEthUniP)) != padP->slotId))
    {
        return TRUE;
    }

    setOidMeIdKey(objKey, OID(pptpEthUniP), MEID(pptpEthUniP));
    ctx.adminState = padP->adminState;
    ctx.relatedAdminState =
      rutMib_getRelatedAdminState(OID(pptpEthUniP), MEID(pptpEthUniP));

    (void)mwLL_configPptpEthUniAdminState(&objKey, &ctx);

    return TRUE;
}

/*****************************************************************************
*  FUNCTION:  configSingleVeipUniObjAdminState
*  PURPOSE:   Configure admin state on a single true VEIP.
*  PARAMETERS:
*      objP - pointer to the VirtualEthernetInterfacePointObject.
*      ctxP - pointer to the OmciEthUniScratchPad input data.
*  RETURNS:
*      TRUE: continue the traversal.
*  NOTES:
*      None.
*****************************************************************************/
static UBOOL8 configSingleVeipUniObjAdminState(void *objP, void *ctxP)
{
    VirtualEthernetInterfacePointObject *veipObjP =
      (VirtualEthernetInterfacePointObject*)objP;
    OmciEthUniScratchPad *padP = (OmciEthUniScratchPad*)ctxP;
    OmciObjKey objKey = {0};
    OmciPptpEthUniUpdateContext ctx = {0};

    /* If slot ID is used as condition. */
    if ((padP->slotId != (UINT32)OMCI_DONT_CARE) &&
      (GetUniMeSlotId(MEID(veipObjP)) != padP->slotId))
    {
        return TRUE;
    }

    setOidMeIdKey(objKey, OID(veipObjP), MEID(veipObjP));
    ctx.adminState = padP->adminState;
    ctx.relatedAdminState =
      rutMib_getRelatedAdminState(OID(veipObjP), MEID(veipObjP));

    (void)mwLL_configPptpEthUniAdminState(&objKey, &ctx);

    return TRUE;
}

/*****************************************************************************
*  FUNCTION:  rutGpon_enableAllPptpEthernetUni
*  PURPOSE:   Un-block all PPTH ETH UNI traffic.
*  PARAMETERS:
*      None.
*  RETURNS:
*      None.
*  NOTES:
*      None.
*****************************************************************************/
void rutGpon_configPptpEthUniAdminStateAll(UINT32 adminState)
{
    OmciEthUniScratchPad pad = {0};

    pad.adminState = adminState;
    pad.slotId = (UINT32)OMCI_DONT_CARE;
    mibWrapper_traverseObj(MDMOID_PPTP_ETHERNET_UNI, NULL,
      configSingleEthUniObjAdminState, &pad);
}

/*****************************************************************************
*  FUNCTION:  rutGpon_configPptpEthUniAdminStateBySlotId
*  PURPOSE:   Config PPTP ETH UNI admin state with matching slot id.
*  PARAMETERS:
*      slotId - slot id.
*      adminState - administrative state.
*  RETURNS:
*      None.
*  NOTES:
*      None.
*****************************************************************************/
void rutGpon_configPptpEthUniAdminStateBySlotId(UINT8 slotId, UINT32 adminState)
{
    OmciEthUniScratchPad pad = {0};

    pad.adminState = adminState;
    pad.slotId = slotId;
    mibWrapper_traverseObj(MDMOID_PPTP_ETHERNET_UNI, NULL,
      configSingleEthUniObjAdminState, &pad);
}

/*****************************************************************************
*  FUNCTION:  rutGpon_configVeipUniAdminStateAll
*  PURPOSE:   Configure VEIP UNI admin state on all VEIP instances.
*             Handles the true VEIP scenario.
*             The "PPTP_ETH_UNI as VEIP" scenario is covered by
*             rutGpon_configPptpEthUniAdminStateBySlotId().
*  PARAMETERS:
*      adminState - administrative state.
*  RETURNS:
*      None.
*  NOTES:
*      None.
*****************************************************************************/
void rutGpon_configVeipUniAdminStateAll(UINT32 adminState)
{
    OmciEthUniScratchPad pad = {0};

    pad.adminState = adminState;
    pad.slotId = (UINT32)OMCI_DONT_CARE;
    mibWrapper_traverseObj(MDMOID_VIRTUAL_ETHERNET_INTERFACE_POINT, NULL,
      configSingleVeipUniObjAdminState, &pad);
}

/*****************************************************************************
*  FUNCTION:  rutGpon_configVeipUniAdminStateBySlotId
*  PURPOSE:   Configure VEIP UNI admin state on VEIP instances matching
*             the given slot id. Handles the true VEIP scenario.
*             The "PPTP_ETH_UNI as VEIP" scenario is covered by
*             rutGpon_configPptpEthUniAdminStateBySlotId().
*  PARAMETERS:
*      slotId - slot id.
*      adminState - administrative state.
*  RETURNS:
*      None.
*  NOTES:
*      None.
*****************************************************************************/
void rutGpon_configVeipUniAdminStateBySlotId(UINT8 slotId, UINT32 adminState)
{
    OmciEthUniScratchPad pad = {0};

    pad.adminState = adminState;
    pad.slotId = slotId;
    mibWrapper_traverseObj(MDMOID_VIRTUAL_ETHERNET_INTERFACE_POINT, NULL,
      configSingleVeipUniObjAdminState, &pad);
}

/*****************************************************************************
*  FUNCTION:  syncSingleAdminState
*  PURPOSE:   Configure admin state on a single object.
*  PARAMETERS:
*      objP - pointer to the object.
*      ctxP - pointer to the input data.
*  RETURNS:
*      TRUE: continue the traversing.
*  NOTES:
*      None.
*****************************************************************************/
static UBOOL8 syncSingleAdminState(void *obj, void *ctxP)
{
    UINT8 adminState;
    OmciGenObject *objP = (OmciGenObject*)obj;
    UBOOL8 initFlag = *(UBOOL8*)ctxP;
    CmsRet ret = CMSRET_SUCCESS;

    adminState = rutMib_getRelatedAdminState(objP->_oid, MEID(objP));
    if (initFlag == TRUE)
    {
        ret = pmapi_pm_admin_create(objP->_oid, MEID(objP), adminState);
    }
    else
    {
        ret = pmapi_pm_admin_set(objP->_oid, MEID(objP), adminState);
    }

    if (ret != CMSRET_SUCCESS)
    {
        omciLog_error("pmapi_admin func for oid %d failed", objP->_oid);
    }

    return TRUE;
}

/*****************************************************************************
*  FUNCTION:  rutGpon_syncPmAdminStateAll
*  PURPOSE:   Sync admin state with the PM module for all related objects.
*  PARAMETERS:
*      initFlag - create or set.
*  RETURNS:
*      None.
*  NOTES:
*      None.
*****************************************************************************/
void rutGpon_syncPmAdminStateAll(UBOOL8 initFlag)
{
    if (initFlag == TRUE)
    {
        pmapi_pm_admin_releaseall();
    }

    syncPmAdminState(MDMOID_ANI_G, initFlag);
    syncPmAdminState(MDMOID_PPTP_ETHERNET_UNI, initFlag);
    syncPmAdminState(MDMOID_VIRTUAL_ETHERNET_INTERFACE_POINT, initFlag);
#ifdef DMP_X_ITU_ORG_VOICE_1
    syncPmAdminState(MDMOID_PPTP_POTS_UNI, initFlag);
#endif /* DMP_X_ITU_ORG_VOICE_1 */
}

/*****************************************************************************
*  FUNCTION:  rutGpon_disableUni
*  PURPOSE:   Block UNI traffic associated with given object.
*  PARAMETERS:
*      oid - object id.
*      meId - ME id.
*  RETURNS:
*      None.
*  NOTES:
*      None.
*****************************************************************************/
void rutGpon_disableUni(UINT16 oid, UINT32 meId)
{
    if (oid == MDMOID_PPTP_ETHERNET_UNI)
    {
        OmciObjKey objKey = {0};
        OmciPptpEthUniUpdateContext ctx =
          {.adminState = ME_ADMIN_STATE_LOCKED};

        setOidMeIdKey(objKey, oid, meId);
        (void)mwLL_configPptpEthUniAdminState(&objKey, &ctx);
    }
    else if (oid == MDMOID_VIRTUAL_ETHERNET_INTERFACE_POINT)
    {
        OmciObjKey objKey = {0};
        OmciPptpEthUniUpdateContext ctx =
          {.adminState = ME_ADMIN_STATE_LOCKED};

        setOidMeIdKey(objKey, oid, meId);
        (void)mwLL_configPptpEthUniAdminState(&objKey, &ctx);
    }
#ifdef DMP_X_ITU_ORG_VOICE_1
    else if (oid == MDMOID_PPTP_POTS_UNI)
    {
        OmciObjKey objKey = {0};
        OmciPptpPotsUniUpdateContext ctx =
          {.adminState = ME_ADMIN_STATE_LOCKED};

        setOidMeIdKey(objKey, oid, meId);
        (void)mwLL_configPptpPotsUniAdminState(&objKey, &ctx);
    }
#endif /* DMP_X_ITU_ORG_VOICE_1 */
}

/*****************************************************************************
*  FUNCTION:  rutGpon_enableUni
*  PURPOSE:   Un-block UNI traffic associated with given object.
*  PARAMETERS:
*      oid - object id.
*      meId - ME id.
*  RETURNS:
*      None.
*  NOTES:
*      None.
*****************************************************************************/
void rutGpon_enableUni(UINT16 oid, UINT32 meId)
{
    if (oid == MDMOID_PPTP_ETHERNET_UNI)
    {
        OmciObjKey objKey = {0};
        OmciPptpEthUniUpdateContext ctx =
          {.adminState = ME_ADMIN_STATE_UNLOCKED,
           .relatedAdminState = ME_ADMIN_STATE_UNLOCKED};

        setOidMeIdKey(objKey, oid, meId);
        (void)mwLL_configPptpEthUniAdminState(&objKey, &ctx);
    }
    else if (oid == MDMOID_VIRTUAL_ETHERNET_INTERFACE_POINT)
    {
        OmciObjKey objKey = {0};
        OmciPptpEthUniUpdateContext ctx =
          {.adminState = ME_ADMIN_STATE_UNLOCKED,
           .relatedAdminState = ME_ADMIN_STATE_UNLOCKED};

        setOidMeIdKey(objKey, oid, meId);
        (void)mwLL_configPptpEthUniAdminState(&objKey, &ctx);
    }
#ifdef DMP_X_ITU_ORG_VOICE_1
    else if (oid == MDMOID_PPTP_POTS_UNI)
    {
        OmciObjKey objKey = {0};
        OmciPptpPotsUniUpdateContext ctx =
          {.adminState = ME_ADMIN_STATE_UNLOCKED,
           .relatedAdminState = ME_ADMIN_STATE_UNLOCKED};

        setOidMeIdKey(objKey, oid, meId);
        (void)mwLL_configPptpPotsUniAdminState(&objKey, &ctx);
    }
#endif /* DMP_X_ITU_ORG_VOICE_1 */
}

/*****************************************************************************
*  FUNCTION:  updateSingleMacBpLearning
*  PURPOSE:   Configure learning mode on a single MAC bridge port object.
*  PARAMETERS:
*      objP - pointer to the object.
*      ctxP - pointer to the input data.
*  RETURNS:
*      TRUE: continue the traversing.
*  NOTES:
*      None.
*****************************************************************************/
static UBOOL8 updateSingleMacBpLearning(void *obj, void *ctxP)
{
    MacBridgePortConfigDataObject *bpcdObjP = (MacBridgePortConfigDataObject*)obj;
    MacBridgeServiceProfileObject *mbspObjP = (MacBridgeServiceProfileObject*)ctxP;

    if ((bpcdObjP->bridgeId == MEID(mbspObjP)) && isUniMacBpcd(bpcdObjP->tpType))
    {
        OmciObjKey rObjKey = {0};
        OmciMacBrgUpdateContext ctx = {.reset = FALSE};

        setOidMeIdKey(rObjKey, rutMib_getMacBpTpOid(bpcdObjP->tpType),
          bpcdObjP->tpPointer);

        ctx.mbspObjP = mbspObjP;
        ctx.bpcdObjP = bpcdObjP;

        (void)mwLL_configUniMacLearning(&rObjKey, &ctx);
    }

    return TRUE;
}

/*****************************************************************************
*  FUNCTION:  rutGpon_updateBrgLearningOnBrgPorts
*  PURPOSE:   Configure MAC learning UNI ports inside the bridge.
*  PARAMETERS:
*      mbspObjP - pointer to MAC bridge service profile object.
*  RETURNS:
*      None.
*  NOTES:
*      None.
*****************************************************************************/
void rutGpon_updateBrgLearningOnBrgPorts(MacBridgeServiceProfileObject
  *mbspObjP)
{
    /*
     * Configure MAC learning on the bridge ports. TODO: For better
     * performance, only traversing MAC bridge ports inside an OMCI MAC
     * bridge.
     */
    mibWrapper_traverseObj(MDMOID_MAC_BRIDGE_PORT_CONFIG_DATA, NULL,
      updateSingleMacBpLearning, mbspObjP);
}

/*****************************************************************************
*  FUNCTION:  setSingleMcastCfgInfoByMop
*  PURPOSE:   For the matched object, construct MW context, and
*             trigger mwLL action.
*  PARAMETERS:
*      objP - pointer to the object.
*      ctxP - pointer to the input data.
*  RETURNS:
*      TRUE: continue the traversing.
*  NOTES:
*      None.
*****************************************************************************/
static UBOOL8 setSingleMcastCfgInfoByMop(void *objP, void *ctxP)
{
    MulticastSubscriberConfigInfoObject *msciObjP =
      (MulticastSubscriberConfigInfoObject*)objP;
    MulticastOperationsProfileObject *mopObjP =
      (MulticastOperationsProfileObject*)ctxP;
    MacBridgePortConfigDataObject *mbpcdObjP = NULL;
    MulticastOperationsProfileObject *tmpObjP = NULL;
    OmciObjKey rObjKey = {0};
    OmciMcastCfgUpdateContext ctx = {.reset = FALSE};
    CmsRet ret = CMSRET_SUCCESS;

    /*
     * Condition to trigger mwLL action: mopObjP is linked with
     * msciObjP, which is linked with a UNI-side mbpcdObjP.
     */
    if (((rutMib_getMopFromMsciMeId(MEID(msciObjP), OMCI_MCAST_UNIVID_UNSPEC,
      &tmpObjP) == CMSRET_SUCCESS) &&
      (MEID(tmpObjP) == MEID(mopObjP))) &&
      (rutMib_getObjByOidMeId(MDMOID_MAC_BRIDGE_PORT_CONFIG_DATA,
      MEID(msciObjP), (void**)&mbpcdObjP) == TRUE) &&
      (isUniMacBpcd(mbpcdObjP->tpType)))
    {
        setOidMeIdKey(rObjKey, rutMib_getMacBpTpOid(mbpcdObjP->tpType),
          mbpcdObjP->tpPointer);
        ctx.mopObjP = mopObjP;
        ctx.msciObjP = msciObjP;

        ret = (CmsRet)mwLL_configUniMcastCfg(&rObjKey, &ctx);
        if (ret != CMSRET_SUCCESS)
        {
            omciLog_error("mwLL failed, ret=%d", ret);
        }
    }

    mibWrapper_checkAndFreeObj(mbpcdObjP);
    mibWrapper_checkAndFreeObj(tmpObjP);

    /* Continue traversal so all UNIs sharing this MOP receive updates. */
    return TRUE;
}

/*****************************************************************************
*  FUNCTION:  rutGpon_updateMcastCfgInfoByMop
*  PURPOSE:   When a MOP object is updated, construct MW context, and
*             trigger mwLL action.
*  PARAMETERS:
*      mopObjP - pointer to the MOP object.
*  RETURNS:
*      None.
*  NOTES:
*      None.
*****************************************************************************/
void rutGpon_updateMcastCfgInfoByMop(MulticastOperationsProfileObject *mopObjP)
{
    mibWrapper_traverseObj(MDMOID_MULTICAST_SUBSCRIBER_CONFIG_INFO, NULL,
      setSingleMcastCfgInfoByMop, mopObjP);
}

/*****************************************************************************
*  FUNCTION:  rutGpon_updateMcastCfgInfoByMsci
*  PURPOSE:   When a MSCI object is updated, construct MW context, and
*             trigger mwLL action.
*  PARAMETERS:
*      msciObjP - pointer to the MSCI object.
*  RETURNS:
*      CmsRet.
*  NOTES:
*      None.
*****************************************************************************/
CmsRet rutGpon_updateMcastCfgInfoByMsci(MulticastSubscriberConfigInfoObject
  *msciObjP)
{
    MulticastOperationsProfileObject *mopObjP = NULL;
    MacBridgePortConfigDataObject *mbpcdObjP = NULL;
    OmciObjKey rObjKey = {0};
    OmciMcastCfgUpdateContext ctx = {.reset = FALSE};
    CmsRet ret = CMSRET_SUCCESS;

    /*
     * Condition to trigger mwLL action: mopObjP is linked with
     * msciObjP, which is linked with a UNI-side mbpcdObjP.
     */
    if ((rutMib_getMopFromMsciMeId(MEID(msciObjP), OMCI_MCAST_UNIVID_UNSPEC,
      &mopObjP) == CMSRET_SUCCESS) &&
      (rutMib_getObjByOidMeId(MDMOID_MAC_BRIDGE_PORT_CONFIG_DATA,
      MEID(msciObjP), (void**)&mbpcdObjP) == TRUE) &&
      (isUniMacBpcd(mbpcdObjP->tpType)))
    {
        setOidMeIdKey(rObjKey, rutMib_getMacBpTpOid(mbpcdObjP->tpType),
          mbpcdObjP->tpPointer);
        ctx.mopObjP = mopObjP;
        ctx.msciObjP = msciObjP;

        ret = (CmsRet)mwLL_configUniMcastCfg(&rObjKey, &ctx);
        if (ret != CMSRET_SUCCESS)
        {
            omciLog_error("mwLL failed, ret=%d", ret);
        }
    }

    mibWrapper_checkAndFreeObj(mopObjP);
    mibWrapper_checkAndFreeObj(mbpcdObjP);

    return ret;
}

/*****************************************************************************
*  FUNCTION:  bridgeTableGet
*  PURPOSE:   Callback function to get bridge table entries
*             for a specific port.
*  PARAMETERS:
*      bpcdMeId - MacBridgePortBridgeTableDataObject ME id.
*      bufP - pointer to output buffer.
*  RETURNS:
*      UINT32 - size of data written to buffer (in bytes), 0 if empty.
*  NOTES:
*      A MacBridgePortBridgeTableDataObject is implicitly linked with a
*      MacBridgePortConfigDataObject, they have the same ME id.
*****************************************************************************/
static UINT32 bridgeTableGet(UINT16 bpcdMeId, UINT8 *bufP)
{
    OmciObjKey rObjKey = {0};
    MacBridgeServiceProfileObject *mbspObjP = NULL;
    MacBridgePortConfigDataObject *bpcdObjP = NULL;
    OmciMacBrgGetContext ctx = {0};

    if (bufP == NULL)
    {
        omciLog_error("bufP is NULL");
        return 0;
    }

    /* Get bpcd object. */
    if (rutMib_getObjByOidMeId(MDMOID_MAC_BRIDGE_PORT_CONFIG_DATA,
      bpcdMeId, (void**)&bpcdObjP) != TRUE)
    {
        omciLog_error("Failed to get ME(bpcd,%u)", bpcdMeId);
        goto out1;
    }

    if (rutMib_getObjByOidMeId(MDMOID_MAC_BRIDGE_SERVICE_PROFILE,
      bpcdObjP->bridgeId, (void**)&mbspObjP) != TRUE)
    {
        omciLog_error("Failed to get ME(mbsp,%u)", bpcdObjP->bridgeId);
        goto out1;
    }

    /*
     * While the MAC bridge table can technically be associated with either
     * UNI or ANI ports, practical use casess are UNI ports only.
     */
    if (isUniMacBpcd(bpcdObjP->tpType) != TRUE)
    {
        omciLog_debug("Skip non-UNI ME(bpcd,%u)", MEID(bpcdObjP));
        goto out1;
    }

    setOidMeIdKey(rObjKey, rutMib_getMacBpTpOid(bpcdObjP->tpType),
      bpcdObjP->tpPointer);

    ctx.mbspObjP = mbspObjP;
    ctx.bpcdObjP = bpcdObjP;
    ctx.bufP = bufP;

    (void)mwLL_getUniBridgeTable(&rObjKey, &ctx);

out1:
    mibWrapper_checkAndFreeObj(mbspObjP);
    mibWrapper_checkAndFreeObj(bpcdObjP);

    omciMwHLTrace("bpcdMeId=%d, bufLen=%u\n", bpcdMeId, ctx.bufLen);

    return ctx.bufLen;
}

/*****************************************************************************
*  FUNCTION:  rutGpon_initBridgeTableCb
*  PURPOSE:   Initialize bridge table callback registration.
*  PARAMETERS:
*      None.
*  RETURNS:
*      None.
*  NOTES:
*      This function registers the callback for bridge table Get operations.
*****************************************************************************/
void rutGpon_initBridgeTableCb(void)
{
    rutMib_registerExtGetTblCbFunc(MDMOID_BRIDGE_TABLE,
      (EXT_GETTBL_CBFUNC)bridgeTableGet);
}

#ifdef DMP_X_BROADCOM_COM_GPONRG_OMCI_FULL_1

/*****************************************************************************
*  FUNCTION:  rutGpon_configRgVeip
*  PURPOSE:   Update service entries, and notify the Gateway application.
*             The configuration is applicable only to a VEIP or "PPTP
*             Ethernet UNI as VEIP" interface.
*  PARAMETERS:
*      veipOid - UNI OID.
*      veipMeId - UNI ME ID.
*      isCreate - create (true) or delete (false).
*      type - OMCI L2 data connectivity model type.
*      ctp - pointer to GEM port object.
*  RETURNS:
*      Number of total service flows if success, or -1 on failed cases.
*  NOTES:
*      None.
*****************************************************************************/
SINT32 rutGpon_configRgVeip(UINT32 veipOid, UINT32 veipMeId, UBOOL8 isCreate,
  OmciMapFilterModelType type, const GemPortNetworkCtpObject *gemCtpObjP)
{
    OmciObjKey rObjKey = {0};
    OmciVeipRgUpdateContext ctx = {0};
    CmsRet ret = CMSRET_SUCCESS;

    setOidMeIdKey(rObjKey, veipOid, veipMeId);

    ctx.newSvcFlowNum = 0;
    ctx.gemCtpObjP = (GemPortNetworkCtpObject*)gemCtpObjP;
    ctx.action = (isCreate)? OMCI_ACTION_CREATE : OMCI_ACTION_DELETE;
    if (isCreate == TRUE)
    {
        ctx.relatedAdminState = rutMib_getRelatedAdminState(veipOid, veipMeId);
    }
    else
    {
        ctx.relatedAdminState = ME_ADMIN_STATE_UNLOCKED;
    }

    ctx.servicesInfoP = omciMem_alloc(sizeof(OmciGemServicesInfo_t));
    if (ctx.servicesInfoP == NULL)
    {
        ret = CMSRET_INTERNAL_ERROR;
        omciLog_error("omciMem_alloc() failed");
        goto out1;
    }

    ret = rutMib_getL2ServiceInfoFromMEs((GemPortNetworkCtpObject*)gemCtpObjP,
      veipOid, veipMeId, type, ctx.servicesInfoP, NULL, NULL, FALSE);
    if (ret != CMSRET_SUCCESS)
    {
        omciLog_error("getL2ServiceInfoFromMEs() failed, meId=%u, ret=%d",
          veipMeId, ret);
        goto out1;
    }

    ret = (CmsRet)mwLL_configVeipRgService(&rObjKey, &ctx);
    omciLogMeIdMsgOnErr("mwLL failed", veipMeId, ret);

out1:
    if (ctx.servicesInfoP != NULL)
    {
        omciMem_freeAndNullPtr(ctx.servicesInfoP);
    }

    omciDebugPrint(OMCI_DEBUG_MODULE_RULE,
      "===> rutGpon_configRgVeip, isCreate=%d, newSvcFlowNum=%u, ret=%d\n",
      isCreate, ctx.newSvcFlowNum, ret);

    return ((ret == CMSRET_SUCCESS) ? (SINT32)ctx.newSvcFlowNum : -1);
}

#endif /* DMP_X_BROADCOM_COM_GPONRG_OMCI_FULL_1 */
