/***********************************************************************
 *
 *  Copyright (c) 2017 Broadcom
 *  All Rights Reserved
 *
<:label-BRCM:2017:proprietary:omcid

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
*      Miscellaneous OMCI MIB related functions.
*
*****************************************************************************/

/* ---- Include Files ----------------------------------------------------- */

#include "owsvc_api.h"
#include "me_handlers.h"


/* ---- Private Constants and Types --------------------------------------- */

/* Defined to simplify operations related to MapperServiceProfileObject. */
typedef struct
{
    UINT32 iwtpPtr[OMCI_PRIO_VAL_MAX];
} OmciMapperIwtpArray;


/* ---- Macro API definitions --------------------------------------------- */

#define isBpcdMeIdFound(_bpcdMeId, _found) \
  (((_bpcdMeId) != INVALID_MEID) || ((_found) == TRUE))

#define getGemIdxFromGemIwtp(tpPtr, portValueP) \
{ \
    CmsRet rc = CMSRET_OBJECT_NOT_FOUND; \
    UINT32 idx = 0; \
 \
    if (tpPtr != INVALID_MEID) \
    { \
        rc = mibUtil_getGemIndexFromGemIwtp(MDMOID_GEM_INTERWORKING_TP, \
          tpPtr, &idx); \
        if (rc == CMSRET_SUCCESS) \
        { \
           *portValueP |= (1 << idx); \
        } \
    } \
}

#define initGetVifNamesCtx(_ctx, _d, _dn, _v, _vn) \
{ \
    (_ctx).devNameP = (_d); \
    (_ctx).devNameLen = (_dn); \
    (_ctx).vifNameP = (_v); \
    (_ctx).vifNameLen = (_vn); \
}


/* ---- Private Function Prototypes --------------------------------------- */


/* ---- Private Variables ------------------------------------------------- */

static UBOOL8 omciMibResetState = FALSE;
static OMCI_GET_VIFNAMES_CALLBACK omciGetVIfNamesCbFunc = NULL;


/* ---- Functions --------------------------------------------------------- */

/*****************************************************************************
*  FUNCTION:  mibUtil_init
*  PURPOSE:   Initialize OMCI internal data structures.
*  PARAMETERS:
*      initCfgP - pointer to init configuration.
*  RETURNS:
*      None.
*  NOTES:
*      None.
*****************************************************************************/
void mibUtil_init(OmciMibUtilInitCfg *initCfgP)
{
    if (initCfgP != NULL)
    {
        omciGetVIfNamesCbFunc = initCfgP->getVifNamesCb;
    }

    /* Initialize OMCI resource data. */
    omciDm_init();

#ifdef DMP_X_BROADCOM_COM_GPONRG_OMCI_FULL_1
    /* Init RG WAN services link list. */
    omci_service_init();
#endif /* DMP_X_BROADCOM_COM_GPONRG_OMCI_FULL_1 */
}

/*****************************************************************************
*  FUNCTION:  mibUtil_setOmciMibResetState
*  PURPOSE:   Set MIB reset state.
*  PARAMETERS:
*      state - TRUE: MIB reset starts. FALSE: MIB reset ends.
*  RETURNS:
*      None.
*  NOTES:
*      The OMCI MIB reset setting and checking is to avoid the repetitive
*      and time consuming operations triggered by the ME deletion.
*****************************************************************************/
void mibUtil_setOmciMibResetState(UBOOL8 state)
{
    omciMibResetState = state;
}

/*****************************************************************************
*  FUNCTION:  mibUtil_getOmciMibResetState
*  PURPOSE:   Get MIB reset state.
*  PARAMETERS:
*      None.
*  RETURNS:
*      UBOOL8.
*  NOTES:
*      None.
*****************************************************************************/
UBOOL8 mibUtil_getOmciMibResetState(void)
{
    return omciMibResetState;
}

/*****************************************************************************
*  FUNCTION:  mibUtil_isAllocIdInitValue
*  PURPOSE:   Check whether the alloc-id is unusable initial value.
*  PARAMETERS:
*      allocId - Alloc id.
*  RETURNS:
*      TRUE - init value, FALSE - otherwise.
*  NOTES:
*      None.
*****************************************************************************/
UBOOL8 mibUtil_isAllocIdInitValue(UINT16 allocId)
{
    OmciPonAppType ponAppType = OMCI_PON_APP_TYPE_984;
    UBOOL8 result = FALSE;

    ponAppType = omciCfg_getOmciAppType();
    if (allocId == OMCI_INIT_ALLOCID)
    {
        result = TRUE;
    }
    else if (allocId == OMCI_INIT_ALLOCID_GPON)
    {
        if (ponAppType == OMCI_PON_APP_TYPE_984)
        {
            result = TRUE;
        }
    }

    return result;
}

/*****************************************************************************
*  FUNCTION:  mibUtil_macBpCfgDataSetUniConfigState
*  PURPOSE:   Set UNI port config state from the specified MAC bridge port.
*  PARAMETERS:
*      tpType - MAC bridge port TP type.
*      tpPointer - MAC bridge port TP pointer.
*  RETURNS:
*      None.
*  NOTES:
*      None.
*****************************************************************************/
void mibUtil_macBpCfgDataSetUniConfigState(UINT8 tpType, UINT32 tpPointer)
{
    switch (tpType)
    {
        case OMCI_BP_TP_PPTP_ETH:
            omciDm_setUniEntryNewOmciConfigState(MDMOID_PPTP_ETHERNET_UNI,
              tpPointer, TRUE);
            break;
        case OMCI_BP_TP_IP_HOST:
        case OMCI_BP_TP_VEIP:
        case OMCI_BP_TP_PPTP_MOCA:
            /*
             * SetUniConfigState is currently only enabled for ETHERNET_UNI.
             * Update here to enable it for other UNI types.
             */
            break;
        default:
            omciLog_debug("Unsupported tpType=%u, tpPointer=%u",
              tpType, tpPointer);
            break;
    }
}

/*****************************************************************************
*  FUNCTION:  mibUtil_extVlanSetUniConfigState
*  PURPOSE:   Set UNI port config state from the specified Extended VLAN ME.
*  PARAMETERS:
*      tpType - Extended VLAN association type.
*      tpPointer - Extended VLAN associated ME pointer.
*  RETURNS:
*      None.
*  NOTES:
*      None.
*****************************************************************************/
void mibUtil_extVlanSetUniConfigState(UINT8 tpType, UINT32 tpPointer)
{
    switch (tpType)
    {
        case OMCI_XVLAN_TP_PPTP_ETH:
            omciDm_setUniEntryNewOmciConfigState(MDMOID_PPTP_ETHERNET_UNI,
              tpPointer, TRUE);
            break;
        case OMCI_XVLAN_TP_MAC_BRIDGE_PORT:
            {
                MacBridgePortConfigDataObject *mbpcdObjP = NULL;
                UINT16 tpOid = rutMib_getXVlanTpOid(tpType);
                UBOOL8 found = FALSE;

                found = rutMib_getObjByOidMeId(tpOid, tpPointer,
                  (void**)&mbpcdObjP);
                if (found == TRUE)
                {
                    mibUtil_macBpCfgDataSetUniConfigState(mbpcdObjP->tpType,
                      mbpcdObjP->tpPointer);
                    mibWrapper_checkAndFreeObj(mbpcdObjP);
                }
                break;
            }
        case OMCI_XVLAN_TP_IP_HOST:
        case OMCI_XVLAN_TP_VEIP:
        case OMCI_XVLAN_TP_PPTP_MOCA:
            /*
             * SetUniConfigState is currently only enabled for ETHERNET_UNI.
             * Update here to enable it for other UNI types.
             */
            break;
        default:
            omciLog_debug("Unsupported tpType=%u, tpPointer=%u",
              tpType, tpPointer);
            break;
    }
}

/*****************************************************************************
*  FUNCTION:  mibUtil_getUniPhyInfo
*  PURPOSE:   Get physical port information of a "real" UNI port (ETH or MOCA).
*  PARAMETERS:
*      uniOid - UNI OID.
*      uniMeId - UNI ME id.
*      phyInfoP - derived physical port information.
*  RETURNS:
*      CmsRet.
*  NOTES:
*      None.
*****************************************************************************/
CmsRet mibUtil_getUniPhyInfo(UINT16 uniOid, UINT32 uniMeId,
  OmciPhyInfo_t *phyInfoP)
{
    CmsRet ret = CMSRET_INTERNAL_ERROR;

    retOnCondLogErrMsgRc((phyInfoP == NULL), "phyInfoP is NULL",
      CMSRET_INVALID_ARGUMENTS);

    switch (uniOid)
    {
        case MDMOID_PPTP_ETHERNET_UNI:
            if (omciCfg_isVeipPptpUni(uniOid, uniMeId) == TRUE)
            {
                /* Support single VEIP. */
                phyInfoP->phyType = OMCI_PHY_VEIP;
                phyInfoP->phyId = VEIP_DEV_ID;
            }
            else
            {
                phyInfoP->phyType = OMCI_PHY_ETHERNET;
                phyInfoP->phyId = omciInv_getEthPortOamIdxFromOmciMeId(uniMeId);
            }
            ret = CMSRET_SUCCESS;
            break;
        case MDMOID_PPTP_MOCA_UNI:
            phyInfoP->phyType = OMCI_PHY_MOCA;
            phyInfoP->phyId = 0;
            ret = CMSRET_SUCCESS;
            break;
        case MDMOID_VIRTUAL_ETHERNET_INTERFACE_POINT:
            /* Support single VEIP. */
            phyInfoP->phyType = OMCI_PHY_VEIP;
            phyInfoP->phyId = VEIP_DEV_ID;
            ret = CMSRET_SUCCESS;
            break;
        case MDMOID_IP_HOST_CONFIG_DATA:
            phyInfoP->phyType = OMCI_PHY_IPHOSTV4;
            phyInfoP->phyId = uniMeId;
            ret = CMSRET_SUCCESS;
            break;
        case MDMOID_IPV6_HOST_CONFIG_DATA:
            phyInfoP->phyType = OMCI_PHY_IPHOSTV6;
            phyInfoP->phyId = uniMeId;
            ret = CMSRET_SUCCESS;
            break;
        default:
            omciLog_error("Unsupported UNI oidMeId(%u,%u)",
              uniOid, uniMeId);
            phyInfoP->phyType = OMCI_PHY_NONE;
            phyInfoP->phyId = 0;
            ret = CMSRET_INTERNAL_ERROR;
            break;
    }

    return ret;
}

/*****************************************************************************
*  FUNCTION:  mibUtil_getUniEntryNewOmciConfigState
*  PURPOSE:   Check whether the OMCI data model has any new configuration
*             on the ANI-UNI path that may have impact to the specified UNI
*             port.
*  PARAMETERS:
*      uniOid - UNI OID.
*      uniMeId - UNI ME id.
*  RETURNS:
*      UBOOL8.
*  NOTES:
*      None.
*****************************************************************************/
UBOOL8 mibUtil_getUniEntryNewOmciConfigState(UINT16 uniOid, UINT16 uniMeId)
{
    UBOOL8 newConfigB = FALSE;
    OmciObjKey uniObjKey = {0};
    OmciObjKey bridgeObjKey = {0};
    CmsRet ret = CMSRET_OBJECT_NOT_FOUND;

    /* Check anything new in the UNI->MAC bridge or UNI->mapper path.  */
    if (omciDm_getUniEntryNewOmciConfigState(uniOid, uniMeId) == TRUE)
    {
        newConfigB = TRUE;
        return newConfigB;
    }

    uniObjKey.oid = uniOid;
    uniObjKey.meId = uniMeId;
    bridgeObjKey.oid = MDMOID_MAC_BRIDGE_SERVICE_PROFILE;
    ret = mibUtil_findLinkedMe(&uniObjKey, &bridgeObjKey);
    if (ret == CMSRET_SUCCESS)
    {
        /* Check anything new in the ANI path.  */
        if (omciDm_getBrgEntryNewOmciConfigState(bridgeObjKey.oid,
          bridgeObjKey.meId) == TRUE)
        {
            newConfigB = TRUE;
        }
    }

    return newConfigB;
}

/*****************************************************************************
*  FUNCTION:  mibUtil_clearConfigState
*  PURPOSE:   Clear the new config indication in the OMCI data model.
*  PARAMETERS:
*      None.
*  RETURNS:
*      None.
*  NOTES:
*      None.
*****************************************************************************/
void mibUtil_clearConfigState(void)
{
    omciDm_clearUniListConfigState();
    omciDm_clearBrgListConfigState();
    omciDm_setMcastCtrlUpdateFlag(FALSE);
    omciDm_setVeipOperStatusToPublishFlag(FALSE);
}

/*****************************************************************************
*  FUNCTION:  mibUtil_reset
*  PURPOSE:   Clean up DM entries upon OMCI MIB reset. Those DM entries are
*             related to ONU-created ME instances.
*             Also clean up the DM status.
*  PARAMETERS:
*      None.
*  RETURNS:
*      None.
*  NOTES:
*      None.
*****************************************************************************/
void mibUtil_reset(void)
{
    omciDm_removeAllUniLinkedMeEntries();
    omciDm_removeAllUniEntries();
    omciDm_removeAllTcontLinkedMeEntries();
    omciDm_removeAllUsPriQLinkedMeEntries();

    omciDm_setVeipOperStatus(FALSE);
}

