/***********************************************************************\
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
*      Mapping the OMCI data model into Linux bridge models, network
*      interfaces and VLAN rules.
*      A brief overview of the mapping:
*      - OMCI MAC service bridge, or 802.1p mapper without MAC bridge ->
*        Linux bridge.
*      - ANI-side traffic mapping related MEs (GEM port, VLAN tagging filter,
*        802.1p mapper, priority queue, etc.) -> classification rules on
*        ANI-side network interfaces.
*      - UNI-side classification and VLAN action related MEs (EXT VLAN) ->
*        classification and tagging rules on UNI-side network interfaces.
*      - VLAN rules are configured based on the OMCI layer 2 forwarding model
*        type (x:M, x:P, x:MP, etc.) and UNI type (ETH UNI, VEIP, IP host,
*        etc.)
*
*****************************************************************************/

/* ---- Include Files ----------------------------------------------------- */

#include "omcimwll_util.h"
/* TODO: to remove. */
#include "me_handlers.h"


/* ---- Private Constants and Types --------------------------------------- */


/* ---- Macro API definitions --------------------------------------------- */

#define getDevIfFromVlanIfNames(vlanIfNames) \
  (((vlanIfNames)->devInterface[0] == '\0') ? NULL : (vlanIfNames)->devInterface)
#define getVlanIfFromVlanIfNames(vlanIfNames) \
  (((vlanIfNames)->vlanInterface[0] == '\0') ? NULL : (vlanIfNames)->vlanInterface)
#define getValidVlanIfFromStr(vlanIfName) \
  (((vlanIfName)[0] == '\0') ? NULL : (vlanIfName))

/*
 * Conditions to create UNI classification/tagging rules:
 * - If the UNI, or bridge port at UNI side is created, create rules. Or, if
 *   the checkOid is MDMOID_VLAN_TAGGING_OPERATION_CONFIGURATION_DATA or
 *   MDMOID_EXTENDED_VLAN_TAGGING_OPERATION_CONFIGURATION_DATA, create rules.
 * - Create UNI rules only when the isNewUni flag is set, as multiple GEM
 *   ports can be connected to the same UNI.
 */
#define needToCreateUniTagRules(_isNewUni, _oid, _meId, _isUniBpcd) \
  ((_isNewUni == TRUE) && \
  ((_oid == MDMOID_PPTP_ETHERNET_UNI) || \
  (_oid == MDMOID_PPTP_MOCA_UNI) || \
  (_oid == MDMOID_IP_HOST_CONFIG_DATA) || \
  (_oid == MDMOID_IPV6_HOST_CONFIG_DATA) || \
  (isUniVeip(_oid, _meId) == TRUE) || \
  (_oid == MDMOID_VLAN_TAGGING_OPERATION_CONFIGURATION_DATA) || \
  (_oid == MDMOID_EXTENDED_VLAN_TAGGING_OPERATION_CONFIGURATION_DATA) || \
  ((_oid == MDMOID_MAC_BRIDGE_PORT_CONFIG_DATA) && (_isUniBpcd == TRUE))))

/*
 * Conditions to create ANI filtering rules:
 * - The action is CREATE or EDIT, and the checkOid is Mapper or bridge port.
 */
#define needToCreateAniTagRules(_action, _aniExist, _gemMeId, \
  _uniOid, _uniMeId, _checkOid, _isUniBpcd) \
  ((_action == OMCI_ACTION_CREATE) || ((_action == OMCI_ACTION_EDIT) && \
  (( _aniExist == FALSE) || \
  ((_checkOid == MDMOID_MAPPER_SERVICE_PROFILE) || \
  ((_checkOid == MDMOID_MAC_BRIDGE_PORT_CONFIG_DATA) && \
  (_isUniBpcd == FALSE))))))

/* Conditions that a checkOid/checkMeId is on the UNI side. */
#define isUniCheckOidMeId(_oid, _meId, _isUniBpcd) \
  ((_oid == MDMOID_PPTP_ETHERNET_UNI) || \
   (_oid == MDMOID_PPTP_MOCA_UNI) || \
   (_oid == MDMOID_IP_HOST_CONFIG_DATA) || \
   (_oid == MDMOID_IPV6_HOST_CONFIG_DATA) || \
   (isUniVeip(_oid, _meId) == TRUE) || \
   (_oid == MDMOID_VLAN_TAGGING_OPERATION_CONFIGURATION_DATA) || \
   (_oid == MDMOID_EXTENDED_VLAN_TAGGING_OPERATION_CONFIGURATION_DATA) || \
   ((_oid == MDMOID_MAC_BRIDGE_PORT_CONFIG_DATA) && (_isUniBpcd == TRUE)))

/* Conditions that a checkOid/checkMeId is on the ANI side. */
#define isAniCheckOidMeId(_oid, _isUniBpcd) \
  ((_oid == MDMOID_GEM_PORT_NETWORK_CTP) || \
   (_oid == MDMOID_MAPPER_SERVICE_PROFILE) || \
   (_oid == MDMOID_GEM_INTERWORKING_TP) || \
   ((_oid == MDMOID_MAC_BRIDGE_PORT_CONFIG_DATA) && (_isUniBpcd == FALSE)))

#define isUniIfNewlyCreated(_x) \
  (((_x)->isVlanIfExistNew == TRUE) && ((_x)->isVlanIfExistCurr == FALSE))


/* ---- Private Function Prototypes --------------------------------------- */

