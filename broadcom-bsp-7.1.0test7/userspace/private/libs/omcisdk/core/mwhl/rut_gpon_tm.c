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
*      OMCI RUT utility that configures QoS, also including T-CONT, GEM etc.
*
*****************************************************************************/

/* ---- Include Files ----------------------------------------------------- */

#include "owsvc_api.h"
#include "me_handlers.h"
#include "omcimwll_util.h"
#include "omci_pm_api.h"


/* ---- Private Constants and Types --------------------------------------- */

typedef struct
{
    TrafficDescriptorObject *tdObjP;
    UBOOL8 reset;
} OmciTdCfgScratchPad;


/* ---- Macro API definitions --------------------------------------------- */

#define getGemPortTypeByDir(_d, _m) \
  (((_d) != OMCI_FLOW_DOWNSTREAM) ? OMCI_SERVICE_UNICAST : \
  ((_m) ? OMCI_SERVICE_MULTICAST : OMCI_SERVICE_BROADCAST))


/* ---- Private Function Prototypes --------------------------------------- */

/*
 * The upstream queue configuration can be triggered by the update of
 * GEM, traffic descriptor, traffic scheduler, priority queue, and T-CONT.
 * When one of the MEs is updated, the handler function needs to carry the
 * newObj info of the updated ME instance, and find other relevant ME
 * instances in the OMCI MIB. Also refer rutGpon_configUsQueue().
 */
static CmsRet configUsQueueByGemPortTcont(const GemPortNetworkCtpObject *ctp,
  TContObject *tcontObjP);
static CmsRet configUsQueueByRelatedMes(UBOOL8 isNewQueue,
  const GemPortNetworkCtpObject *ctp, TContObject *tcontObjP,
  TrafficDescriptorObject *tdObjP, UBOOL8 tdReset);
static void configUsQueueShaperByGemTd(const GemPortNetworkCtpObject *ctp,
  TrafficDescriptorObject *tdObjP, UBOOL8 tdReset);
static CmsRet deleteUsQueueByGem(const GemPortNetworkCtpObject *ctp);
static UINT32 getUsQueueGemUserNum(UINT16 priQMeId);

static UBOOL8 configSingleGemTd(void *objP, void *ctxP);
static UBOOL8 configSingleMacBpTd(void *objP, void *ctxP);

static void getGemPortUsDsPQId(const GemPortNetworkCtpObject *ctp,
  UINT16 *usPQIdP, UINT16 *dsPQIdP);
void setUsQueueTmInitParams(TContObject *tcontObjP,
  UBOOL8 *isComplexTsP, UINT32 *tmPolicyP, int *numQueuesP);


/* ---- Private Variables ------------------------------------------------- */


/* ---- Functions --------------------------------------------------------- */

/*****************************************************************************
*  FUNCTION:  deleteUsQueueByGem
*  PURPOSE:   Delete upstream queue for a given GEM port.
*  PARAMETERS:
*      ctp - pointer to GEM port object.
*  RETURNS:
*      CmsRet.
*  NOTES:
*      None.
*****************************************************************************/
static CmsRet deleteUsQueueByGem(const GemPortNetworkCtpObject *gemCtpObjP)
{
    OmciUsPQDeleteContext ctx = {0};
    UINT32 usQId;
    CmsRet ret = CMSRET_SUCCESS;

    if (omciCfg_getOmciTmOption() == OMCI_TRAFFIC_MANAGEMENT_RATE)
    {
        omciLog_notice("For rate controlled ONU, GEM port ME does not"
          "include PQ info.");
        return CMSRET_SUCCESS;
    }

    ret = mibUtil_getUsQidFromGemPort(MEID(gemCtpObjP), &usQId);
    if (ret != CMSRET_SUCCESS)
    {
        omciLog_error("getUsQidFromGemPortNetworkCtp() failed, "
          "ME(gemctp,%u)", MEID(gemCtpObjP));
        return CMSRET_OBJECT_NOT_FOUND;
    }

    ctx.qid = usQId;
    ctx.tcontMeId = gemCtpObjP->TContPtr;
    ret = (CmsRet)mwLL_deletePriorityQueueUs(NULL, &ctx);
    if (ret != CMSRET_SUCCESS)
    {
        omciLog_error("deleteUsQueue() failed, ME(gemctp,%u), "
          "usTrafficMgmtPtr=%u",
          MEID(gemCtpObjP), gemCtpObjP->usTrafficMgmtPtr);
    }

    omciDebugPrint(OMCI_DEBUG_MODULE_RULE,
      "===> deleteUsQueueByGem, ME(gemctp,%u), ret=%d\n",
      MEID(gemCtpObjP), ret);

    return ret;
}

/*****************************************************************************
*  FUNCTION:  configUsQueueShaperByGemTd
*  PURPOSE:   Configure upstream queue shaping for the given GEM and TD.
*  PARAMETERS:
*      ctp - pointer to GEM port object.
*      tdObj - pointer to traffic descriptor object.
*      tdReset - reset flag, true: set traffic descriptor related
*        configuration to default.
*  RETURNS:
*      CmsRet.
*  NOTES:
*      This implementation uses priority queue to configure GEM port shaping.
*      The assumption is either each GEM port has its own priority queue, or
*      multiple GEM ports sharing the same PQ have the same traffic descriptor
*      configuration.
*      To handle the case that multiple GEM ports share one priority queue,
*      check whether current GEM is the only user of the priority queue. If
*      not, do not configure shaping on the upstream queue.
*      The priority queue must have been created before the shaping
*      configuration is applied.
*****************************************************************************/
static void configUsQueueShaperByGemTd(const GemPortNetworkCtpObject *ctp,
  TrafficDescriptorObject *tdObjP, UBOOL8 tdReset)
{
    UBOOL8 found = FALSE;
    CmsRet ret = CMSRET_SUCCESS;
    TContObject *tcontObjP = NULL;

    /* An upstream PQ may exist only if T-CONT has a valid alloc-id. */
    found = rutMib_getObjByOidMeId(MDMOID_T_CONT, ctp->TContPtr,
      (void**)&tcontObjP);
    if (found != TRUE)
    {
        omciLog_notice("rutMib_getObjByOidMeId() failed, ME(gemctp,%u), "
          "ME(TContPtr,%u)", MEID(ctp), ctp->TContPtr);
        return;
    }

    if (getUsQueueGemUserNum(ctp->usTrafficMgmtPtr) <= 1)
    {
        ret = configUsQueueByRelatedMes(FALSE, ctp, tcontObjP, tdObjP,
          tdReset);
        if (ret != CMSRET_SUCCESS)
        {
            omciLog_error("configGemPortUsQueue() failed, ME(gemctp,%u)",
              MEID(ctp));
        }
    }

    mibWrapper_checkAndFreeObj(tcontObjP);
}