/*****************************************************************************
*  FUNCTION:  mibUtil_updateMacBridgePortConfigData
*  PURPOSE:   Update the OMCI data model when a MAC bridge port config data
*             ME instance is updated.
*  PARAMETERS:
*      objP - pointer to the OMCI object.
*      action - OMCI action.
*      postPathFlag - indication on whether the function is called after
*        rutGpon_checkObjActionInModelPath().
*  RETURNS:
*      None.
*  NOTES:
*      None.
*****************************************************************************/
void mibUtil_updateMacBridgePortConfigData(const MacBridgePortConfigDataObject
  *objP, OmciObjectAction action, UBOOL8 postPathFlag)
{
    UINT16 tpOid;

    if (objP == NULL)
    {
        omciLog_error("objP is NULL");
        return;
    }

    tpOid = rutMib_getMacBpTpOid(objP->tpType);

    if (action == OMCI_ACTION_CREATE)
    {
        // Mark the bridge is updated
        omciDm_setBrgEntryConfigState(MDMOID_MAC_BRIDGE_SERVICE_PROFILE,
          objP->bridgeId, TRUE);

        // Create linker
        omciDm_addLinkerMeEntry(MDMOID_MAC_BRIDGE_PORT_CONFIG_DATA,
          MEID(objP), OMCI_LINKED_ME_NUM_4);

        // Add the linked mac bridge ME
        omciDm_addLinkedMe(MDMOID_MAC_BRIDGE_PORT_CONFIG_DATA,
          MEID(objP),
          MDMOID_MAC_BRIDGE_SERVICE_PROFILE, objP->bridgeId);

        if (isAniMacBpcd(objP->tpType))
        {
            // Add mac bridge as linked ME for the given ANI
            omciDm_addLinkedMe(tpOid, objP->tpPointer,
              MDMOID_MAC_BRIDGE_PORT_CONFIG_DATA, MEID(objP));
            omciDm_addLinkedMe(tpOid, objP->tpPointer,
              MDMOID_MAC_BRIDGE_SERVICE_PROFILE, objP->bridgeId);
        }
        else if (isUniMacBpcd(objP->tpType))
        {
            // Add mac bridge as linked ME for the given UNI
            omciDm_addLinkedMe(tpOid, objP->tpPointer,
              MDMOID_MAC_BRIDGE_PORT_CONFIG_DATA, MEID(objP));
            omciDm_addLinkedMe(tpOid, objP->tpPointer,
              MDMOID_MAC_BRIDGE_SERVICE_PROFILE, objP->bridgeId);
            omciDm_incBrgEntryUniRefCnt(MDMOID_MAC_BRIDGE_SERVICE_PROFILE,
              objP->bridgeId);
        }
    }
    else if (action == OMCI_ACTION_EDIT)
    {
        // Mark the UNI is updated if MAC bridge port is linked with a UNI
        mibUtil_macBpCfgDataSetUniConfigState(objP->tpType, objP->tpPointer);
    }
    else if ((action == OMCI_ACTION_DELETE) && (postPathFlag == FALSE))
    {
        // Mark the UNI is updated if MAC bridge port is linked with a UNI
        mibUtil_macBpCfgDataSetUniConfigState(objP->tpType, objP->tpPointer);

        // Mark the bridge is updated
        omciDm_setBrgEntryConfigState(MDMOID_MAC_BRIDGE_SERVICE_PROFILE,
          objP->bridgeId, TRUE);
    }
    else if ((action == OMCI_ACTION_DELETE) && (postPathFlag == TRUE))
    {
        if (isAniMacBpcd(objP->tpType))
        {
            // Remove mac bridge as linked ME for the given ANI
            omciDm_removeLinkedMe(tpOid, objP->tpPointer,
              MDMOID_MAC_BRIDGE_PORT_CONFIG_DATA, MEID(objP));
            omciDm_removeLinkedMe(tpOid, objP->tpPointer,
              MDMOID_MAC_BRIDGE_SERVICE_PROFILE, objP->bridgeId);
        }
        else if (isUniMacBpcd(objP->tpType))
        {
            // Remove mac bridge as linked ME for the given UNI
            omciDm_removeLinkedMe(tpOid, objP->tpPointer,
              MDMOID_MAC_BRIDGE_PORT_CONFIG_DATA, MEID(objP));
            omciDm_removeLinkedMe(tpOid, objP->tpPointer,
              MDMOID_MAC_BRIDGE_SERVICE_PROFILE, objP->bridgeId);
            omciDm_decBrgEntryUniRefCnt(MDMOID_MAC_BRIDGE_SERVICE_PROFILE,
              objP->bridgeId);
        }

        // Remove linker and linked MEs.
        omciDm_removeLinkerMeEntry(MDMOID_MAC_BRIDGE_PORT_CONFIG_DATA,
          MEID(objP));
    }
}

/*****************************************************************************
*  FUNCTION:  mibUtil_getMapperIwtpEntry
*  PURPOSE:   Get the GEM IWTP ME id of the given P-bit priority in a given
*             Mapper.
*  PARAMETERS:
*      objP - pointer to the Mapper object.
*      idx - P-bit priority value.
*  RETURNS:
*      GEM IWTP ME id or INVALID_MEID.
*  NOTES:
*      None.
*****************************************************************************/
UINT16 mibUtil_getMapperIwtpEntry(const MapperServiceProfileObject *objP,
  UINT32 idx)
{
    OmciMapperIwtpArray *arrayP = NULL;

    retOnCondLogErrMsgRc((objP == NULL), "objP is NULL",
      INVALID_MEID);

    arrayP = (OmciMapperIwtpArray*)&(objP->iwTpPtrPri0);

    return arrayP->iwtpPtr[idx];
}

/*****************************************************************************
*  FUNCTION:  mibUtil_setMapperIwtpEntry
*  PURPOSE:   Set the GEM IWTP ME id of the given P-bit priority in a given
*             Mapper.
*  PARAMETERS:
*      objP - pointer to the Mapper object.
*      idx - P-bit priority value.
*      value - GEM IWTP ME value to be set.
*  RETURNS:
*      None.
*  NOTES:
*      None.
*****************************************************************************/
void mibUtil_setMapperIwtpEntry(const MapperServiceProfileObject *objP,
  UINT32 idx, UINT16 val)
{
    OmciMapperIwtpArray *arrayP = NULL;

    if (objP == NULL)
    {
        omciLog_error("objP is NULL");
        return;
    }

    arrayP = (OmciMapperIwtpArray*)&(objP->iwTpPtrPri0);

    arrayP->iwtpPtr[idx] = val;
}

/*****************************************************************************
*  FUNCTION:  mibUtil_updateVlanTaggingFilterData
*  PURPOSE:   Update the OMCI data model when a VLAN tagging filter data ME
*             instance is updated.
*  PARAMETERS:
*      objP - pointer to the OMCI object.
*      action - OMCI action.
*      postPathFlag - indication on whether the function is called after
*        rutGpon_checkObjActionInModelPath().
*  RETURNS:
*      None.
*  NOTES:
*      None.
*****************************************************************************/
void mibUtil_updateVlanTaggingFilterData(
  const VlanTaggingFilterDataObject *objP,
  OmciObjectAction action __attribute__((unused)),
  UBOOL8 postPathFlag __attribute__((unused)))
{
    OmciObjKey linkerObjKey = {0};
    OmciObjKey bridgeObjKey = {0};
    CmsRet ret = CMSRET_SUCCESS;

    if (objP == NULL)
    {
        omciLog_error("objP is NULL");
        return;
    }

    linkerObjKey.oid = MDMOID_MAC_BRIDGE_PORT_CONFIG_DATA;
    linkerObjKey.meId = MEID(objP);
    bridgeObjKey.oid = MDMOID_MAC_BRIDGE_SERVICE_PROFILE;
    ret = mibUtil_findLinkedMe(&linkerObjKey, &bridgeObjKey);
    if (ret == CMSRET_SUCCESS)
    {
        omciDm_setBrgEntryConfigState(MDMOID_MAC_BRIDGE_SERVICE_PROFILE,
          bridgeObjKey.meId, TRUE);
    }
}

/*****************************************************************************
*  FUNCTION:  mibUtil_getUsQidFromGemPort
*  PURPOSE:   Get upstream queue id from the given GEM port ME id.
*  PARAMETERS:
*      gemMeId - GEM port ME id.
*      usQIdP - upstream queue id.
*  RETURNS:
*      CmsRet.
*  NOTES:
*      This function may be used after the GEM port has been created and the
*      queue id info is available in DM.
*****************************************************************************/
CmsRet mibUtil_getUsQidFromGemPort(UINT16 gemMeId, UINT32 *usQIdP)
{
    CmsRet ret = CMSRET_SUCCESS;
    UINT16 drvIdx;
    UINT16 usQId;
    UINT16 dsQId;

    retOnCondLogErrMsgRc((usQIdP == NULL), "usQIdP is NULL",
      CMSRET_INVALID_ARGUMENTS);

    ret = omciDm_findGemEntry(gemMeId, &drvIdx, &usQId, &dsQId);
    if (ret == CMSRET_SUCCESS)
    {
        *usQIdP = usQId;
    }
    else
    {
        omciLog_error("Cannot get index for GEM port ME %d, ret=%d",
          gemMeId, ret);
        ret = CMSRET_INTERNAL_ERROR;
    }

    return ret;
}

/*****************************************************************************
*  FUNCTION:  mibUtil_isGemPortMulticast
*  PURPOSE:   Check whether the GEM port is a multicast GEM.
*  PARAMETERS:
*      gemMeId - GEM port ME instance.
*  RETURNS:
*      TRUE if the given GEM port is connected to MulticastGemInterworkingTp.
*  NOTES:
*      This function checks DM data, not the raw OMCI MIB.
*****************************************************************************/
UBOOL8 mibUtil_isGemPortMulticast(UINT16 gemMeId)
{
    UBOOL8 isMcast = FALSE;
    OmciPhyInfo_t aniInfo = {0};
    CmsRet ret = CMSRET_SUCCESS;

    if ((ret = omciDm_getGemPhyInfo(gemMeId, &aniInfo)) == CMSRET_SUCCESS)
    {
        isMcast = (aniInfo.gemPortType == OMCI_SERVICE_MULTICAST) ?
          TRUE : FALSE;
    }

    omciDebugPrint(OMCI_DEBUG_MODULE_MODEL,
      "===> mibUtil_isGemPortMulticast, gemMeId=%u, isMcast=%d\n",
      gemMeId, isMcast);

    return isMcast;
}

/*****************************************************************************
*  FUNCTION:  mibUtil_isGemPortBroadcast
*  PURPOSE:   Check whether the GEM port is an incidental broadcast GEM.
*  PARAMETERS:
*      gemMeId - GEM port ME instance.
*  RETURNS:
*      TRUE if the given GEM port is connected to GemInterworkingTpObject and
*      its direction is downstream only.
*  NOTES:
*      This function checks DM data, not the raw OMCI MIB.
*****************************************************************************/
UBOOL8 mibUtil_isGemPortBroadcast(UINT16 gemMeId)
{
    UBOOL8 isBcast = FALSE;
    OmciPhyInfo_t aniInfo = {0};
    CmsRet ret = CMSRET_SUCCESS;

    if ((ret = omciDm_getGemPhyInfo(gemMeId, &aniInfo)) == CMSRET_SUCCESS)
    {
        isBcast = (aniInfo.gemPortType == OMCI_SERVICE_BROADCAST) ?
          TRUE : FALSE;
    }

    omciDebugPrint(OMCI_DEBUG_MODULE_MODEL,
      "===> mibUtil_isGemPortBroadcast, gemMeId=%u, isBcast=%d\n",
      gemMeId, isBcast);

    return isBcast;
}

/*****************************************************************************
*  FUNCTION:  mibUtil_getGemIndexFromGemPort
*  PURPOSE:   Get GEM port index from the given GEM port ME id.
*  PARAMETERS:
*      meId - GEM port ME id.
*      gemIdxP - GEM port index.
*  RETURNS:
*      CmsRet.
*  NOTES:
*      This function may be used after the GEM port has been created.
*****************************************************************************/
CmsRet mibUtil_getGemIndexFromGemPort(UINT16 meId, UINT32 *gemIdxP)
{
    CmsRet ret = CMSRET_SUCCESS;
    UINT16 drvIdx;
    UINT16 usQId;
    UINT16 dsQId;

    retOnCondLogErrMsgRc((gemIdxP == NULL),  "gemIdxP is NULL",
      CMSRET_INVALID_ARGUMENTS);

    ret = omciDm_findGemEntry(meId, &drvIdx, &usQId, &dsQId);
    if (ret == CMSRET_SUCCESS)
    {
        *gemIdxP = drvIdx;
    }
    else
    {
        omciLog_error("Cannot get GEM Port Index for ME id %d, ret=%d",
          meId, ret);
        ret = CMSRET_INTERNAL_ERROR;
    }

    omciDebugPrint(OMCI_DEBUG_MODULE_MODEL,
      "===> mibUtil_getGemIndexFromGemPort, "
      "meId %d index=%d, ret=%d\n",
      meId, *gemIdxP, ret);

    return ret;
}