static OmciObjNiType getOidMeIdAniUniType(UINT32 oid, UINT32 meId,
  UINT32 uniBpcdMeId);
static void applyUniConfigPostProc(OmciUniTp_t *uniPortP, UBOOL8 firstAniLoop,
  UBOOL8 isNewUniIfCreated, OmciUniInfo_t *uniInfoP,
  OmciL2DataCfgAniUni_t *omciAniUniCfgP, const GemPortNetworkCtpObject *ctp);
static UBOOL8 removeAniToUniPathRulesByGemObj(OmciDmGemUniPairInfo *infoP,
  void *ctxP);
static void flushFlowsAction(OmciObjKey *objKeyP,
  OmciDmUniConfigState *uniConfigStateP);
static void createVlanFlowsTrigger(const OmciAniUniIfPair *infoP);


/* ---- Private Variables ------------------------------------------------- */

/* Virtual interface status callback function. */
static OMCI_VIF_STATUS_CALLBACK omciVifStatusCbFunc = NULL;


/* ---- Functions --------------------------------------------------------- */

/*****************************************************************************
*  FUNCTION:  getOidMeIdAniUniType
*  PURPOSE:   Check the input oidMeId is on the UNI or ANI side.
*  PARAMETERS:
*      oid - object id.
*      meId - OMCI ME id.
*      uniBpcdMeId - UNI-side MAC bridge port ME id.
*  RETURNS:
*      OmciObjNiType.
*  NOTES:
*      None.
*****************************************************************************/
static OmciObjNiType getOidMeIdAniUniType(UINT32 oid, UINT32 meId,
  UINT32 uniBpcdMeId)
{
    OmciObjNiType objType = OMCI_OBJTYPE_NONE;
    /* Check MAC bridge port is on the ANI or UNI side. */
    UBOOL8 isUniBpcd = ((oid == MDMOID_MAC_BRIDGE_PORT_CONFIG_DATA) &&
      (meId == uniBpcdMeId)) ? TRUE : FALSE;

    if (isUniCheckOidMeId(oid, meId, isUniBpcd) == TRUE)
    {
        objType = OMCI_OBJTYPE_UNI;
    }
    else if (isAniCheckOidMeId(oid, isUniBpcd) == TRUE)
    {
        objType = OMCI_OBJTYPE_ANI;
    }
    else
    {
        omciLog_debug("Do nothing for oidMeId(%u,%u)", oid, meId);
    }

    return objType;
}

/*****************************************************************************
*  FUNCTION:  mwLL_registerVifStatusCallback
*  PURPOSE:   Register the virtual interface callback function.
*  PARAMETERS:
*      cbFuncP - pointer to the callback function.
*  RETURNS:
*      None.
*  NOTES:
*      None.
*****************************************************************************/
void mwLL_registerVifStatusCallback(OMCI_VIF_STATUS_CALLBACK cbFuncP)
{
    omciVifStatusCbFunc = cbFuncP;
}

