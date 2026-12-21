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
*      The OMCI data model parsing module theory of operation:
*
*    - In the ITU-T G.988 OMCI data model, the Ethernet service is represented
*      by a collection of inter-connected ME instances. Those ME instances can
*      be categorized as UNI-side and ANI-side MEs. A GEM and a UNI are
*      correlated when the UNI-side MEs and ANI-side MEs are connected by
*      the same OMCI MAC bridge or 802.1p Mapper, and there is a complete path
*      between the GEM and the UNI in the OMCI data model diagram.
*
*    - In the OMCISDK implementation, the list of UNI-side MEs for a given
*      UNI are defined in OmciUniRelatedMeIdList_t. Similarly, the list of
*      ANI-side MEs are defined in OmciGemRelatedMeIdList_t. A completed
*      GEM-UNI path is referred as "inPath" in this implementation.
*
*    - The OMCI data model parsing module in OMCISDK performs the following
*      functions:
*      * For each UNI ME, build the OmciUniRelatedMeIdList_t. For each GEM
*        port, build the OmciGemRelatedMeIdList_t.
*      * Check whether the UNI ME and GEM port ME are correlated or inpath.
*        If yes, collect the Ethernet service related information from the
*        OMCI MIB, derive the Ethernet connectivity model (such as 1:MP, N:P,
*        etc.), and then call handleModelPath() to configure the device.
*
*    - Some terms used in the OMCI data model parsing module.
*      * checkOid/checkMeId - it refers to the check point on a GEM-UNI path.
*        The check point can be any ME that is on the GEM-UNI path, such as
*        MAC bridge port, MAC bridge, etc. Creating/setting/deleting a
*        checkOid/checkMeId may have impact to the GEM-UNI data path, and
*        may need to be reflected to the device configuration.
*
*****************************************************************************/

/* ---- Include Files ----------------------------------------------------- */

#include "owsvc_api.h"
#include "me_handlers.h"


/* ---- Private Constants and Types --------------------------------------- */

/* The scratch pad for Ethernet service configuration. */
typedef struct
{
    OmciL2SvcCtlData ctrlData;
    GemPortNetworkCtpObject *gemObjP;
    OmciPhyInfo_t *aniPortP;
    OmciAniInfo_t *aniInfoP;
    OmciUniTp_t *uniPortP;
    OmciUniInfo_t *uniInfoP;

    OmciGemRelatedMeIdList_t gemMeIdList;
    OmciUniRelatedMeIdList_t uniMeIdList;
} OmciL2SvcScratchPad;


/* ---- Macro API definitions --------------------------------------------- */

/* Free up memory allocated in aniInfo. */
#define freeAniInfo(_aniInfo) \
do { \
  if (((_aniInfo).omciAniCfg.hasTciFilter == TRUE) && \
    ((_aniInfo).omciAniCfg.vlanTciFilterInfo.pVlanTciTbl != NULL)) \
  { \
      omciMem_free((_aniInfo).omciAniCfg.vlanTciFilterInfo.pVlanTciTbl); \
      (_aniInfo).omciAniCfg.vlanTciFilterInfo.pVlanTciTbl = NULL; \
  } \
} while (0)

/* Free up memory allocated in uniInfo. */
#define freeUniInfo(_uniInfo) \
do { \
  if (((_uniInfo).omciUniCfg.hasExtVlan == TRUE) && \
  ((_uniInfo).omciUniCfg.extVlanCfg.pTagOperTbl != NULL)) \
  { \
      omciMem_free((_uniInfo).omciUniCfg.extVlanCfg.pTagOperTbl); \
      (_uniInfo).omciUniCfg.extVlanCfg.pTagOperTbl = NULL; \
  } \
} while (0)

#define copyVlanIfNames(vlanIfNames, devIfName, vlanIfName) \
do { \
    memset((vlanIfNames), 0x0, sizeof(OmciDmVlanIfNames)); \
 \
    if ((devIfName) != NULL) \
    { \
        omciUtl_strncpy((vlanIfNames)->devInterface, (devIfName), \
          OMCI_IFNAME_LEN); \
    } \
    if ((vlanIfName) != NULL) \
    { \
        omciUtl_strncpy((vlanIfNames)->vlanInterface, (vlanIfName), \
          OMCI_IFNAME_LEN); \
    } \
} while (0)

