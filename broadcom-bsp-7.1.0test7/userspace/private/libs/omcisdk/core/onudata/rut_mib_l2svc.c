/***********************************************************************
 *
 *  Copyright (c) 2018 Broadcom
 *  All Rights Reserved
 *
<:label-BRCM:2018:proprietary:omcid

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
*      OMCI utility for the L2 data service model, it is based on the
*      path flow implementation in rut_mib_flow.c.
*
*****************************************************************************/

/* ---- Include Files ----------------------------------------------------- */

#include "owsvc_api.h"
#include "me_handlers.h"


/* ---- Private Constants and Types --------------------------------------- */


/* ---- Macro API definitions --------------------------------------------- */

#define getModelTypeName(t) modelName[t]
#define getServiceTypeName(t) servceType[t]

#define copyVlanTagParamfromUniFlow(_aniFlow, _uniFlowP, _idx, _param) \
{ \
    if ((_aniFlow.nbrOfTags > _idx) && (_uniFlowP->nbrOfTags == _aniFlow.nbrOfTags)) \
    { \
        if ((OMCI_IS_DONT_CARE(_aniFlow.vlanTags[_idx]._param)) && \
          (!OMCI_IS_DONT_CARE(_uniFlowP->vlanTags[_idx]._param))) \
        { \
            _aniFlow.vlanTags[_idx]._param = _uniFlowP->vlanTags[_idx]._param; \
        } \
    } \
}

#define printGemUniPairHdr(_p, _gemPortId) \
{ \
  omciPrintf("\n-----------------------------------------------------\n"); \
  omciPrintf("GEM(meId,portID,idx) UNI(  oid, meId)  Conn-Model  \n"); \
  omciPrintf("   (%4d %6d %3d)    (%5d,%5d)  %-5s\n", \
    (_p)->gemMeId, (_gemPortId), (_p)->gemDrvIdx, \
    (_p)->uniOid, (_p)->uniMeId, getModelTypeName((_p)->modelType)); \
}

#define printServiceFlowInfo(_f) \
{ \
  UINT32 idx; \
  omciPrintf("-----------------------------------------------------\n"); \
  omciPrintf("Derived flow info at UNI:   num=%d\n", (_f)->numberOfEntries); \
 \
  for (idx = 0; idx < (_f)->numberOfEntries; idx++) \
  { \
    omciPrintf("%4d:                (type = %5s, tagNum = %2d, " \
      "pbit = %2d, vlanId = %4d)\n", \
      idx, \
      getServiceTypeName((_f)->services[idx].linkParams.serviceType), \
      (_f)->services[idx].serviceParams.nbrOfTags, \
      (_f)->services[idx].serviceParams.pbits, \
      (_f)->services[idx].serviceParams.vlanId); \
  } \
  omciPrintf("-----------------------------------------------------\n"); \
}

#define printEthFlow(_s, _uf, _i) \
{ \
    omciPrintf("%s:      tagNum = %2d, pbit = %2d, vlanId = %4d)\n", \
      _s, (_uf).nbrOfTags, \
      OMCI_IS_DONT_CARE((_uf).vlanTags[(_i)].pbits) ? \
      -1 : (_uf).vlanTags[(_i)].pbits, \
      OMCI_IS_DONT_CARE((_uf).vlanTags[(_i)].vlanId) ? \
      -1 : (_uf).vlanTags[(_i)].vlanId); \
}

#define abortOnResExceeded(funcName, ret) \
{ \
    if (ret == CMSRET_RESOURCE_EXCEEDED) \
    { \
        omciLog_error("%s() failed, ret=%d", funcName, ret); \
        goto out1; \
    } \
}


/* ---- Private Function Prototypes --------------------------------------- */

static CmsRet updateServiceEntry(GponWanLinkParams *linkParamsP,
  GponWanServiceParams *serviceParamsP, OmciGemServicesInfo_t *serviceInfoP);
static CmsRet extractServicesInfoFromPathFlows(GemPortNetworkCtpObject *ctp,
  OmciMapFilterModelType type, OmciPathFlow_t *pFlowUs,
  OmciPathFlow_t *pFlowDs, OmciGemServicesInfo_t *pServicesInfo,
  OmciEthFlows *ethFlowsP, OmciUniEthFlow *uniFlowP);
static CmsRet extractServiceFlows(GemPortNetworkCtpObject *ctp,
  OmciMapFilterModelType type, UINT16 inputTpid, UINT16 outputTpid,
  UINT8 dsMode, OmciExtVlanTagOper_t *pExtVlanTagOper, UINT8 fwdOper,
  OmciVlanTciFilter_t *pVlanTciFilter, UINT8 mapperPbits,
  OmciGemServicesInfo_t *pServicesInfo, OmciEthFlows *ethFlowsP,
  OmciUniEthFlow *uniFlowP);
static CmsRet extractPathFlowsFromFiltersInfo(GemPortNetworkCtpObject *ctp,
  OmciMapFilterModelType type, UINT8 *pbits,
  OmciVlanTciFilterInfo_t *pTagFilterInfo,
  OmciExtVlanTagOperInfo_t *pExtTagOperInfo,
  OmciGemServicesInfo_t *pServicesInfo,
  OmciEthFlows *ethFlowsP,
  OmciUniEthFlow *uniFlowP);
static void setUniEthFlowFromDsIgmpTci(UINT8 tagNum, UINT8 tagType,
  UINT16 mcastTci, OmciUniEthFlow *uniEthFlowP);

/* Debug functions. */
static void printGemUniFlowInfo(OmciDmGemUniPairInfo *infoP);
static void printMcastUniVlanInfo(OmciDmGemUniPairInfo *infoP);


/* ---- Private Variables ------------------------------------------------- */

static char *modelName[] = OmciMapFilterModelName;
static char *servceType[] = {"ucast", "mcast", "bcast"};
static OMCI_INSIGHT_PROBE_CALLBACK omciInsightProbeCbFunc = NULL;


/* ---- Functions --------------------------------------------------------- */

/*****************************************************************************
*  FUNCTION:  rutMib_registerL2SvcInsightProbeCb
*  PURPOSE:   Register the OMCI Insight callback function.
*  PARAMETERS:
*      cbFuncP - pointer to the callback function.
*  RETURNS:
*      None.
*  NOTES:
*      None.
*****************************************************************************/
void rutMib_registerL2SvcInsightProbeCb(OMCI_INSIGHT_PROBE_CALLBACK cbFuncP)
{
    omciInsightProbeCbFunc = cbFuncP;
}