/*****************************************************************************
*  FUNCTION:  applyUniConfigPostProc
*  PURPOSE:   Apply UNI configurations (if applicable and needed) after
*             a new UNI network interface is created, or when this function
*             is invoked first time for the given UNI.
*  PARAMETERS:
*      uniPortP - pointer to the UNI port.
*      firstAniLoop - TRUE if this is the first GEM loop for uniPortP.
*        An UNI may be linked with multiple GEM ports, therefore,
*        applyUniConfigPostProc() may be invoked multiple times for the same
*        uniPortP. For better performance, both firstAniLoop and
*        isNewUniIfCreated are used to reduce the number of function calls
*        inside this function.
*      isNewUniIfCreated - whether the UNI interface is newly created.
*      uniInfoP - pointer to the UNI-side data.
*      aniPortP - pointer to the ANI-side(GEM) port.
*      omciAniUniCfgP - pointer to ANI/UNI shared info.
*      ctp - pointer to GEM port object.
*  RETURNS:
*      None.
*  NOTES:
*      None.
*****************************************************************************/
static void applyUniConfigPostProc(OmciUniTp_t *uniPortP, UBOOL8 firstAniLoop,
  UBOOL8 isNewUniIfCreated, OmciUniInfo_t *uniInfoP,
  OmciL2DataCfgAniUni_t *omciAniUniCfgP __attribute__((unused)),
  const GemPortNetworkCtpObject *ctp __attribute__((unused)))
{
    OwPalResourceId rcId = {0};
    OwPalUpdateL2dataParams pulParams = {0};
    OmciInterfaceStatus ifStatus = {0};
    CmsRet ret = CMSRET_SUCCESS;

    rcId.brgPort.brgId.id = uniInfoP->bridgeMeId;
    snprintf(rcId.brgPort.brgId.name, sizeof(rcId.brgPort.brgId.name),
      "%s", uniInfoP->brgName);
    rcId.brgPort.phyPort.phyType = uniPortP->phyType;
    rcId.brgPort.phyPort.phyId = uniPortP->phyId;

    if (isNewUniIfCreated == TRUE)
    {
        if (isPhyUniVeip(uniPortP->phyType) == TRUE)
        {
            if (omciVifStatusCbFunc != NULL)
            {
                snprintf(ifStatus.ifName, sizeof(ifStatus.ifName), "%s",
                  getUniVlanInterface(uniInfoP));
                ifStatus.isLinkUp = getUniVlanStateNew(uniInfoP);
                ifStatus.isCreated = isNewUniIfCreated;
                omciVifStatusCbFunc(&ifStatus);
            }
        }
        else if (isPhyUniRealDev(uniPortP->phyType) == TRUE)
        {
            /*
             * Configure MAC limit. The reason it is done here is because
             * the MAC limit API may be called only after the virtual
             * interface has been created.
             */
            pulParams.brgPort.depth = getUniMacLimitCfg(uniInfoP);
            ret = (CmsRet)_owpal_updateL2data(OWPAL_UPDTL2_UNILEARNDEPTH,
              &rcId, &pulParams);
            if (ret != CMSRET_SUCCESS)
            {
                omciLog_error("_owpal_updateL2data(UNILEARNDEPTH) failed, "
                  "uniPort(%d,%u), ret=%d",
                  uniPortP->phyType, uniPortP->phyId, ret);
            }
        }
    }

    /* Configure IGMP rate limit. */
    if ((isNewUniIfCreated == TRUE) || (firstAniLoop == TRUE))
    {
        if ((isPhyUniVeip(uniPortP->phyType) == TRUE) ||
          (isPhyUniRealDev(uniPortP->phyType) == TRUE))
        {
            pulParams.igmpRateLimit = getUniIgmpRateLimitCfg(uniInfoP);
            ret = (CmsRet)_owpal_updateL2data(OWPAL_UPDTL2_UNIIGMPRL,
              &rcId, &pulParams);
            if (ret != CMSRET_SUCCESS)
            {
                omciLog_error("_owpal_updateL2data(UNIIGMPRL) failed, "
                  "uniPort(%d,%u), ret=%d",
                  uniPortP->phyType, uniPortP->phyId, ret);
            }
        }
    }

    /*
     * Invoke updateIpHostObjByInterface()/updateIpv6HostObjByInterface()
     * regardless of the isNewUniIfCreated flag. The reason is that those
     * two functions handle the ipOptions attribute update, which could
     * be changed after the interface for the IP host has been created.
     */
    if (isPhyUniIpHost(uniPortP->phyType) == TRUE)
    {
        if (uniInfoP->uniOid == MDMOID_IP_HOST_CONFIG_DATA)
        {
            ret = rutGpon_updateIpHostObjByInterface(uniInfoP->uniMeId,
              getUniVlanInterface(uniInfoP));
            if (ret != CMSRET_SUCCESS)
            {
                omciLog_error("updateIpHostObjByInterface() failed, "
                  "uniPort(%d,%u), ret=%d",
                  uniPortP->phyType, uniPortP->phyId, ret);
            }
        }
#ifdef SUPPORT_IPV6
        else if (uniInfoP->uniOid == MDMOID_IPV6_HOST_CONFIG_DATA)
        {
            ret = rutGpon_updateIpv6HostObjByInterface(uniInfoP->uniMeId,
              getUniVlanInterface(uniInfoP));
            if (ret != CMSRET_SUCCESS)
            {
                omciLog_error("updateIpv6HostObjByInterface() failed, "
                  "uniPort(%d,%u), ret=%d",
                  uniPortP->phyType, uniPortP->phyId, ret);
            }
        }
#endif /* SUPPORT_IPV6 */
    }

#ifdef DMP_X_BROADCOM_COM_GPONRG_OMCI_FULL_1
    /* Notify Gateway application. */
    if (isPhyUniVeip(uniPortP->phyType) == TRUE)
    {
        (void)rutGpon_configRgVeip(uniInfoP->uniOid, uniInfoP->uniMeId, TRUE,
          omciAniUniCfgP->modelType, ctp);
    }
#endif /* DMP_X_BROADCOM_COM_GPONRG_OMCI_FULL_1 */

    omciMwLLTrace("UNI oidMeId(%u,%u), uniPort(%d,%u), "
      "brgName=%s, firstAniLoop=%d, isNewUniIfCreated=%d, ret=%d\n",
      uniInfoP->uniOid, uniInfoP->uniMeId, uniPortP->phyType, uniPortP->phyId,
      uniInfoP->brgName, firstAniLoop, isNewUniIfCreated, ret);
}

/*****************************************************************************
*  FUNCTION:  saveVlanFlowstoCreate
*  PURPOSE:   Save the rx/tx interface pair that has flows to create.
*  PARAMETERS:
*      rxIface - rx VLAN interface.
*      txIface - tx VLAN interface.
*  RETURNS:
*      None.
*  NOTES:
*      None.
*****************************************************************************/
static void saveVlanFlowstoCreate(char *rxIface, char *txIface)
{
    omciDm_addVlanFlowIfPair(rxIface, txIface);
}