#define skipVeipUniModelPath(_meId) omciCfg_isDummyVeipMeInst((_meId))


/* ---- Private Function Prototypes --------------------------------------- */

static UBOOL8 skipPptpEthernetUniModelPath(UINT32 meId);
static void checkModelData(void);
static void configEthServiceModelPath(void);
#ifdef OMCI_TR69_DUAL_STACK
static UBOOL8 checkTr069MgmtServerSingleIpHost(void *objP, void *ctxP);
#endif /* OMCI_TR69_DUAL_STACK */


/* ---- Private Variables ------------------------------------------------- */


/* ---- Functions --------------------------------------------------------- */

/*****************************************************************************
*  FUNCTION:  skipPptpEthernetUniModelPath
*  PURPOSE:   Check conditions of skipping the model path handling for the
*             given PPTP Ethernet UNI port.
*  PARAMETERS:
*      meId - PPTP ETH UNI ME id.
*  RETURNS:
*      TRUE to skip, FALSE otherwise.
*  NOTES:
*      Skip the given PPTP Ethernet UNI port model path in following cases:
*      - "uniDataPathMode" is true, and there is no OMCI data model update
*        related to that UNI.
*      - The UNI is in RG_ONT mode.
*****************************************************************************/
static UBOOL8 skipPptpEthernetUniModelPath(UINT32 meId)
{
    UBOOL8 toSkip = FALSE;
    UINT32 portIdx = 0;
    OmciInvEthPortInfo portInfo = {0};

    if (omciCfg_getUniDataPathMode() == TRUE)
    {
        if (mibUtil_getUniEntryNewOmciConfigState(MDMOID_PPTP_ETHERNET_UNI,
          meId) == FALSE)
        {
            toSkip = TRUE;
            omciLog_notice("skip PPTP_ETHERNET_UNI %d"
              "UNI data path mode TRUE", meId);
        }
    }
    else if ((isUniRealPptpEthUni(MDMOID_PPTP_ETHERNET_UNI, meId) == TRUE))
    {
        portIdx = omciInv_getEthPortOamIdxFromOmciMeId(meId);
        if ((omciInv_getEthPortInfo(portIdx, &portInfo) == TRUE) &&
          (portInfo.portType == OMCI_ETH_PORT_TYPE_RG_ONT))
        {
            toSkip = TRUE;
            omciLog_notice("skip PPTP_ETHERNET_UNI %d RG ONT mode", meId);
        }
    }

    return toSkip;
}