/*****************************************************************************
*  FUNCTION:  mibUtil_getEnetIndex
*  PURPOSE:   Get physical port index for the ETH UNI ME id.
*  PARAMETERS:
*      meId - ME id.
*      portIdxP - pointer to physical port index.
*  RETURNS:
*      CmsRet.
*  NOTES:
*      None.
*****************************************************************************/
CmsRet mibUtil_getEnetIndex(UINT16 meId, UINT32 *portIdxP)
{
    CmsRet ret = CMSRET_OBJECT_NOT_FOUND;
    UINT16 portIndex = OMCI_PHY_ETH_PORT_MAX;

    retOnCondLogErrMsgRc((portIdxP == NULL), "portIdxP is NULL",
      CMSRET_INVALID_ARGUMENTS);

    if (omciCfg_isVeipPptpUni(MDMOID_PPTP_ETHERNET_UNI, meId) == TRUE)
    {
        portIndex = PORT_VEIP;
        ret = CMSRET_SUCCESS;
    }
    else
    {
        portIndex = omciInv_getEthPortOamIdxFromOmciMeId(meId);
        if (portIndex < OMCI_PHY_ETH_PORT_MAX)
        {
            ret = CMSRET_SUCCESS;
        }
    }

    *portIdxP = portIndex;

    return ret;
}

/*****************************************************************************
*  FUNCTION:  mibUtil_getVirtIntfMeId
*  PURPOSE:   Get the OMCI ME object and ME id of the VEIP interface.
*  PARAMETERS:
*      uniOidP - UNI oid.
*      uniMeIdP - OMCI ME id.
*  RETURNS:
*      CmsRet.
*  NOTES:
*      None.
*****************************************************************************/
CmsRet mibUtil_getVirtIntfMeId(UINT16 *uniOidP, UINT16 *uniMeIdP)
{
    CmsRet ret = CMSRET_OBJECT_NOT_FOUND;
    UINT16 meId;

    retOnCondLogErrMsgRc((uniOidP == NULL) || (uniMeIdP == NULL),
      "uniOidP or uniMeIdP is NULL", CMSRET_INVALID_ARGUMENTS);

    /* First check if it is the "PPTP_ETH_UNI as VEIP" case. */
    if (omciInv_isEthUniAsVeip(&meId) == TRUE)
    {
        *uniOidP = MDMOID_PPTP_ETHERNET_UNI;
        *uniMeIdP = meId;
        ret = CMSRET_SUCCESS;

        omciDebugPrint(OMCI_DEBUG_MODULE_MODEL,
          "===> ETHUNI oidMeId(%u,%u), ret=%d\n",
          *uniOidP, *uniMeIdP, ret);
    }
    else
    {
        if (omciInv_getFirstUniMeId(OMCI_PHY_VEIP, &meId) == TRUE)
        {
            *uniOidP = MDMOID_VIRTUAL_ETHERNET_INTERFACE_POINT;
            *uniMeIdP = meId;
            ret = CMSRET_SUCCESS;
        }

        omciDebugPrint(OMCI_DEBUG_MODULE_MODEL,
          "===> VEIP oidMeId(%u,%u), ret=%d\n",
          *uniOidP, *uniMeIdP, ret);
    }

    return ret;
}

/*****************************************************************************
*  FUNCTION:  mibUtil_getGemIndexFromGemIwtp
*  PURPOSE:   Get physical port index for the GEM IWTP (unicast or multicast).
*  PARAMETERS:
*      oid - object id.
*      meId - ME id.
*      portIdxP - pointer to physical port index.
*  RETURNS:
*      CmsRet.
*  NOTES:
*      None.
*****************************************************************************/
CmsRet mibUtil_getGemIndexFromGemIwtp(UINT16 oid, UINT16 meId, UINT32 *portIdxP)
{
    CmsRet ret = CMSRET_OBJECT_NOT_FOUND;
    GemInterworkingTpObject *objP = NULL;
    UBOOL8 found = FALSE;

    found = rutMib_getObjByOidMeId(oid, meId, (void**)&objP);
    if (found == TRUE)
    {
        ret = mibUtil_getGemIndexFromGemPort(
          objP->gemPortNetCtpConnPtr, portIdxP);
    }

    mibWrapper_checkAndFreeObj(objP);

    return ret;
}

/*****************************************************************************
*  FUNCTION:  mibUtil_getGemIndexFromMapper
*  PURPOSE:   Get physical port index for the GEM port.
*  PARAMETERS:
*      meId - ME id.
*      portIdxP - pointer to physical port index.
*  RETURNS:
*      CmsRet.
*  NOTES:
*      TODO: this function is from legacy omci_pm_find1pMapperGemPort(), it
*      has range limitation on GEM index.
*****************************************************************************/
CmsRet mibUtil_getGemIndexFromMapper(UINT16 meId, UINT32 *portIdxP)
{
    CmsRet ret = CMSRET_OBJECT_NOT_FOUND;
    MapperServiceProfileObject *objP = NULL;
    UBOOL8 found = FALSE;
    UINT32 portValue = 0;

    retOnCondLogErrMsgRc((portIdxP == NULL), "portIdxP is NULL",
      CMSRET_INVALID_ARGUMENTS);

    found = rutMib_getObjByOidMeId(MDMOID_MAPPER_SERVICE_PROFILE,
      meId, (void**)&objP);
    if (found == TRUE)
    {
        getGemIdxFromGemIwtp(objP->iwTpPtrPri0, &portValue);
        getGemIdxFromGemIwtp(objP->iwTpPtrPri1, &portValue);
        getGemIdxFromGemIwtp(objP->iwTpPtrPri2, &portValue);
        getGemIdxFromGemIwtp(objP->iwTpPtrPri3, &portValue);
        getGemIdxFromGemIwtp(objP->iwTpPtrPri4, &portValue);
        getGemIdxFromGemIwtp(objP->iwTpPtrPri5, &portValue);
        getGemIdxFromGemIwtp(objP->iwTpPtrPri6, &portValue);
        getGemIdxFromGemIwtp(objP->iwTpPtrPri7, &portValue);
        ret = CMSRET_SUCCESS;
    }

    mibWrapper_checkAndFreeObj(objP);

    *portIdxP = portValue;
    return ret;
}

/*****************************************************************************
*  FUNCTION:  mibUtil_getPhyPortIndexFromMacBpcd
*  PURPOSE:   Get the associated physical port index from MAC bridge port
*             config data ME.
*  PARAMETERS:
*      meId - MAC bridge port config data ME id.
*      tpTypeP - pointer to returned MAC bridge port TP type.
*      phyType - pointer to returned physical port type.
*      portIdxP - pointer to returned physical port index.
*  RETURNS:
*      CmsRet.
*  NOTES:
*      None.
*****************************************************************************/
CmsRet mibUtil_getPhyPortIndexFromMacBpcd(UINT16 meId, UINT8 *tpTypeP,
  OmciPhyType *phyTypeP, UINT32 *portIdxP)
{
    CmsRet ret = CMSRET_OBJECT_NOT_FOUND;
    MacBridgePortConfigDataObject *objP = NULL;
    OmciPhyInfo_t phyInfo = {0};
    UBOOL8 found = FALSE;

    found = rutMib_getObjByOidMeId(MDMOID_MAC_BRIDGE_PORT_CONFIG_DATA,
      meId, (void**)&objP);
    if (found == TRUE)
    {
        if (mibUtil_getUniPhyInfo(rutMib_getMacBpTpOid(objP->tpType),
          objP->tpPointer, &phyInfo) == CMSRET_SUCCESS)
        {
            testSetPtr(phyTypeP, phyInfo.phyType);
        }

        testSetPtr(tpTypeP, objP->tpType);

        switch (objP->tpType)
        {
            case OMCI_BP_TP_PPTP_ETH:
                ret = mibUtil_getEnetIndex(objP->tpPointer, portIdxP);
                break;
            case OMCI_BP_TP_MAPPER_SERVICE:
                ret = mibUtil_getGemIndexFromMapper(objP->tpPointer,
                  portIdxP);
                break;
            case OMCI_BP_TP_GEM_INTERWORKING:
                ret = mibUtil_getGemIndexFromGemIwtp(
                  MDMOID_GEM_INTERWORKING_TP,
                  objP->tpPointer, portIdxP);
                break;
            case OMCI_BP_TP_MCAST_GEM_INTERWORKING:
                ret = mibUtil_getGemIndexFromGemIwtp(
                  MDMOID_MULTICAST_GEM_INTERWORKING_TP,
                  objP->tpPointer, portIdxP);
                break;
            case OMCI_BP_TP_VEIP:
                *portIdxP = PORT_VEIP;
                ret = CMSRET_SUCCESS;
                break;
            case OMCI_BP_TP_PPTP_MOCA:
                break;
        }
    }

    mibWrapper_checkAndFreeObj(objP);

    return ret;
}

/*****************************************************************************
*  FUNCTION:  mibUtil_getBridgeNameFromBrgMapperMeId
*  PURPOSE:   Get bridge name from the given BCM_MacBridgeServiceProfileObject
*             or BCM_MapperServiceProfileObject.
*  PARAMETERS:
*      brgMapperOid - bridge or mapper oid.
*      brgMapperMeId - bridge or mapper ME id.
*      bridgeName - bridge name.
*      bridgeIdxP - pointer to the optional bridge index.
*  RETURNS:
*      CmsRet.
*  NOTES:
*      None.
*****************************************************************************/
CmsRet mibUtil_getBridgeNameFromBrgMapperMeId(UINT16 brgMapperOid,
  UINT32 brgMapperMeId, char bridgeName[], int *bridgeIdxP)
{
    char *brgNameP = NULL;
    SINT32 brgIdx = 0;
    CmsRet ret = CMSRET_OBJECT_NOT_FOUND;

    retOnCondLogErrMsgMeKeyRc((bridgeName == NULL), "NULL bridgeName",
      brgMapperOid, brgMapperMeId, CMSRET_INVALID_ARGUMENTS);

    if (omciDm_getBrgEntryIdxName(brgMapperOid, brgMapperMeId, &brgIdx,
      &brgNameP) == TRUE)
    {
        snprintf(bridgeName, OMCI_BRNAME_LEN, "%s", brgNameP);
        if (bridgeIdxP != NULL)
        {
            *bridgeIdxP = brgIdx;
        }
        ret = CMSRET_SUCCESS;
    }
    else
    {
        omciLog_error("omciDm_getBrgEntryIdxName() failed, oidMeId(%u,%u)",
          brgMapperOid, brgMapperMeId);
    }

    return ret;
}

/*****************************************************************************
*  FUNCTION:  mibUtil_getQidFromGemPortIndex
*  PURPOSE:   Get downstream/upstream priority queue id from the given
*             GEM port index.
*  PARAMETERS:
*      gemPortIndex - gem port index.
*      dir - upstream or downstream.
*      pQid - pointer to priority queue id.
*  RETURNS:
*      CmsRet.
*  NOTES:
*      None.
*****************************************************************************/
CmsRet mibUtil_getQidFromGemPortIndex(UINT32 gemPortIndex,
  OmciFLowDirection dir, UINT16 *pQid)
{
    UBOOL8 found = FALSE;

    retOnCondLogErrMsgRc((pQid == NULL), "pQid is NULL",
      CMSRET_INVALID_ARGUMENTS);

    if (dir == OMCI_FLOW_UPSTREAM)
    {
        found = omciDm_getGemPortIdxUsQid(gemPortIndex, pQid);
    }
    else
    {
        found = omciDm_getGemPortIdxDsQid(gemPortIndex, pQid);
    }

    return ((found == TRUE) && (*pQid != OMCI_QID_NOT_EXIST))?
      CMSRET_SUCCESS: CMSRET_OBJECT_NOT_FOUND;
}