/*****************************************************************************
*  FUNCTION:  rutMib_getEthConnModel
*  PURPOSE:   Find the Ethernet connectivity model.
*  PARAMETERS:
*      uniOid - UNI OID.
*      uniMeId - UNI ME id.
*      gemMeId - GEM port ME id.
*      uniMeIdListP - pointer to the list of MEs associated with the UNI.
*      gemMeIdListP - pointer to the list of MEs associated with the GEM.
*  RETURNS:
*      OmciMapFilterModelType.
*  NOTES:
*      None.
*****************************************************************************/
OmciMapFilterModelType rutMib_getEthConnModel(UINT16 uniOid, UINT32 uniMeId,
  UINT32 gemMeId __attribute__((unused)), OmciUniRelatedMeIdList_t
  *uniMeIdListP, OmciGemRelatedMeIdList_t *gemMeIdListP)
{
    OmciMapFilterModelType modelType = OMCI_MF_MODEL_NONE;
    MapperServiceProfileObject *mapperObjP = NULL;
    UINT16 brgUniCnt = 0;

    /* If both UNI and GEM share the same mapper -> 1:M. */
    if ((isValidMeId(uniMeIdListP->mapperMeId)) &&
        (isValidMeId(gemMeIdListP->mapperMeId)) &&
        (uniMeIdListP->mapperMeId == gemMeIdListP->mapperMeId))
    {
        modelType = OMCI_MF_MODEL_1_MAP;
    }
    /* If both UNI and GEM are on the same MAC bridge -> X:P or X:MP. */
    else if ((isValidMeId(uniMeIdListP->bpcdMeId)) &&
      (isValidMeId(uniMeIdListP->mbspMeId)) &&
#ifndef OMCIWA_ALLOW_MEID_FFFF
      /* Relax the verification. Refer to OMCIWA_ALLOW_MEID_FFFF. */
      (isValidMeId(gemMeIdListP->bpcdMeId)) &&
#endif /* OMCIWA_ALLOW_MEID_FFFF */
      (isValidMeId(gemMeIdListP->mbspMeId)) &&
      (uniMeIdListP->mbspMeId == gemMeIdListP->mbspMeId))
    {
        /* Assert (brgUniCnt >= 1). */
        brgUniCnt = omciDm_getBrgEntryUniRefCnt(
          MDMOID_MAC_BRIDGE_SERVICE_PROFILE,
          uniMeIdListP->mbspMeId);
        omciAssert((brgUniCnt >= 1), "uni(%u,%u) is not linked",
          uniOid, uniMeId);

        /* If GEM is related to a Mapper -> X:MP. */
        if (isValidMeId(gemMeIdListP->mapperMeId))
        {
            /* Assert Mapper is to bridge mapping. */
            if (mibWrapper_getObjByOidMeId(MDMOID_MAPPER_SERVICE_PROFILE,
              gemMeIdListP->mapperMeId, (void**)&mapperObjP, NULL) == TRUE)
            {
                omciAssert(((mapperObjP->tpPointer == INVALID_MEID) &&
                  (mapperObjP->tpType == OMCI_MS_TP_BRIDGE)),
                  "Unexpected mapper, meId=%u, tpPointer=0x%x, tpType=%d",
                  gemMeIdListP->mapperMeId, mapperObjP->tpPointer,
                  mapperObjP->tpType);
                mibWrapper_checkAndFreeObj(mapperObjP);
            }

            modelType = (brgUniCnt > 1) ? OMCI_MF_MODEL_N_MAP_FILTER :
              OMCI_MF_MODEL_1_MAP_FILTER;
        }
        /* If GEM is not related to a Mapper -> X:P. */
        else
        {
            modelType = (brgUniCnt > 1) ? OMCI_MF_MODEL_N_FILTER :
              OMCI_MF_MODEL_1_FILTER;
        }

        /*
         * Special handling for OMCI_MF_MODEL_N_MAP. Both N:M and N:MP are
         * bridge mapping-based, the difference between N:M and N:MP is
         * N:MP has vlan tagging filter.
         */
        if ((modelType == OMCI_MF_MODEL_N_MAP_FILTER) &&
          (isValidMeId(gemMeIdListP->vtfMeId) != TRUE))
        {
            modelType = OMCI_MF_MODEL_N_MAP;
        }
    }
    else
    {
        omciLog_debug("uni(%u,%u) gem(%u,%u) not linked",
          uniOid, uniMeId, MDMOID_GEM_PORT_NETWORK_CTP, gemMeId);
    }

    omciLog_debug("EthConnModel for uni(%u,%u) and gem(%u,%u) is (%s)",
      uniOid, uniMeId, MDMOID_GEM_PORT_NETWORK_CTP, gemMeId,
      getModelTypeName(modelType));

    return modelType;
}

/*****************************************************************************
*  FUNCTION:  updateServiceEntry
*  PURPOSE:   Update the service info table.
*  PARAMETERS:
*      linkParamsP - pointer to the link (GEM) parameter (input).
*      serviceParamsP - pointer to the service parameter (input).
*      serviceInfoP - pointer to the service info to be updated (result).
*  RETURNS:
*      CmsRet.
*  NOTES:
*      None.
*****************************************************************************/
static CmsRet updateServiceEntry(GponWanLinkParams *linkParamsP,
  GponWanServiceParams *serviceParamsP, OmciGemServicesInfo_t *serviceInfoP)
{
    UINT32 curEntryNum = serviceInfoP->numberOfEntries;
    GponWanLinkParams *curLinkParamsP = NULL;
    GponWanServiceParams *curServiceParamsP = NULL;
    UINT32 idx;
    CmsRet ret = CMSRET_SUCCESS;

    /*
     * Check if an entry with the same content already exists. Since the
     * calling function traverses the GemUniLList, curEntryNum is small,
     * therefore the performance of the for loop below is not a concern.
     */
    for (idx = 0; idx < curEntryNum; idx++)
    {
        curLinkParamsP = &(serviceInfoP->services[idx].linkParams);
        curServiceParamsP = &(serviceInfoP->services[idx].serviceParams);

        if ((curLinkParamsP->portID == linkParamsP->portID) &&
          (curLinkParamsP->serviceType == linkParamsP->serviceType) &&
          (curServiceParamsP->nbrOfTags == serviceParamsP->nbrOfTags) &&
          (curServiceParamsP->pbits == serviceParamsP->pbits) &&
          (curServiceParamsP->vlanId == serviceParamsP->vlanId))
        {
            ret = CMSRET_OBJECT_ALREADY_EXISTS;
            omciLog_debug("Same entry already exists, "
              "linkParams(gemPortId=%u, serviceType=%u),"
              "serviceParams(nbrOfTags=%d, pbits=%d, vlanId=%d)",
              linkParamsP->portID, linkParamsP->serviceType,
              serviceParamsP->nbrOfTags, serviceParamsP->pbits,
              serviceParamsP->vlanId);
            goto out1;
        }
    }

    if (curEntryNum >= OMCI_GEM_SERVICES_MAX)
    {
        omciLog_error("Service index %d overflow, max=%d",
          curEntryNum, OMCI_GEM_SERVICES_MAX);
        ret = CMSRET_RESOURCE_EXCEEDED;
        goto out1;
    }

    /* Add the new entry. */
    curLinkParamsP = &(serviceInfoP->services[curEntryNum].linkParams);
    curServiceParamsP = &(serviceInfoP->services[curEntryNum].serviceParams);

    curLinkParamsP->portID = linkParamsP->portID;
    curLinkParamsP->serviceType = linkParamsP->serviceType;
    curServiceParamsP->nbrOfTags = serviceParamsP->nbrOfTags;
    curServiceParamsP->pbits = serviceParamsP->pbits;
    curServiceParamsP->vlanId = serviceParamsP->vlanId;

    serviceInfoP->numberOfEntries++;

out1:
    omciFlowTrace(
      "===> updateServiceEntry, linkParams(gemPortId=%u, serviceType=%u), "
      "serviceParams(nbrOfTags=%d, pbits=%d, vlanId=%d), "
      "totalEntries=%u, ret=%d\n",
      linkParamsP->portID, linkParamsP->serviceType,
      serviceParamsP->nbrOfTags, serviceParamsP->pbits, serviceParamsP->vlanId,
      serviceInfoP->numberOfEntries, ret);

    return ret;
}