/*****************************************************************************
*  FUNCTION:  handleModelPathConfig
*  PURPOSE:   The function that triggers Ethernet flow configuration.
*  PARAMETERS:
*      l2SvcInfoP - pointer to L2 service scratch pad.
*  RETURNS:
*      CmsRet.
*  NOTES:
*      None.
*****************************************************************************/
static CmsRet handleModelPathConfig(OmciL2SvcScratchPad *l2SvcInfoP)
{
    OmciDmVlanIfNames aniVlanIfNames = {0};
    OmciDmVlanIfNames uniVlanIfNames = {0};
    OmciAniInfo_t *aniInfoP = l2SvcInfoP->aniInfoP;
    OmciUniInfo_t *uniInfoP = l2SvcInfoP->uniInfoP;
    OmciAniUniPalInfo palInfo = {0};
    CmsRet ret = CMSRET_SUCCESS;

    ret = mwLL_configRules(&(l2SvcInfoP->ctrlData), l2SvcInfoP->gemObjP,
      l2SvcInfoP->aniPortP, aniInfoP, l2SvcInfoP->uniPortP, uniInfoP);
    if (ret == CMSRET_SUCCESS)
    {
        copyVlanIfNames(&aniVlanIfNames, getAniDevInterface(aniInfoP),
          getAniVlanInterface(aniInfoP));
        copyVlanIfNames(&uniVlanIfNames, getUniDevInterface(uniInfoP),
          getUniVlanInterface(uniInfoP));

        /* Save the GEM/UNI pair info for future reference. */
        omciDm_addGemUniPair((MEID(l2SvcInfoP->gemObjP)), uniInfoP->uniOid,
          uniInfoP->uniMeId, &aniVlanIfNames, &uniVlanIfNames,
          uniInfoP->bridgeOid, uniInfoP->bridgeMeId,
          getGemModelType(aniInfoP));

        palInfo.numOfDsRules = getAniUniNumOfDsRulesNew(aniInfoP);
        palInfo.numOfDefDsRules = getAniUniNumOfDefDsRulesNew(aniInfoP);

        omciLog_debug("gem(%u,%u), uni(%u,%u), "
          "numOfDsRules=%u, numOfDefDsRules=%u",
          OID(l2SvcInfoP->gemObjP), MEID(l2SvcInfoP->gemObjP),
          l2SvcInfoP->ctrlData.uniOid, l2SvcInfoP->ctrlData.uniMeId,
          palInfo.numOfDsRules, palInfo.numOfDefDsRules);

        omciDm_updateGemUniPairPalInfo((MEID(l2SvcInfoP->gemObjP)),
          uniInfoP->uniOid, uniInfoP->uniMeId, &palInfo);

        /*
         * Set the flag to indicate the UNI has updated device
         * configuration.
         */
        omciDm_setUniEntryDeviceConfigedState(l2SvcInfoP->ctrlData.uniOid,
          l2SvcInfoP->ctrlData.uniMeId, TRUE);
    }

    omciDebugPrint(OMCI_DEBUG_MODULE_MODEL,
      "===> handleModelPathConfig(), uni(%u,%u), gem(%u,%u), "
      "modelType=%u, ret=%d\n",
      l2SvcInfoP->ctrlData.uniOid, l2SvcInfoP->ctrlData.uniMeId,
      OID(l2SvcInfoP->gemObjP), MEID(l2SvcInfoP->gemObjP),
      getGemModelType(aniInfoP), ret);

    return ret;
}

/*****************************************************************************
*  FUNCTION:  handleModelPathDelete
*  PURPOSE:   The function that triggers Ethernet flow configuration.
*  PARAMETERS:
*      ctp - pointer to GEM port object.
*      checkOid - check OID.
*      checkMeId - check ME id.
*      uniOid - UNI oid.
*      uniMeId - UNI ME id.
*      type - OMCI L2 data connectivity model type.
*  RETURNS:
*      CmsRet.
*  NOTES:
*      None.
*****************************************************************************/
static CmsRet handleModelPathDelete(GemPortNetworkCtpObject *ctp,
  UINT16 checkOid, UINT32 checkMeId, UINT16 uniOid, UINT32 uniMeId,
  OmciMapFilterModelType type)
{
    OmciDmServiceInfo curServiceInfo = {0};
    UBOOL8 found = FALSE;
    CmsRet ret = CMSRET_SUCCESS;

    /* Make sure the input UNI type is valid and supported. */
    gotoOutOnCondLogErrMsgMeKey((isSupportedUniType(uniOid) != TRUE),
      "Invalid UNI oid", uniOid, uniMeId, out);

    found = mibUtil_getCurServiceInfo(MEID(ctp),
      uniOid, uniMeId, &curServiceInfo);
    if (found == TRUE)
    {
        ret = mwLL_deleteRules(ctp, checkOid, checkMeId, uniOid,
          uniMeId, type, &curServiceInfo);
        if (ret == CMSRET_SUCCESS)
        {
            omciDm_removeGemUniPair(MEID(ctp), uniOid, uniMeId);
            /*
             * Set the flag to indicate the UNI has updated device
             * configuration.
             */
            omciDm_setUniEntryDeviceConfigedState(uniOid, uniMeId, TRUE);
        }
        else
        {
            omciLog_error("rutGpon_deleteRules() failed, GEM meId(%u), "
            "uni(%u,%u)", MEID(ctp), uniOid, uniMeId);
        }
    }
    else
    {
        omciLog_debug("Skipping non-pair GEM meId(%u), uni(%u,%u)",
          MEID(ctp), uniOid, uniMeId);
    }

out:

    return ret;
}