/*****************************************************************************
*  FUNCTION:  getUsQInfoFromTcontLinkedMeList
*  PURPOSE:   Get upstream PQ info based on T-CONT linked me List.
*  PARAMETERS:
*      pQMeId - PQ ME id.
*      pQIdP - Queue index pointer.
*      pqObjPP - priority queue object pointer.
*  RETURNS:
*      CmsRet.
*  NOTES:
*      None.
*****************************************************************************/
static CmsRet getUsQInfoFromTcontLinkedMeList(UINT16 pQMeId, UINT16 *pQIdP,
  PriorityQueueObject **pqObjPP)
{
    UBOOL8 found = FALSE;
    PriorityQueueObject *pqObjP = NULL;
    UBOOL8 freeObj = TRUE;
    UINT16 tcontMeId;
    UINT32 tcontPQNum = 0;
    OmciObjKey linkedMes[OMCI_PHY_US_PQ_MAX] = {0};
    UINT32 idx;

    /* When pqObjPP is NULL, caller just needs the pQId. */
    retOnCondLogErrMsgRc((pQIdP == NULL), "pQIdP is NULL",
      CMSRET_INVALID_ARGUMENTS);

    *pQIdP = OMCI_QID_NOT_EXIST;

    found = rutMib_getObjByOidMeId(MDMOID_PRIORITY_QUEUE, pQMeId,
      (void**)&pqObjP);
    if (found != TRUE)
    {
        return CMSRET_OBJECT_NOT_FOUND;
    }

    found = FALSE;
    tcontMeId = GetRelatedPortSlotPort(pqObjP->relatedPort);
    tcontPQNum = omciDm_getLinkedMeList(MDMOID_T_CONT, tcontMeId,
      &linkedMes[0], OMCI_PHY_US_PQ_MAX);
    if (tcontPQNum == 0)
    {
        omciLog_error("T-CONT ME %d does not have any PQ",
          tcontMeId);
        goto out1;
    }

    for (idx = 0; idx < tcontPQNum; idx++)
    {
        if (linkedMes[idx].meId == pQMeId)
        {
            *pQIdP = idx;
            if (pqObjPP != NULL)
            {
                *pqObjPP = pqObjP;
                freeObj = FALSE;
            }
            found = TRUE;
            break;
        }
    }

    if (found != TRUE)
    {
        omciLog_error("T-CONT ME %d does not have PQ ME %d",
          tcontMeId, pQMeId);
    }

out1:
    if (freeObj == TRUE)
    {
        mibWrapper_checkAndFreeObj(pqObjP);
    }

    return (found == TRUE) ? CMSRET_SUCCESS : CMSRET_OBJECT_NOT_FOUND;
}

/*****************************************************************************
*  FUNCTION:  mibUtil_getQidFromPriorityQueue
*  PURPOSE:   Get PQ id and info.
*  PARAMETERS:
*      pQMeId - PQ ME id.
*      pQIdP - Queue index pointer.
*      pqObjPP - priority queue object pointer.
*  RETURNS:
*      CmsRet.
*  NOTES:
*      pQId is the relative id, within the 0.."max pq num per port" range.
*****************************************************************************/
CmsRet mibUtil_getQidFromPriorityQueue(UINT16 pQMeId, UINT16 *pQIdP,
  PriorityQueueObject **pqObjPP)
{
    UBOOL8 isDsDir;
    CmsRet ret = CMSRET_SUCCESS;

    /* When pqObjPP is NULL, caller just needs the pQId. */
    retOnCondLogErrMsgRc((pQIdP == NULL), "pQid is NULL",
      CMSRET_INVALID_ARGUMENTS);

    *pQIdP = OMCI_QID_NOT_EXIST;
    if (pqObjPP != NULL)
    {
        *pqObjPP = NULL;
    }

    if (!isValidMeId(pQMeId))
    {
        return CMSRET_OBJECT_NOT_FOUND;
    }

    isDsDir = IS_DS_QUEUE(pQMeId);

    if (isDsDir == TRUE)
    {
        /* Downstream. */
        ret = rutMib_getQidFromPriorityQueue(pQMeId, pQIdP, pqObjPP);
        if (ret == CMSRET_SUCCESS)
        {
            *pQIdP += omciInv_getDsQOmciDevOffset();
        }
    }
    else
    {
        /* Upstream. */
        ret = getUsQInfoFromTcontLinkedMeList(pQMeId, pQIdP, pqObjPP);
    }

    if (ret != CMSRET_SUCCESS)
    {
        omciLog_error("getQidFromPriorityQueue failed, "
          "pQMeId=%d, ret=%d",
          pQMeId, ret);
    }

    omciDebugPrint(OMCI_DEBUG_MODULE_MODEL,
      "===> getQidFromPriorityQueue, dir=%s, pQMeId=%d, qid=%d, ret=%d\n",
      (isDsDir? "DS" : "US"), pQMeId, *pQIdP, ret);

    return ret;
}

/*****************************************************************************
*  FUNCTION:  collectBrgListFunc
*  PURPOSE:   Collect all GEM/UNI pairs matching with the given MAC bridge
              oid and ME id.
*  PARAMETERS:
*      infoP - pointer to the GEM/UNI pair data.
*      ctxP - pointer to the input data.
*  RETURNS:
*      TRUE for keepgoing, FALSE otherwise.
*  NOTES:
*      None.
*****************************************************************************/
static UBOOL8 collectBrgListFunc(OmciDmGemUniPairInfo *infoP, void *ctxP)
{
    OmciBrgInfoList *brgListP = (OmciBrgInfoList*)ctxP;
    OmciBrgInfo *entryP = NULL;
    UINT32 idx = 0;

    for (idx = 0; idx < brgListP->brgCnt; idx++)
    {
        entryP = &brgListP->info[idx];

        if ((infoP->brgOid == entryP->objKey.oid) &&
          (infoP->brgMeId == entryP->objKey.meId))
           break;
    }

    if ((idx == brgListP->brgCnt) && (idx < OMCI_MAC_BRG_MAX))
    {
        entryP = &brgListP->info[brgListP->brgCnt];
        /* Add brg to the list. */
        entryP->objKey.oid = infoP->brgOid;
        entryP->objKey.meId = infoP->brgMeId;
        memcpy(&entryP->aniVlanIfNames, &infoP->aniVlanIfNames,
          sizeof(OmciDmVlanIfNames));
        brgListP->brgCnt++;
    }

    return TRUE;
}

/*****************************************************************************
*  FUNCTION:  mibUtil_getGemBrgList
*  PURPOSE:   Get list of bridges linked with the given GEM port.
*  PARAMETERS:
*      gemMeId - GEM ME id.
*      brgListP - pointer to retrieved bridge list.
*  RETURNS:
*      Number of linked bridges.
*  NOTES:
*      None.
*****************************************************************************/
UINT32 mibUtil_getGemBrgList(UINT32 gemMeId, OmciBrgInfoList *brgListP)
{
    OmciBrgInfoList brgList = {0};
    UINT32 count;

    retOnCondLogErrMsgRc((brgListP == NULL), "brgListP is NULL",
      CMSRET_INVALID_ARGUMENTS);

    brgList.gemMeId = gemMeId;
    count = omciDm_travCompActGemUniLListByGem(gemMeId, collectBrgListFunc,
      NULL, &brgList);
    if (count > 0)
    {
        memcpy(brgListP, &brgList, sizeof(brgList));
    }

    return count;
}

/*****************************************************************************
*  FUNCTION:  uniCmpFunc
*  PURPOSE:   Check whether an GEM/UNI pair matches with the given UNI
              oid and ME id.
*  PARAMETERS:
*      infoP - pointer to the GEM/UNI pair data.
*      ctxP - pointer to the input data.
*  RETURNS:
*      TRUE on match, FALSE otherwise.
*  NOTES:
*      None.
*****************************************************************************/
static UBOOL8 uniCmpFunc(OmciDmGemUniPairInfo *infoP, void *ctxP)
{
    OmciDmGemUniPairInfo *refP = (OmciDmGemUniPairInfo*)ctxP;
    UBOOL8 found = FALSE;

    found = ((infoP->uniOid == refP->uniOid) &&
      (infoP->uniMeId == refP->uniMeId));

    return found;
}

/*****************************************************************************
*  FUNCTION:  copyGemUniPairFunc
*  PURPOSE:   Copy the GEM/UNI pair to user-provided data.
*  PARAMETERS:
*      infoP - pointer to the GEM/UNI pair data.
*      ctxP - pointer to the user-provided data.
*  RETURNS:
*      TRUE for keepgoing, FALSE otherwise.
*  NOTES:
*      None.
*****************************************************************************/
static UBOOL8 copyGemUniPairFunc(OmciDmGemUniPairInfo *infoP, void *ctxP)
{
    memcpy(ctxP, infoP, sizeof(OmciDmGemUniPairInfo));

    return TRUE;
}

/*****************************************************************************
*  FUNCTION:  mibUtil_getGemUniPairInfo
*  PURPOSE:   Get GEM/UNI pair info for the given GEM/UNI.
*  PARAMETERS:
*      gemMeId - GEM ME id.
*      uniOid - UNI OID.
*      uniMeId - UNI ME id.
*      gemUniPairInfoP - pointer to GEM/UNI pair.
*  RETURNS:
*      UBOOL8.
*  NOTES:
*      None.
*****************************************************************************/
UBOOL8 mibUtil_getGemUniPairInfo(UINT32 gemMeId, UINT16 uniOid,
  UINT32 uniMeId, OmciDmGemUniPairInfo *gemUniPairInfoP)
{
    OmciDmGemUniPairInfo gemUniPairInfo = {0};
    UINT32 count;

    retOnCondLogErrMsgRc((gemUniPairInfoP == NULL), "Invalid gemUniPairInfoP",
      FALSE);

    memset(gemUniPairInfoP, 0x0, sizeof(gemUniPairInfo));

    gemUniPairInfo.uniOid = uniOid;
    gemUniPairInfo.uniMeId = uniMeId;
    count = omciDm_travCompActGemUniLListByGem(gemMeId, copyGemUniPairFunc,
      uniCmpFunc, &gemUniPairInfo);
    if (count == 1)
    {
        memcpy(gemUniPairInfoP, &gemUniPairInfo, sizeof(gemUniPairInfo));
    }
    else if (count > 1)
    {
        omciLog_error("Unexpected multiple UNI entries for GEM %d, uni(%u,%u)",
          gemMeId, uniOid, uniMeId);
    }

    return ((count == 0) ? FALSE : TRUE);
}

/*****************************************************************************
*  FUNCTION:  brgMeIdCmpFunc
*  PURPOSE:   Check whether an GEM/UNI pair matches with the given MAC bridge
              oid and ME id.
*  PARAMETERS:
*      infoP - pointer to the GEM/UNI pair data.
*      ctxP - pointer to the input data.
*  RETURNS:
*      TRUE on match, FALSE otherwise.
*  NOTES:
*      None.
*****************************************************************************/
static UBOOL8 brgMeIdCmpFunc(OmciDmGemUniPairInfo *infoP, void *ctxP)
{
    OmciObjKey *brgKeyP = (OmciObjKey*)ctxP;
    UBOOL8 found = FALSE;

    found = ((infoP->brgOid == brgKeyP->oid) &&
      (infoP->brgMeId == brgKeyP->meId));

    return found;
}

/*****************************************************************************
*  FUNCTION:  mibUtil_isBrgLinkedWithAnyGem
*  PURPOSE:   Find whether the specified bridge is linked with any GEM ports.
*  PARAMETERS:
*      brgObKeyP - pointer to the bridge object oid and ME id.
*  RETURNS:
*      TRUE if the bridge is linked with any gem port, FALSE otherwise.
*  NOTES:
*      None.
*****************************************************************************/
UBOOL8 mibUtil_isBrgLinkedWithAnyGem(OmciObjKey *brgObKeyP)
{
    UINT32 matched = 0;

    retOnCondLogErrMsgRc((brgObKeyP == NULL), "brgObKeyP is NULL", FALSE);

    matched = omciDm_travCompActGemUniLList(NULL, brgMeIdCmpFunc, brgObKeyP);

    return ((matched > 0) ? TRUE : FALSE);
}

/*****************************************************************************
*  FUNCTION:  mibUtil_findLinkedMe
*  PURPOSE:   Get the linked object key from the given linker object key.
*  PARAMETERS:
*      linkerObjKeyP - pointer to the linker object key.
*      linkedObjKeyP - pointer to the linked object key.
*  RETURNS:
*      CmsRet.
*  NOTES:
*      None.
*****************************************************************************/
CmsRet mibUtil_findLinkedMe(const OmciObjKey *linkerObjKeyP,
  OmciObjKey *linkedObjKeyP)
{
    CmsRet ret = CMSRET_OBJECT_NOT_FOUND;
    OmciObjKey linkedMes[OMCI_LINKED_ME_NUM_4] = {0};
    UINT32 count;
    UINT32 idx;

    count = omciDm_getLinkedMeList(linkerObjKeyP->oid, linkerObjKeyP->meId,
      &linkedMes[0], OMCI_LINKED_ME_NUM_4);
    if (count == 0)
    {
        return CMSRET_OBJECT_NOT_FOUND;
    }

    for (idx = 0; idx < count; idx++)
    {
        if (linkedMes[idx].oid == linkedObjKeyP->oid)
        {
            linkedObjKeyP->meId = linkedMes[idx].meId;
            ret = CMSRET_SUCCESS;
            break;
        }
    }

    return ret;
}