/*****************************************************************************
*  FUNCTION:  configUsQueueByRelatedMes
*  PURPOSE:   Configure upstream queue using relevant MEs as input.
*  PARAMETERS:
*      isNewQueue - possible new queue indication.
*      ctp - pointer to GEM port object.
*      tcontObjP - pointer to T-CONT object.
*      tdObj - pointer to traffic descriptor object.
*      tdReset - reset flag, true: set traffic descriptor related
*        configuration to default.
*  RETURNS:
*      CmsRet.
*  NOTES:
*      None.
*****************************************************************************/
static CmsRet configUsQueueByRelatedMes(UBOOL8 isNewQueue,
  const GemPortNetworkCtpObject *ctp, TContObject *tcontObjP,
  TrafficDescriptorObject *tdObjP, UBOOL8 tdReset)
{
    PriorityQueueObject *pqObjP = NULL;
    TrafficSchedulerObject *tsObjP = NULL;
    OmciObjKey rObjKey = {0};
    OmciPQUpdateContext ctx = {0};
    CmsRet ret = CMSRET_SUCCESS;

    if (omciCfg_getOmciTmOption() == OMCI_TRAFFIC_MANAGEMENT_RATE)
    {
        omciLog_notice("For rate controlled ONU, GEM port ME does not"
          "include PQ info.");
        return CMSRET_SUCCESS;
    }

    if (mibUtil_isAllocIdInitValue(tcontObjP->allocId) == TRUE)
    {
        omciLog_error("Invalid allocId for ME(tCont,%u)",
          MEID(tcontObjP));
        return CMSRET_SUCCESS;
    }

    if (rutMib_getObjByOidMeId(MDMOID_PRIORITY_QUEUE,
      ctp->usTrafficMgmtPtr, (void**)&pqObjP) != TRUE)
    {
        omciLog_error("getQidFromPriorityQueue() failed, ME(gemctp,%u)",
          MEID(ctp));
        return CMSRET_SUCCESS;
    }

    /* Check the existence of traffic scheduler. */
    if ((isValidMeIdEx(pqObjP->trafficSchedulerPtr) == TRUE) &&
      (rutMib_getObjByOidMeId(MDMOID_TRAFFIC_SCHEDULER,
      pqObjP->trafficSchedulerPtr, (void**)&tsObjP) != TRUE))
    {
        omciLog_debug("ME(pq,%u), non-existing "
          "trafficSchedulerPtr(%u)",
          MEID(pqObjP), pqObjP->trafficSchedulerPtr);
    }

    ret = rutGpon_buildUsPQUpdateContextByRelatedMes(pqObjP, isNewQueue,
      tcontObjP, tsObjP, ((tdReset == TRUE) ? NULL : tdObjP), TRUE, &ctx);
    gotoOutOnErrMeKey("buildUsPQUpdateContextByRelatedMes() failed",
      OID(pqObjP), MEID(pqObjP), ret, out1);

    setOidMeIdKey(rObjKey, OID(pqObjP), MEID(pqObjP));
    ret = (CmsRet)mwLL_configPriorityQueueUs(&rObjKey, &ctx);
    if (ret != CMSRET_SUCCESS)
    {
        omciLog_error("mwLL failed, ME(gemctp,%u)", MEID(ctp));
    }

out1:
    mibWrapper_checkAndFreeObj(tsObjP);
    mibWrapper_checkAndFreeObj(pqObjP);

    omciDebugPrint(OMCI_DEBUG_MODULE_RULE,
      "===> configGemTcontUsQueue, ME(gemctp,%u), ret=%d\n",
      MEID(ctp), ret);

    return ret;
}

/*****************************************************************************
*  FUNCTION:  rutGpon_configUsQueueByGemPort
*  PURPOSE:   Configure upstream queue using GEM port as input.
*  PARAMETERS:
*      ctp - pointer to GEM port object.
*      isNewQueue - possible new queue indication.
*  RETURNS:
*      CmsRet.
*  NOTES:
*      None.
*****************************************************************************/
CmsRet rutGpon_configUsQueueByGemPort(const GemPortNetworkCtpObject *ctp,
  UBOOL8 isNewQueue)
{
    UBOOL8 found = FALSE;
    TContObject *tcontObjP = NULL;
    TrafficDescriptorObject *tdObjFindP = NULL;
    TrafficDescriptorObject *tdObjUseP = NULL;
    CmsRet ret = CMSRET_SUCCESS;

    /* An upstream PQ may exist only if T-CONT has a valid alloc-id. */
    found = rutMib_getObjByOidMeId(MDMOID_T_CONT, ctp->TContPtr,
      (void**)&tcontObjP);
    if (found != TRUE)
    {
        omciLog_notice("rutMib_getObjByOidMeId() failed, ME(tCont,%u)",
          ctp->TContPtr);
        return CMSRET_SUCCESS;
    }

    found = rutMib_getObjByOidMeId(MDMOID_TRAFFIC_DESCRIPTOR,
      ctp->usTrafficDescProfilePtr, (void**)&tdObjFindP);
    if (found == TRUE)
    {
        tdObjUseP = tdObjFindP;
    }

    ret = configUsQueueByRelatedMes(isNewQueue, ctp, tcontObjP, tdObjUseP,
      FALSE);
    if (ret != CMSRET_SUCCESS)
    {
        omciLog_error("configUsQueueByRelatedMes() failed, ME(gemctp,%u)",
          MEID(ctp));
    }

    mibWrapper_checkAndFreeObj(tcontObjP);
    mibWrapper_checkAndFreeObj(tdObjFindP);

    omciDebugPrint(OMCI_DEBUG_MODULE_RULE,
      "===> configUsQueueByGemPort, ME(gemctp,%u), ret=%d\n",
      MEID(ctp), ret);

    return ret;
}

/*****************************************************************************
*  FUNCTION:  configUsQueueByGemPortTcont
*  PURPOSE:   Configure upstream queue using GEM port and T-CONT as input.
*  PARAMETERS:
*      ctp - pointer to GEM port object.
*      tcontObjP - pointer to T-CONT object.
*  RETURNS:
*      CmsRet.
*  NOTES:
*****************************************************************************/
static CmsRet configUsQueueByGemPortTcont(const GemPortNetworkCtpObject *ctp,
  TContObject *tcontObjP)
{
    UBOOL8 found = FALSE;
    TrafficDescriptorObject *tdObjFindP = NULL;
    TrafficDescriptorObject *tdObjUseP = NULL;
    CmsRet ret = CMSRET_SUCCESS;

    found = rutMib_getObjByOidMeId(MDMOID_TRAFFIC_DESCRIPTOR,
      ctp->usTrafficDescProfilePtr, (void**)&tdObjFindP);
    if (found == TRUE)
    {
        tdObjUseP = tdObjFindP;
    }

    ret = configUsQueueByRelatedMes(TRUE, ctp, tcontObjP, tdObjUseP,
      FALSE);
    if (ret != CMSRET_SUCCESS)
    {
        omciLog_error("configUsQueueByRelatedMes() failed, ME(gemctp,%u)",
          MEID(ctp));
    }

    mibWrapper_checkAndFreeObj(tdObjFindP);

    omciDebugPrint(OMCI_DEBUG_MODULE_RULE,
      "===> configUsQueueByGemPortTcont, ME(gemctp,%u), ret=%d\n",
      MEID(ctp), ret);

    return ret;
}

