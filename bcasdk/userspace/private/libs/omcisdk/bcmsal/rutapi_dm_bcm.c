/***********************************************************************
 *
 *  Copyright (c) 2020 Broadcom
 *  All Rights Reserved
 *
<:label-BRCM:2020:proprietary:omcid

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
*      GPON data model implementation.
*
*      Notes:
*       - This file is related to GPON DB objects that are BCM specific,
*         it does not handle RDK GPON DM or BBF TR-181 XPON DM.
*         Functions in this file are common to CMS/BDK.
*
*****************************************************************************/

#if defined(OMCISAL_GPONDM_1)

/* ---- Include Files ----------------------------------------------------- */

#include "omcicfg_defs.h"
#include "omciobj_defs.h"
#include "omci_dm_res.h"
#include "owsvc_api.h"
#include "owrut_cmsdefs.h"
#include "owrut_proc.h"
#include "owrut_ldb.h"
#include "owrut_bcmapi.h"
#include "ponsys_api.h"

/* CMS/BDK-specific header files. */
#include "mdm_validstrings.h"
#include "cms_core.h"


/* ---- Private Constants and Types --------------------------------------- */

/* This structure must be aligned with the MDM object defined in mdm_object.h. */
typedef struct
{
    MdmObjectId _oid;
    UINT16 _sequenceNum;
    UINT32 managedEntityId;
} OmciGenMdmObject;


/* ---- Macro API definitions --------------------------------------------- */


/* ---- Private Function Prototypes --------------------------------------- */

/* Functions related to the OMCI data model exposed to the system. */
static void mapOmciObjToMdmObjIpHostConfigData(void *omciObj, void *mdmObj);
static void mapOmciObjToMdmObjBcmIpHostConfigData(void *omciObj, void *mdmObj);
static void mapOmciObjToMdmObjIpv6HostConfigData(void *omciObj, void *mdmObj);
static void mapOmciObjToMdmObjBcmIpv6HostConfigData(void *omciObj, void *mdmObj);
static void mapOmciObjToMdmObj(UINT32 oid, void *omciObj, void *mdmObj);
static void mapBcmPrivDataToMdmObj(UINT32 oid, void *bcmPrivData,
  void *mdmObj);
static UINT32 mapOmciToMdmExtOid(UINT32 oid);
static UBOOL8 isMdmObjectExisted(UINT32 oid, UINT32 meId);
static CmsRet addMdmObjectInstance(UINT32 mdmOid, UINT32 meId);
static CmsRet delMdmObjectInstance(UINT32 mdmOid, UINT32 meId);
static UBOOL8 checkAndInitTcontPoliciesAttr(BcmOmciConfigSystemObject *objP);
static void updateOmciCfgData(BcmOmciConfigSystemObject *srcP,
  OmciSysConf *dstP);


/* ---- Private Variables ------------------------------------------------- */


/* ---- Functions --------------------------------------------------------- */

/*****************************************************************************
*  FUNCTION:  mapOmciObjToMdmObjIpHostConfigData
*  PURPOSE:   Map the OMCI object to the corresponding MDM object.
*  PARAMETERS:
*      omciObj - pointer to the OMCI object.
*      mdmObj - pointer to the MDM object.
*  RETURNS:
*      None.
*  NOTES:
*      None.
*****************************************************************************/
static void mapOmciObjToMdmObjIpHostConfigData(void *omciObj, void *mdmObj)
{
    IpHostConfigDataObject *objOmciP = (IpHostConfigDataObject*)omciObj;
    BcmOmciRtdIpHostConfigDataObject *objMdmP =
      (BcmOmciRtdIpHostConfigDataObject*)mdmObj;

    objMdmP->ipOptions = objOmciP->ipOptions;
    CMSMEM_REPLACE_STRING_FLAGS(objMdmP->ontId, objOmciP->ontId, 0);
    objMdmP->ipAddress = objOmciP->ipAddress;
    objMdmP->mask = objOmciP->mask;
    objMdmP->gateway = objOmciP->gateway;
    objMdmP->primaryDns = objOmciP->primaryDns;
    objMdmP->secondaryDns = objOmciP->secondaryDns;
    objMdmP->currentAddress = objOmciP->currentAddress;
    objMdmP->currentMask = objOmciP->currentMask;
    objMdmP->currentGateway = objOmciP->currentGateway;
    objMdmP->currentPrimaryDns = objOmciP->currentPrimaryDns;
    objMdmP->currentSecondaryDns = objOmciP->currentSecondaryDns;

    CMSMEM_REPLACE_STRING_FLAGS(objMdmP->domainName, objOmciP->domainName, 0);
    CMSMEM_REPLACE_STRING_FLAGS(objMdmP->hostName, objOmciP->hostName, 0);
}