/*****************************************************************************
*  FUNCTION:  mibUtil_getBridgeOidMeIdFromUniMeId
*  PURPOSE:   Find linked MAC bridge or Mapper from the given UNI port.
*  PARAMETERS:
*      uniOid - UNI oid.
*      uniMeId - UNI ME id.
*      brgMapperOidP - bridge or mapper oid.
*      brgMapperMeIdP - bridge or mapper ME id.
*  RETURNS:
*      CmsRet.
*  NOTES:
*      None.
*****************************************************************************/
CmsRet mibUtil_getBridgeOidMeIdFromUniMeId(UINT16 uniOid, UINT32 uniMeId,
  UINT32 *brgMapperOidP, UINT32 *brgMapperMeIdP)
{
    OmciObjKey linker = {0};
    OmciObjKey linked = {0};
    CmsRet ret = CMSRET_OBJECT_NOT_FOUND;

    /* Search MAC bridge service profile ME instance linked with UNI. */
    linker.oid = uniOid;
    linker.meId = uniMeId;
    linked.oid = MDMOID_MAC_BRIDGE_SERVICE_PROFILE;
    ret = mibUtil_findLinkedMe(&linker, &linked);
    if (ret == CMSRET_SUCCESS)
    {
        testSetPtr(brgMapperOidP, MDMOID_MAC_BRIDGE_SERVICE_PROFILE);
        testSetPtr(brgMapperMeIdP, linked.meId);
        goto out1;
    }

    /* Search Mapper service profile ME instance linked with UNI. */
    linker.oid = uniOid;
    linker.meId = uniMeId;
    linked.oid = MDMOID_MAPPER_SERVICE_PROFILE;
    ret = mibUtil_findLinkedMe(&linker, &linked);
    if (ret == CMSRET_SUCCESS)
    {
        testSetPtr(brgMapperOidP, MDMOID_MAPPER_SERVICE_PROFILE);
        testSetPtr(brgMapperMeIdP, linked.meId);
    }

out1:
    omciDebugPrint(OMCI_DEBUG_MODULE_MODEL,
      "===> mibUtil_getBridgeOidMeIdFromUniMeId, "
      "UNI oidMeId(%u,%u), bridge oidMeId(%u,%u), ret=%d\n",
      uniOid, uniMeId, getMeIdFromPtr(brgMapperOidP),
      getMeIdFromPtr(brgMapperMeIdP), ret);

    return ret;
}

/*****************************************************************************
*  FUNCTION:  mibUtil_getBridgePortMeIdFromUniMeId
*  PURPOSE:   Get linked MAC bridge port object from the given UNI ME id.
*  PARAMETERS:
*      uniOid - UNI oid.
*      uniMeId - UNI ME id.
*      bpcdMeIdP - pointer to the MAC bridge port ME id.
*  RETURNS:
*      CmsRet.
*  NOTES:
*      None.
*****************************************************************************/
CmsRet mibUtil_getBridgePortMeIdFromUniMeId(UINT16 uniOid, UINT32 uniMeId,
  UINT32 *bpcdMeIdP)
{
    OmciObjKey linker = {0};
    OmciObjKey linked = {0};
    CmsRet ret = CMSRET_OBJECT_NOT_FOUND;

    /* Search MAC BCPD ME instance linked with UNI. */
    linker.oid = uniOid;
    linker.meId = uniMeId;
    linked.oid = MDMOID_MAC_BRIDGE_PORT_CONFIG_DATA;
    ret = mibUtil_findLinkedMe(&linker, &linked);
    if (ret == CMSRET_SUCCESS)
    {
        testSetPtr(bpcdMeIdP, linked.meId);
    }

    omciDebugPrint(OMCI_DEBUG_MODULE_MODEL,
      "===> mibUtil_getBridgePortMeIdFromUniMeId, "
      "UNI oidMeId(%u,%u), portMeId=%d, ret=%d\n",
      uniOid, uniMeId, getMeIdFromPtr(bpcdMeIdP), ret);

    return ret;
}

/*****************************************************************************
*  FUNCTION:  mibUtil_getExtVlanOperMeIdFromUniMeId
*  PURPOSE:   Get linked extended VLAN object from the given UNI ME id.
*  PARAMETERS:
*      uniOid - UNI oid.
*      uniMeId - UNI ME id.
*      extVlanMeIdP - pointer to the extended VLAN ME id.
*  RETURNS:
*      CmsRet.
*  NOTES:
*      None.
*****************************************************************************/
CmsRet mibUtil_getExtVlanOperMeIdFromUniMeId(UINT16 uniOid, UINT32 uniMeId,
  UINT32 *extVlanMeIdP)
{
    OmciObjKey linker = {0};
    OmciObjKey linked = {0};
    CmsRet ret = CMSRET_OBJECT_NOT_FOUND;

    /* Search XVLAN ME instance linked with UNI. */
    linker.oid = uniOid;
    linker.meId = uniMeId;
    linked.oid = MDMOID_EXTENDED_VLAN_TAGGING_OPERATION_CONFIGURATION_DATA;
    ret = mibUtil_findLinkedMe(&linker, &linked);
    if (ret == CMSRET_SUCCESS)
    {
        testSetPtr(extVlanMeIdP, linked.meId);
        goto out1;
    }

    /*
     * If XVLAN ME instance on UNI is not found, search it on
     * MAC bridge port linked with UNI.
     */
    linker.oid = uniOid;
    linker.meId = uniMeId;
    linked.oid = MDMOID_MAC_BRIDGE_PORT_CONFIG_DATA;
    ret = mibUtil_findLinkedMe(&linker, &linked);
    if (ret != CMSRET_SUCCESS)
    {
        goto out1;
    }

    linker.oid = MDMOID_MAC_BRIDGE_PORT_CONFIG_DATA;
    linker.meId = linked.meId;
    linked.oid = MDMOID_EXTENDED_VLAN_TAGGING_OPERATION_CONFIGURATION_DATA;
    ret = mibUtil_findLinkedMe(&linker, &linked);
    if (ret == CMSRET_SUCCESS)
    {
        testSetPtr(extVlanMeIdP, linked.meId);
        goto out1;
    }

out1:
    omciDebugPrint(OMCI_DEBUG_MODULE_MODEL,
      "===> mibUtil_getExtVlanOperMeIdFromUniMeId, UNI oidMeId(%u,%u), "
      "extVlanMeId=%d, ret=%d\n",
       uniOid, uniMeId, getMeIdFromPtr(extVlanMeIdP), ret);

    return ret;
}

/*****************************************************************************
*  FUNCTION:  mibUtil_getVlanOperMeIdFromUniMeId
*  PURPOSE:   Get linked simple VLAN object from the given UNI ME id.
*  PARAMETERS:
*      uniOid - UNI oid.
*      uniMeId - UNI ME id.
*      vlanMeIdP - pointer to the simple VLAN ME id.
*  RETURNS:
*      CmsRet.
*  NOTES:
*      None.
*****************************************************************************/
CmsRet mibUtil_getVlanOperMeIdFromUniMeId(UINT16 uniOid, UINT32 uniMeId,
  UINT32 *vlanMeIdP)
{
    OmciObjKey linker = {0};
    OmciObjKey linked = {0};
    CmsRet ret = CMSRET_OBJECT_NOT_FOUND;

    /* Search VLAN ME instance linked with UNI. */
    linker.oid = uniOid;
    linker.meId = uniMeId;
    linked.oid = MDMOID_VLAN_TAGGING_OPERATION_CONFIGURATION_DATA;
    ret = mibUtil_findLinkedMe(&linker, &linked);
    if (ret == CMSRET_SUCCESS)
    {
        testSetPtr(vlanMeIdP, linked.meId);
        goto out1;
    }

    /*
     * If VLAN ME instance on UNI is not found, search it on
     * MAC bridge port linked with UNI.
     */
    linker.oid = uniOid;
    linker.meId = uniMeId;
    linked.oid = MDMOID_MAC_BRIDGE_PORT_CONFIG_DATA;
    ret = mibUtil_findLinkedMe(&linker, &linked);
    if (ret != CMSRET_SUCCESS)
    {
        goto out1;
    }

    linker.oid = MDMOID_MAC_BRIDGE_PORT_CONFIG_DATA;
    linker.meId = linked.meId;
    linked.oid = MDMOID_VLAN_TAGGING_OPERATION_CONFIGURATION_DATA;
    ret = mibUtil_findLinkedMe(&linker, &linked);
    if (ret == CMSRET_SUCCESS)
    {
        testSetPtr(vlanMeIdP, linked.meId);
        goto out1;
    }

out1:
    omciDebugPrint(OMCI_DEBUG_MODULE_MODEL,
      "===> mibUtil_getVlanOperMeIdFromUniMeId, UNI oidMeId(%u,%u), "
      "vlanMeId=%d, ret=%d\n",
      uniOid, uniMeId, getMeIdFromPtr(vlanMeIdP), ret);

    return ret;
}

/*****************************************************************************
*  FUNCTION:  validateDscpToPbits
*  PURPOSE:   Validate the DSCP-2-PBIT array.
*  PARAMETERS:
*      dscpToPbit - pointer to DSCP2PBIT array.
*  RETURNS:
*      CmsRet.
*  NOTES:
*      None.
*****************************************************************************/
static CmsRet validateDscpToPbits(UINT8 *dscpToPbitP)
{
    UINT32 i = 0;
    UBOOL8 isValidDscpToPbits = TRUE;

    for (i = 0; i < OMCI_DSCP_NUM_MAX; i++)
    {
        if (dscpToPbitP[i] >= OMCI_FILTER_PRIO_NONE)
        {
            isValidDscpToPbits = FALSE;
            break;
        }
    }

    return (isValidDscpToPbits == TRUE) ? CMSRET_SUCCESS :
      CMSRET_INVALID_PARAM_VALUE;
}

/*****************************************************************************
*  FUNCTION:  mibUtil_getDscpToPbitFromUniMeId
*  PURPOSE:   Get DscpToPbitInfo in the Extended VLAN ME from the given UNI.
*  PARAMETERS:
*      uniOid - UNI oid.
*      uniMeId - UNI ME id.
*      dscpToPbitCfgP - pointer to OmciDscpPbitMappingInfo_t.
*  RETURNS:
*      CmsRet.
*  NOTES:
*      None.
*****************************************************************************/
CmsRet mibUtil_getDscpToPbitFromUniMeId(UINT16 uniOid, UINT32 uniMeId,
  OmciDscpPbitMappingInfo_t *dscpToPbitCfgP)
{
    UINT32 vlanMeId;
    ExtendedVlanTaggingOperationConfigurationDataObject *xVlanObjP = NULL;
    CmsRet ret = CMSRET_OBJECT_NOT_FOUND;

    retOnCondLogErrMsgRc((dscpToPbitCfgP == NULL),
      "dscpToPbitCfgP is NULL", CMSRET_INVALID_ARGUMENTS);

    ret = mibUtil_getExtVlanOperMeIdFromUniMeId(uniOid, uniMeId, &vlanMeId);
    if (ret == CMSRET_SUCCESS)
    {
        if (mibWrapper_getObjByOidMeId(
          MDMOID_EXTENDED_VLAN_TAGGING_OPERATION_CONFIGURATION_DATA,
          vlanMeId, (void**)&xVlanObjP, NULL) == TRUE)
        {
            ret = rutMib_getDscpToPbitFromExtendedVlan(xVlanObjP, dscpToPbitCfgP);
            mibWrapper_checkAndFreeObj(xVlanObjP);

            ret = (ret != CMSRET_SUCCESS) ? ret :
              validateDscpToPbits(dscpToPbitCfgP->dscpToPbit);
        }
        else
        {
            ret = CMSRET_OBJECT_NOT_FOUND;
        }
    }

    omciDebugPrint(OMCI_DEBUG_MODULE_MODEL,
      "===> mibUtil_getDscpToPbitFromUniMeId, UNI oidMeId(%u,%u), ret=%d\n",
      uniOid, uniMeId, ret);

    return ret;
}

/*****************************************************************************
*  FUNCTION:  getPbitsFromMapper
*  PURPOSE:   Get pbits array from the given GEM IWTP and Mapper.
*  PARAMETERS:
*      tpMeId - GEM IWTP ME id.
*      mapper - pointer to MapperServiceProfileObject.
*      pbits - pointer to returned pbits array.
*  RETURNS:
*      UBOOL8.
*  NOTES:
*      None.
*****************************************************************************/
static UBOOL8 getPbitsFromMapper(UINT16 tpMeId, MapperServiceProfileObject *objP,
  UINT8 *pbits)
{
    UBOOL8 found = FALSE;
    UINT32 i = 0;

    for (i = OMCI_FILTER_PRIO_MIN; i <= OMCI_FILTER_PRIO_MAX; i++)
    {
        if (mibUtil_getMapperIwtpEntry(objP, i) == tpMeId)
        {
            pbits[i] = i;
            found = TRUE;
        }
    }

    return found;
}