/*****************************************************************************
*  FUNCTION:  rutGpon_configPptpEthShaping
*  PURPOSE:   Configure PPTP ETH UNI upstream/downstream QoS shaping.
*  PARAMETERS:
*      mbpcdObjP - pointer to MAC bridge port object.
*      dir - upstream or downstream.
*      reset - reset flag, true: set traffic descriptor related
*        configuration to default.
*  RETURNS:
*      CmsRet.
*  NOTES:
*      None.
*****************************************************************************/
CmsRet rutGpon_configPptpEthShaping(MacBridgePortConfigDataObject
  *mbpcdObjP, OmciFLowDirection dir, UBOOL8 reset)
{
    OmciObjKey objKey = {0};
    UBOOL8 found = FALSE;
    TrafficDescriptorObject *tdObjP = NULL;
    OmciTdUpdateContext ctx = {0};
    CmsRet ret = CMSRET_SUCCESS;

    setOidMeIdKey(objKey, MDMOID_PPTP_ETHERNET_UNI, mbpcdObjP->tpPointer);

    ctx.mbpcdObjP = mbpcdObjP;
    ctx.dir = dir;
    ctx.reset = reset;

    if (dir == OMCI_FLOW_UPSTREAM)
    {
        found = rutMib_getObjByOidMeId(MDMOID_TRAFFIC_DESCRIPTOR,
          mbpcdObjP->inTdPointer, (void**)&tdObjP);
    }
    else
    {
        found = rutMib_getObjByOidMeId(MDMOID_TRAFFIC_DESCRIPTOR,
          mbpcdObjP->outTdPointer, (void**)&tdObjP);
    }

    ctx.tdObjP = (found == TRUE) ? tdObjP : NULL;

    ret = (CmsRet)mwLL_configPptpEthUniShaping(&objKey, &ctx);

    mibWrapper_checkAndFreeObj(tdObjP);

    return ret;
}

/*****************************************************************************
*  FUNCTION:  configSingleGemTd
*  PURPOSE:   Configure traffic descriptor on a single object.
*  PARAMETERS:
*      objP - pointer to the object.
*      ctxP - pointer to the input data.
*  RETURNS:
*      TRUE: continue the traversing.
*  NOTES:
*      None.
*****************************************************************************/
static UBOOL8 configSingleGemTd(void *objP, void *ctxP)
{
    GemPortNetworkCtpObject *ctpObjP = (GemPortNetworkCtpObject*)objP;
    OmciTdCfgScratchPad *padP = (OmciTdCfgScratchPad*)ctxP;

    if (ctpObjP->usTrafficDescProfilePtr == MEID(padP->tdObjP))
    {
        configUsQueueShaperByGemTd(ctpObjP, padP->tdObjP, padP->reset);
    }

    return TRUE;
}

/*****************************************************************************
*  FUNCTION:  configSingleMacBpTd
*  PURPOSE:   Configure traffic descriptor on a single object.
*  PARAMETERS:
*      objP - pointer to the object.
*      ctxP - pointer to the input data.
*  RETURNS:
*      TRUE: continue the traversing.
*  NOTES:
*      None.
*****************************************************************************/
static UBOOL8 configSingleMacBpTd(void *objP, void *ctxP)
{
    MacBridgePortConfigDataObject *portP = (MacBridgePortConfigDataObject*)objP;
    OmciTdCfgScratchPad *padP = (OmciTdCfgScratchPad*)ctxP;
    UBOOL8 usFound = FALSE;
    UBOOL8 dsFound = FALSE;

    usFound = ((portP->inTdPointer == MEID(padP->tdObjP)) &&
      (portP->tpType == OMCI_BP_TP_PPTP_ETH));
    dsFound = ((portP->outTdPointer == MEID(padP->tdObjP)) &&
      (portP->tpType == OMCI_BP_TP_PPTP_ETH));
    if (usFound == TRUE)
    {
        rutGpon_configPptpEthShaping(portP,
          OMCI_FLOW_UPSTREAM, padP->reset);
    }
    if (dsFound == TRUE)
    {
        rutGpon_configPptpEthShaping(portP,
          OMCI_FLOW_DOWNSTREAM, padP->reset);
    }

    return TRUE;
}

/*****************************************************************************
*  FUNCTION:  rutGpon_configTD
*  PURPOSE:   Configure traffic descriptor.
*  PARAMETERS:
*      tdObjP - pointer to the traffic descriptor object.
*      reset - reset flag, true: set traffic descriptor related configuration
*        to default.
*  RETURNS:
*      CmsRet.
*  NOTES:
*      This implementation assumes a TD instance may be shared by multiple
*      GEM port or MAC bridge port config data instances, therefore the search
*      continues when the first match is found. This assumption may not be
*      always the case.
*****************************************************************************/
void rutGpon_configTD(TrafficDescriptorObject *tdObjP, UBOOL8 reset)
{
    OmciTdCfgScratchPad pad = {0};

    pad.tdObjP = tdObjP;
    pad.reset = reset;

    /* First check the GEM port. */
    mibWrapper_traverseObj(MDMOID_GEM_PORT_NETWORK_CTP, NULL,
      configSingleGemTd, &pad);

    /* Secondly check the macBridgePort. */
    mibWrapper_traverseObj(MDMOID_MAC_BRIDGE_PORT_CONFIG_DATA, NULL,
      configSingleMacBpTd, &pad);
}