/*****************************************************************************
*  FUNCTION:  mapOmciObjToMdmObjBcmIpHostConfigData
*  PURPOSE:   Map the OMCI object to the corresponding MDM object.
*  PARAMETERS:
*      omciObj - pointer to the OMCI object.
*      mdmObj - pointer to the MDM object.
*  RETURNS:
*      None.
*  NOTES:
*      None.
*****************************************************************************/
static void mapOmciObjToMdmObjBcmIpHostConfigData(void *omciObj, void *mdmObj)
{
    OmciDmIpHostPrivateData *objOmciP = (OmciDmIpHostPrivateData*)omciObj;
    BcmOmciRtdIpHostConfigDataExtObject *objMdmP =
      (BcmOmciRtdIpHostConfigDataExtObject*)mdmObj;

    objMdmP->connectionStatus = objOmciP->connectionStatus;
    objMdmP->dhcpcPid = objOmciP->dhcpcPid;
    CMSMEM_REPLACE_STRING_FLAGS(objMdmP->interfaceName, objOmciP->ifName, 0);
}

/*****************************************************************************
*  FUNCTION:  mapOmciObjToMdmObjIpv6HostConfigData
*  PURPOSE:   Map the OMCI object to the corresponding MDM object.
*  PARAMETERS:
*      omciObj - pointer to the OMCI object.
*      mdmObj - pointer to the MDM object.
*  RETURNS:
*      None.
*  NOTES:
*      None.
*****************************************************************************/
static void mapOmciObjToMdmObjIpv6HostConfigData(void *omciObj, void *mdmObj)
{
    Ipv6HostConfigDataObject *objOmciP = (Ipv6HostConfigDataObject*)omciObj;
    BcmOmciRtdIpv6HostConfigDataObject *objMdmP =
      (BcmOmciRtdIpv6HostConfigDataObject*)mdmObj;

    objMdmP->ipOptions = objOmciP->ipOptions;
    CMSMEM_REPLACE_STRING_FLAGS(objMdmP->onuId, objOmciP->onuId, 0);
    CMSMEM_REPLACE_STRING_FLAGS(objMdmP->ipv6Address, objOmciP->ipv6Address, 0);
    CMSMEM_REPLACE_STRING_FLAGS(objMdmP->defaultRouter, objOmciP->defaultRouter, 0);
    CMSMEM_REPLACE_STRING_FLAGS(objMdmP->primaryDns, objOmciP->primaryDns, 0);
    CMSMEM_REPLACE_STRING_FLAGS(objMdmP->secondaryDns, objOmciP->secondaryDns, 0);
    CMSMEM_REPLACE_STRING_FLAGS(objMdmP->duid, objOmciP->duid, 0);
    CMSMEM_REPLACE_STRING_FLAGS(objMdmP->onlinkPrefix, objOmciP->onlinkPrefix, 0);

    /* Refer to updateIPv6HostCurrentTablePtr() for the background. */
    CMSMEM_REPLACE_STRING_FLAGS(objMdmP->currentAddressTable,
      objOmciP->currentAddressTable, 0);
    CMSMEM_REPLACE_STRING_FLAGS(objMdmP->currentDefaultRouterTable,
      objOmciP->currentDefaultRouterTable, 0);
    CMSMEM_REPLACE_STRING_FLAGS(objMdmP->currentDnsTable,
      objOmciP->currentDnsTable, 0);
    CMSMEM_REPLACE_STRING_FLAGS(objMdmP->currentOnlinkPrefixTable,
      objOmciP->currentOnlinkPrefixTable, 0);
}

/*****************************************************************************
*  FUNCTION:  mapOmciObjToMdmObjBcmIpv6HostConfigData
*  PURPOSE:   Map the OMCI object to the corresponding MDM object.
*  PARAMETERS:
*      omciObj - pointer to the OMCI object.
*      mdmObj - pointer to the MDM object.
*  RETURNS:
*      None.
*  NOTES:
*      None.
*****************************************************************************/
static void mapOmciObjToMdmObjBcmIpv6HostConfigData(void *omciObj, void *mdmObj)
{
    OmciDmIpv6HostPrivateData *objOmciP = (OmciDmIpv6HostPrivateData*)omciObj;
    BcmOmciRtdIpv6HostConfigDataExtObject *objMdmP =
      (BcmOmciRtdIpv6HostConfigDataExtObject*)mdmObj;

    objMdmP->connectionStatus = objOmciP->connectionStatus;
    objMdmP->dhcpcPid = objOmciP->dhcpcPid;
    CMSMEM_REPLACE_STRING_FLAGS(objMdmP->interfaceName, objOmciP->ifName, 0);
    objMdmP->MFlag = objOmciP->MFlag;
    objMdmP->OFlag = objOmciP->OFlag;
}

/*****************************************************************************
*  FUNCTION:  mapOmciObjToMdmObj
*  PURPOSE:   Map the OMCI object to the corresponding MDM object.
*  PARAMETERS:
*      oid - OMCI object id.
*      omciObj - pointer to the OMCI object.
*      mdmObj - pointer to the MDM object.
*  RETURNS:
*      None.
*  NOTES:
*      This function is used to store a small set of the OMCI objects that
*      may be acccessed/updated by one or more external processes. OMCI only
*      updates the R/W attributes of a MDM object.
*****************************************************************************/
static void mapOmciObjToMdmObj(UINT32 oid, void *omciObj, void *mdmObj)
{
    switch (oid)
    {
        case MDMOID_IP_HOST_CONFIG_DATA:
            mapOmciObjToMdmObjIpHostConfigData(omciObj, mdmObj);
            break;
        case MDMOID_IPV6_HOST_CONFIG_DATA:
            mapOmciObjToMdmObjIpv6HostConfigData(omciObj, mdmObj);
            break;
        default:
            omciLog_error("Unknown oid=%d", oid);
            break;
    }
}