#ifdef OMCI_TR69_DUAL_STACK
/*****************************************************************************
*  FUNCTION:  checkTr069MgmtServerSingleIpHost
*  PURPOSE:   Callback function on a single IP host ME instance.
*  PARAMETERS:
*      objP - pointer to the object.
*      ctxP - pointer to the input data.
*  RETURNS:
*      TRUE on continue, FALSE on stop.
*  NOTES:
*      None.
*****************************************************************************/
static UBOOL8 checkTr069MgmtServerSingleIpHost(void *objP, void *ctxP
  __attribute__((unused)))
{
    rutGpon_checkTr069MgmtServerIpHost(OID((OmciGenObject*)objP),
      MEID((OmciGenObject*)objP));

    return TRUE;
}
#endif /* OMCI_TR69_DUAL_STACK */

/*****************************************************************************
*  FUNCTION:  checkModelData
*  PURPOSE:   In the OMCI data model, the information may be scattered in
*             several different ME instances. This function checks OMCI data
*             model and consolidate the data.
*  PARAMETERS:
*      None.
*  RETURNS:
*      None.
*  NOTES:
*      None.
*****************************************************************************/
static void checkModelData(void)
{
#ifdef OMCI_TR69_DUAL_STACK
    rutGpon_checkTr069MgmtServer();
    mibWrapper_traverseObj(MDMOID_IP_HOST_CONFIG_DATA, NULL,
      checkTr069MgmtServerSingleIpHost, NULL);
#endif /* OMCI_TR69_DUAL_STACK */
}

/*****************************************************************************
*  FUNCTION:  configModelPathSingleUniGem
*  PURPOSE:   Callback function on a single UNI and GEM pair.
*  PARAMETERS:
*      objP - pointer to the object.
*      ctxP - pointer to the input data.
*  RETURNS:
*      TRUE on continue, FALSE on stop.
*  NOTES:
*      None.
*****************************************************************************/
static UBOOL8 configModelPathSingleUniGem(void *objP, void *ctxP)
{
    OmciPhyInfo_t aniPort = {0};
    OmciAniInfo_t aniInfo = {0};
    GemPortNetworkCtpObject *gemObjP = (GemPortNetworkCtpObject*)objP;
    OmciL2SvcScratchPad *l2SvcInfoP = (OmciL2SvcScratchPad*)ctxP;
    OmciL2SvcCtlData *ctrlDataP = &(l2SvcInfoP->ctrlData);
    UBOOL8 inPath = FALSE;
    CmsRet ret = CMSRET_SUCCESS;

    /* To make sure ucast GEM ports are processed before mcast/bcast. */
    if ((ctrlDataP->dir == OMCI_FLOW_UPSTREAM) &&
      (gemObjP->direction == OMCI_FLOW_DOWNSTREAM))
    {
        goto out1;
    }
    if ((ctrlDataP->dir == OMCI_FLOW_DOWNSTREAM) &&
      (gemObjP->direction != OMCI_FLOW_DOWNSTREAM))
    {
        goto out1;
    }

    if (ctrlDataP->action == OMCI_ACTION_DELETE)
    {
        ret = handleModelPathDelete((GemPortNetworkCtpObject*)gemObjP,
          ctrlDataP->checkOid, ctrlDataP->checkMeId, ctrlDataP->uniOid,
          ctrlDataP->uniMeId, OMCI_MF_MODEL_NONE);
        inPath = TRUE;
    }
    else
    {
        /* Build the ANI data. */
        ret = mibUtil_buildEthServiceModelAniInfo(gemObjP, ctrlDataP->uniOid,
          ctrlDataP->uniMeId, &(l2SvcInfoP->gemMeIdList),
          &(l2SvcInfoP->uniMeIdList), &aniPort, &aniInfo);
        if (ret != CMSRET_SUCCESS)
        {
            omciLog_error("mibUtil_buildEthServiceModelAniInfo() failed, "
              "GEM meId(%u), uni(%u,%u)", MEID(gemObjP), ctrlDataP->uniOid,
              ctrlDataP->uniMeId);
            goto out1;
        }

        /* Put aniPort, aniInfo, and gemObjP in the scratch pad. */
        l2SvcInfoP->aniPortP = &aniPort;
        l2SvcInfoP->aniInfoP = &aniInfo;
        l2SvcInfoP->gemObjP = gemObjP;

        /* Update the firstAniLoop flag. */
        l2SvcInfoP->uniInfoP->firstAniLoop = ctrlDataP->isNewUni;

        /* Special handling for multicast GEM. */
        ctrlDataP->isNewUni = (mibUtil_isGemPortMulticast(MEID(gemObjP)) &&
          ctrlDataP->isNewUni) ? FALSE : ctrlDataP->isNewUni;

        /* Call handleModelPathConfig() for device configuration. */
        if (getGemModelType(&aniInfo) != OMCI_MF_MODEL_NONE)
        {
            inPath = TRUE;
            ret = handleModelPathConfig(l2SvcInfoP);
        }

        /* Done, free up memory allocated in aniInfo. */
        freeAniInfo(aniInfo);
    }

    /*
     * If there's FIRST completed path from UNI to ANI then set isNewUni to
     * FALSE to avoid creating filters at UNI side again, since 1 UNI can
     * connect to multiple GEM ports.
     */
    if ((ret == CMSRET_SUCCESS) && (inPath == TRUE) && (ctrlDataP->isNewUni
      == TRUE) && (mibUtil_isGemPortMulticast(MEID(gemObjP)) == FALSE))
    {
        ctrlDataP->isNewUni = FALSE;
    }

out1:
    /* Continue the traversing. */
    return TRUE;
}