/*****************************************************************************
*  FUNCTION:  rutGpon_deConfigGemPort
*  PURPOSE:   GEM port deletion handler. Disable GEM port, de-configure GEM
*             port, set interface down, remove GEM port interface.
*  PARAMETERS:
*      ctp - pointer to GEM port object.
*  RETURNS:
*      CmsRet.
*  NOTES:
*      In case multiple GEM ports share one US PQ, configGemPortShapingUs()
*      should not be called when one GEM port is removed and other GEM ports
*      are still using the US PQ. This function also supports the option of
*      removing PQ when it is not used by any GEM port.
*****************************************************************************/
CmsRet rutGpon_deConfigGemPort(const GemPortNetworkCtpObject *ctp)
{
    OmciMwObjInfo iObjInfo = {0};
    OmciGemPortDeleteContext ctx = {0};
    TrafficDescriptorObject *tdObjP = NULL;
    UBOOL8 foundTd = FALSE;
    CmsRet ret = CMSRET_SUCCESS;

    initIObjInfo(iObjInfo, ctp, NULL, NULL, NULL);

    ctx.isMcast = (ctp->direction == OMCI_FLOW_DOWNSTREAM) ?
      mibUtil_isGemPortMulticast(MEID(ctp)) : FALSE;

    /*
     * Special handling for GemPortNetworkCtpObject: the mwLL delete
     * function is invoked twice, here for the first time.
     */
    ctx.updatePhase = MW_UPDATE_PHASE_0;
    ret = (CmsRet)mwLL_gemPortNetworkCtpObj_delete(&iObjInfo, &ctx);
    if (ret != CMSRET_SUCCESS)
    {
        omciLog_error("mwLL failed, ME(gemctp,%u), ret=%d",
          MEID(ctp), ret);
        return ret;
    }

    /* Upstream queue handling. */
    if (ctp->direction != OMCI_FLOW_DOWNSTREAM)
    {
        /* Reset upstream shaping. */
        if (ctp->usTrafficDescProfilePtr)
        {
            foundTd = rutMib_getObjByOidMeId(MDMOID_TRAFFIC_DESCRIPTOR,
              ctp->usTrafficDescProfilePtr, (void**)&tdObjP);
            if (foundTd == TRUE)
            {
                configUsQueueShaperByGemTd(ctp, tdObjP, TRUE);
                mibWrapper_checkAndFreeObj(tdObjP);
            }
        }

        if (omciCfg_getOmciTmOption() != OMCI_TRAFFIC_MANAGEMENT_RATE)
        {
            /* Remove GEM from upstream PQ linker. */
            omciDm_removeLinkedMe(MDMOID_PRIORITY_QUEUE,
              ctp->usTrafficMgmtPtr,
              MDMOID_GEM_PORT_NETWORK_CTP, MEID(ctp));
        }

        /* Delete the us HW queue if it is not used by any GEM port anymore. */
        if ((getUsQueueGemUserNum(ctp->usTrafficMgmtPtr)
          == 0) && (omciCfg_getUsPQInitMode() == OMCI_USPQ_INIT_GEM))
        {
            ret = deleteUsQueueByGem(ctp);
        }
    }

    /* Delete VLAN rules associated with the GEM. */
    mwLL_deleteRulesByGemObj(ctp);

    /*
     * Special handling for GemPortNetworkCtpObject: the mwLL delete
     * function is invoked for the second time.
     */
    ctx.updatePhase = MW_UPDATE_PHASE_1;
    ret = (CmsRet)mwLL_gemPortNetworkCtpObj_delete(&iObjInfo, &ctx);
    if (ret != CMSRET_SUCCESS)
    {
        omciLog_error("mwLL failed, ME(gemctp,%u), ret=%d", MEID(ctp), ret);
        return ret;
    }

    omciDebugPrint(OMCI_DEBUG_MODULE_RULE,
      "===> rutGpon_deConfigGemPort, ME(gemctp,%u), ret=%d\n",
      MEID(ctp), ret);

    return ret;
}

/*****************************************************************************
*  FUNCTION:  getGemPortUsDsPQId
*  PURPOSE:   Get us/ds priority queue id from the GEM port in OMCI MIB.
*             queue id is the 0-based index within the parent T-CONT/port.
*  PARAMETERS:
*      ctp - pointer to GEM port object.
*      usPQIdP - pointer to us queue id.
*      dsPQIdP - pointer to ds queue id.
*  RETURNS:
*      None.
*  NOTES:
*      None.
*****************************************************************************/
static void getGemPortUsDsPQId(const GemPortNetworkCtpObject *ctp,
  UINT16 *usPQIdP, UINT16 *dsPQIdP)
{
    UINT16 usPQId = OMCI_QID_NOT_EXIST;
    UINT16 dsPQId = OMCI_QID_NOT_EXIST;
    CmsRet ret = CMSRET_SUCCESS;

    if (ctp->direction != OMCI_FLOW_DOWNSTREAM)
    {
        ret = mibUtil_getQidFromPriorityQueue(ctp->usTrafficMgmtPtr,
          &usPQId, NULL);
        if (ret != CMSRET_SUCCESS)
        {
            omciLog_error("getQidFromPriorityQueue(us) failed, "
              "GEM meId=%u, portIdValue=%u, usTrafficMgmtPtr=%u, ret=%d",
              MEID(ctp), ctp->portIdValue, ctp->usTrafficMgmtPtr, ret);
        }
    }

    ret = mibUtil_getQidFromPriorityQueue(ctp->dsPriQueuePtr,
      &dsPQId, NULL);
    if (ret != CMSRET_SUCCESS)
    {
        omciLog_error("getQidFromPriorityQueue(ds) failed, "
          "GEM meId=%u, portIdValue=%u, dsPriQueuePtr=%u, ret=%d",
          MEID(ctp), ctp->portIdValue, ctp->dsPriQueuePtr, ret);
    }

    if (usPQIdP != NULL)
    {
        *usPQIdP = usPQId;
    }

    if (dsPQIdP != NULL)
    {
        *dsPQIdP = dsPQId;
    }
}

/*****************************************************************************
*  FUNCTION:  rutGpon_buildGemPortUpdateContext
*  PURPOSE:   Construct MW context.
*  PARAMETERS:
*      objP - pointer to the object.
*      ctxP - configuration context pointer.
*  RETURNS:
*      CmsRet.
*  NOTES:
*      None.
*****************************************************************************/
CmsRet rutGpon_buildGemPortUpdateContext(GemPortNetworkCtpObject *objP,
  OmciGemPortUpdateContext *ctxP)
{
    TContObject *tcontObjP = NULL;

    memset(ctxP, 0x0, sizeof(OmciGemPortUpdateContext));

    /* If GEM port is bidirectional then get T-CONT. */
    if (objP->direction != OMCI_FLOW_DOWNSTREAM)
    {
        if (rutMib_getObjByOidMeId(MDMOID_T_CONT, objP->TContPtr,
          (void**)&tcontObjP) == TRUE)
        {
            ctxP->tcontObjP = tcontObjP;
        }
        else
        {
            omciLog_error("ME(gemctp,%u), non-existing TContPtr(%u)",
              MEID(objP), objP->TContPtr);
            return CMSRET_OBJECT_NOT_FOUND;
        }
    }

    ctxP->gemPortType = getGemPortTypeByDir(objP->direction,
      rutMib_isGemPortMulticast(MEID(objP)));

    /* Get US/DS priority queue id from the GEM port. */
    getGemPortUsDsPQId(objP, &(ctxP->usPQId), &(ctxP->dsPQId));

    return CMSRET_SUCCESS;
}