/*****************************************************************************
*  FUNCTION:  extractServicesInfoFromPathFlows
*  PURPOSE:   Extract the service info from OMCI path flows.
*  PARAMETERS:
*      ctp - pointer to the GEM port object.
*      type - OMCI L2 data connectivity model type.
*      pFlowUs - pointer to the OMCI path flow.
*      pFlowDs - pointer to the OMCI path flow.
*      pServicesInfo - pointer to the service info (result).
*      ethFlowsP - pointer to the ethFlows (result).
*      uniFlowP - pointer to the UNI ethFlow (result).
*  RETURNS:
*      CmsRet.
*  NOTES:
*      The UNI port information is implicitly included.
*****************************************************************************/
static CmsRet extractServicesInfoFromPathFlows(GemPortNetworkCtpObject *ctp,
  OmciMapFilterModelType type, OmciPathFlow_t *pFlowUs,
  OmciPathFlow_t *pFlowDs, OmciGemServicesInfo_t *pServicesInfo,
  OmciEthFlows *ethFlowsP, OmciUniEthFlow *uniFlowP)
{
    UINT32 gemPortIndex = 0;
    OmciGponWanServiceType serviceType = OMCI_SERVICE_UNICAST;
    CmsRet ret = CMSRET_SUCCESS;
    OmciFlowFilterVlanVal_t *filterVlanP = NULL;
    GponWanLinkParams linkParams = {0};
    GponWanServiceParams serviceParams = {0};

    if ((pFlowUs == NULL) || (pFlowDs == NULL))
    {
        omciLog_error("Invalid argument, pFlowUs=%p, pFlowDs=%p",
          pFlowUs, pFlowDs);
        return CMSRET_INVALID_ARGUMENTS;
    }

    /* Do not extract the service info if both us/ds flows are denied. */
    if ((pFlowUs->flowDenied == TRUE) && (pFlowDs->flowDenied == TRUE))
    {
        return CMSRET_SUCCESS;
    }

    if ((ret = mibUtil_getGemIndexFromGemPort(MEID(ctp), &gemPortIndex))
      != CMSRET_SUCCESS)
    {
        omciLog_error("mibUtil_getGemIndexFromGemPort() failed, GEM %d",
          ctp->portIdValue);
        return ret;
    }

    if (mibUtil_isGemPortMulticast(MEID(ctp)) == TRUE)
    {
        serviceType = OMCI_SERVICE_MULTICAST;
    }
    else if (mibUtil_isGemPortBroadcast(MEID(ctp)) == TRUE)
    {
        serviceType = OMCI_SERVICE_BROADCAST;
    }
    else
    {
        serviceType = OMCI_SERVICE_UNICAST;
    }

    /* Construct linkParams & serviceParams based on GEM and path flow data. */
    memset(&linkParams, 0x0, sizeof(linkParams));
    memset(&serviceParams, 0x0, sizeof(serviceParams));

    linkParams.gemPortIndex = gemPortIndex;
    linkParams.portID = ctp->portIdValue;
    linkParams.serviceType = serviceType;
    linkParams.flowDirection = ctp->direction;

    serviceParams.pbits = OMCI_FILTER_PRIO_NONE;
    serviceParams.vlanId = OMCI_FILTER_VLANID_NONE;
    serviceParams.pbits = OMCI_FILTER_DONT_CARE;
    serviceParams.vlanId = OMCI_FILTER_DONT_CARE;
    serviceParams.nbrOfTags = pFlowUs->filter.vlan.nbrOfTags;

    if (pFlowUs->filter.vlan.nbrOfTags == OMCI_FILTER_TYPE_DOUBLE_TAG)
    {
        filterVlanP = &pFlowUs->filter.vlan.outer;
    }
    else
    {
        filterVlanP = &pFlowUs->filter.vlan.inner;
    }

    // if model is mapper model then only check for pbits filter
    if (type == OMCI_MF_MODEL_1_MAP || type == OMCI_MF_MODEL_N_MAP)
    {
        // only increase numberOfEntries if there's pbits filter
        if (!OMCI_IS_DONT_CARE(filterVlanP->pbits))
        {
            serviceParams.pbits = filterVlanP->pbits;
        }
    }
    else
    {
        // only increase numberOfEntries if there's vlan filter
        if (!OMCI_IS_DONT_CARE(filterVlanP->pbits))
        {
            serviceParams.pbits = filterVlanP->pbits;
        }

        if (!OMCI_IS_DONT_CARE(filterVlanP->vid))
        {
            serviceParams.vlanId = filterVlanP->vid;
        }
    }

    /* Update the service info table. */
    ret = updateServiceEntry(&linkParams, &serviceParams, pServicesInfo);

    /* Derive the ANI ethFlow if a UNI ethFlow matches with the path flow. */
    if ((ethFlowsP != NULL) && (ret == CMSRET_SUCCESS))
    {
        OmciFLowDirection dir = OMCI_FLOW_UPSTREAM;

        dir = (ethFlowsP->uniFlow.dir == OMCI_ETHFLOW_EGRESS) ?
          OMCI_FLOW_DOWNSTREAM : OMCI_FLOW_UPSTREAM;
        rutMib_updateAniEthFlowOnMatch(dir, pFlowUs, pFlowDs, &linkParams,
          ethFlowsP);
    }

    if (ret == CMSRET_OBJECT_ALREADY_EXISTS)
    {
        /* Silently treat it as success. */
        ret = CMSRET_SUCCESS;
    }

    /*
     * Derive the UNI ethFlow if an ANI ethFlow matches with the path flow.
     * This is done even in the ALREADY_EXISTS case.
     */
    if ((uniFlowP != NULL) && (ret == CMSRET_SUCCESS))
    {
        OmciFLowDirection dir = OMCI_FLOW_UPSTREAM;

        dir = (uniFlowP->aniFlow.dir == OMCI_ETHFLOW_INGRESS) ?
          OMCI_FLOW_DOWNSTREAM : OMCI_FLOW_UPSTREAM;
        rutMib_updateUniEthFlowOnMatch(dir, pFlowUs, pFlowDs,
          &linkParams, uniFlowP);
    }

    return ret;
}