/*****************************************************************************
*  FUNCTION:  mwLL_configRules
*  PURPOSE:   Create or edit VLAN rules.
*  PARAMETERS:
*      ctrlDataP - pointer to L2 service control data.
*      gemObjP - pointer to GEM port object.
*      aniPortP - pointer to the ANI-side(GEM) port.
*      aniInfoP - pointer to the ANI-side(GEM) data.
*      uniPortP - pointer to the UNI port.
*      uniInfoP - pointer to the UNI-side data.
*  RETURNS:
*      CmsRet.
*  NOTES:
*      1) SFU configuration: the 1:M mapping model requires special handling.
*      For simplicity, use 1:P mapping model for comparison, the differences
*      in the data model and handling are:
*      - At OMCI level: 1:M uses Mapper (no bridging functions). 1:P uses
*        MAC bridge, which may also be used to configure MAC limit and
*        aging when the MAC bridge ME instance is created.
*      - At Linux level: An OMCI Mapper in the 1:M model is 1:1 mapped to
*        a Linux bridge. An OMCI bridge in the 1:P model is 1:1 mapped to
*        a Linux bridge.
*      - Handling: For 1:P model, the Linux bridge is created when the
*        corresponding OMCI bridge is created. For 1:M model, the Linux
*        bridge is created below. The reasons are: 1) OMCI MAC bridge may
*        also configure MAC limit and aging, therefore the Linux bridge
*        needs to be created immediately when the OMCI bridge is created.
*        OMCI Mapper is just a connector. 2) if a Linux bridge is created
*        immediately when an OMCI Mapper is created, such Linux bridge may
*        have to be removed later if the final OMCI model is x:MP or N:M,
*        not 1:M.
*
*      2) HGU configuration: Linux bridge is not used in the VEIP case.
*      Therefore, need to remove the Linux bridge created earlier when the
*      corresponding OMCI bridge was created.
*****************************************************************************/
CmsRet mwLL_configRules(OmciL2SvcCtlData *ctrlDataP,
  GemPortNetworkCtpObject *gemObjP, OmciPhyInfo_t *aniPortP,
  OmciAniInfo_t *aniInfoP, OmciUniTp_t *uniPortP, OmciUniInfo_t *uniInfoP)
{
    OmciMapFilterModelType type = getGemModelType(aniInfoP);
    char *aniVlanIfName = getAniVlanInterface(aniInfoP);
    char *uniVlanIfName = getUniVlanInterface(uniInfoP);
    UBOOL8 isNewUniIfCreated = FALSE;
    UBOOL8 isUniBpcd = FALSE;
    CmsRet ret = CMSRET_SUCCESS;

    if ((isIfNameValid(aniVlanIfName) != TRUE) ||
      (isIfNameValid(uniVlanIfName) != TRUE))
    {
        ret = CMSRET_INTERNAL_ERROR;
        omciLog_error("Invalid DEV or VLAN interface name");
        goto out;
    }

    /* If checkOid is mbpcd, check whether it is on ANI-side or UNI-side. */
    isUniBpcd = ((ctrlDataP->checkOid == MDMOID_MAC_BRIDGE_PORT_CONFIG_DATA) &&
      (ctrlDataP->checkMeId == uniInfoP->bpcdMeId)) ? TRUE : FALSE;

    /*
     * Create ANI tag rules before UNI tag rules, as the VEIP interface
     * uses ANI interface as its devInterface.
     * For EDIT case, create ANI tag rules when Mapper or MBPCD (linked
     * with VTF) is updated.
     */
    if (needToCreateAniTagRules(ctrlDataP->action,
      isDefaultAniRulesCreated(aniInfoP), MEID(gemObjP), ctrlDataP->uniOid,
      ctrlDataP->uniMeId, ctrlDataP->checkOid, isUniBpcd) == TRUE)
    {
        if ((type == OMCI_MF_MODEL_1_MAP) && (isUniVeipUni(uniInfoP) == FALSE))
        {
            /*
             * Special handling: create Linux bridge here only in 1:M mode
             * and when UNI is NOT VEIP. Refer to the notes at the beginning
             * of this function.
             */
            ret = mwLL_addBridgeInterface(uniInfoP->brgName);
            gotoOutOnErrLogErrNameValRc("addBridgeInterface() failed",
              "gemPortId", getGemPortId(aniInfoP), ret, out);
        }
        else if (isUniVeipUni(uniInfoP) == TRUE)
        {
            /*
             * Special handling: delete bridge interface in VEIP case.
             * Refer to the notes at the beginning of this function.
             */
            ret = mwLL_deleteBridgeInterface(uniInfoP->brgName);
            gotoOutOnErrLogErrNameValRc("deleteBridgeInterface() failed",
              "gemPortId", getGemPortId(aniInfoP), ret, out);
        }

        /* Create ANI tag rules. */
        {
            OwPalUpdateFlowParams pufParams = {0};

            pufParams.action = OWPAL_FLOWACTION_CREATE;
            pufParams.flowData.aniPortP = aniPortP;
            pufParams.flowData.aniInfoP = aniInfoP;
            pufParams.flowData.uniPortP = uniPortP;
            pufParams.flowData.uniInfoP = uniInfoP;
            ret = (CmsRet)_owpal_updateFlow(OWPAL_UPDTFLOW_ANIRULE, NULL, &pufParams);
            gotoOutOnErrLogErrNameValRc("_owpal_updateFlow(ANIRULE) failed",
              "gemPortId", getGemPortId(aniInfoP), ret, out);
        }

        /* Save the state that downstream GEM rules are created . */
        omciDm_setGemDsRuleConfigedState(getGemMeId(aniInfoP), TRUE);

        /* Save the state that default ANI tag rules are newly created . */
        if ((isDefaultAniRulesCreated(aniInfoP) == FALSE) &&
          (isDefaultAniRulesNewlyCreated(aniInfoP) == TRUE))
        {
            char *aniDevIfName = getAniDevInterface(aniInfoP);
            omciDm_addGemDevInterface(getGemMeId(aniInfoP), aniDevIfName);
        }

        /*
         * If the interface is for multicast traffic, update mcast config info.
         * Note in the ONU/RG (HGU) case, network interfaces can be pre-created.
         * Therefore the update is done here regardless whether the interface
         * is newly created or not.
         */
        if (isGemMcast(aniPortP) == TRUE)
        {
            OwSalUpdateMcastParams salParams = {0};
            char *mcastIfNameP = getUsMcastCtlIfName(aniInfoP, uniInfoP);

            salParams.mcastIfNamesP = mcastIfNameP;
            (void)_owsal_updateMcast(OWSAL_UPDTMCAST_MCASTINTF, NULL,
              &salParams);

            omciDm_setMcastCtrlUpdateFlag(TRUE);
        }
    }

    /* Create UNI tag rules. */
    if ((mwLL_isInterfaceExisted(uniVlanIfName) == FALSE) ||
      (needToCreateUniTagRules(ctrlDataP->isNewUni, ctrlDataP->checkOid,
      ctrlDataP->checkMeId, isUniBpcd) == TRUE))
    {
        OwPalUpdateFlowParams pufParams = {0};

        pufParams.action = OWPAL_FLOWACTION_CREATE;
        pufParams.flowData.uniPortP = uniPortP;
        pufParams.flowData.uniInfoP = uniInfoP;
        ret = (CmsRet)_owpal_updateFlow(OWPAL_UPDTFLOW_UNIRULE, NULL, &pufParams);
        gotoOutOnErrMeKey("_owpal_updateFlow(UNIRULE)", ctrlDataP->uniOid,
          ctrlDataP->uniMeId, ret, out);

        if (isPhyUniRealDev(uniPortP->phyType) == TRUE)
        {
            OwSalUpdateParams salParams = { .rcOwner.omciTaken = TRUE };

            (void)_owsal_updateGen(OWSAL_UPDT_UNIOMCICTL,
              (OwSalResourceId*)uniPortP, &salParams);
        }

        isNewUniIfCreated = isUniIfNewlyCreated(uniInfoP);
    }

    /*
     * To improve performance, OMCID calls saveVlanFlowstoCreate() here,
     * then invokes createVlanFlowsTrigger() at the end. Also note
     * the isNewUniIfCreated flag should not be used as the condition
     * to invoke saveVlanFlowstoCreate(). When there are updates on
     * an existing interface, both saveVlanFlowstoCreate() and
     * createVlanFlowsTrigger() need to be invoked.
     */
    if (isPhyUniRealDev(uniPortP->phyType) == TRUE)
    {
        saveVlanFlowstoCreate(aniVlanIfName, uniVlanIfName);
    }

    /* Configure UNI-side multicast rules, skipping IP host. */
    if (isPhyUniIpHost(uniPortP->phyType) != TRUE)
    {
        OwPalUpdateFlowParams pufParams = {0};

        pufParams.action = OWPAL_FLOWACTION_CREATE;
        pufParams.flowData.aniPortP = aniPortP;
        pufParams.flowData.uniPortP = uniPortP;
        pufParams.flowData.uniInfoP = uniInfoP;
        (void)_owpal_updateFlow(OWPAL_UPDTFLOW_UNIDSMCASTRULE,
          NULL, &pufParams);
    }

    applyUniConfigPostProc(uniPortP, ctrlDataP->isNewUni, isNewUniIfCreated,
      uniInfoP, &(aniInfoP->omciAniUniCfg), gemObjP);

    ret = CMSRET_SUCCESS;

out:
    omciMwLLTrace("aniMeId=%d, isNewUni=%d, checkOid=%d, "
      "checkMeId=%d, uniOid=%d, uniMeId=%d, type=%d, "
      "isNewUniIfCreated=%d, ret=%d\n",
      MEID(gemObjP), ctrlDataP->isNewUni, ctrlDataP->checkOid,
      ctrlDataP->checkMeId, ctrlDataP->uniOid, ctrlDataP->uniMeId,
      type, isNewUniIfCreated, ret);

    return ret;
}