/*****************************************************************************
*  FUNCTION:  configModelPathSingleUni
*  PURPOSE:   Callback function on a single UNI.
*  PARAMETERS:
*      objP - pointer to the UNI object.
*      ctxP - pointer to the input data.
*  RETURNS:
*      TRUE on continue, FALSE on stop.
*  NOTES:
*      None.
*****************************************************************************/
static UBOOL8 configModelPathSingleUni(void *objP, void *ctxP)
{
    OmciGenObject *uniObjP = (OmciGenObject*)objP;
    UINT16 uniOid = OID(uniObjP);
    UINT32 uniMeId = MEID(uniObjP);
    OmciL2SvcScratchPad *l2SvcInfoP = (OmciL2SvcScratchPad*)ctxP;
    OmciUniRelatedMeIdList_t *uniMeIdListP = &(l2SvcInfoP->uniMeIdList);
    OmciL2SvcCtlData *ctrlDataP = &(l2SvcInfoP->ctrlData);
    OmciUniTp_t uniPort = {0};
    OmciUniInfo_t uniInfo = {0};
    UBOOL8 found = FALSE;
    CmsRet ret = CMSRET_SUCCESS;

    /* Make sure the input uniOid is valid and supported. */
    gotoOutOnCondLogErrMsgMeKey((isSupportedUniType(uniOid) != TRUE),
      "Invalid UNI oid", uniOid, uniMeId, out1);

    if ((uniOid == MDMOID_PPTP_ETHERNET_UNI) &&
      (skipPptpEthernetUniModelPath(uniMeId) == TRUE))
    {
        /* Skip if there is no new OMCI configuration related to the UNI. */
        omciLog_debug("Skip uni(%u,%u) with no new config",
          uniOid, uniMeId);
        goto out1;
    }
#ifdef OMCIWA_CREATE_DUMMY_VEIPME
    else if ((uniOid == MDMOID_VIRTUAL_ETHERNET_INTERFACE_POINT) &&
      (skipVeipUniModelPath(uniMeId) == TRUE))
    {
        /* Skip if the UNI is a dummy VEIP interface. */
        omciLog_debug("Skip dummy uni(%u,%u)",
          uniOid, uniMeId);
        goto out1;
    }
#endif /* OMCIWA_CREATE_DUMMY_VEIPME */

    found = mibUtil_getUniLinkedMes(uniOid, uniMeId,
      &(uniMeIdListP->mapperMeId), &(uniMeIdListP->bpcdMeId),
      &(uniMeIdListP->mbspMeId), &(uniMeIdListP->extVlanMeId),
      &(uniMeIdListP->vlanMeId));
    if (found != TRUE)
    {
        /* Skip if the UNI is not linked with others in the OMCI MIB. */
        omciLog_debug("uni(%u,%u) not inPath, skip", uniOid, uniMeId);
        goto out1;
    }

    ret = mibUtil_getUniPhyInfo(uniOid, uniMeId, &uniPort);
    gotoOutOnErrMeKey("getUniPhyInfo", uniOid, uniMeId, ret, out1);

    ret = mibUtil_buildEthServiceModelUniInfo(uniOid, uniMeId, &uniInfo);
    gotoOutOnErrMeKey("buildEthServiceModelUniInfo", uniOid, uniMeId,
      ret, out1);

    /*
     * The code below first checks unicast GEM ports then multicast
     * / broadcast GEM port(s). Note the OMCI sequence from the OLT,
     * and the corresponding GEM port order in the OMCI MIB maybe
     * different (ex. multicast/broadcast GEM ports created before
     * unicast GEM ports.
     */
    ctrlDataP->checkOid = ctrlDataP->uniOid = uniOid;
    ctrlDataP->checkMeId = ctrlDataP->uniMeId = uniMeId;
    ctrlDataP->isNewUni = TRUE;
    l2SvcInfoP->uniPortP = &uniPort;
    l2SvcInfoP->uniInfoP = &uniInfo;

    /* First check unicast GEM ports. */
    ctrlDataP->dir = OMCI_FLOW_UPSTREAM;
    mibWrapper_traverseObj(MDMOID_GEM_PORT_NETWORK_CTP, NULL,
      configModelPathSingleUniGem, l2SvcInfoP);

    /* Then check multicast/broadcast GEM ports. */
    ctrlDataP->dir = OMCI_FLOW_DOWNSTREAM;
    mibWrapper_traverseObj(MDMOID_GEM_PORT_NETWORK_CTP, NULL,
      configModelPathSingleUniGem, l2SvcInfoP);

    /* Done, free up memory allocated in uniInfo. */
    freeUniInfo(uniInfo);

out1:
    /* Continue the traversing. */
    return TRUE;
}