/*****************************************************************************
*  FUNCTION:  extractServiceFlows
*  PURPOSE:   Compute the service info from the given ME info.
*             1. OMCI ME -> path flow.
*             2. path flow -> service info.
*  PARAMETERS:
*      ctp - pointer to the GEM port object.
*      type - OMCI L2 data connectivity model type.
*      inputTpid - input TPID in EXT VLAN ME.
*      outputTpid - output TPID in EXT VLAN ME.
*      dsMode - Downstream mode in EXT VLAN ME.
*      pExtVlanTagOper - pointer to OmciExtVlanTagOper_t.
*      fwdOper - forward operation defined in VLAN tagging filter.
*      pVlanTciFilter - VLAN TCI filter.
*      mapperPbits - pbit value in mapper ME.
*      pServicesInfo - resulting service info.
*      ethFlowsP - pointer to the ethFlows (result).
*      uniFlowP - pointer to the UNI ethFlow (result).
*  RETURNS:
*      CmsRet.
*  NOTES:
*      The UNI port information is implicitly included.
*****************************************************************************/
static CmsRet extractServiceFlows(GemPortNetworkCtpObject *ctp,
  OmciMapFilterModelType type, UINT16 inputTpid, UINT16 outputTpid,
  UINT8 dsMode, OmciExtVlanTagOper_t *pExtVlanTagOper, UINT8 fwdOper,
  OmciVlanTciFilter_t *pVlanTciFilter, UINT8 mapperPbits,
  OmciGemServicesInfo_t *pServicesInfo, OmciEthFlows *ethFlowsP,
  OmciUniEthFlow *uniFlowP)
{
    CmsRet retFlow = CMSRET_SUCCESS, ret = CMSRET_SUCCESS;
    OmciPathFlow_t flowUs = {0}, flowDs = {0};

    initPathFlowData(flowUs);
    initPathFlowData(flowDs);

    if ((mapperPbits != OMCI_FILTER_PRIO_NONE) || (pExtVlanTagOper != NULL) ||
      (pVlanTciFilter != NULL))
    {
        retFlow = rutMib_extractPathFlows(inputTpid, outputTpid, dsMode,
          FALSE, pExtVlanTagOper, fwdOper, pVlanTciFilter, mapperPbits,
          &flowUs, &flowDs);
        if ((retFlow != CMSRET_SUCCESS) && (retFlow != CMSRET_REQUEST_DENIED))
        {
            /* REQUEST_DENIED is not a real error. */
            omciLog_error("rutMib_extractPathFlows() failed, gemPortId=%u",
              ctp->portIdValue);
            return CMSRET_SUCCESS;
        }
    }

    ret = extractServicesInfoFromPathFlows(ctp, type, &flowUs, &flowDs,
      pServicesInfo, ethFlowsP, uniFlowP);
    if (ret != CMSRET_SUCCESS)
    {
        omciLog_error("extractServicesInfoFromPathFlows() failed, gemPortId=%u",
          ctp->portIdValue);
    }

    return ret;
}