/*****************************************************************************
*  FUNCTION:  isMdmObjectExisted
*  PURPOSE:   Check whether the object instance has been created.
*  PARAMETERS:
*      oid - MDM object ID (not class ID).
*      meId - OMCI ME ID.
*  RETURNS:
*      UBOOL8.
*  NOTES:
*      None.
*****************************************************************************/
static UBOOL8 isMdmObjectExisted(UINT32 oid, UINT32 meId)
{
    CmsRet ret = CMSRET_SUCCESS;
    UBOOL8 found = FALSE;
    void *obj = NULL;
    InstanceIdStack iidStack = EMPTY_INSTANCE_ID_STACK;

    if ((ret = omciCmsAcquireLock()) != CMSRET_SUCCESS)
    {
        omciLog_error("failed to get lock, ret=%d", ret);
        return FALSE;
    }

    /* Search instance that has matched ME ID. */
    while ((!found) && (cmsObj_getNextFlags(oid, &iidStack,
      OGF_NO_VALUE_UPDATE, (void**)&obj) == CMSRET_SUCCESS))
    {
        found = (((OmciGenMdmObject*)obj)->managedEntityId == meId);
        cmsObj_free((void**)&obj);
    }

    omciCmsReleaseLock();

    return found;
}

/*****************************************************************************
*  FUNCTION:  checkAndInitTcontPoliciesAttr
*  PURPOSE:   Initialize tcontPolicies attribute.
*  PARAMETERS:
*      objP - pointer to BcmOmciConfigSystemObject object in MDM.
*  RETURNS:
*      UBOOL8. True if objP is updated.
*  NOTES:
*      None.
*****************************************************************************/
static UBOOL8 checkAndInitTcontPoliciesAttr(BcmOmciConfigSystemObject *objP)
{
    CmsRet ret = CMSRET_SUCCESS;
    UINT8  *tcontPoliciesBufP = NULL;
    UINT32 tcontPoliciesBufLen = 0;
    UINT32 bufSize = sizeof(UINT16) * get_rdpa_user_num_tconts();
    char *hexStr = NULL;
    UBOOL8 updated = FALSE;

    ret = cmsUtl_hexStringToBinaryBuf(objP->tcontPolicies, &tcontPoliciesBufP,
       &tcontPoliciesBufLen);
    if (ret != CMSRET_SUCCESS)
    {
        omciLog_error("Could not convert HEXBINARY omciSys.tcontPolicies,"
          "ret = %d", ret);
        goto out1;
    }

    /*
     * In case the T-CONT policy is not configured, use default setting:
     * Number of T-CONTs: OMCI_TCONT_DFLT
     * T-CONT policy: SP
     * Number of PQs per T-CONT: OMCI_DFLT_PQ_PER_TCONT
     */
    if (tcontPoliciesBufLen != bufSize)
    {
        UINT8 *newBufP = cmsMem_realloc(tcontPoliciesBufP, bufSize);

        if (newBufP == NULL)
        {
            omciLog_error("cmsMem_realloc(%u) failed for tcontPolicies", bufSize);
            goto out1;
        }
        tcontPoliciesBufP = newBufP;
        tcontPoliciesBufLen = bufSize;

        omciSetTcontPoliciesBuf(tcontPoliciesBufP, bufSize,
          get_rdpa_user_num_tconts(),
          OMCI_TCONT_POL_POLICY_SP, OMCI_DFLT_PQ_PER_TCONT);

        if ((ret = cmsUtl_binaryBufToHexString(tcontPoliciesBufP,
          tcontPoliciesBufLen, &hexStr)) == CMSRET_SUCCESS)
        {
            CMSMEM_REPLACE_STRING_FLAGS(objP->tcontPolicies, hexStr, 0);
            CMSMEM_FREE_BUF_AND_NULL_PTR(hexStr);
            objP->numberOfTConts = OMCI_TCONT_DFLT;
            updated = TRUE;
        }
        else
        {
            omciLog_error("Could not convert BINARY to HEXBINARY "
              "omciSys.tcontPolicies, ret = %d", ret);
        }
    }

out1:
    CMSMEM_FREE_BUF_AND_NULL_PTR(tcontPoliciesBufP);

    return updated;
}