/*****************************************************************************
*  FUNCTION:  rutGpon_buildMcastGemUpdateContext
*  PURPOSE:   Construct MW context.
*  PARAMETERS:
*      objP - pointer to MulticastGemInterworkingTpObject.
*      ctxP - configuration context pointer.
*  RETURNS:
*      CmsRet.
*  NOTES:
*      None.
*****************************************************************************/
CmsRet rutGpon_buildMcastGemUpdateContext(MulticastGemInterworkingTpObject *objP,
  OmciMBcastGemPortUpdateContext *ctxP)
{
    GemPortNetworkCtpObject *ctpObjP = NULL;
    UBOOL8 found = FALSE;
    CmsRet ret = CMSRET_SUCCESS;

    found = rutMib_getObjByOidMeId(MDMOID_GEM_PORT_NETWORK_CTP,
      objP->gemPortNetCtpConnPtr, (void**)&ctpObjP);
    if (found == TRUE)
    {
        ctxP->gemCtpObjP = ctpObjP;
        getGemPortUsDsPQId(ctpObjP, NULL, &(ctxP->dsPQId));
    }
    else
    {
        ret = CMSRET_OBJECT_NOT_FOUND;
        omciLog_debug("oidMeId(%u,%u) not found", MDMOID_GEM_PORT_NETWORK_CTP,
          objP->gemPortNetCtpConnPtr);
    }

    return ret;
}

/*****************************************************************************
*  FUNCTION:  rutGpon_configGemPortAllocId
*  PURPOSE:   Re-configure all related GEM ports in case alloc-id is changed.
*  PARAMETERS:
*      tcontObjP - pointer to T-CONT object.
*  RETURNS:
*      CMSRET_SUCCESS, or the first mwLL error encountered while iterating.
*      All matching GEM ports are always processed; iteration continues even
*      after a failure so that one bad port does not block the rest.
*  NOTES:
*      Uses the get-modify-set pattern: each GEM CTP is obtained as an owned
*      copy (no GET callback, so PAL is not queried), the mwLL layer updates
*      encryptionState on that copy, and the result is written back to the
*      MIB with mibWrapper_setObjNoRclCb (no EDIT callback fired).
*****************************************************************************/
CmsRet rutGpon_configGemPortAllocId(TContObject *tcontObjP)
{
    GemPortNetworkCtpObject *ctpObjP = NULL;
    InstanceInfo ii = {0};
    UINT32 meInst = OMCI_MEID_ALL;
    OmciMwObjInfo iObjInfo = {0};
    OmciObjKey rObjKey = {0};
    OmciTcontUpdateContext llCtx = {0};
    CmsRet ret = CMSRET_SUCCESS;
    CmsRet mwllRet = CMSRET_SUCCESS;

    while (mibWrapper_getNextObjByOidMeId(MDMOID_GEM_PORT_NETWORK_CTP,
      meInst, MIBACCESS_NOCALLBACK, (void**)&ctpObjP, &ii) == TRUE)
    {
        meInst = MEID(ctpObjP);

        if ((ctpObjP->direction != OMCI_FLOW_DOWNSTREAM) &&
          (ctpObjP->TContPtr == MEID(tcontObjP)))
        {
            initIObjInfo(iObjInfo, ctpObjP, NULL, NULL, NULL);

            mwllRet = (CmsRet)mwLL_gemPortNetworkCtpObj_get(&iObjInfo, NULL);
            if (mwllRet != CMSRET_SUCCESS)
            {
                omciLog_error("mwLL failed, ME(gemctp,%u), ret=%d",
                  MEID(ctpObjP), mwllRet);
                if (ret == CMSRET_SUCCESS)
                {
                    ret = mwllRet;
                }
            }
            else
            {
                setOidMeIdKey(rObjKey, OID(ctpObjP), MEID(ctpObjP));
                llCtx.tcontObjP = tcontObjP;
                llCtx.gemCtpObjP = ctpObjP;
                llCtx.gemPortType = getGemPortTypeByDir(ctpObjP->direction,
                  rutMib_isGemPortMulticast(MEID(ctpObjP)));
                mwllRet = (CmsRet)mwLL_configGemPortNetworkCtpTcont(&rObjKey,
                  &llCtx);
                if (mwllRet == CMSRET_SUCCESS)
                {
                    /*
                     * Write the updated encryptionState back to the live tree
                     * without firing the EDIT callback.
                     */
                    mibWrapper_setObjNoRclCb(&ii, ctpObjP);
                    configUsQueueByGemPortTcont(ctpObjP, tcontObjP);
                }
                else
                {
                    omciLog_error("mwLL_configGemPortNetworkCtpTcont failed, "
                      "ME(gemctp,%u), ret=%d", MEID(ctpObjP), mwllRet);
                    if (ret == CMSRET_SUCCESS)
                    {
                        ret = mwllRet;
                    }
                }
            }
        }

        mibWrapper_checkAndFreeObj(ctpObjP);
        ctpObjP = NULL;
    }

    omciDebugPrint(OMCI_DEBUG_MODULE_RULE,
      "===> rutGpon_configGemPortAllocId, tcontMeId=%d, allocId=%d, ret=%d\n",
      MEID(tcontObjP), tcontObjP->allocId, ret);

    return ret;
}

/*****************************************************************************
*  FUNCTION:  disableGemPort
*  PURPOSE:   Block single GEM port.
*  PARAMETERS:
*      objP - pointer to the object.
*      ctxP - pointer to the input data.
*  RETURNS:
*      None.
*  NOTES:
*      None.
*****************************************************************************/
static UBOOL8 disableGemPort(void *objP, void *ctxP __attribute__((unused)))
{
    GemPortNetworkCtpObject *gemCtpObjP = (GemPortNetworkCtpObject*)objP;

    setGemPortAdminState(gemCtpObjP->portIdValue, FALSE);

    return TRUE;
}

/*****************************************************************************
*  FUNCTION:  rutGpon_disableAllGemPortNetworkCtp
*  PURPOSE:   Block all GEM port traffic.
*  PARAMETERS:
*      None.
*  RETURNS:
*      None.
*  NOTES:
*      None.
*****************************************************************************/
void rutGpon_disableAllGemPortNetworkCtp(void)
{
    mibWrapper_traverseObj(MDMOID_GEM_PORT_NETWORK_CTP, NULL,
      disableGemPort, NULL);
}