/*****************************************************************************
*  FUNCTION:  extractPathFlowsFromFiltersInfo
*  PURPOSE:   Compute the service info from the given ME info.
*  PARAMETERS:
*      ctp - pointer to the GEM port object.
*      type - OMCI L2 data connectivity model type.
*      pbits - pointer to the pbit list from 8021.p mapper.
*      pTagFilterInfo - pointer to the VLAN filter info.
*      pExtTagOperInfo - pointer to the EXT VLAN info.
*      pServicesInfo - pointer to the service info (result).
*      ethFlowsP - pointer to the ethFlows (result).
*      uniFlowP - pointer to the UNI ethFlow (result).
*  RETURNS:
*      CmsRet.
*  NOTES:
*      The UNI port information is implicitly included.
*****************************************************************************/
static CmsRet extractPathFlowsFromFiltersInfo(GemPortNetworkCtpObject *ctp,
  OmciMapFilterModelType type, UINT8 *pbits,
  OmciVlanTciFilterInfo_t *pTagFilterInfo,
  OmciExtVlanTagOperInfo_t *pExtTagOperInfo,
  OmciGemServicesInfo_t *pServicesInfo,
  OmciEthFlows *ethFlowsP,
  OmciUniEthFlow *uniFlowP)
{
    UINT16 inputTpid = 0;
    UINT16 outputTpid = 0;
    UINT8 dsMode = OMCI_XVLAN_DOWNSTREAM_NONE;
    OmciExtVlanTagOper_t *extVlanOperP = NULL;
    UINT8 fwdOper = 0;
    OmciVlanTciFilter_t *pVlanTciFilter = NULL;
    UINT8 mapperPbits = OMCI_DONT_CARE;
    UINT32 i = 0, j = 0, k = 0;
    CmsRet ret = CMSRET_INTERNAL_ERROR;

    if ((pExtTagOperInfo == NULL) || (pTagFilterInfo == NULL))
    {
        omciLog_error("Invalid argument, pExtTagOperInfo=%p, "
          "pTagFilterInfo=%p", pExtTagOperInfo, pTagFilterInfo);
        return CMSRET_INVALID_ARGUMENTS;
    }

    inputTpid = pExtTagOperInfo->inputTpid;
    outputTpid = pExtTagOperInfo->outputTpid;
    dsMode = pExtTagOperInfo->downstreamMode;

    fwdOper = pTagFilterInfo->forwardOperation;

    /* Case: Extended VLAN + VLAN tagging filter + 802.1p mapper combination. */
    if (pbits != NULL && pExtTagOperInfo->numberOfEntries > 0 &&
      pTagFilterInfo->numberOfEntries > 0)
    {
        for (i = OMCI_FILTER_PRIO_MIN; i <= OMCI_FILTER_PRIO_MAX; i++)
        {
            /* Configure with only valid pbits. Same for other cases below. */
            if (pbits[i] >= OMCI_FILTER_PRIO_NONE)
            {
                continue;
            }

            mapperPbits = pbits[i];

            for (j = 0; j < pExtTagOperInfo->numberOfEntries; j++)
            {
                /* Skip the discard frame case. Same for other cases below. */
                if (pExtTagOperInfo->pTagOperTbl[j].removeType ==
                  OMCI_TREATMENT_DISCARD_FRAME)
                {
                    continue;
                }

                extVlanOperP = &pExtTagOperInfo->pTagOperTbl[j];

                for (k = 0; k < pTagFilterInfo->numberOfEntries; k++)
                {
                    pVlanTciFilter = &pTagFilterInfo->pVlanTciTbl[k];

                    ret = extractServiceFlows(ctp, type, inputTpid, outputTpid,
                      dsMode, extVlanOperP, fwdOper, pVlanTciFilter,
                      mapperPbits, pServicesInfo, ethFlowsP, uniFlowP);
                    abortOnResExceeded("extractServiceFlows", ret);
                }
            }
        }
    }
    /* Case: Extended VLAN + 802.1p mapper combination. */
    else if (pbits != NULL && pExtTagOperInfo->numberOfEntries > 0 &&
      pTagFilterInfo->numberOfEntries == 0)
    {
        for (i = OMCI_FILTER_PRIO_MIN; i <= OMCI_FILTER_PRIO_MAX; i++)
        {
            if (pbits[i] >= OMCI_FILTER_PRIO_NONE)
            {
                continue;
            }

            mapperPbits = pbits[i];

            for (j = 0; j < pExtTagOperInfo->numberOfEntries; j++)
            {
                if (pExtTagOperInfo->pTagOperTbl[j].removeType ==
                  OMCI_TREATMENT_DISCARD_FRAME)
                {
                    continue;
                }

                extVlanOperP = &pExtTagOperInfo->pTagOperTbl[j];

                ret = extractServiceFlows(ctp, type, inputTpid, outputTpid,
                  dsMode, extVlanOperP, fwdOper, pVlanTciFilter,
                  mapperPbits, pServicesInfo, ethFlowsP, uniFlowP);
                abortOnResExceeded("extractServiceFlows", ret);
            }
        }
    }
    /* Case: VLAN tagging filter + 802.1p mapper combination. */
    else if (pbits != NULL && pExtTagOperInfo->numberOfEntries == 0 &&
      pTagFilterInfo->numberOfEntries > 0)
    {
        for (i = OMCI_FILTER_PRIO_MIN; i <= OMCI_FILTER_PRIO_MAX; i++)
        {
            if (pbits[i] >= OMCI_FILTER_PRIO_NONE)
            {
                continue;
            }

            mapperPbits = pbits[i];

            for (k = 0; k < pTagFilterInfo->numberOfEntries; k++)
            {
                pVlanTciFilter = &pTagFilterInfo->pVlanTciTbl[k];

                ret = extractServiceFlows(ctp, type, inputTpid, outputTpid,
                  dsMode, extVlanOperP, fwdOper, pVlanTciFilter,
                  mapperPbits, pServicesInfo, ethFlowsP, uniFlowP);
                abortOnResExceeded("extractServiceFlows", ret);
            }
        }
    }
    /* Case: Extended VLAN + VLAN tagging filter combination. */
    else if (pbits == NULL && pExtTagOperInfo->numberOfEntries > 0 &&
      pTagFilterInfo->numberOfEntries > 0)
    {
        for (j = 0; j < pExtTagOperInfo->numberOfEntries; j++)
        {
            if (pExtTagOperInfo->pTagOperTbl[j].removeType ==
              OMCI_TREATMENT_DISCARD_FRAME)
            {
                continue;
            }

            extVlanOperP = &pExtTagOperInfo->pTagOperTbl[j];

            for (k = 0; k < pTagFilterInfo->numberOfEntries; k++)
            {
                pVlanTciFilter = &pTagFilterInfo->pVlanTciTbl[k];

                ret = extractServiceFlows(ctp, type, inputTpid, outputTpid,
                  dsMode, extVlanOperP, fwdOper, pVlanTciFilter,
                  mapperPbits, pServicesInfo, ethFlowsP, uniFlowP);
                abortOnResExceeded("extractServiceFlows", ret);
            }
        }
    }
    /* Case: 802.1p mapper only. */
    else if (pbits != NULL && pExtTagOperInfo->numberOfEntries == 0 &&
      pTagFilterInfo->numberOfEntries == 0)
    {
        for (i = OMCI_FILTER_PRIO_MIN; i <= OMCI_FILTER_PRIO_MAX; i++)
        {
            if (pbits[i] >= OMCI_FILTER_PRIO_NONE)
            {
                continue;
            }

            mapperPbits = pbits[i];

            ret = extractServiceFlows(ctp, type, inputTpid, outputTpid,
              dsMode, extVlanOperP, fwdOper, pVlanTciFilter,
              mapperPbits, pServicesInfo, ethFlowsP, uniFlowP);
            abortOnResExceeded("extractServiceFlows", ret);
        }
    }
    /* Case: Extended VLAN only. */
    else if (pbits == NULL && pExtTagOperInfo->numberOfEntries > 0 &&
      pTagFilterInfo->numberOfEntries == 0)
    {
        for (j = 0; j < pExtTagOperInfo->numberOfEntries; j++)
        {
            if (pExtTagOperInfo->pTagOperTbl[j].removeType ==
              OMCI_TREATMENT_DISCARD_FRAME)
            {
                continue;
            }

            extVlanOperP = &pExtTagOperInfo->pTagOperTbl[j];

            ret = extractServiceFlows(ctp, type, inputTpid, outputTpid,
              dsMode, extVlanOperP, fwdOper, pVlanTciFilter,
              mapperPbits, pServicesInfo, ethFlowsP, uniFlowP);
            abortOnResExceeded("extractServiceFlows", ret);
        }
    }
    /* Case: VLAN tagging filter only. */
    else if (pbits == NULL && pExtTagOperInfo->numberOfEntries == 0 &&
      pTagFilterInfo->numberOfEntries > 0)
    {
        for (k = 0; k < pTagFilterInfo->numberOfEntries; k++)
        {
            pVlanTciFilter = &pTagFilterInfo->pVlanTciTbl[k];

            ret = extractServiceFlows(ctp, type, inputTpid, outputTpid,
              dsMode, extVlanOperP, fwdOper, pVlanTciFilter,
              mapperPbits, pServicesInfo, ethFlowsP, uniFlowP);
            abortOnResExceeded("extractServiceFlows", ret);
        }
    }
    /* Case: None. */
    else if (pbits == NULL && pExtTagOperInfo->numberOfEntries == 0 &&
      pTagFilterInfo->numberOfEntries == 0)
    {
        ret = extractServiceFlows(ctp, type, inputTpid, outputTpid,
          dsMode, extVlanOperP, fwdOper, pVlanTciFilter,
          OMCI_DONT_CARE, pServicesInfo, ethFlowsP, uniFlowP);
    }

out1:
    if (ret != CMSRET_SUCCESS)
    {
        omciLog_error("extractServiceFlows() failed, gemPortId=%u",
          ctp->portIdValue);
    }

    omciFlowTrace(
      "===> extractPathFlowsFromFiltersInfo, aniMeId=%d, tagOperNum=%d, "
      "tagFilterNum=%d, ret=%d\n",
      MEID(ctp), pExtTagOperInfo->numberOfEntries,
      pTagFilterInfo->numberOfEntries, ret);

    return ret;
}