/*****************************************************************************
*  FUNCTION:  mwLL_deleteRules
*  PURPOSE:   Delete network interfaces and rules.
*  PARAMETERS:
*      ctp - pointer to GEM object.
*      checkOid - check OID.
*      checkMeId - check ME id.
*      uniOid - UNI OID.
*      uniMeId - UNI ME id.
*      type - OMCI layer 2 forwarding model type.
*      curServiceInfoP - pointer to the current service info.
*  RETURNS:
*      CmsRet.
*  NOTES:
*      The OMCI ANI-UNI path in the OMCI MIB could have been broken when
*      this function is called, therefore, this function should use the
*      data model info saved in OmciDmGemUniPairInfo, not the raw OMCI MIB.
*****************************************************************************/
CmsRet mwLL_deleteRules(const GemPortNetworkCtpObject *ctp,
  UINT32 checkOid, UINT32 checkMeId, UINT32 uniOid, UINT32 uniMeId,
  OmciMapFilterModelType type, OmciDmServiceInfo *curServiceInfoP)
{
    char *uniDevIfName = NULL;
    char *uniVlanIfName = NULL;
    OmciPhyInfo_t uniPort = {0};
    OmciPhyInfo_t aniPort = {0};
    OmciObjNiType checkOidType = OMCI_OBJTYPE_NONE;
    OwPalUpdateFlowParams pufParams = {0};
    CmsRet ret = CMSRET_SUCCESS;

    if ((curServiceInfoP == NULL) ||(ctp == NULL))
    {
        ret = CMSRET_INVALID_ARGUMENTS;
        omciLog_error("Invalid input");
        return ret;
    }

    uniDevIfName = getDmSvcUniDevInterface(curServiceInfoP);
    uniVlanIfName = getDmSvcUniVlanInterface(curServiceInfoP);
    if ((isIfNameValid(uniDevIfName) != TRUE) ||
      (isIfNameValid(uniVlanIfName) != TRUE))
    {
        ret = CMSRET_INTERNAL_ERROR;
        omciLog_error("Invalid DEV or VLAN interface name");
        goto out;
    }

    ret = mibUtil_getUniPhyInfo(uniOid, uniMeId, &uniPort);
    gotoOutOnErrMeKey("mibUtil_getUniPhyInfo", uniOid, uniMeId, ret, out);

    ret = omciDm_getGemPhyInfo(MEID(ctp), &aniPort);
    if (ret != CMSRET_SUCCESS)
    {
        /*
         * This should not occur, but in case it does, just construct
         * aniPort from curServiceInfoP.
         */
        omciLog_error("omciDm_getGemPhyInfo() failed, gemMeId=%u", MEID(ctp));
        aniPort.phyType = OMCI_PHY_GPON;
        aniPort.phyId = curServiceInfoP->gemDrvIdx;
    }

    checkOidType = getOidMeIdAniUniType(checkOid, checkMeId,
      curServiceInfoP->bpcdMeId);
    if (checkOidType == OMCI_OBJTYPE_UNI)
    {
        /* Delete UNI tag rules. */
        if (isPhyUniRealDev(uniPort.phyType) == TRUE)
        {
            OwSalUpdateParams salParams = { .rcOwner.omciTaken = FALSE };

            pufParams.action = OWPAL_FLOWACTION_DELETE;
            pufParams.flowData.uniPortP = &uniPort;
            pufParams.flowData.uniIfNames = &(curServiceInfoP->uniVlanIfNames);
            ret = (CmsRet)_owpal_updateFlow(OWPAL_UPDTFLOW_UNIRULE,
              NULL, &pufParams);
            omciLogOnErr("_owpal_updateFlow(UNIRULE) failed", ret);

            (void)_owsal_updateGen(OWSAL_UPDT_UNIOMCICTL,
              (OwSalResourceId*)&uniPort, &salParams);

            omciDm_setMcastCtrlUpdateFlag(TRUE);
        }
        else if (isPhyUniIpHost(uniPort.phyType) == TRUE)
        {
            pufParams.action = OWPAL_FLOWACTION_DELETE;
            pufParams.flowData.uniPortP = &uniPort;
            pufParams.flowData.uniIfNames = &(curServiceInfoP->uniVlanIfNames);
            ret = (CmsRet)_owpal_updateFlow(OWPAL_UPDTFLOW_UNIRULE,
              NULL, &pufParams);
            omciLogOnErr("_owpal_updateFlow(UNIRULE) failed", ret);

            omciDm_setMcastCtrlUpdateFlag(TRUE);

            rutGpon_configTcpUdpTosRulesByIpHost(uniMeId, FALSE);
        }
        else if (isPhyUniVeip(uniPort.phyType) == TRUE)
        {
#ifdef DMP_X_BROADCOM_COM_GPONRG_OMCI_FULL_1
            /* Tear down the interface if # of service flows is 0. */
            if (rutGpon_configRgVeip(uniOid, uniMeId, FALSE, type, ctp) == 0)
            {
                pufParams.action = OWPAL_FLOWACTION_DELETE;
                pufParams.flowData.uniPortP = &uniPort;
                pufParams.flowData.uniIfNames = &(curServiceInfoP->uniVlanIfNames);
                ret = (CmsRet)_owpal_updateFlow(OWPAL_UPDTFLOW_UNIRULE,
                  NULL, &pufParams);
                omciLogOnErr("_owpal_updateFlow(UNIRULE) failed", ret);

                omciDm_setMcastCtrlUpdateFlag(TRUE);
            }
#endif /* DMP_X_BROADCOM_COM_GPONRG_OMCI_FULL_1 */
        }
    }
    else if (checkOidType == OMCI_OBJTYPE_ANI)
    {
        /* Delete ANI tag rules. */
#ifdef DMP_X_BROADCOM_COM_GPONRG_OMCI_FULL_1
        if (isUniVeip(uniOid, uniMeId) == TRUE)
        {
            if (rutGpon_configRgVeip(uniOid, uniMeId, FALSE, type, ctp) == 0)
            {
                pufParams.action = OWPAL_FLOWACTION_DELETE;
                pufParams.flowData.uniPortP = &uniPort;
                pufParams.flowData.uniIfNames = &(curServiceInfoP->uniVlanIfNames);
                ret = (CmsRet)_owpal_updateFlow(OWPAL_UPDTFLOW_UNIRULE,
                  NULL, &pufParams);
                omciLogOnErr("_owpal_updateFlow(UNIRULE) failed", ret);

                omciDm_setMcastCtrlUpdateFlag(TRUE);

                pufParams.action = OWPAL_FLOWACTION_DELETE;
                pufParams.flowData.aniPortP = &aniPort;
                pufParams.flowData.aniIfNames = &(curServiceInfoP->aniVlanIfNames);
                ret = (CmsRet)_owpal_updateFlow(OWPAL_UPDTFLOW_ANIRULE,
                  NULL, &pufParams);
            }
        }
        else
#endif /* DMP_X_BROADCOM_COM_GPONRG_OMCI_FULL_1 */
        {
            pufParams.action = OWPAL_FLOWACTION_DELETE;
            pufParams.flowData.aniPortP = &aniPort;
            pufParams.flowData.aniIfNames = &(curServiceInfoP->aniVlanIfNames);
            ret = (CmsRet)_owpal_updateFlow(OWPAL_UPDTFLOW_ANIRULE,
              NULL, &pufParams);
        }
    }

out:
    omciMwLLTrace("aniMeId=%d, checkOid=%d, checkMeId=%d, "
      "uniOid=%d, uniMeId=%d, type=%d, ret=%d\n",
      MEID(ctp), checkOid, checkMeId, uniOid, uniMeId, type, ret);

    return ret;
}