/*****************************************************************************
*  FUNCTION:  mibUtil_getUniLinkedMes
*  PURPOSE:   Get MEs related to a UNI port ME.
*  PARAMETERS:
*      uniOid - UNI oid.
*      uniMeId - UNI ME id.
*      mapperMeIdP - pointer to returned Mapper ME id.
*      bpcdMeIdP - pointer to returned MAC bridge port ME id.
*      mbspMeIdP - pointer to returned MAC bridge ME id.
*      extVlanMeIdP - pointer to returned ext VLAN ME id.
*      vlanMeIdP - pointer to returned simple VLAN ME id.
*  RETURNS:
*      TRUE if either Mapper or MAC bridge port is found.
*  NOTES:
*      None.
*****************************************************************************/
UBOOL8 mibUtil_getUniLinkedMes(UINT16 uniOid, UINT16 uniMeId, UINT16 *mapperMeIdP,
  UINT16 *bpcdMeIdP, UINT16 *mbspMeIdP, UINT16 *extVlanMeIdP, UINT16 *vlanMeIdP)
{
    OmciObjKey linkedMes[OMCI_LINKED_ME_NUM_4] = {0};
    UINT32 count;
    UINT32 idx;
    UINT16 vlanMeId, extVlanMeId, mapperMeId, bpcdMeId, mbspMeId;
    UINT32 tmpMeId;
    UBOOL8 found = FALSE;

    vlanMeId = extVlanMeId = mapperMeId = bpcdMeId = mbspMeId = INVALID_MEID;
    tmpMeId = INVALID_MEID;

    /* Find MEs linked with the UNI. */
    count = omciDm_getLinkedMeList(uniOid, uniMeId, &linkedMes[0],
      OMCI_LINKED_ME_NUM_4);
    for (idx = 0; idx < count; idx++)
    {
        if (linkedMes[idx].oid == MDMOID_MAPPER_SERVICE_PROFILE)
        {
            mapperMeId = linkedMes[idx].meId;
        }
        if (linkedMes[idx].oid == MDMOID_MAC_BRIDGE_PORT_CONFIG_DATA)
        {
            bpcdMeId = linkedMes[idx].meId;
        }
        if (linkedMes[idx].oid == MDMOID_MAC_BRIDGE_SERVICE_PROFILE)
        {
            mbspMeId = linkedMes[idx].meId;
        }
    }

    /*
     * extVlanMe and vlanMe do not co-exist on a single UNI. This lookup is
     * keyed only by uniOid/uniMeId (loop-invariant), so it belongs outside
     * the linkedMes loop above instead of being redone once per entry.
     */
    if (mibUtil_getExtVlanOperMeIdFromUniMeId(uniOid, uniMeId, &tmpMeId)
      == CMSRET_SUCCESS)
    {
        extVlanMeId = tmpMeId;
    }
    else if (mibUtil_getVlanOperMeIdFromUniMeId(uniOid, uniMeId, &tmpMeId)
      == CMSRET_SUCCESS)
    {
        vlanMeId = tmpMeId;
    }

    /* Check if a MAC bridge port or a Mapper is found. */
    found = ((mapperMeId != INVALID_MEID) || (bpcdMeId != INVALID_MEID)) ?
      TRUE : FALSE;

    /* Set the returned values. */
    testSetPtr(extVlanMeIdP, extVlanMeId);
    testSetPtr(vlanMeIdP, vlanMeId);
    testSetPtr(mapperMeIdP, mapperMeId);
    testSetPtr(bpcdMeIdP, bpcdMeId);
    testSetPtr(mbspMeIdP, mbspMeId);

    omciDebugPrint(OMCI_DEBUG_MODULE_MODEL,
      "===> mibUtil_getUniLinkedMes(%u,%u) "
      "mapperMeId=%u, bpcdMeId=%u, mbspMeId=%u, extVlanMeId=%u, vlanMeId=%u, "
      "found=%d\n",
      uniOid, uniMeId, mapperMeId, bpcdMeId, mbspMeId, extVlanMeId,
      vlanMeId, found);

    return found;
}

/*****************************************************************************
*  FUNCTION:  mibUtil_getGemLinkedMes
*  PURPOSE:   Get MEs related to a GEM port ME instance.
*  PARAMETERS:
*      gemMeId - GEM port ME id.
*      inMbspMeIdP - pointer to the input MAC bridge ME id. A GEM port may be
*        linked with multiple MAC bridges (and corresponding multiple MAC
*        bridge ports). This parameter specifies which MAC bridge to look into.
*      iwtpMeIdP - pointer to returned GEM IWTP ME id.
*      miwtpMeIdP - pointer to returned multicast GEM IWTP ME id.
*      mapperMeIdP - pointer to returned Mapper ME id.
*      bpcdMeIdP - pointer to returned MAC bridge port ME id.
*      mbspMeIdP - pointer to returned MAC bridge ME id.
*  RETURNS:
*      TRUE if either Mapper or MAC bridge port is found.
*  NOTES:
*****************************************************************************/
UBOOL8 mibUtil_getGemLinkedMes(UINT16 gemMeId, UINT16 *inMbspMeIdP,
  UINT16 *iwtpMeIdP, UINT16 *miwtpMeIdP, UINT16 *mapperMeIdP,
  UINT16 *bpcdMeIdP, UINT16 *mbspMeIdP)
{
    OmciObjKey linkedMes[OMCI_LINKED_ME_NUM_4] = {0};
    OmciObjKey iwtpLinkedMes[OMCI_LINKED_ME_NUM_16] = {0};
    UINT32 count;
    UINT32 idx;
    UINT16 iwtpMeId, mapperMeId, bpcdMeId, mbspMeId, iwtpOid;
    UBOOL8 isGemMcast = FALSE;
    UBOOL8 found = FALSE;
    UBOOL8 bpcdMeIdFound = FALSE;

    iwtpMeId = mapperMeId = bpcdMeId = mbspMeId = INVALID_MEID;

    /* Find GEM IWTP linked with GEM port. */
    count = omciDm_getLinkedMeList(MDMOID_GEM_PORT_NETWORK_CTP, gemMeId,
      &linkedMes[0], OMCI_LINKED_ME_NUM_4);
    for (idx = 0; idx < count; idx++)
    {
        if ((linkedMes[idx].oid == MDMOID_GEM_INTERWORKING_TP) ||
          (linkedMes[idx].oid == MDMOID_MULTICAST_GEM_INTERWORKING_TP))
        {
            iwtpMeId = linkedMes[idx].meId;
            if (linkedMes[idx].oid == MDMOID_MULTICAST_GEM_INTERWORKING_TP)
            {
                isGemMcast = TRUE;
            }
            break;
        }
    }

    /* If GEM IWTP is not found, quit any further processing. */
    if (iwtpMeId == INVALID_MEID)
    {
        goto out1;
    }

    /* Find Mapper, MAC bridge port, and MAC bridge linked with GEM IWTP. */
    iwtpOid = (isGemMcast == FALSE) ? MDMOID_GEM_INTERWORKING_TP :
      MDMOID_MULTICAST_GEM_INTERWORKING_TP;
    count = omciDm_getLinkedMeList(iwtpOid, iwtpMeId, &iwtpLinkedMes[0],
      OMCI_LINKED_ME_NUM_16);

    /*
     * A bi-directional GEM port may be linked with a mapper, or MAC bridge and
     * MAC bridge port pair. A broadcast GEM or multicast GEM may be linked
     * with multiple MAC bridges. Log an error if inMbspMeIdP is NULL, and
     * count > 2, and the caller function expects a single returned MAC bridge
     * port or MAC bridge.
     */
    if ((inMbspMeIdP == NULL) && (count > 2) && ((bpcdMeIdP != NULL) ||
      (mbspMeIdP != NULL)))
    {
        omciLog_error("GEM IWTP ME oidMeId(%u,%u) has %u linked MEs, "
          "but the input MAC bridge is empty", iwtpOid, iwtpMeId,
          count);
        goto out1;
    }

    for (idx = 0; idx < count; idx++)
    {
        if (iwtpLinkedMes[idx].oid == MDMOID_MAPPER_SERVICE_PROFILE)
        {
            mapperMeId = iwtpLinkedMes[idx].meId;
        }

        if (iwtpLinkedMes[idx].oid == MDMOID_MAC_BRIDGE_PORT_CONFIG_DATA)
        {
            if ((inMbspMeIdP != NULL) && (*inMbspMeIdP != INVALID_MEID))
            {
                OmciObjKey linker = {0};
                OmciObjKey linked = {0};
                CmsRet ret = CMSRET_OBJECT_NOT_FOUND;

                /*
                 * The MAC bridge service profile ME id is available
                 * from the input - Use mbpcd oidMeId to search for the mbsp
                 * linked with this mbpcd, if found, verify the linked mbsp
                 * ME id = input MAC bridge service profile ME id. This is
                 * a sanity check to make sure the OMCI MIB and the internal
                 * meta data are consistent.
                 */
                linker.oid = iwtpLinkedMes[idx].oid;
                linker.meId = iwtpLinkedMes[idx].meId;
                linked.oid = MDMOID_MAC_BRIDGE_SERVICE_PROFILE;
                ret = mibUtil_findLinkedMe(&linker, &linked);
                if ((ret == CMSRET_SUCCESS) && (*inMbspMeIdP == linked.meId))
                {
                    /* Sanity check OK. */
                    bpcdMeId = iwtpLinkedMes[idx].meId;
#ifdef OMCIWA_ALLOW_MEID_FFFF
                    if ((bpcdMeId == INVALID_MEID) && (isGemMcast == TRUE))
                    {
                        bpcdMeIdFound = TRUE;
                        omciLog_notice("\nThe OLT uses 0xffff for "
                          "MacBridgePortConfigData ME linked with multicast "
                          "GEM IWTP ME oidMeId(%u,%u)", iwtpOid, iwtpMeId);
                    }
#endif /* OMCIWA_ALLOW_MEID_FFFF */
                }
            }
            else
            {
                /*
                 * The MAC bridge service profile ME id is not available
                 * from the input - do not perform sanity check, use
                 * the iwtpLinkedMes[] result directly.
                 */
                bpcdMeId = iwtpLinkedMes[idx].meId;
            }
        }

        if (iwtpLinkedMes[idx].oid == MDMOID_MAC_BRIDGE_SERVICE_PROFILE)
        {
            if ((inMbspMeIdP != NULL) && (*inMbspMeIdP != INVALID_MEID))
            {
                if (*inMbspMeIdP == iwtpLinkedMes[idx].meId)
                {
                    mbspMeId = iwtpLinkedMes[idx].meId;
                }
            }
            else
            {
                mbspMeId = iwtpLinkedMes[idx].meId;
            }
        }

        /* Found mapper or MAC bridge, no need to continue. */
        if (((isBpcdMeIdFound(bpcdMeId, bpcdMeIdFound) != FALSE) &&
          (mbspMeId != INVALID_MEID)) || (mapperMeId != INVALID_MEID))
        {
            break;
        }
    }

    /* Stop the look up if MAC bridge port is found, or mapper is not found. */
    if ((isBpcdMeIdFound(bpcdMeId, bpcdMeIdFound) != FALSE) ||
      (mapperMeId == INVALID_MEID))
    {
        goto out1;
    }

    /* Find MAC bridge port and MAC bridge linked with Mapper. */
    count = omciDm_getLinkedMeList(MDMOID_MAPPER_SERVICE_PROFILE, mapperMeId,
      &linkedMes[0], OMCI_LINKED_ME_NUM_4);
    for (idx = 0; idx < count; idx++)
    {
        if (linkedMes[idx].oid == MDMOID_MAC_BRIDGE_PORT_CONFIG_DATA)
        {
            bpcdMeId = linkedMes[idx].meId;
        }
        if (linkedMes[idx].oid == MDMOID_MAC_BRIDGE_SERVICE_PROFILE)
        {
            mbspMeId = linkedMes[idx].meId;
        }
    }

out1:
    /* Check if a MAC bridge port or a Mapper is found. */
    found = ((isBpcdMeIdFound(bpcdMeId, bpcdMeIdFound) != FALSE) ||
      (mapperMeId != INVALID_MEID)) ? TRUE : FALSE;

    /* Set the returned values. */
    if (isGemMcast == FALSE)
    {
        testSetPtr(iwtpMeIdP, iwtpMeId);
    }
    else
    {
        testSetPtr(miwtpMeIdP, iwtpMeId);
    }

    testSetPtr(mapperMeIdP, mapperMeId);
    testSetPtr(bpcdMeIdP, bpcdMeId);
    testSetPtr(mbspMeIdP, mbspMeId);

    omciDebugPrint(OMCI_DEBUG_MODULE_MODEL,
      "===> mibUtil_getGemLinkedMes(), mcast=%u, "
      "gemMeId=%d, iwtpMeId=%u, mapperMeId=%u, bpcdMeId=%u, mbspMeId=%u, "
      "found=%d\n",
      isGemMcast, gemMeId, iwtpMeId, mapperMeId, bpcdMeId, mbspMeId, found);

    return found;
}

/*****************************************************************************
*  FUNCTION:  mibUtil_getPbitsFromGemPort
*  PURPOSE:   Get related mapper pbits from the given GEM port ME id.
*  PARAMETERS:
*      gemMeId - GEM port ME id.
*      pbits - pointer to returned pbits array.
*      mapperMeIdP - pointer to the returned Mapper ME id.
*  RETURNS:
*      CmsRet.
*  NOTES:
*      None.
*****************************************************************************/
CmsRet mibUtil_getPbitsFromGemPort(UINT16 gemMeId, UINT8 *pbits,
  UINT32 *mapperMeIdP)
{
    UINT16 mapperMeId = INVALID_MEID, iwtpMeId = INVALID_MEID;
    MapperServiceProfileObject *mapperObjP = NULL;
    CmsRet ret = CMSRET_OBJECT_NOT_FOUND;

    retOnCondLogErrMsgRc((pbits == NULL), "pbits is NULL",
      CMSRET_INVALID_ARGUMENTS);

    if ((mibUtil_getGemLinkedMes(gemMeId, NULL, &iwtpMeId, NULL, &mapperMeId,
      NULL, NULL) == TRUE) && (mapperMeId != INVALID_MEID))
    {
        if ((rutMib_getObjByOidMeId(MDMOID_MAPPER_SERVICE_PROFILE,
          mapperMeId, (void**)&mapperObjP) == TRUE) &&
          (getPbitsFromMapper(iwtpMeId, mapperObjP, pbits) == TRUE))
        {
            testSetPtr(mapperMeIdP, mapperMeId);
            ret = CMSRET_SUCCESS;
        }
        mibWrapper_checkAndFreeObj(mapperObjP);
    }

    omciDebugPrint(OMCI_DEBUG_MODULE_MODEL,
      "===> mibUtil_getPbitsFromGemPort, "
      "gemMeId=%u, iwtpMeId=%u, mapperMeId=%u, \n"
            "pbits=[%d|%d|%d|%d|%d|%d|%d|%d], ret=%d\n",
      gemMeId, iwtpMeId, getMeIdFromPtr(mapperMeIdP),
      pbits[0], pbits[1], pbits[2], pbits[3],
      pbits[4], pbits[5], pbits[6], pbits[7], ret);

    return ret;
}