/*****************************************************************************
*  FUNCTION:  rutMib_getL2ServiceInfoFromMEs
*  PURPOSE:   Extract service info from related OMCI MEs. First obtain the
*             associated OMCI MEs (VLAN tagging filter, 802.1p mapper,
*             Extended/simple VLAN ME, then compute/derive the service info.
*             Note vlanId/pbits in service info are values on the UNI.
*  PARAMETERS:
*      ctp - pointer to GEM port object.
*      uniOid - UNI OID.
*      uniMeId - UNI ME id.
*      type - OMCI L2 data connectivity model type.
*      pServicesInfo - output service info.
*      ethFlowsP - pointer to the ethFlows (result).
*      uniFlowP - pointer to the UNI ethFlow (result).
*      printB - print the service info.
*  RETURNS:
*      CmsRet.
*  NOTES:
*      None.
*****************************************************************************/
CmsRet rutMib_getL2ServiceInfoFromMEs(GemPortNetworkCtpObject *ctp,
  UINT16 uniOid, UINT32 uniMeId, OmciMapFilterModelType type,
  OmciGemServicesInfo_t *pServicesInfo, OmciEthFlows *ethFlowsP,
  OmciUniEthFlow *uniFlowP, UBOOL8 printB)
{
    UBOOL8 isPbitsNeeded = FALSE, isFilterNeeded = FALSE;
    UINT8 pbits[OMCI_FILTER_PRIO_NONE] = {0};
    UINT32 mapperMeId = 0, bridgeMeId = 0;
    UINT32 extVlanNum = 0;
    OmciExtVlanTagOperInfo_t extTagOperInfo = {0};
    OmciVlanTciFilterInfo_t tagFilterInfo = {0};
    OmciVlanTagOperInfo_t tagOperInfo = {0};
    CmsRet ret = CMSRET_INTERNAL_ERROR;

    initPbitsArray(pbits);

    // setup Extended VLAN tagging rule operation table
    ret = rutMib_allocExtTagOperInfo(uniOid, uniMeId, &extTagOperInfo);
    if (ret != CMSRET_SUCCESS)
        goto out;

    // retrieve VLAN tagging operation configuration data if any
    rutMib_getTagOperInfo(uniOid, uniMeId, &tagOperInfo);

    /* convert Vlan to XVlan if Vlan exists and XVlan does not */
    if (tagOperInfo.tagIsExisted == TRUE && extTagOperInfo.numberOfEntries == 0)
    {
        if (tagOperInfo.upstreamMode == OMCI_VLAN_UPSTREAM_TAG ||
            tagOperInfo.upstreamMode == OMCI_VLAN_UPSTREAM_PREPEND)
        {
            extTagOperInfo.numberOfEntries = extVlanNum = 2;
            extTagOperInfo.pTagOperTbl = omciMem_alloc
                (sizeof(OmciExtVlanTagOper_t) * extVlanNum);
            if (extTagOperInfo.pTagOperTbl == NULL)
            {
                omciLog_error("Cannot allocate memory for OmciExtVlanTagOper_t");
                goto out;
            }
            // set input tpid and output tpid to default values
            extTagOperInfo.inputTpid = extTagOperInfo.outputTpid = 0x8100;
            if (tagOperInfo.downstreamMode == OMCI_VLAN_DOWNSTREAM_STRIP)
                extTagOperInfo.downstreamMode = OMCI_XVLAN_DOWNSTREAM_INVERSE;
            else
                extTagOperInfo.downstreamMode = OMCI_XVLAN_DOWNSTREAM_NONE;
            // convert VLAN oper. to Extended VLAN oper.
            rutMib_convertVlanToXVlan(&tagOperInfo, extTagOperInfo.pTagOperTbl);
        }
    }

    // only config VLAN filter when bridge service profile is existed
    isFilterNeeded = (type == OMCI_MF_MODEL_1_FILTER ||
      type == OMCI_MF_MODEL_1_MAP_FILTER || type == OMCI_MF_MODEL_N_FILTER ||
      type == OMCI_MF_MODEL_N_MAP_FILTER);
    if (isFilterNeeded == TRUE)
    {
        // get bridge ME ID
        ret = mibUtil_getBridgeOidMeIdFromUniMeId(uniOid, uniMeId, NULL,
          &bridgeMeId);
        if (ret != CMSRET_SUCCESS)
        {
            goto out;
        }
        // setup VLAN tagging filter table. OK if not found.
        (void)rutMib_allocTagFilterInfoFromGem(MEID(ctp),
          bridgeMeId, NULL, &tagFilterInfo);
    }

    // only config PBITS when mapper service profile is existed
    // and only for upstream
    isPbitsNeeded = ((ctp->direction != OMCI_FLOW_DOWNSTREAM) &&
      (type == OMCI_MF_MODEL_1_MAP || type == OMCI_MF_MODEL_1_MAP_FILTER ||
      type == OMCI_MF_MODEL_N_MAP || type == OMCI_MF_MODEL_N_MAP_FILTER));
    if (isPbitsNeeded == TRUE)
    {
        ret = mibUtil_getPbitsFromGemPort(MEID(ctp), pbits, &mapperMeId);
        if (ret != CMSRET_SUCCESS)
        {
            omciLog_error("mibUtil_getPbitsFromGemPort() failed, "
              "gemMeId=%d, ret=%d\n",
              MEID(ctp), ret);
            goto out;
        }

        ret = extractPathFlowsFromFiltersInfo(ctp, type, pbits,
          &tagFilterInfo, &extTagOperInfo, pServicesInfo,
          ethFlowsP, uniFlowP);
    }
    else
    {
        ret = extractPathFlowsFromFiltersInfo(ctp, type, NULL,
          &tagFilterInfo, &extTagOperInfo, pServicesInfo,
          ethFlowsP, uniFlowP);
    }

    if (printB == TRUE)
    {
        if (isPbitsNeeded == TRUE)
        {
            omciDebug_dumpGemMapperInfo(mapperMeId, pbits);
        }

        if ((tagFilterInfo.numberOfEntries > 0) &&
          (tagFilterInfo.pVlanTciTbl != NULL))
        {
            omciDebug_dumpVlanFilterInfo(bridgeMeId, &tagFilterInfo);
        }
    }

out:
    if (extTagOperInfo.pTagOperTbl != NULL)
    {
        omciMem_freeAndNullPtr(extTagOperInfo.pTagOperTbl);
    }

    if (tagFilterInfo.pVlanTciTbl != NULL)
    {
        omciMem_freeAndNullPtr(tagFilterInfo.pVlanTciTbl);
    }

    omciFlowTrace("===> getServiceInfoFromMEs, aniMeId=%d, tagOperNum=%d, "
      "tagFilterNum=%d, ret=%d\n",
      MEID(ctp), extTagOperInfo.numberOfEntries,
      tagFilterInfo.numberOfEntries, ret);

    return ret;
}