/*****************************************************************************
*  FUNCTION:  configEthServiceModelPath
*  PURPOSE:   Configures Ethernet services.
*  PARAMETERS:
*      None.
*  RETURNS:
*      None.
*  NOTES:
*      None.
*****************************************************************************/
static void configEthServiceModelPath(void)
{
    OmciL2SvcScratchPad l2SvcInfo = {0};

    l2SvcInfo.ctrlData.action = OMCI_ACTION_CREATE;

    /* Traverse all UNI types. */
    mibWrapper_traverseObj(MDMOID_PPTP_ETHERNET_UNI, NULL,
      configModelPathSingleUni, &l2SvcInfo);
    mibWrapper_traverseObj(MDMOID_PPTP_MOCA_UNI, NULL,
      configModelPathSingleUni, &l2SvcInfo);
    mibWrapper_traverseObj(MDMOID_IP_HOST_CONFIG_DATA, NULL,
      configModelPathSingleUni, &l2SvcInfo);
    mibWrapper_traverseObj(MDMOID_IPV6_HOST_CONFIG_DATA, NULL,
      configModelPathSingleUni, &l2SvcInfo);
    mibWrapper_traverseObj(MDMOID_VIRTUAL_ETHERNET_INTERFACE_POINT, NULL,
      configModelPathSingleUni, &l2SvcInfo);

    /* Perform post-configuration actions. */
    mwLL_configEthServiceModelPathPostActions();
}