/*****************************************************************************
*  FUNCTION:  updateOmciCfgData
*  PURPOSE:   Update OmciSysConf with BcmOmciConfigSystemObject parameters.
*  PARAMETERS:
*      srcP - pointer to BcmOmciConfigSystemObject object.
*      dstP - pointer to OmciSysConf in OMCI SDK.
*  RETURNS:
*      None.
*  NOTES:
*      None.
*****************************************************************************/
static void updateOmciCfgData(BcmOmciConfigSystemObject *srcP,
  OmciSysConf *dstP)
{
    dstP->ani.tcontMeId = srcP->tcontManagedEntityId;
    dstP->ani.numOfTconts = srcP->numberOfTConts;
    dstP->ani.queueInit = srcP->queueInit;
    dstP->ani.numOfTs = srcP->trafficSchedulers;
    dstP->ani.allocIdInitValue = srcP->allocIdInitValue;
    dstP->ani.tmOption = srcP->trafficManagementOption;

    dstP->eth.ethTypes = srcP->ethernetTypes;
    dstP->eth.ethMeId1 = srcP->ethernetManagedEntityId1;
    dstP->eth.ethMeId2 = srcP->ethernetManagedEntityId2;
    dstP->eth.ethMeId3 = srcP->ethernetManagedEntityId3;
    dstP->eth.ethMeId4 = srcP->ethernetManagedEntityId4;
    dstP->eth.ethMeId5 = srcP->ethernetManagedEntityId5;
    dstP->eth.ethMeId6 = srcP->ethernetManagedEntityId6;
    dstP->eth.ethMeId7 = srcP->ethernetManagedEntityId7;
    dstP->eth.ethMeId8 = srcP->ethernetManagedEntityId8;
    dstP->eth.flexIdMode = srcP->ethUniFlexIdMode;
    dstP->eth.feSlotId = srcP->ethUniFeSlotId;
    dstP->eth.gbeSlotId = srcP->ethUniGbeSlotId;
    dstP->eth.xgeSlotId = srcP->ethUni10GSlotId;
    dstP->eth.veipPptpUni0 = srcP->veipPptpUni0;
    dstP->eth.veipMeId1 = srcP->veipManagedEntityId1;
    dstP->eth.veipMeIdDummy1 = srcP->veipMeIdDummy1;
    dstP->eth.numOfVeipDummyPorts = srcP->numberOfVeipDummyPorts;

    dstP->moca.numOfMocaPorts = srcP->numberOfMocaPorts;
    dstP->moca.mocaMeId1 = srcP->mocaManagedEntityId1;
    dstP->moca.mocaMeId2 = srcP->mocaManagedEntityId2;

    dstP->voice.numOfPotsPorts = srcP->numberOfPotsPorts;
    dstP->voice.potsMeId1 = srcP->potsManagedEntityId1;
    dstP->voice.potsMeId2 = srcP->potsManagedEntityId2;
    dstP->voice.voiceModelOption = srcP->voiceModelOption;

    dstP->omci.omccVersion = srcP->omccVersion;
    dstP->omci.promiscMode = srcP->promiscMode;
    dstP->omci.extMsgSetEnable = srcP->extMsgSetEnable;
    dstP->omci.debugFlags = srcP->debugFlags;

    dstP->datapath.mapperDsMode = srcP->mapperDsMode;
    dstP->datapath.localXvlanDsMode = srcP->localExtVlanDsMode;
    dstP->datapath.xvlanSortMode = srcP->extVlanSortMode;
    dstP->datapath.xvlanDfltRuleMode = srcP->extVlanDefaultRuleEnable;
    dstP->datapath.uniDataPathMode = srcP->uniDataPathMode;
    dstP->datapath.numOfDSQsPerUni = srcP->numberOfDSQueuesPerUni;
    dstP->datapath.dsInvalidQAction = srcP->dsInvalidQueueAction;

    dstP->mcast.hostCtrlMode = srcP->mcastHostCtrlMode;
    dstP->mcast.joinForceForward = srcP->joinForceForward;

    dstP->misc.brgGrpFwdMask = srcP->bridgeGroupFwdMask;
    dstP->misc.qosOwner = srcP->qosOwner;
    dstP->misc.qosQidPrioMap = srcP->qosQidPrioMap;

    /* Data type hexBinary requires special handling. */
    dstP->ani.tcontPolicies = cmsMem_strdup(srcP->tcontPolicies);
    dstP->eqpt.psk = cmsMem_strdup(srcP->psk);
    dstP->eqpt.logicalOnuId = cmsMem_strdup(srcP->logicalOnuId);
    dstP->eqpt.logicalPassword = cmsMem_strdup(srcP->logicalPassword);
}