/*****************************************************************************
*  FUNCTION:  mibUtil_getDscpToPbitFromGemPort
*  PURPOSE:   Get DscpToPbitInfo in the Mapper object related to the given
*             GemPortNetworkCtpObject.
*  PARAMETERS:
*      gemMeId - GEM port ME id.
*      dscpToPbitP - pointer to OmciDscpPbitMappingInfo_t.
*  RETURNS:
*      CmsRet.
*  NOTES:
*      None.
*****************************************************************************/
CmsRet mibUtil_getDscpToPbitFromGemPort(UINT16 gemMeId,
  OmciDscpPbitMappingInfo_t *dscpToPbitP)
{
    UINT16 mapperMeId = INVALID_MEID, iwtpMeId = INVALID_MEID;
    MapperServiceProfileObject *objP = NULL;
    CmsRet ret = CMSRET_OBJECT_NOT_FOUND;

    retOnCondLogErrMsgRc((dscpToPbitP == NULL), "dscpToPbitP is NULL",
      CMSRET_INVALID_ARGUMENTS);

    if ((mibUtil_getGemLinkedMes(gemMeId, NULL, &iwtpMeId, NULL, &mapperMeId,
      NULL, NULL) == TRUE) && (mapperMeId != INVALID_MEID))
    {
        if (rutMib_getObjByOidMeId(MDMOID_MAPPER_SERVICE_PROFILE, mapperMeId,
          (void**)&objP) == TRUE)
        {
            ret = rutMib_getDscpToPbitFromMapper(objP, dscpToPbitP);
            mibWrapper_checkAndFreeObj(objP);

            ret = (ret != CMSRET_SUCCESS) ? ret :
              validateDscpToPbits(dscpToPbitP->dscpToPbit);
        }
    }

    omciDebugPrint(OMCI_DEBUG_MODULE_MODEL,
      "===> mibUtil_getDscpToPbitFromGemPort, "
      "gemMeId=%d, option=%u, defaultPbit=%u, ret=%d\n",
      gemMeId, dscpToPbitP->unmarkedFrameOption,
      dscpToPbitP->defaultPBitMarking, ret);

    return ret;
}

/*****************************************************************************
*  FUNCTION:  mibUtil_getVlanFilterFromGem
*  PURPOSE:   Find linked VLAN filter ME from the given GEM port and bridge.
*  PARAMETERS:
*      gemMeId - GEM port ME id.
*      bridgeMeId - MAC bridge ME id.
*      objP - pointer to returned VLAN tagging filter ME instance.
*  RETURNS:
*      CmsRet.
*  NOTES:
*      None.
*****************************************************************************/
CmsRet mibUtil_getVlanFilterFromGem(UINT16 gemMeId, UINT16 bridgeMeId,
  void **objP)
{
    UINT16 bpcdMeId = INVALID_MEID, iwtpMeId = INVALID_MEID;
    VlanTaggingFilterDataObject *vtfObjP = NULL;
    CmsRet ret = CMSRET_OBJECT_NOT_FOUND;

    if ((mibUtil_getGemLinkedMes(gemMeId, &bridgeMeId, &iwtpMeId, NULL, NULL,
      &bpcdMeId, NULL) == TRUE) && (bpcdMeId != INVALID_MEID))
    {
        if (rutMib_getObjByOidMeId(MDMOID_VLAN_TAGGING_FILTER_DATA, bpcdMeId,
          (void**)&vtfObjP) == TRUE)
        {
            testSetPtr(objP, vtfObjP);
            ret = CMSRET_SUCCESS;
        }
    }

    omciDebugPrint(OMCI_DEBUG_MODULE_MODEL,
      "===> mibUtil_getVlanFilterFromGem, "
      "gemMeId=%d, bridgeMeId=%u, filterMeId=%u, ret=%d\n",
      gemMeId, bridgeMeId, bpcdMeId, ret);

    return ret;
}

/*****************************************************************************
*  FUNCTION:  mibUtil_getUniDsMcastTciInfo
*  PURPOSE:   Get DS multicast TCI data for the given UNI.
*  PARAMETERS:
*      uniOid - UNI OID.
*      uniMeId - UNI ME id.
*      bridgeOid - MAC bridge or Mapper oid.
*      bridgeMeId - MAC bridge or Mapper ME id.
*      dsMcastTciP - pointer to the multicast TCI data.
*  RETURNS:
*      CmsRet.
*  NOTES:
*      Multicast related MEs (such as MSCI) may be associated with a UNI-side
*      MAC bridge port (common case), or a Mapper (defined in G.988 but not
*      seen in deployment). This function supports the first case.
*****************************************************************************/
CmsRet mibUtil_getUniDsMcastTciInfo(UINT16 uniOid, UINT32 uniMeId,
  UINT16 bridgeOid, UINT32 bridgeMeId, OmciDsMcastTciInfo_t *dsMcastTciP)
{
    UINT8 dsTagType = OMCI_MCAST_DS_TAG_NONE;
    UINT16 dsMcastTci = 0;
    UINT32 vidListNum = 0;
    UINT16 vidList[MCAST_VID_LIST_MAX] = {0};
    CmsRet ret = CMSRET_SUCCESS;

    retOnCondLogErrMsgRc((dsMcastTciP == NULL), "dsMcastTciP is NULL",
      CMSRET_INVALID_ARGUMENTS);

    initMcastVidList(vidList);
    if (bridgeOid == MDMOID_MAC_BRIDGE_SERVICE_PROFILE)
    {
        /* Get the multicast VLAN info associated with the UNI. */
        ret = rutMib_getDsMcastTciFromBridgeMeId(bridgeMeId, &dsTagType,
          &dsMcastTci);
        if ((ret == CMSRET_SUCCESS) && (dsTagType != OMCI_MCAST_DS_TAG_NONE))
        {
            ret = rutMib_getMcastAclAniVidListFromUniMeId(uniOid, uniMeId,
              OMCI_MCAST_UNIVID_UNSPEC, TRUE, &vidListNum, &vidList[0]);
            if (ret != CMSRET_SUCCESS)
            {
                omciLog_debug("getMcastAclAniVidListFromUniMeId() failed, "
                  "UNI oidMeId(%u,%u), ret=%d",
                  uniOid, uniMeId, ret);
            }
        }
    }
    else
    {
        /* 1:M + multicast is not seen in deployment, skip. */
        omciLog_debug("Skip oidMeId(%u,%u), brgMapper(%u,%u) for multicast.",
          uniOid, uniMeId, bridgeOid, bridgeMeId);
    }

    dsMcastTciP->dsTagType = dsTagType;
    dsMcastTciP->dsMcastTci = dsMcastTci;
    dsMcastTciP->vidListNum = vidListNum;
    memcpy(&(dsMcastTciP->vidList), &vidList, sizeof(vidList));

    return ret;
}

/*****************************************************************************
*  FUNCTION:  mibUtil_buildEthServiceModelUniInfo
*  PURPOSE:   Build UNI information structure from the OMCI model. Save the
*             information in the data model for better lookup performance.
*  PARAMETERS:
*      uniOid - UNI OID.
*      uniMeId - UNI ME id.
*      uniInfoP - pointer to the UNI-side data.
*  RETURNS:
*      CmsRet.
*  NOTES:
*      None.
*****************************************************************************/
CmsRet mibUtil_buildEthServiceModelUniInfo(UINT16 uniOid, UINT32 uniMeId,
  OmciUniInfo_t *uniInfoP)
{
    UINT32 bridgeOid = 0;        /* MAC bridge or Mapper. */
    UINT32 bridgeMeId = 0;
    UINT32 bpcdMeId = 0;         /* MAC bridge port linked with the UNI. */
    int brgIdx = -1;
    char brgName[OMCI_BRNAME_LEN] = {0};
    OmciIfEndPt endPt = {0};
    OmciAniUniVifNames ctx = {0};
    CmsRet ret = CMSRET_SUCCESS;

    retOnCondLogErrMsgRc((uniInfoP == NULL), "uniInfoP is NULL",
      CMSRET_INVALID_ARGUMENTS);

    memset(uniInfoP, 0x0, sizeof(OmciUniInfo_t));

    /* Get MAC bridge or mapper associated with the UNI. */
    ret = mibUtil_getBridgeOidMeIdFromUniMeId(uniOid, uniMeId, &bridgeOid,
      &bridgeMeId);
    gotoOutOnErrMeKey("mibUtil_getBridgeOidMeIdFromUniMeId() failed",
      uniOid, uniMeId, ret, out);

    ret = mibUtil_getBridgeNameFromBrgMapperMeId(bridgeOid, bridgeMeId,
      brgName, &brgIdx);
    gotoOutOnErrMeKey("rutMib_getBridgeNameFromBrgMapperMeId() failed",
      uniOid, uniMeId, ret, out);

    if (bridgeOid == MDMOID_MAC_BRIDGE_SERVICE_PROFILE)
    {
        ret = mibUtil_getBridgePortMeIdFromUniMeId(uniOid,
          uniMeId, &bpcdMeId);
        gotoOutOnErrMeKey("mibUtil_getBridgePortMeIdFromUniMeId() failed",
          uniOid, uniMeId, ret, out);

        /* Set MAC limit associated with the UNI in uniInfoP. */
        uniInfoP->omciUniCfg.macLearningDepth = rutMib_getAttrValueInt(
          MDMOID_MAC_BRIDGE_PORT_CONFIG_DATA, bpcdMeId, "macLearningDepth");
        uniInfoP->omciUniCfg.hasMacLearningDepth = TRUE;
    }

    uniInfoP->uniOid = uniOid;
    uniInfoP->uniMeId = uniMeId;
    uniInfoP->bridgeOid = bridgeOid;
    uniInfoP->bridgeMeId = bridgeMeId;
    uniInfoP->bpcdMeId = bpcdMeId;
    uniInfoP->brgIdx = brgIdx;

    snprintf(uniInfoP->brgName, sizeof(uniInfoP->brgName), "%s", brgName);

    /* Set US multicast TCI configuration in uniInfoP. */
    uniInfoP->omciUniCfg.hasUsMcastTci = (rutMib_getUsMcastTciFromUniMeId(
      uniOid, uniMeId, OMCI_MCAST_UNIVID_UNSPEC,
      &(getUniUsMcastTciCfg(uniInfoP)->usTagType),
      &(getUniUsMcastTciCfg(uniInfoP)->usIgmpTci)) ==
      CMSRET_SUCCESS) ? TRUE : FALSE;

    /* Set DS multicast TCI associated with the UNI in uniInfoP. */
    uniInfoP->omciUniCfg.hasDsMcastTci = (mibUtil_getUniDsMcastTciInfo(
      uniOid, uniMeId, bridgeOid, bridgeMeId,
      &(uniInfoP->omciUniCfg.dsMcastTciCfg)) ==
      CMSRET_SUCCESS) ? TRUE : FALSE;

    /* Set IGMP rate limit associated with the UNI in uniInfoP. */
    if ((bridgeOid == MDMOID_MAC_BRIDGE_SERVICE_PROFILE) &&
      rutMib_getIgmpRateLimitFromUniMeId(uniOid, uniMeId,
      OMCI_MCAST_UNIVID_UNSPEC, &(uniInfoP->omciUniCfg.igmpRate))
      == CMSRET_SUCCESS)
    {
        uniInfoP->omciUniCfg.hasIgmpRateLimit = TRUE;
    }

    /* Set DSCP-to-pbit mapping configuration in uniInfoP. */
    uniInfoP->omciUniCfg.hasDscpToPbit = (mibUtil_getDscpToPbitFromUniMeId(
      uniOid, uniMeId, &(uniInfoP->omciUniCfg.dscpToPbitCfg)) ==
      CMSRET_SUCCESS) ? TRUE : FALSE;

    /* Set simple VLAN configuration in uniInfoP. */
    uniInfoP->omciUniCfg.hasSimpleVlan = (rutMib_getTagOperInfo(
      uniOid, uniMeId, &(uniInfoP->omciUniCfg.simpleVlanCfg)) ==
      CMSRET_SUCCESS) ? TRUE : FALSE;

    /* Set Extended VLAN configuration in uniInfoP. */
    uniInfoP->omciUniCfg.hasExtVlan = ((rutMib_allocExtTagOperInfo(
      uniOid, uniMeId, &(uniInfoP->omciUniCfg.extVlanCfg)) ==
      CMSRET_SUCCESS) && (uniInfoP->omciUniCfg.extVlanCfg.tagIsExisted
      == TRUE)) ? TRUE : FALSE;

    uniInfoP->omciUniCfg.isUniVeipUni = isUniVeip(uniOid, uniMeId);

    /* Get local settings. */
    uniInfoP->omciUniCfg.extVlanDefaultRuleMode =
      omciCfg_getExtVlanDefaultRuleMode();
    uniInfoP->omciUniCfg.extVlanLocalDsMode =
      omciCfg_getExtVlanLocalDsMode();

    /* Get network interfaces associated with the UNI. */

    ret = mibUtil_getUniPhyInfo(uniOid, uniMeId, &(endPt.phyPort));
    gotoOutOnErrMeKey("mibUtil_getUniPhyInfo() failed", uniOid, uniMeId,
      ret, out);

    gotoOutOnCondLogErr((omciGetVIfNamesCbFunc == NULL),
      "omciGetVIfNamesCbFunc is NULL", out);

    endPt.niType = OMCI_OBJTYPE_UNI;
    endPt.uniBrgId.id = bridgeMeId;
    snprintf(endPt.uniBrgId.name, sizeof(endPt.uniBrgId.name),
      "%s", brgName);
    initGetVifNamesCtx(ctx, uniInfoP->devInterface,
      sizeof(uniInfoP->devInterface),
      uniInfoP->vlanInterface,
      sizeof(uniInfoP->vlanInterface));

    ret = omciGetVIfNamesCbFunc(&endPt, &ctx);
    if (ret == CMSRET_SUCCESS)
    {
        /* Save uniInfoP for debugging purpose. */
        omciDm_setUniModelInfo(uniOid, uniMeId, uniInfoP);
    }
    else
    {
        omciLog_error("omciGetVIfNamesCbFunc() failed, ret=%d", ret);
    }

out:
    omciDebugPrint(OMCI_DEBUG_MODULE_MODEL,
      "===> mibUtil_buildEthServiceModelUniInfo, "
      "UNI oidMeId(%u,%u), bridgeMeId=%d, "
      "devIf=%s, vlanIf=%s, ret=%d\n",
      uniOid, uniMeId, uniInfoP->bridgeMeId,
      uniInfoP->devInterface, uniInfoP->vlanInterface, ret);

    return ret;
}