/*****************************************************************************
*  FUNCTION:  enableGemPort
*  PURPOSE:   Unblock single GEM port.
*  PARAMETERS:
*      objP - pointer to the object.
*      ctxP - pointer to the input data.
*  RETURNS:
*      None.
*  NOTES:
*      None.
*****************************************************************************/
static UBOOL8 enableGemPort(void *objP, void *ctxP __attribute__((unused)))
{
    GemPortNetworkCtpObject *gemCtpObjP = (GemPortNetworkCtpObject*)objP;

    if (ME_ADMIN_STATE_UNLOCKED ==
        rutMib_getRelatedAdminState(MDMOID_GEM_PORT_NETWORK_CTP,
        MEID(gemCtpObjP)))
    {
        setGemPortAdminState(gemCtpObjP->portIdValue, TRUE);
    }

    return TRUE;
}

/*****************************************************************************
*  FUNCTION:  rutGpon_enableAllGemPortNetworkCtp
*  PURPOSE:   Unblock all GEM port traffic.
*  PARAMETERS:
*      None.
*  RETURNS:
*      None.
*  NOTES:
*      None.
*****************************************************************************/
void rutGpon_enableAllGemPortNetworkCtp(void)
{
    mibWrapper_traverseObj(MDMOID_GEM_PORT_NETWORK_CTP, NULL,
      enableGemPort, NULL);
}

/*****************************************************************************
*  FUNCTION:  enableSingleTcont
*  PURPOSE:   Unblock single T-CONT.
*  PARAMETERS:
*      objP - pointer to the object.
*      ctxP - pointer to the input data.
*  RETURNS:
*      None.
*  NOTES:
*      None.
*****************************************************************************/
static UBOOL8 enableSingleTcont(void *objP, void *ctxP __attribute__((unused)))
{
    TContObject *tcontObjP = (TContObject*)objP;
    UINT16 tcontIdx;

    if ((ME_ADMIN_STATE_UNLOCKED ==
      rutMib_getRelatedAdminState(MDMOID_T_CONT, MEID(tcontObjP))) &&
      (mibUtil_isAllocIdInitValue(tcontObjP->allocId) == FALSE))
    {
        tcontIdx = omciGetTcontIdxFromMeId(MEID(tcontObjP));
        setTcontAdminState(tcontIdx, TRUE);
    }

    return TRUE;
}

/*****************************************************************************
*  FUNCTION:  rutGpon_enableAllTconts
*  PURPOSE:   Unblock all T-CONT traffic.
*  PARAMETERS:
*      None.
*  RETURNS:
*      None.
*  NOTES:
*      None.
*****************************************************************************/
void rutGpon_enableAllTconts(void)
{
    mibWrapper_traverseObj(MDMOID_T_CONT, NULL, enableSingleTcont, NULL);
}

/*****************************************************************************
*  FUNCTION:  disableSingleTcont
*  PURPOSE:   Block single T-CONT.
*  PARAMETERS:
*      objP - pointer to the object.
*      ctxP - pointer to the input data.
*  RETURNS:
*      None.
*  NOTES:
*      None.
*****************************************************************************/
static UBOOL8 disableSingleTcont(void *objP, void *ctxP __attribute__((unused)))
{
    TContObject *tcontObjP = (TContObject*)objP;
    UINT16 tcontIdx;

    if (mibUtil_isAllocIdInitValue(tcontObjP->allocId) == FALSE)
    {
        tcontIdx = omciGetTcontIdxFromMeId(MEID(tcontObjP));
        setTcontAdminState(tcontIdx, FALSE);
    }

    return TRUE;
}

/*****************************************************************************
*  FUNCTION:  rutGpon_disableAllTconts
*  PURPOSE:   Block all T-CONT traffic.
*  PARAMETERS:
*      None.
*  RETURNS:
*      None.
*  NOTES:
*      None.
*****************************************************************************/
void rutGpon_disableAllTconts(void)
{
    mibWrapper_traverseObj(MDMOID_T_CONT, NULL, disableSingleTcont, NULL);
}

/*****************************************************************************
*  FUNCTION:  rutGpon_buildUsPQUpdateContextByRelatedMes
*  PURPOSE:   Construct MW context.
*  PARAMETERS:
*      pqObjP - pointer to priority queue object.
*      isNewQueue - possible new queue indication.
*      tcontObjP - pointer to T-CONT object.
*      tsObjP - pointer to traffic scheduler object.
*      tdObjP - pointer to traffic descriptor object.
*      tdUpdatedB - TD update flag, set to false when the information is not
*        available.
*      ctxP - configuration context pointer (result).
*  RETURNS:
*      CmsRet.
*  NOTES:
*      None.
*****************************************************************************/
CmsRet rutGpon_buildUsPQUpdateContextByRelatedMes(PriorityQueueObject *pqObjP,
  UBOOL8 isNewQueue, TContObject *tcontObjP, TrafficSchedulerObject *tsObjP,
  TrafficDescriptorObject *tdObjP, UBOOL8 tdUpdatedB,
  OmciPQUpdateContext *ctxP)
{
    CmsRet ret = CMSRET_SUCCESS;

    memset(ctxP, 0x0, sizeof(OmciPQUpdateContext));

    ret = mibUtil_getQidFromPriorityQueue(MEID(pqObjP), &(ctxP->qid), NULL);
    if (ret != CMSRET_SUCCESS)
    {
        /* Use qid 0 to continue. */
        omciLog_error("getQidFromPriorityQueue() failed, "
          "ME(pq,meId=%u), ret=%d", MEID(pqObjP), ret);
    }

    /* Upstream. */
    ctxP->isDirDs = IS_DS_QUEUE(MEID(pqObjP));
    ctxP->pqObjP = pqObjP;
    ctxP->us.tcontObjP = tcontObjP;
    ctxP->us.tsObjP = tsObjP;

    /*
     * Create an individual HW queue if the queue is first used and
     * init mode is GEM.
     */
     if ((omciCfg_getUsPQInitMode() == OMCI_USPQ_INIT_GEM) &&
       (isNewQueue == TRUE))
     {
         ctxP->createQFlag = TRUE;
     }
     else
     {
         ctxP->createQFlag = FALSE;
     }

     ctxP->us.tdObjP = tdObjP;
     ctxP->us.tdUpdatedB = tdUpdatedB;

     setUsQueueTmInitParams(tcontObjP, &(ctxP->us.isComplexTs),
       &(ctxP->us.tmPolicy), &(ctxP->us.numQueues));

    return CMSRET_SUCCESS;
}