/*****************************************************************************
*  FUNCTION:  dmBCM_updateOmciSysCfg
*  PURPOSE:   Update OmciSysConf with BcmOmciConfigSystemObject.
*  PARAMETERS:
*      cfgDataP - pointer to OmciSysConf.
*  RETURNS:
*      None.
*  NOTES:
*      None.
*****************************************************************************/
void dmBCM_updateOmciSysCfg(OmciSysConf *cfgDataP)
{
    CmsRet ret = CMSRET_SUCCESS;
    InstanceIdStack iidStack = EMPTY_INSTANCE_ID_STACK;
    BcmOmciConfigSystemObject *obj = NULL;

    if ((ret = omciCmsAcquireLock()) != CMSRET_SUCCESS)
    {
        omciLog_error("failed to get lock, ret=%d", ret);
        return;
    }

    ret = cmsObj_get(MDMOID_BCM_OMCI_CONFIG_SYSTEM, &iidStack, 0, (void*)&obj);
    if (ret != CMSRET_SUCCESS)
    {
        omciCmsReleaseLock();
        omciLog_error("cmsObj_get() failed, ret=%d", ret);
        return;
    }

    /* Init T-CONT policy in the Local GPON DB. */
    if (checkAndInitTcontPoliciesAttr(obj) == TRUE)
    {
        cmsObj_set(obj, &iidStack);
        cmsMgm_saveConfigToFlash();
    }

    /*
     * Replace local GPON DB with the following parameters determined
     * by the platform. Refer to updateConfByEnv().
     */
    obj->numberOfXtmUniPorts = cfgDataP->eth.numOfXtmUniPorts;
    obj->numberOfEthernetPorts = cfgDataP->eth.numOfEthPorts;
    obj->numberOfVeipPorts = cfgDataP->eth.numOfVeipPorts;
    obj->ponAppType = cfgDataP->ani.ponAppType;
    obj->ponIfType = cfgDataP->ani.ponIfType;
    obj->numberOfDSQueuesPerUni = cfgDataP->datapath.numOfDSQsPerUni;
    obj->defaultLanBrgName = cmsMem_strdup(cfgDataP->misc.dfltLanBrgName);
#ifdef DMP_X_BROADCOM_COM_GPONRG_OMCI_FULL_1
#ifdef ENABLE_PPTPETHUNI_AS_VEIP
    obj->veipPptpUni0 = cfgDataP->eth.veipPptpUni0;
    obj->veipManagedEntityId1 = cfgDataP->eth.veipMeId1;
#endif /* ENABLE_PPTPETHUNI_AS_VEIP */
#endif /* DMP_X_BROADCOM_COM_GPONRG_OMCI_FULL_1 */

    cmsObj_set(obj, &iidStack);

    /* Now update cfgDataP with BcmOmciConfigSystemObject. */
    updateOmciCfgData(obj, cfgDataP);

    cmsObj_free((void**)&obj);

    omciCmsReleaseLock();
}

/*****************************************************************************
*  FUNCTION:  mapOmciToMdmOid
*  PURPOSE:   Find the object id of a copied OMCI object instance in CMS.
*  PARAMETERS:
*      oid - OMCI object id.
*  RETURNS:
*      Object id of the copied instance in CMS.
*  NOTES:
*      None.
*****************************************************************************/
static UINT32 mapOmciToMdmOid(UINT32 oid)
{
    UINT32 mdmOid = 0;

    switch (oid)
    {
        case MDMOID_IP_HOST_CONFIG_DATA:
            mdmOid = MDMOID_BCM_OMCI_RTD_IP_HOST_CONFIG_DATA;
            break;
        case MDMOID_IPV6_HOST_CONFIG_DATA:
            mdmOid = MDMOID_BCM_OMCI_RTD_IPV6_HOST_CONFIG_DATA;
            break;
        case MDMOID_IPV6_CURRENT_ADDRESS_TABLE:
            mdmOid = MDMOID_BCM_OMCI_RTD_IPV6_CURRENT_ADDRESS_TABLE;
            break;
        case MDMOID_IPV6_CURRENT_DEFAULT_ROUTER_TABLE:
            mdmOid = MDMOID_BCM_OMCI_RTD_IPV6_CURRENT_DEFAULT_ROUTER_TABLE;
            break;
        case MDMOID_IPV6_CURRENT_DNS_TABLE:
            mdmOid = MDMOID_BCM_OMCI_RTD_IPV6_CURRENT_DNS_TABLE;
            break;
        case MDMOID_IPV6_CURRENT_ONLINK_PREFIX_TABLE:
            mdmOid = MDMOID_BCM_OMCI_RTD_IPV6_CURRENT_ONLINK_PREFIX_TABLE;
            break;
        default:
            omciLog_error("Unknown oid=%d", oid);
            break;
    }

    return mdmOid;
}

/*****************************************************************************
*  FUNCTION:  mapOmciToMdmExtOid
*  PURPOSE:   Find the extension MDM object id for a given OMCI object id.
*  PARAMETERS:
*      oid - OMCI object id.
*  RETURNS:
*      Extension MDM object id, or 0 if no extension exists.
*  NOTES:
*      None.
*****************************************************************************/
static UINT32 mapOmciToMdmExtOid(UINT32 oid)
{
    UINT32 mdmExtOid = 0;

    switch (oid)
    {
        case MDMOID_IP_HOST_CONFIG_DATA:
            mdmExtOid = MDMOID_BCM_OMCI_RTD_IP_HOST_CONFIG_DATA_EXT;
            break;
        case MDMOID_IPV6_HOST_CONFIG_DATA:
            mdmExtOid = MDMOID_BCM_OMCI_RTD_IPV6_HOST_CONFIG_DATA_EXT;
            break;
        default:
            break;
    }

    return mdmExtOid;
}