/*****************************************************************************
*  FUNCTION:  printGemUniFlowInfo
*  PURPOSE:   Print L2 flow info related to the GEM/UNI pair.
*  PARAMETERS:
*      infoP - pointer to the GEM/UNI pair data.
*  RETURNS:
*      None.
*  NOTES:
*      None.
*****************************************************************************/
static void printGemUniFlowInfo(OmciDmGemUniPairInfo *infoP)
{
    CmsRet ret = CMSRET_SUCCESS;
    OmciGemServicesInfo_t *serviceInfoP = NULL;
    GemPortNetworkCtpObject *gemCtpObjP = NULL;
    UBOOL8 found = FALSE;

    found = rutMib_getObjByOidMeId(MDMOID_GEM_PORT_NETWORK_CTP,
      infoP->gemMeId, (void**)&gemCtpObjP);
    if (found != TRUE)
    {
        omciLog_error("Could not get gemMeId %d", infoP->gemMeId);
        return;
    }

    serviceInfoP = omciMem_alloc(sizeof(OmciGemServicesInfo_t));
    if (serviceInfoP != NULL)
    {
        printGemUniPairHdr(infoP, gemCtpObjP->portIdValue);

        ret = rutMib_getL2ServiceInfoFromMEs(gemCtpObjP, infoP->uniOid,
          infoP->uniMeId, infoP->modelType, serviceInfoP, NULL, NULL, TRUE);
        if (ret != CMSRET_SUCCESS)
        {
            omciLog_error("getServiceInfoFromMEs() failed, gemMeId %d"
              "uni(%u,%u)", infoP->gemMeId, infoP->uniOid, infoP->uniMeId);
        }

        printServiceFlowInfo(serviceInfoP);

        /*
         * OMCI Insight:
         * No flow configuration between a GEM and a UNI.
         */
        if ((omciInsightProbeCbFunc != NULL) &&
          (serviceInfoP->numberOfEntries == 0))
        {
            OmciObjKey rObjKey = {0};
            OmciIssueData issueData = {0};

            setOidMeIdKey(rObjKey, infoP->uniOid, infoP->uniMeId);
            setOidMeIdKey(issueData.linkedMe, MDMOID_GEM_PORT_NETWORK_CTP,
              MEID(gemCtpObjP));
            omciInsightProbeCbFunc(&rObjKey, OMCI_ISSUE_NOFLOW, &issueData);
        }

        omciMem_freeAndNullPtr(serviceInfoP);
    }
    else
    {
        omciLog_error("omciMem_alloc() failed");
    }

    mibWrapper_checkAndFreeObj(gemCtpObjP);
}

/*****************************************************************************
*  FUNCTION:  setUniEthFlowFromDsIgmpTci
*  PURPOSE:   Set ethFlow data based on the DsIgmpTci attribute.
*  PARAMETERS:
*      tagNum - Number of VLAN tags.
*      tagType - "downstream IGMP and multicast TCI" opcode.
*      mcastTci - "downstream IGMP and multicast TCI" VLAN tag value.
*      uniEthFlowP - pointer to the UNI ethFlow (result).
*  RETURNS:
*      None.
*  NOTES:
*      None.
*****************************************************************************/
static void setUniEthFlowFromDsIgmpTci(UINT8 tagNum, UINT8 tagType,
  UINT16 mcastTci, OmciUniEthFlow *uniEthFlowP)
{
    UINT8 pbits = ((mcastTci & 0xE000) >> 13);
    UINT8 dei = ((mcastTci & 0x1000) >> 12);
    UINT16 vlanId = (mcastTci & 0x0FFF);

    if (uniEthFlowP->aniFlow.nbrOfTags != 1)
    {
        omciLog_error("tagNum=%u not expected", tagNum);
        return;
    }

    switch (tagType)
    {
        case OMCI_MCAST_DS_TAG_STRIP:
        {
            uniEthFlowP->uniFlow.nbrOfTags = uniEthFlowP->aniFlow.nbrOfTags - 1;
            break;
        }
        case OMCI_MCAST_DS_TAG_REPLACE_TCI:
        case OMCI_MCAST_DS_TAG_REPLACE_TCI_FROM_SUBS:
        {
            uniEthFlowP->uniFlow.vlanTags[0].pbits = pbits;
            uniEthFlowP->uniFlow.vlanTags[0].dei = dei;
            uniEthFlowP->uniFlow.vlanTags[0].vlanId = vlanId;
            uniEthFlowP->uniFlow.nbrOfTags = uniEthFlowP->aniFlow.nbrOfTags;
            break;
        }
        case OMCI_MCAST_DS_TAG_REPLACE_VLAN:
        case OMCI_MCAST_DS_TAG_REPLACE_VLAN_FROM_SUBS:
        {
            uniEthFlowP->uniFlow.vlanTags[0].vlanId = vlanId;
            uniEthFlowP->uniFlow.nbrOfTags = uniEthFlowP->aniFlow.nbrOfTags;
            break;
        }
        default:
        {
            omciLog_debug("tagType=%d not handled", tagType);
            break;
        }
    }
}