/*****************************************************************************
*  FUNCTION:  rutGpon_buildPQUpdateContext
*  PURPOSE:   Construct MW context.
*  PARAMETERS:
*      objP - pointer to the object.
*      ctxP - configuration context pointer (result).
*  RETURNS:
*      CmsRet.
*  NOTES:
*      None.
*****************************************************************************/
CmsRet rutGpon_buildPQUpdateContext(PriorityQueueObject *objP,
  OmciPQUpdateContext *ctxP)
{
    CmsRet ret = CMSRET_SUCCESS;
    CmsRet ret2 = CMSRET_SUCCESS;

    memset(ctxP, 0x0, sizeof(OmciPQUpdateContext));

    ret2 = mibUtil_getQidFromPriorityQueue(MEID(objP), &(ctxP->qid), NULL);
    if (ret2 != CMSRET_SUCCESS)
    {
        /* Use qid 0 to continue. */
        omciLog_error("getQidFromPriorityQueue() failed, "
          "ME(pq,meId=%u), ret=%d", MEID(objP), ret2);
    }

    ctxP->isDirDs = IS_DS_QUEUE(MEID(objP));
    ctxP->pqObjP = objP;

    if (ctxP->isDirDs != TRUE)
    {
        /* Upstream. */
        TContObject *tcontObjP = NULL;
        TrafficSchedulerObject *tsObjP = NULL;
        UINT16 tcontMeId;

        tcontMeId = GetRelatedPortSlotPort(objP->relatedPort);

        /* Check the existence of T-CONT (mandatory). */
        if (rutMib_getObjByOidMeId(MDMOID_T_CONT, tcontMeId,
          (void**)&tcontObjP) == TRUE)
        {
            ctxP->us.tcontObjP = tcontObjP;
        }
        else
        {
            ret = CMSRET_OBJECT_NOT_FOUND;
            omciLog_error("ME(pq,%u), non-existing relatedPort(%u)",
              MEID(objP), objP->relatedPort);
            goto out1;
        }

        /* Check the existence of traffic scheduler (optional). */
        if ((isValidMeIdEx(objP->trafficSchedulerPtr) == TRUE) &&
          (rutMib_getObjByOidMeId(MDMOID_TRAFFIC_SCHEDULER,
          objP->trafficSchedulerPtr, (void**)&tsObjP) == TRUE))
        {
            ctxP->us.tsObjP = tsObjP;
        }
        else
        {
            omciLog_debug("ME(pq,%u), non-existing "
              "trafficSchedulerPtr(%u)",
              MEID(objP), objP->trafficSchedulerPtr);
        }

        setUsQueueTmInitParams(tcontObjP, &(ctxP->us.isComplexTs),
          &(ctxP->us.tmPolicy), &(ctxP->us.numQueues));
    }
    else
    {
        /* Downstream. */
    }

out1:
    return ret;
}

/*****************************************************************************
*  FUNCTION:  getUsQueueGemUserNum
*  PURPOSE:   Get number of GEM users for the given upstream PQ.
*  PARAMETERS:
*      priQMeId - PQ OMCI ME id.
*  RETURNS:
*      Number of GEM users.
*  NOTES:
*      None.
*****************************************************************************/
static UINT32 getUsQueueGemUserNum(UINT16 priQMeId)
{
    UINT32 count;
    OmciObjKey linkedMes[GEM_PER_PQ_MAX] = {0};

    count = omciDm_getLinkedMeList(MDMOID_PRIORITY_QUEUE,
      priQMeId, &linkedMes[0], GEM_PER_PQ_MAX);

    return count;
}

/*****************************************************************************
*  FUNCTION:  setUsQueueTmInitParams
*  PURPOSE:   Determine TM endpt parameters - the default number of
*             queues and scheduling policy for the given T-CONT.
*  PARAMETERS:
*      tcontObjP - pointer to T-CONT object.
*      isComplexTsP - whether it is a complex (other than SP or WRR) scheduling.
*      tmPolicyP - pointer to OMCI scheduling policy.
*      numQueuesP - pointer to default number of queues to be created.
*  RETURNS:
*      None.
*  NOTES:
*      None.
*****************************************************************************/
void setUsQueueTmInitParams(TContObject *tcontObjP,
  UBOOL8 *isComplexTsP, UINT32 *tmPolicyP, int *numQueuesP)
{
    UINT32 tcontPQNum;
    OmciObjKey linkedMes[OMCI_PHY_US_PQ_MAX] = {0};
    PriorityQueueObject *pqObjP = NULL;
    UINT32 idx;
    UINT32 tsMeId1 = INVALID_MEID;
    UINT32 tsMeId2 = INVALID_MEID;
    UINT32 tsRefCnt = 0;
    UBOOL8 found = FALSE;
    TrafficSchedulerObject *tsObjP = NULL;

    /* Default setting. */
    *isComplexTsP = FALSE;

    *tmPolicyP = (tcontObjP->policy == OMCI_SCHEDULE_POLICY_WRR) ?
      OMCI_SCHEDULE_POLICY_WRR : OMCI_SCHEDULE_POLICY_HOL;

    /* Get all priority queues in OMCI MIB related to the given T-CONT. */
    tcontPQNum = omciDm_getLinkedMeList(MDMOID_T_CONT,
      MEID(tcontObjP), &linkedMes[0], OMCI_PHY_US_PQ_MAX);
    if (tcontPQNum == 0)
    {
        omciLog_error("T-CONT ME %d does not have any PQ",
          MEID(tcontObjP));
        /* This is an unlikely case, but not a real error. */
        *numQueuesP = OMCI_DFLT_PQ_PER_TCONT;
        return;
    }
    else
    {
        *numQueuesP = tcontPQNum;
    }

    /* For each PQ, check if it is linked with a valid TS. */
    for (idx = 0; idx < tcontPQNum; idx++)
    {
        found = rutMib_getObjByOidMeId(MDMOID_PRIORITY_QUEUE,
          linkedMes[idx].meId, (void**)&pqObjP);
        if (found == TRUE)
        {
            if ((pqObjP->trafficSchedulerPtr != INVALID_MEID) &&
              (pqObjP->trafficSchedulerPtr != 0))
            {
                tsRefCnt++;
                if (tsMeId1 == INVALID_MEID)
                {
                    tsMeId1 = pqObjP->trafficSchedulerPtr;
                }
                else if ((tsMeId1 != pqObjP->trafficSchedulerPtr) &&
                  (tsMeId2 == INVALID_MEID))
                {
                    tsMeId2 = pqObjP->trafficSchedulerPtr;
                }
            }
            mibWrapper_checkAndFreeObj(pqObjP);
        }
        else
        {
            omciLog_error("(rutMib_getObjByOidMeId(PRIORITY_QUEUE) "
              "not found, PQ ME %d",
              linkedMes[idx].meId);
        }
    }

    /*
     * If all PQs are pointing to T-CONT directly, or all PQs are pointing
     * a single TS, T-CONT scheduling mode is simple SP or WRR; Otherwise
     * a possible mixed SP + WRR mode.
     */
    if ((tsMeId1 == INVALID_MEID) && (tsMeId2 == INVALID_MEID))
    {
        *tmPolicyP = (tcontObjP->policy == OMCI_SCHEDULE_POLICY_WRR) ?
          OMCI_SCHEDULE_POLICY_WRR : OMCI_SCHEDULE_POLICY_HOL;
    }
    else if ((tsRefCnt == tcontPQNum) && (tsMeId2 == INVALID_MEID))
    {
        found = rutMib_getObjByOidMeId(MDMOID_TRAFFIC_SCHEDULER,
          tsMeId1, (void**)&tsObjP);
        if (found == TRUE)
        {
            *tmPolicyP = (tsObjP->policy == OMCI_SCHEDULE_POLICY_WRR) ?
              OMCI_SCHEDULE_POLICY_WRR : OMCI_SCHEDULE_POLICY_HOL;
            mibWrapper_checkAndFreeObj(tsObjP);
        }
    }
    else
    {
        *isComplexTsP = TRUE;
    }
}