/*****************************************************************************
*  FUNCTION:  rutGpon_checkObjActionInModelPath
*  PURPOSE:   Checks the Ethernet service model when a single ME instance is
*             updated. Also refer to the notes in rutGpon_handleModelPath().
*  PARAMETERS:
*      checkOid - input oid.
*      checkMeId - input ME ID.
*      action - action related to the input oidMeId. The action may have
*        impact to the Ethernet service data model.
*  RETURNS:
*      None.
*  NOTES:
*      - Flow creation/deletion may also occur in rutGpon_handleModelPath().
*      - Flow deletion may also occur when a GEM port is deleted, in
*        rutGpon_deleteRulesByGemObj().
*      - For now, this function only handle the cases when checkOid is a UNI
*        port type, and when the action is Delete. In other words,
*        configModelPathSingleUni() inside this function is called only
*        during the OMCI MIB reset case. When it is necessary, this function
*        can be updated to call configModelPathSingleUni() when any ME
*        instance related to the Ethernet service, such as GEM, GEM IWTP,
*        MAC bridge port, Mapper, VLAN tagging filter, etc. is updated.
*****************************************************************************/
void rutGpon_checkObjActionInModelPath(UINT16 checkOid, UINT32 checkMeId,
  OmciObjectAction action)
{
    OmciL2SvcScratchPad l2SvcInfo = {0};
    OmciGenObject *objP = NULL;

    if ((action == OMCI_ACTION_DELETE) && (isSupportedUniType(checkOid) == TRUE))
    {
        if (mibWrapper_getObjByOidMeId(checkOid, checkMeId, (void**)&objP,
          NULL) == TRUE)
        {
            l2SvcInfo.ctrlData.action = OMCI_ACTION_DELETE;
            configModelPathSingleUni(objP, &l2SvcInfo);
            mibWrapper_checkAndFreeObj(objP);
        }
        else
        {
            omciLog_error("checkOidMeId(%u,%u) does not exist",
              checkOid, checkMeId);
        }
    }
}

/*****************************************************************************
*  FUNCTION:  rutGpon_handleModelPath
*  PURPOSE:   Parses the OMCI MIB and configures services.
*  PARAMETERS:
*      None.
*  RETURNS:
*      CmsRet.
*  NOTES:
*      OMCISDK uses both handleModelPath() and checkObjActionInModelPath().
*      rutGpon_handleModelPath() is invoked when the omcid process is
*      scheduled to parse the entire Ethernet service data model in the OMCI
*      MIB, and configure the device accordingly.
*      rutGpon_checkObjActionInModelPath() is invoked when a particular ME
*      instance related to the Ethernet service data model is updated
*      (create, delete, set).
*****************************************************************************/
void rutGpon_handleModelPath(void)
{
#ifdef OMCI_PROFILING_ENABLE
    /* Debug counters to measure the number of OMCI MIB accesses. */
    UINT32 startCounter, endCounter, deltaCounter;

    startCounter = mibWrapper_debugGetReadAccessCounter();
#endif

    /* Parse miscellaneous MEs that may need additional handling. */
    checkModelData();

    /*
     * Parse Ethernet service related MEs in the OMCI MIB, and configure
     * Ethernet services.
     */
    configEthServiceModelPath();

    /* Parse Voice related MEs in the OMCI MIB, */
#if defined(DMP_X_ITU_ORG_VOICE_1)
    rutGpon_setupOmciVoipObjects();
#endif /* #defined(DMP_X_ITU_ORG_VOICE_1) */

#ifdef OMCI_PROFILING_ENABLE
    /*
     * This is for debugging purpose only. A large number of OMCI ME
     * instance read accesses is not expected, therefore indicates
     * potential areas for performance improvement.
   . */
    endCounter = mibWrapper_debugGetReadAccessCounter();

    omciUint32Delta(startCounter, endCounter, deltaCounter);
    if (deltaCounter >= OMCIMIB_OBJ_READ_ALERT_THR)
    {
        omciLog_error("Potential performance issue: "
          "large number of OMCI MIB object read accesses %u",
          deltaCounter);
    }
    else
    {
        omciLog_debug("Number of OMCI MIB object read accesses %u",
          deltaCounter);
    }
#endif
}