/*****************************************************************************
*  FUNCTION:  mapBcmPrivDataToMdmObj
*  PURPOSE:   Map BCM private data to the corresponding extension MDM object.
*  PARAMETERS:
*      oid - OMCI object id.
*      bcmPrivData - pointer to the BCM private data.
*      mdmObj - pointer to the extension MDM object.
*  RETURNS:
*      None.
*  NOTES:
*      None.
*****************************************************************************/
static void mapBcmPrivDataToMdmObj(UINT32 oid, void *bcmPrivData,
  void *mdmObj)
{
    switch (oid)
    {
        case MDMOID_IP_HOST_CONFIG_DATA:
            mapOmciObjToMdmObjBcmIpHostConfigData(bcmPrivData, mdmObj);
            break;
        case MDMOID_IPV6_HOST_CONFIG_DATA:
            mapOmciObjToMdmObjBcmIpv6HostConfigData(bcmPrivData, mdmObj);
            break;
        default:
            break;
    }
}

/*****************************************************************************
*  FUNCTION:  addMdmObjectInstance
*  PURPOSE:   Create a single MDM object instance with the given meId.
*  PARAMETERS:
*      mdmOid - MDM object id.
*      meId - OMCI ME ID.
*  RETURNS:
*      CmsRet.
*  NOTES:
*      None.
*****************************************************************************/
static CmsRet addMdmObjectInstance(UINT32 mdmOid, UINT32 meId)
{
    UINT32 flags = 0;
    void *obj = NULL;
    InstanceIdStack iidStack = EMPTY_INSTANCE_ID_STACK;
    CmsRet ret = CMSRET_SUCCESS;

    /* Do nothing if instance is already created. */
    if (isMdmObjectExisted(mdmOid, meId) == TRUE)
    {
        omciLog_debug("mdmOid=%d, id = %d already exists", mdmOid, meId);
        return ret;
    }

    omciCmsAcquireLockRetOnErr();

    /* Add new instance. */
    if ((ret = cmsObj_addInstance(mdmOid, &iidStack)) != CMSRET_SUCCESS)
    {
        omciCmsReleaseLock();
        omciLog_error("Could not create mdmOid=%d, meId=%d, ret=%d",
          mdmOid, meId, ret);
        return ret;
    }

    omciLog_debug("New mdmOid=%d, meId=%d, created at %s",
      mdmOid, meId, cmsMdm_dumpIidStack(&iidStack));

    if ((ret = cmsObj_get(mdmOid, &iidStack, flags, (void**)&obj)) !=
      CMSRET_SUCCESS)
    {
        cmsObj_deleteInstance(mdmOid, &iidStack);
        omciCmsReleaseLock();
        omciLog_error("Could not get mdmOid=%d, meId=%d, ret=%d",
          mdmOid, meId, ret);
        return ret;
    }

    ((OmciGenMdmObject*)obj)->managedEntityId = meId;

    /* Set new instance. */
    if ((ret = cmsObj_set(obj, &iidStack)) != CMSRET_SUCCESS)
    {
        omciLog_error("Could not set mdmOid=%d, meId=%d, ret=%d",
          mdmOid, meId, ret);
        cmsObj_deleteInstance(mdmOid, &iidStack);
    }

    cmsObj_free((void**)&obj);
    omciCmsReleaseLock();

    return ret;
}

/*****************************************************************************
*  FUNCTION:  delMdmObjectInstance
*  PURPOSE:   Delete a single MDM object instance with the given meId.
*  PARAMETERS:
*      mdmOid - MDM object id.
*      meId - OMCI ME ID.
*  RETURNS:
*      CmsRet.
*  NOTES:
*      None.
*****************************************************************************/
static CmsRet delMdmObjectInstance(UINT32 mdmOid, UINT32 meId)
{
    UBOOL8 found = FALSE;
    void *obj = NULL;
    InstanceIdStack iidStack = EMPTY_INSTANCE_ID_STACK;
    CmsRet ret = CMSRET_SUCCESS;

    omciCmsAcquireLockRetOnErr();

    while ((!found) && ((ret = cmsObj_getNext(mdmOid, &iidStack, (void**)&obj))
      == CMSRET_SUCCESS))
    {
        found = (((OmciGenMdmObject*)obj)->managedEntityId == meId);
        if (found == TRUE)
        {
            omciLog_debug("Delete mdmOid=%d, meId=%d, at %s",
              mdmOid, meId, cmsMdm_dumpIidStack(&iidStack));
            ret = cmsObj_deleteInstance(mdmOid, &iidStack);
        }
        cmsObj_free((void**)&obj);
    }

    if (found != TRUE)
    {
        omciLog_error("Could not find mdmOid=%d with meId=%d",
          mdmOid, meId);
        ret = CMSRET_OBJECT_NOT_FOUND;
    }

    omciCmsReleaseLock();
    return ret;
}