/*****************************************************************************
*  FUNCTION:  rutGpon_createPriorityQueuesByTcont
*  PURPOSE:   Create and configure upstream queues using T-CONT as input.
*  PARAMETERS:
*      tcontObjP - pointer to T-CONT object.
*  RETURNS:
*      CmsRet.
*  NOTES:
*      This function allows the OLT re-arranges the T-CONT and PQ mapping
*      in the OMCI MIB, before it starts using the T-CONTs and PQs.
*****************************************************************************/
CmsRet rutGpon_createPriorityQueuesByTcont(TContObject *tcontObjP)
{
    UINT32 count;
    OmciObjKey linkedMes[OMCI_PHY_US_PQ_MAX] = {0};
    OmciObjKey rObjKeyArray[OMCI_PHY_US_PQ_MAX] = {0};
    OmciPQUpdateContext ctxArray[OMCI_PHY_US_PQ_MAX] = {0};
    PriorityQueueObject *pqObjArray[OMCI_PHY_US_PQ_MAX] = {0};
    TrafficSchedulerObject *tsObjArray[OMCI_PHY_US_PQ_MAX] = {0};
    UINT32 validCount = 0;
    UINT32 idx;
    UINT16 qid = 0;
    CmsRet ret = CMSRET_SUCCESS;

    if (omciCfg_getUsPQInitMode() != OMCI_USPQ_INIT_TCONT)
    {
        return CMSRET_SUCCESS;
    }

    /* tcontObjP is mandatory. */
    if (tcontObjP == NULL)
    {
        omciLog_error("Invalid param, tcontObjP is NULL");
        return CMSRET_INVALID_ARGUMENTS;
    }

    /* Find priority queues related to the T-CONT from OMCI MIB. */
    count = omciDm_getLinkedMeList(MDMOID_T_CONT, MEID(tcontObjP),
      &linkedMes[0], OMCI_PHY_US_PQ_MAX);
    if (count == 0)
    {
        omciLog_error("ME(tcont,%u) does not have any PQ", MEID(tcontObjP));
        return CMSRET_SUCCESS;
    }

    /* Batch process all T-CONT queues for better performance. */

    /* Step 1, collect all valid queue contexts. */
    for (idx = 0; idx < count; idx++)
    {
        PriorityQueueObject *pqObjP = NULL;
        TrafficSchedulerObject *tsObjP = NULL;

        ret = mibUtil_getQidFromPriorityQueue(linkedMes[idx].meId,
          &qid, &pqObjP);
        if (ret != CMSRET_SUCCESS)
        {
            omciLog_error("getQidFromPriorityQueue() failed, "
              "ME(pq,%u)", linkedMes[idx].meId);
            continue; /* Move on to the next idx. */
        }

        /* Check the existence of a traffic scheduler. */
        if ((isValidMeIdEx(pqObjP->trafficSchedulerPtr) == TRUE) &&
          (rutMib_getObjByOidMeId(MDMOID_TRAFFIC_SCHEDULER,
          pqObjP->trafficSchedulerPtr, (void**)&tsObjP) != TRUE))
        {
            omciLog_debug("(rutMib_getObjByOidMeId(TRAFFIC_SCHEDULER) "
              "not found, ME(pq,%u)", MEID(pqObjP));
        }

        ret = rutGpon_buildUsPQUpdateContextByRelatedMes(pqObjP, TRUE,
          tcontObjP, tsObjP, NULL, FALSE, &ctxArray[validCount]);
        if (ret != CMSRET_SUCCESS)
        {
            /*
             * Free objects immediately for failed contexts.
             * Continue processing other queues.
             */
            omciLog_error("buildUsPQUpdateContextByRelatedMes() failed, "
              "ME(pq,%u), ret=%d", MEID(pqObjP), ret);
            mibWrapper_checkAndFreeObj(tsObjP);
            mibWrapper_checkAndFreeObj(pqObjP);
        }
        else
        {
            /* Store the object key and track objects for later cleanup. */
            setOidMeIdKey(rObjKeyArray[validCount], OID(pqObjP),
              MEID(pqObjP));
            pqObjArray[validCount] = pqObjP;
            tsObjArray[validCount] = tsObjP;
            validCount++;

            omciLog_debug("Collected queue ME(pq,%u), qid=%u, validCount=%u",
              MEID(pqObjP), qid, validCount);
        }
    }

    /* Step 2, batch configure all valid queues. */
    if (validCount > 0)
    {
        omciLog_debug("Batch configuring %u queues for ME(tcont,%u)",
          validCount, MEID(tcontObjP));

        ret = (CmsRet)mwLL_configMultiPriorityQueuesUs(rObjKeyArray,
          ctxArray, validCount);
        if (ret != CMSRET_SUCCESS)
        {
            omciLog_error("mwLL_configMultiPriorityQueuesUs() failed, "
              "ME(tcont,%u), validCount=%u, ret=%d",
              MEID(tcontObjP), validCount, ret);
        }

        /* Free all objects used in valid contexts. */
        for (idx = 0; idx < validCount; idx++)
        {
            mibWrapper_checkAndFreeObj(tsObjArray[idx]);
            mibWrapper_checkAndFreeObj(pqObjArray[idx]);
        }
    }
    else
    {
        /* Only log an error. */
        omciLog_error("No valid queues found to configure for ME(tcont,%u)",
          MEID(tcontObjP));
    }

    omciDebugPrint(OMCI_DEBUG_MODULE_RULE,
      "===> rutGpon_createPriorityQueuesByTcont, tcontIdx=%d, count=%d\n",
      omciGetTcontIdxFromMeId(MEID(tcontObjP)), count);

    return CMSRET_SUCCESS;
}