/*****************************************************************************
*  FUNCTION:  mibUtil_buildEthServiceModelAniInfo
*  PURPOSE:   Build ANI information structure from the OMCI MIB. Save the
*             information in the data model for better lookup performance.
*  PARAMETERS:
*      gemObjP - pointer to GEM port object.
*      uniOid - UNI OID.
*      uniMeId - UNI ME id.
*      gemMeIdListP - pointer to the list of MEs associated with the GEM.
*      uniMeIdListP - pointer to the list of MEs associated with the UNI.
*      aniPortP - pointer to the resulting ANI-side(GEM) port.
*      aniInfoP - pointer to the resulting ANI-side(GEM) data.
*  RETURNS:
*      CmsRet.
*  NOTES:
*      None.
*****************************************************************************/
CmsRet mibUtil_buildEthServiceModelAniInfo(const GemPortNetworkCtpObject *gemObjP,
  UINT16 uniOid, UINT32 uniMeId, OmciGemRelatedMeIdList_t *gemMeIdListP,
  OmciUniRelatedMeIdList_t *uniMeIdListP, OmciPhyInfo_t *aniPortP,
  OmciAniInfo_t *aniInfoP)
{
    OmciL2DataCfgGem_t *gemCfgP = NULL;
    OmciL2DataCfgAni_t *aniCfgP = NULL;
    OmciL2DataCfgAniUni_t *aniUniCfgP = NULL;
    OmciPhyInfo_t aniPhyInfo = {0};
    UBOOL8 found = FALSE;
    UINT16 gemMeId = MEID(gemObjP);
    OmciMapFilterModelType modelType = OMCI_MF_MODEL_NONE;
    UINT32 brgMapperMeId = 0, omciBrgMapperMeId = 0;
    OmciIfEndPt endPt = {0};
    OmciAniUniVifNames ctx = {0};
    CmsRet ret = CMSRET_SUCCESS;

    retOnCondLogErrMsgRc(((gemObjP == NULL) || (gemMeIdListP == NULL) ||
      (uniMeIdListP == NULL) || (aniPortP == NULL) || (aniInfoP == NULL)),
      "Invalid input", CMSRET_INVALID_ARGUMENTS);

    memset(aniPortP, 0x0, sizeof(OmciPhyInfo_t));
    memset(aniInfoP, 0x0, sizeof(OmciAniInfo_t));
    aniCfgP = &(aniInfoP->omciAniCfg);
    gemCfgP = &(aniInfoP->omciGemCfg);
    aniUniCfgP = &(aniInfoP->omciAniUniCfg);

    /* Build OmciGemRelatedMeIdList. */
    found = mibUtil_getGemLinkedMes(gemMeId, &(uniMeIdListP->mbspMeId),
      &(gemMeIdListP->iwtpMeId), &(gemMeIdListP->miwtpMeId),
      &(gemMeIdListP->mapperMeId), &(gemMeIdListP->bpcdMeId),
      &(gemMeIdListP->mbspMeId));
    if (found != TRUE)
    {
        /*
         * It is not common (but not an error) if a GEM is
         * created but not linked.
         */
        omciLog_debug("GEM oidMeId(%u,%u) not inPath, skip.",
          OID(gemObjP), gemMeId);
        goto out;
    }

    /* Set GEM port configuration data in aniInfoP. */

    ret = omciDm_getGemPhyInfo(gemMeId, &aniPhyInfo);
    gotoOutOnErrMeKey("omciDm_getGemPhyInfo", OID(gemObjP), gemMeId, ret, out);

    ret = omciDm_findGemEntry(gemMeId, &(gemCfgP->drvIdx),
      &(gemCfgP->usPQId), &(gemCfgP->dsPQId));
    gotoOutOnErrMeKey("omciDm_findGemEntry", OID(gemObjP), gemMeId, ret, out);

    memcpy(aniPortP, &aniPhyInfo, sizeof(aniPhyInfo));

    gemCfgP->gemMeId = gemMeId;
    gemCfgP->portId = gemObjP->portIdValue;
    gemCfgP->dir = gemObjP->direction;
    gemCfgP->portType = aniPhyInfo.gemPortType;
    gemCfgP->setDsQOption = omciCfg_getOnuOmciDsInvalidQueueAction();

    modelType = rutMib_getEthConnModel(uniOid, uniMeId, gemMeId,
      uniMeIdListP, gemMeIdListP);
    if (modelType == OMCI_MF_MODEL_NONE)
    {
        omciLog_debug("gem(%u,%u) and uni(%u,%u) not inPath, skip.",
          OID(gemObjP), gemMeId, uniOid, uniMeId);
          goto out;
    }

    aniUniCfgP->modelType = modelType;

    /* OMCI mapper is relevant to a unicast GEM port only. */
    if (aniPhyInfo.gemPortType == OMCI_SERVICE_UNICAST)
    {
        MapperServiceProfileObject *mapperObjP = NULL;

        initPbitsArray(aniCfgP->pbits);
        aniCfgP->hasPbits = FALSE;
        aniCfgP->hasDscpToPbit = FALSE;

        /*
         * gemMeIdListP->iwtpMeId/mapperMeId were already resolved above via
         * mibUtil_getGemLinkedMes(); fetch the Mapper object once here and
         * reuse it for both pbits and DSCP-to-pbit, instead of letting
         * mibUtil_getPbitsFromGemPort()/mibUtil_getDscpToPbitFromGemPort()
         * each independently re-resolve the same linked MEs and re-fetch
         * the same Mapper object.
         */
        if ((gemMeIdListP->mapperMeId != INVALID_MEID) &&
          (rutMib_getObjByOidMeId(MDMOID_MAPPER_SERVICE_PROFILE,
          gemMeIdListP->mapperMeId, (void**)&mapperObjP) == TRUE))
        {
            aniCfgP->hasPbits = (getPbitsFromMapper(gemMeIdListP->iwtpMeId,
              mapperObjP, aniCfgP->pbits) == TRUE) ? TRUE : FALSE;

            /* Set DSCP-to-pbit mapping configuration in aniInfoP. */
            ret = rutMib_getDscpToPbitFromMapper(mapperObjP,
              &(aniCfgP->dscpToPbitCfg));
            ret = (ret != CMSRET_SUCCESS) ? ret :
              validateDscpToPbits(aniCfgP->dscpToPbitCfg.dscpToPbit);
            aniCfgP->hasDscpToPbit = (ret == CMSRET_SUCCESS) ? TRUE : FALSE;

            mibWrapper_checkAndFreeObj(mapperObjP);
        }
    }

    /* Set brgMapper info in aniInfoP. */
    if ((modelType == OMCI_MF_MODEL_1_MAP) || (modelType == OMCI_MF_MODEL_N_MAP))
    {
        aniUniCfgP->brgMapper.oid = MDMOID_MAPPER_SERVICE_PROFILE;
        aniUniCfgP->brgMapper.meId = gemMeIdListP->mapperMeId;
        omciBrgMapperMeId = gemMeIdListP->mapperMeId;
    }
    else
    {
        aniUniCfgP->brgMapper.oid = MDMOID_MAC_BRIDGE_SERVICE_PROFILE;
        aniUniCfgP->brgMapper.meId = gemMeIdListP->mbspMeId;
        omciBrgMapperMeId = gemMeIdListP->mbspMeId;

        /* Get VLAN tagging filter configuration. Only applicable to bridge. */
        aniCfgP->hasTciFilter = (rutMib_allocTagFilterInfoFromGem(gemMeId,
          omciBrgMapperMeId, NULL, &(aniCfgP->vlanTciFilterInfo)) ==
          CMSRET_SUCCESS) ? TRUE : FALSE;
    }

    /* Set local settings in aniInfoP. */
    aniCfgP->tmOption = omciCfg_getOmciTmOption();
    aniCfgP->mapperDsMode = omciCfg_getMapperDsMode();

    /*
     * Assign brgMapperMeId with the real omciBrgMapperMeId only when UNI is
     * NOT VEIP. VEIP uses 0 in VEIP_PHY_INTERFACE and VEIP_DEV_INTERFACE.
     */
    if (isUniVeip(uniOid, uniMeId) == FALSE)
    {
        brgMapperMeId = omciBrgMapperMeId;
    }

    /* Get network interfaces associated with the ANI. */

    gotoOutOnCondLogErr((omciGetVIfNamesCbFunc == NULL),
      "omciGetVIfNamesCbFunc is NULL", out);

    endPt.niType = OMCI_OBJTYPE_ANI;
    endPt.phyPort.phyType = OMCI_PHY_GPON;
    endPt.phyPort.phyId = brgMapperMeId;
    endPt.aniDevId = brgMapperMeId;
    initGetVifNamesCtx(ctx, aniInfoP->palAniInfo.devInterface,
      sizeof(aniInfoP->palAniInfo.devInterface),
      aniInfoP->palAniInfo.vlanInterface,
      sizeof(aniInfoP->palAniInfo.vlanInterface));

    ret = omciGetVIfNamesCbFunc(&endPt, &ctx);
    gotoOutOnErrMeKey("omciGetVIfNamesCbFunc",
      OID(gemObjP), gemMeId, ret, out);

    aniInfoP->palAniInfo.defaultAniRulesCreated =
      (omciDm_getGemDevInterface(gemMeId,
      getAniDevInterface(aniInfoP))
      == CMSRET_SUCCESS) ? TRUE : FALSE;

    setDsGemRuleCreatedFlag(aniInfoP,
      omciDm_getGemDsRuleConfigedState(gemMeId));

    /*
     * Get the old/current palInfo, which can be used by PAL for clean up,
     * before configuring new rules.
     */
    {
        OmciAniUniPalInfo palInfo = {0};

        if (omciDm_getGemUniPairPalInfo(gemMeId, uniOid, uniMeId, &palInfo)
          == CMSRET_SUCCESS)
       {
           setAniUniNumOfDsRulesCurr(aniInfoP, palInfo.numOfDsRules);
           setAniUniNumOfDefDsRulesCurr(aniInfoP, palInfo.numOfDefDsRules);
       }
    }

    if (ret == CMSRET_SUCCESS)
    {
        /* Save aniInfoP for debugging purpose. */
        omciDm_setGemAniInfo(gemMeId, aniInfoP);
    }

out:
    omciDebugPrint(OMCI_DEBUG_MODULE_MODEL,
      "===> mibUtil_buildEthServiceModelAniInfo, "
      "gemMeId=%u, UNI oidMeId(%u,%u), hasPbits=%d, "
      "hasDscpToPbit=%d, hasTciFilter=%d\n",
      gemMeId, uniOid, uniMeId, aniCfgP->hasPbits, aniCfgP->hasDscpToPbit,
      aniCfgP->hasTciFilter);

    return ret;
}