/*****************************************************************************
*  FUNCTION:  owapi_rut_addAutoObject
*  PURPOSE:   Add an auto object instance.
*  PARAMETERS:
*      oid - OMCI object ID (not class ID).
*      meId - OMCI ME ID.
*  RETURNS:
*      CmsRet.
*  NOTES:
*      addAutoObject, setAutoObject and delAutoObject functions are to create
*      a copy of IP host config data or TCP/UDP config data ME instance in MDM.
*      The usage of these ME instance copies in MDM is outside of the core
*      OMCI SDK and is handled by the external Gateway software package.
*****************************************************************************/
CmsRet owapi_rut_addAutoObject(UINT32 oid, UINT32 meId)
{
    UINT32 mdmOid = mapOmciToMdmOid(oid);
    UINT32 mdmExtOid = mapOmciToMdmExtOid(oid);
    CmsRet ret = CMSRET_SUCCESS;

    ret = addMdmObjectInstance(mdmOid, meId);

    if ((ret == CMSRET_SUCCESS) && (mdmExtOid != 0))
    {
        ret = addMdmObjectInstance(mdmExtOid, meId);
    }

    return ret;
}

/*****************************************************************************
*  FUNCTION:  setMdmObjectInstance
*  PURPOSE:   Set a single MDM object instance with the given meId.
*  PARAMETERS:
*      mdmOid - MDM object id.
*      meId - OMCI ME ID.
*      srcData - pointer to the source data.
*      mapFn - function to map source data to MDM object fields.
*      mapArg - argument passed to mapFn (typically the OMCI object id).
*  RETURNS:
*      CmsRet.
*  NOTES:
*      None.
*****************************************************************************/
static CmsRet setMdmObjectInstance(UINT32 mdmOid, UINT32 meId,
  void *srcData, void (*mapFn)(UINT32, void *, void *), UINT32 mapArg)
{
    UBOOL8 found = FALSE;
    void *obj = NULL;
    InstanceIdStack iidStack = EMPTY_INSTANCE_ID_STACK;
    CmsRet ret = CMSRET_SUCCESS;

    omciCmsAcquireLockRetOnErr();

    /* Search instance that has matched ME ID. */
    while ((!found) && ((ret = cmsObj_getNext(mdmOid, &iidStack, (void**)&obj))
      == CMSRET_SUCCESS))
    {
        found = (((OmciGenMdmObject*)obj)->managedEntityId == meId);
        /* Free obj if not found. */
        if (found == FALSE)
        {
            cmsObj_free((void**)&obj);
        }
    }

    /* Set the object. */
    if (found == TRUE)
    {
        mapFn(mapArg, srcData, obj);

        ret = cmsObj_set(obj, &iidStack);
        cmsObj_free((void**)&obj);
        if (ret != CMSRET_SUCCESS)
        {
            omciLog_error("Could not set mdmOid=%d, meId=%d, ret=%d",
              mdmOid, meId, ret);
        }
    }
    else
    {
        omciLog_error("Could not find mdmOid=%d with meId=%d",
          mdmOid, meId);
        ret = CMSRET_OBJECT_NOT_FOUND;
    }

    omciCmsReleaseLock();
    return ret;
}

/*****************************************************************************
*  FUNCTION:  owapi_rut_setAutoObject
*  PURPOSE:   Set an auto object instance.
*  PARAMETERS:
*      oid - OMCI object ID (not class ID).
*      meId - OMCI ME ID.
*      omciObj - pointer to the OMCI object.
*      bcmPrivDataP - pointer to BCM private data (may be NULL).
*  RETURNS:
*      CmsRet.
*  NOTES:
*      None.
*****************************************************************************/
CmsRet owapi_rut_setAutoObject(UINT32 oid, UINT32 meId, void *omciObj,
  void *bcmPrivDataP)
{
    UINT32 mdmOid = mapOmciToMdmOid(oid);
    UINT32 mdmExtOid = mapOmciToMdmExtOid(oid);
    CmsRet ret = CMSRET_SUCCESS;

    ret = setMdmObjectInstance(mdmOid, meId, omciObj,
      mapOmciObjToMdmObj, oid);

    if ((ret == CMSRET_SUCCESS) && (bcmPrivDataP != NULL))
    {
        if (mdmExtOid != 0)
        {
            ret = setMdmObjectInstance(mdmExtOid, meId, bcmPrivDataP,
              mapBcmPrivDataToMdmObj, oid);
        }
    }

    return ret;
}

/*****************************************************************************
*  FUNCTION:  owapi_rut_delAutoObject
*  PURPOSE:   Delete an auto object instance.
*  PARAMETERS:
*      oid - OMCI object ID (not class ID).
*      meId - OMCI ME ID.
*  RETURNS:
*      CmsRet.
*  NOTES:
*      None.
*****************************************************************************/
CmsRet owapi_rut_delAutoObject(UINT32 oid, UINT32 meId)
{
    UINT32 mdmOid = mapOmciToMdmOid(oid);
    UINT32 mdmExtOid = mapOmciToMdmExtOid(oid);
    CmsRet ret = CMSRET_SUCCESS;

    /* Delete extension first, then basic. */
    if (mdmExtOid != 0)
    {
        (void)delMdmObjectInstance(mdmExtOid, meId);
    }

    ret = delMdmObjectInstance(mdmOid, meId);

    return ret;
}