/*****************************************************************************
*  FUNCTION:  printMcastUniVlanInfo
*  PURPOSE:   Print UNI-side multicast VLAN info related to the GEM/UNI pair.
*  PARAMETERS:
*      infoP - pointer to the GEM/UNI pair data.
*  RETURNS:
*      None.
*  NOTES:
*      None.
*****************************************************************************/
static void printMcastUniVlanInfo(OmciDmGemUniPairInfo *infoP)
{
    GemPortNetworkCtpObject *gemCtpObjP = NULL;
    OmciUniEthFlow uniFlow = {0};
    UINT8 dsTagType = 0;
    UINT16 dsMcastTci = 0;

    if (mibUtil_isGemPortMulticast(infoP->gemMeId) != TRUE)
    {
        omciLog_debug("Skipping non-multicast gemMeId %d", infoP->gemMeId);
        return;
    }

    if (rutMib_getObjByOidMeId(MDMOID_GEM_PORT_NETWORK_CTP,
      infoP->gemMeId, (void**)&gemCtpObjP) != TRUE)
    {
        omciLog_error("ME(gemctp,%u) not found",
          infoP->gemMeId);
        return;
    }

    /* Set uniFlow inputs. Multicast is mostly 1-tagged in deployment. */
    memset(&uniFlow, 0x0, sizeof(uniFlow));
    uniFlow.uniPort.oid = infoP->uniOid;
    uniFlow.uniPort.meId = infoP->uniMeId;

    initEthFlowData(uniFlow.aniFlow);
    uniFlow.aniFlow.dir = OMCI_ETHFLOW_INGRESS;
    uniFlow.aniFlow.nbrOfTags = 1;
    uniFlow.uniFlow.dir = OMCI_ETHFLOW_EGRESS;

    /* TODO: multiple DsMcastTci values may exist when MSP is configured. */
    if ((rutMib_getDsMcastTciFromUniMeId(infoP->uniOid, infoP->uniMeId,
      OMCI_MCAST_UNIVID_UNSPEC, &dsTagType, &dsMcastTci) == CMSRET_SUCCESS)
      && (dsTagType != OMCI_MCAST_DS_TAG_NONE))
    {
        /* If dsTagType is not NONE, easy. */
        char *mcastDsTagTypeName[] = OmciMcastDsTagCtlName;
        UINT32 mcastDsTagTypeNameSz =
          sizeof(mcastDsTagTypeName) / sizeof(mcastDsTagTypeName[0]);

        setUniEthFlowFromDsIgmpTci(uniFlow.aniFlow.nbrOfTags,
          dsTagType, dsMcastTci, &uniFlow);

        omciPrintf("DsIgmpMcastTci:           type = %d(%s), tci = 0x%x\n",
          dsTagType,
          (dsTagType < mcastDsTagTypeNameSz) ? mcastDsTagTypeName[dsTagType] : "?",
          dsMcastTci);

        printEthFlow("Derived flow at UNI", uniFlow.uniFlow, 0);
    }
    else
    {
        /* Otherwise, find the uniFlow in a hard way. */

        OmciGemServicesInfo_t *serviceInfoP = NULL;
        UINT16 vidList[MCAST_VID_LIST_MAX] = {0};
        UINT32 vidListNum = 0;
        UINT32 idx;
        UBOOL8 isFlowVlanDif = FALSE;
        OmciEthFlow refFlow;

        serviceInfoP = omciMem_alloc(sizeof(OmciGemServicesInfo_t));
        if (serviceInfoP == NULL)
        {
            omciLog_error("omciMem_alloc() failed");
            goto out1;
        }

        if (rutMib_getMcastAclAniVidListFromUniMeId(
          infoP->uniOid, infoP->uniMeId, OMCI_MCAST_UNIVID_UNSPEC,
          TRUE, &vidListNum, &vidList[0]) != CMSRET_SUCCESS)
        {
            vidListNum = 1;
            vidList[0] = (UINT16)OMCI_DONT_CARE;
        }

        /*
         * OMCI Insight:
         * Multiple Multicast VLANs in DACL table.
         */
        if ((omciInsightProbeCbFunc != NULL) && (vidListNum > 1))
        {
            OmciObjKey rObjKey = {0};
            OmciIssueData issueData = {0};

            setOidMeIdKey(rObjKey, infoP->uniOid, infoP->uniMeId);
            issueData.data32 = vidListNum;
            omciInsightProbeCbFunc(&rObjKey, OMCI_ISSUE_XMVLAN, &issueData);
        }

        for (idx = 0; idx < vidListNum; idx++)
        {
            uniFlow.aniFlow.vlanTags[0].vlanId = vidList[idx];
            uniFlow.isFlowMatched = FALSE;

            if (OMCI_IS_DONT_CARE(vidList[idx]))
            {
                omciPrintf("Multicast VLAN in DACL:   vid(ANI) = <X>\n");
            }
            else
            {
                omciPrintf("Multicast VLAN in DACL:   vid(ANI) = %4d\n",
                  vidList[idx]);
            }

            /* Obtain the uniFlow. */
            if (rutMib_getL2ServiceInfoFromMEs(gemCtpObjP, infoP->uniOid,
              infoP->uniMeId, infoP->modelType, serviceInfoP,
              NULL, &uniFlow, TRUE) != CMSRET_SUCCESS)
            {
                omciLog_error("getServiceInfoFromMEs() failed, "
                  "gemMeId=%u, uni(%u,%u)",
                  infoP->gemMeId, infoP->uniOid, infoP->uniMeId);
                continue;
            }

            if (uniFlow.isFlowMatched == TRUE)
            {
                if (idx == 0)
                {
                    (void)memcpy_s(&refFlow, sizeof(OmciEthFlow),
                      &uniFlow.uniFlow, sizeof(OmciEthFlow));
                }
                else
                {
                    isFlowVlanDif = ((isFlowVlanDif != TRUE) &&
                      (memcmp(&refFlow, &uniFlow.uniFlow,
                      sizeof(OmciEthFlow)) != 0)) ? TRUE : isFlowVlanDif;
                }

                printEthFlow("Derived flow at UNI", uniFlow.uniFlow, 0);
            }
            else
            {
                omciPrintf("Derived flow at UNI:      None");
            }

            if ((omciInsightProbeCbFunc != NULL) &&
              (uniFlow.isFlowMatched != TRUE))
            {
                OmciObjKey rObjKey = {0};
                OmciIssueData issueData = {0};

                setOidMeIdKey(rObjKey, MDMOID_GEM_PORT_NETWORK_CTP,
                  infoP->gemMeId);
                setOidMeIdKey(issueData.linkedMe,
                  infoP->uniOid, infoP->uniMeId);
                issueData.data32 = vidList[idx];
                omciInsightProbeCbFunc(&rObjKey, OMCI_ISSUE_NOFLOWVLAN,
                  &issueData);
            }
        }

        /*
         * OMCI Insight:
         * Multiple resulting VLANs on UNI for multicast flows.
         * Such configuration is allowed by G.988, however it is not
         * widely used, especially in the ONU/RG (HGU) mode. And it can be
         * an issue when the RG domain expects one single VID.
         */
        if ((omciInsightProbeCbFunc != NULL) && (isFlowVlanDif == TRUE))
        {
            OmciObjKey rObjKey = {0};
            OmciIssueData issueData = {0};

            setOidMeIdKey(rObjKey, infoP->uniOid, infoP->uniMeId);
            issueData.data32 = vidListNum;
            omciInsightProbeCbFunc(&rObjKey, OMCI_ISSUE_MFLOWVLANCFG,
              &issueData);
        }

        omciMem_freeAndNullPtr(serviceInfoP);
    }

out1:
    mibWrapper_checkAndFreeObj(gemCtpObjP);
}

/*****************************************************************************
*  FUNCTION:  omciDebug_dumpL2DataServiceInfo
*  PURPOSE:   Print OMCI L2 data service model info.
*  PARAMETERS:
*      None.
*  RETURNS:
*      None.
*  NOTES:
*      None.
*****************************************************************************/
void omciDebug_dumpL2DataServiceInfo(void)
{
    omciPrintf("-----------------------------------------------------\n");
    omciPrintf("OMCI L2 data service model:\n");

    omciDm_traverseGemUniLList(printGemUniFlowInfo);
    omciPrintf("\n");
}

/*****************************************************************************
*  FUNCTION:  omciDebug_dumpL2McastVlanInfo
*  PURPOSE:   Print OMCI L2 multicast VLAN info.
*  PARAMETERS:
*      None.
*  RETURNS:
*      None.
*  NOTES:
*      None.
*****************************************************************************/
void omciDebug_dumpL2McastVlanInfo(void)
{
    omciPrintf("-----------------------------------------------------\n");
    omciPrintf("OMCI multicast VLAN info:\n");

    omciDm_traverseGemUniLList(printMcastUniVlanInfo);

    omciPrintf("\n");
}