#ifdef DMP_X_BROADCOM_COM_GPONRG_OMCI_FULL_1
/*****************************************************************************
*  FUNCTION:  removeVeipRules
*  PURPOSE:   Clean up VEIP rules related to a GEM/UNI pair.
*  PARAMETERS:
*      infoP - pointer to the GEM/UNI pair data.
*  RETURNS:
*      None.
*  NOTES:
*      None.
*****************************************************************************/
void removeVeipRules(OmciDmGemUniPairInfo *infoP)
{
    GemPortNetworkCtpObject *gemCtpObjP = NULL;
    UBOOL8 found = FALSE;

    if (isUniVeip(infoP->uniOid, infoP->uniMeId) == TRUE)
    {
        found = rutMib_getObjByOidMeId(MDMOID_GEM_PORT_NETWORK_CTP,
          infoP->gemMeId, (void**)&gemCtpObjP);
        if (found != TRUE)
        {
            omciLog_error("Could not get gemMeId %d",
              infoP->gemMeId);
            return;
        }

        (void)rutGpon_configRgVeip(infoP->uniOid, infoP->uniMeId, FALSE,
          infoP->modelType, gemCtpObjP);
        mibWrapper_checkAndFreeObj(gemCtpObjP);
    }
}
#endif /* DMP_X_BROADCOM_COM_GPONRG_OMCI_FULL_1 */