/*****************************************************************************
*  FUNCTION:  owapi_rut_getBrgFwdMask
*  PURPOSE:   Get linux bridge forwarding mask setting. OMCI looks up the
*             value when creating a new Linux bridge. The configuration is
*             done outside of OMCI. It defines the Linux bridge forwarding
*             mask at /sys/class/net/brx/bridge/group_fwd_mask, based on the
*             following bit map:
*               Bridge Group Address 01-80-C2-00-00-00 - BIT 0
*               (MAC Control) 802.3 01-80-C2-00-00-01 - BIT 1
*               (Link Aggregation) 802.3 01-80-C2-00-00-02 - BIT 2
*               802.1X PAE address 01-80-C2-00-00-03 - BIT 3
*  PARAMETERS:
*      brgFwdMask - linux bridge forwarding mask.
*  RETURNS:
*      CmsRet.
*  NOTES:
*      None.
*****************************************************************************/
CmsRet owapi_rut_getBrgFwdMask(UINT32 *brgFwdMask)
{
    CmsRet ret = CMSRET_SUCCESS;
    InstanceIdStack iidStack = EMPTY_INSTANCE_ID_STACK;
    BcmOmciConfigSystemObject *omciSysObjP = NULL;

    omciCmsAcquireLockRetOnErr();

    if ((ret = cmsObj_get(MDMOID_BCM_OMCI_CONFIG_SYSTEM, &iidStack,
      OGF_NO_VALUE_UPDATE, (void*)&omciSysObjP)) == CMSRET_SUCCESS)
    {
        *brgFwdMask = omciSysObjP->bridgeGroupFwdMask;
        cmsObj_free((void**)&omciSysObjP);
    }

    omciCmsReleaseLock();

    return ret;
}

/*****************************************************************************
*  FUNCTION:  owapi_rut_updateUniPortOmciControl
*  PURPOSE:   Update UNI port OMCI control state.
*  PARAMETERS:
*      uniPortP - pointer to the UNI port.
*      taken - TRUE: OMCI has been provisioned on ths UNI, and there is
*        likely valid GEM/UNI path(s) in the OMCI data model;
*        FALSE: otherwise.
*  RETURNS:
*      None.
*  NOTES:
*      None.
*****************************************************************************/
void owapi_rut_updateUniPortOmciControl(OmciPhyInfo_t *uniPortP, UBOOL8 taken)
{
    CmsRet ret = CMSRET_SUCCESS;
    InstanceIdStack iidStack = EMPTY_INSTANCE_ID_STACK;
    BcmOmciConfigSystemObject *omciSysObjP = NULL;
    OmciEthPortMgmt_t eth = {0};

    if (uniPortP->phyType != OMCI_PHY_ETHERNET)
    {
        omciLog_debug("Do nothing, uniPort(%d,%u), taken=%d",
          uniPortP->phyType, uniPortP->phyId, taken);
        return;
    }

    if ((ret = omciCmsAcquireLock()) != CMSRET_SUCCESS)
    {
        omciLog_error("failed to get lock, ret=%d", ret);
        return;
    }

    if ((ret = cmsObj_get(MDMOID_BCM_OMCI_CONFIG_SYSTEM, &iidStack,
      OGF_NO_VALUE_UPDATE, (void*)&omciSysObjP)) == CMSRET_SUCCESS)
    {
        eth.omciManaged.all = omciSysObjP->ethOmciManaged;
        omciSetEthPortOmciManaged(eth.omciManaged.all, uniPortP->phyId, taken);
        omciSysObjP->ethOmciManaged = eth.omciManaged.all;
        if ((ret = cmsObj_set(omciSysObjP, &iidStack)) != CMSRET_SUCCESS)
        {
            omciLog_error("cmsObj_set() failed, oid=%u, ret=%d",
              MDMOID_BCM_OMCI_CONFIG_SYSTEM, ret);
        }
        cmsObj_free((void**)&omciSysObjP);
    }

    omciCmsReleaseLock();
}

/*****************************************************************************
*  FUNCTION:  dmBCM_getPonIfTypeInDbLocked
*  PURPOSE:   Get PON interface type setting.
*  PARAMETERS:
*      ponIfTypeP - pointer to the PON interface type.
*  RETURNS:
*      CmsRet.
*  NOTES:
*      None.
*****************************************************************************/
CmsRet dmBCM_getPonIfTypeInDbLocked(OmciCircuitPackType *ponIfTypeP)
{
    CmsRet ret = CMSRET_SUCCESS;
    InstanceIdStack iidStack = EMPTY_INSTANCE_ID_STACK;
    BcmOmciConfigSystemObject *omciSysObjP = NULL;

    if ((ret = cmsObj_get(MDMOID_BCM_OMCI_CONFIG_SYSTEM, &iidStack,
      OGF_NO_VALUE_UPDATE, (void*)&omciSysObjP)) == CMSRET_SUCCESS)
    {
        *ponIfTypeP = omciSysObjP->ponIfType;
        cmsObj_free((void**)&omciSysObjP);
    }

    return ret;
}

#endif /* OMCISAL_GPONDM_1 */