/*****************************************************************************
*  FUNCTION:  removeAniToUniPathRules
*  PURPOSE:   Clean up rules related to a GEM/UNI pair.
*  PARAMETERS:
*      infoP - pointer to the GEM/UNI pair data.
*  RETURNS:
*      None.
*  NOTES:
*      None.
*****************************************************************************/
static void removeAniToUniPathRules(OmciDmGemUniPairInfo *infoP)
{
    GemPortNetworkCtpObject *gemCtpObjP = NULL;
    UBOOL8 found = FALSE;
    CmsRet ret = CMSRET_OBJECT_NOT_FOUND;

    found = rutMib_getObjByOidMeId(MDMOID_GEM_PORT_NETWORK_CTP,
      infoP->gemMeId, (void**)&gemCtpObjP);
    if (found != TRUE)
    {
        omciLog_error("Could not get gemMeId %d",
          infoP->gemMeId);
        return;
    }

    ret = mwLL_deleteRules(gemCtpObjP, infoP->uniOid, infoP->uniMeId,
      infoP->uniOid, infoP->uniMeId, infoP->modelType, infoP);
    if (ret != CMSRET_SUCCESS)
    {
        omciLog_error("mwLL_deleteRules() failed, UNI oidMeId(%u,%u)",
          infoP->uniOid, infoP->uniMeId);
    }
    mibWrapper_checkAndFreeObj(gemCtpObjP);
}

/*****************************************************************************
*  FUNCTION:  removeAniToUniPathRulesByGemObj
*  PURPOSE:   Clean up rules related to a GEM/UNI pair.
*  PARAMETERS:
*      infoP - pointer to the GEM/UNI pair data.
*      ctxP - pointer to the input data (GemPortNetworkCtpObject).
*  RETURNS:
*      TRUE - keepgoing.
*  NOTES:
*      None.
*****************************************************************************/
static UBOOL8 removeAniToUniPathRulesByGemObj(OmciDmGemUniPairInfo *infoP,
  void *ctxP)
{
    GemPortNetworkCtpObject *gemCtpObjP = (GemPortNetworkCtpObject*)ctxP;
    CmsRet ret = CMSRET_OBJECT_NOT_FOUND;

    ret = mwLL_deleteRules(gemCtpObjP, infoP->uniOid, infoP->uniMeId,
      infoP->uniOid, infoP->uniMeId, infoP->modelType, infoP);
    if (ret != CMSRET_SUCCESS)
    {
        omciLog_error("mwLL_deleteRules() failed, UNI oidMeId(%u,%u)",
          infoP->uniOid, infoP->uniMeId);
    }

    return TRUE;
}

/*****************************************************************************
*  FUNCTION:  mwLL_deleteRulesByGemObj
*  PURPOSE:   Clean up rules related to a given GEM.
*  PARAMETERS:
*      gemCtpObjP - pointer to the GEM port object.
*  RETURNS:
*      TRUE GEM port found in the DM GEM/UNI list, FALSE otherwise.
*  NOTES:
*      None.
*****************************************************************************/
UBOOL8 mwLL_deleteRulesByGemObj(const GemPortNetworkCtpObject *gemCtpObjP)
{
    UINT32 count;
    UINT32 gemIdx = 0;
    OmciPhyInfo_t aniPort = {0};

    count = omciDm_travCompActGemUniLListByGem(MEID(gemCtpObjP),
      removeAniToUniPathRulesByGemObj, NULL, (void*)gemCtpObjP);
    if (count == 0)
    {
        omciLog_debug("omciDm_travCompActGemUniLListByGem() no match "
          "for GEM meId=%d", MEID(gemCtpObjP));
    }

    /*
     * Purge all VLAN rules (from any VLAN interfaces) associated with the
     * given GEM.
     */
    if (mibUtil_getGemIndexFromGemPort(MEID(gemCtpObjP), &gemIdx) ==
      CMSRET_SUCCESS)
    {
        OwPalUpdateFlowParams pufParams = {0};

        /* Remove gem port out of default gpon interface. */
        mwLL_removeGemFromDefaultGponIf(gemIdx);

        aniPort.phyType = OMCI_PHY_GPON;
        aniPort.phyId = gemIdx;

        pufParams.action = OWPAL_FLOWACTION_DELBYGEM;
        pufParams.flowData.aniPortP = &aniPort;
        (void)_owpal_updateFlow(OWPAL_UPDTFLOW_ANIRULE, NULL, &pufParams);
    }

    return ((count == 0) ? FALSE : TRUE);
}

/*****************************************************************************
*  FUNCTION:  mwLL_deleteAllRules
*  PURPOSE:   Clean up all existing rules and network interfaces.
*  PARAMETERS:
*      None.
*  RETURNS:
*      None.
*  NOTES:
*      This function is used by OMCI MIB reset.
*****************************************************************************/
void mwLL_deleteAllRules(void)
{
    OwPalUpdateFlowParams pufParams = {0};

    pufParams.action = OWPAL_FLOWACTION_DELALL;
    (void)_owpal_updateFlow(OWPAL_UPDTFLOW_ACTION, NULL, &pufParams);

#ifdef DMP_X_BROADCOM_COM_GPONRG_OMCI_FULL_1
    // this function has to be called before deleting veip0
    // since all veip0.1, veip0.2 interfaces have to be deleted first
    omciDm_traverseGemUniLList(removeVeipRules);

    // clean up all existed RG WAN services
    // this function has to called after removeVeipRules()
    omci_service_exit();
#endif   // DMP_X_BROADCOM_COM_GPONRG_OMCI_FULL_1

    omciDm_traverseGemUniLList(removeAniToUniPathRules);

    /*
     * [MIB_RESET_PERF] Drain batched 'ip link del ethX.Y' commands
     * and restore ETH UNI bridge membership (once per port instead
     * of once per GEM/UNI pair).
     */
    mwLL_flushDeferredCmds();
}

/*****************************************************************************
*  FUNCTION:  flushFlowsAction
*  PURPOSE:   Callback function to flush device layer flows for the given
*             UNI port.
*  PARAMETERS:
*      objKeyP - pointer to the object key.
*      uniConfigStateP - pointer to the UNI configuration state data.
*  RETURNS:
*      None.
*  NOTES:
*      None.
*****************************************************************************/
static void flushFlowsAction(OmciObjKey *objKeyP,
  OmciDmUniConfigState *uniConfigStateP)
{
    OwPalResourceId rcId = {0};

    if (uniConfigStateP->deviceConfigedB == TRUE)
    {
        if (mibUtil_getUniPhyInfo(objKeyP->oid, objKeyP->meId,
          &(rcId.brgPort.phyPort)) == CMSRET_SUCCESS)
        {
            (void)_owpal_updateL2data(OWPAL_UPDTL2_FLUSHFLOWS,
              &rcId, NULL);
        }
    }
}

/*****************************************************************************
*  FUNCTION:  createVlanFlowsTrigger
*  PURPOSE:   Trigger the creation of actual flows.
*  PARAMETERS:
*      infoP - rx/tx VLAN interface pair.
*  RETURNS:
*      None.
*  NOTES:
*      None.
*****************************************************************************/
static void createVlanFlowsTrigger(const OmciAniUniIfPair *infoP)
{
    OwPalUpdateFlowParams pufParams = {.action = OWPAL_FLOWACTION_TRIGGER};

    pufParams.pair = (OmciAniUniIfPair*)infoP;
    (void)_owpal_updateFlow(OWPAL_UPDTFLOW_ACTION, NULL, &pufParams);
}

/*****************************************************************************
*  FUNCTION:  mwLL_configEthServiceModelPathPostActions
*  PURPOSE:   Actions after Ethernet services have been configured.
*  PARAMETERS:
*      None.
*  RETURNS:
*      CmsRet.
*  NOTES:
*      None.
*****************************************************************************/
void mwLL_configEthServiceModelPathPostActions(void)
{
    UBOOL8 l2dataProvStatus = FALSE;

    /* Create VLAN flows. */
    if (omciDm_getVlanFlowIfPairCount() != 0)
    {
        /*
         * Check the notes related to saveVlanFlowstoCreate() in
         * mwLL_configRules().
         */
        omciDm_traverseSavedVlanFlowIfPair(createVlanFlowsTrigger);
    }

    /* Re-configure multicast control. */
    if (omciDm_getMcastCtrlUpdateFlag() == TRUE)
    {
        mwLL_reloadMcastCtrl();
    }

    /* Flush device layer flows. */
    omciDm_traverseUniLList(flushFlowsAction);

    /* Publish the VEIP operational status. */
    if (omciDm_getVeipOperStatusToPublishFlag(&l2dataProvStatus) == TRUE)
    {
        mwLL_publishVeipOperStatus(l2dataProvStatus);
    }

    mibUtil_clearConfigState();

#ifdef OMCIWA_ENABLE_EXEC_DEBUG_CMD
    mwLL_execDebugCmds();
#endif /* OMCIWA_ENABLE_EXEC_DEBUG_CMD */
}
