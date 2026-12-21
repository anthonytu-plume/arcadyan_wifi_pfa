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
*      Portions of this code may have been modified by generative ai.
*
*****************************************************************************/

/* ---- Include Files ----------------------------------------------------- */

#include "omcimwll_util.h"


/* ---- Private Constants and Types --------------------------------------- */

/* Decoded size (bytes) of the PriorityQueue packetDropQueueThr attribute. */
#define OMCI_PKTDROPQTHR_SIZE 8


/* ---- Macro API definitions --------------------------------------------- */

#define isAnyTcontQueueCreated(tcontIdx) \
  ((omciDm_getTcontHwQRefCnt(tcontIdx) == 0) ? FALSE : TRUE)

#define getWeightFromPriorityQueue(_pqObjP) \
  (((_pqObjP)->weight == 0) ? 1 : (_pqObjP)->weight)
#define getPrioFromPriorityQueue(_pqObjP) \
  ((GetRelatedPortPrio((_pqObjP)->relatedPort) <= OMCI_PRIO_MAX) ? \
  GetRelatedPortPrio((_pqObjP)->relatedPort) : 0)


/* ---- Private Function Prototypes --------------------------------------- */

static UINT16 getEthUniPQMaxSize(OwPalTmEndPtInfo *endPtP);
static BcmRet validateConfigUsQueueParams(UINT16 qid, TContObject *tcontObjP,
  PriorityQueueObject *pqObjP, TrafficSchedulerObject *tsObjP,
  TrafficDescriptorObject *tdObjP);
static BcmRet setTmEndPtInfo(UBOOL8 isDirDs, UINT16 oid, UINT16 meId,
  OwPalTmEndPtInfo *endPtInfoP);
static UBOOL8 isUsQueueCreated(UINT16 tcontIdx, UINT16 qid);
static BcmRet setConfigUsQueueTmParams(UINT16 qid, TContObject *tcontObjP,
  PriorityQueueObject *pqObjP, TrafficSchedulerObject *tsObjP,
  TrafficDescriptorObject *tdObjP, UBOOL8 tdUpdatedB,
  OwPalTmPQInfo *pqInfoP);
static BcmRet pktDropQThrConvert(const char *thrHexStr, PktDropQThr_t
  *pktDropQThr);
static BcmRet configDropPrecedence(UINT16 qid, UINT16 slotPortId,
  UINT8 dpcmKey, UBOOL8 isDirDs);
static BcmRet configPktDropQThr(UINT16 qid, UINT16 slotPortId,
  PriorityQueueObject *pqObjP, UBOOL8 isDirDs);
static BcmRet configMultiPktDropQThr(UINT16 *qidArrayP, UINT16 slotPortId,
  PriorityQueueObject **pqObjArrayPP, UBOOL8 isDirDs, UINT8 numQueues);
static BcmRet configUsQueue(OmciPQUpdateContext *ctxP, UBOOL8 *hwQConfiguredP);
static BcmRet configDsQueue(UINT16 slotPortId, UINT16 qid,
  PriorityQueueObject *pqObjP);
static BcmRet applyMultiQueueDropThresholds(OmciPQUpdateContext *ctxArrayP,
  UINT8 numQueues, BcmRet *lastErrorP);


/* ---- Private Variables ------------------------------------------------- */


/* ---- Functions --------------------------------------------------------- */

/*****************************************************************************
*  FUNCTION:  validateConfigUsQueueParams
*  PURPOSE:   Validate OMCI ME attribute values.
*  PARAMETERS:
*      qid - unique qid within the T-CONT.
*      tcontObjP - pointer to T-CONT object.
*      pqObjP - pointer to priority queue object.
*      tsObjP - pointer to traffic scheduler object.
*      tdObjP - pointer to traffic descriptor object.
*  RETURNS:
*      BcmRet.
*  NOTES:
*      None.
*****************************************************************************/
static BcmRet validateConfigUsQueueParams(UINT16 qid, TContObject *tcontObjP,
  PriorityQueueObject *pqObjP,
  TrafficSchedulerObject *tsObjP __attribute__((unused)),
  TrafficDescriptorObject *tdObjP __attribute__((unused)))
{
    /* tcontObjP and pQObjP are mandatory. */
    if ((tcontObjP == NULL) || (pqObjP == NULL))
    {
        omciLog_error("Invalid param, tcontObjP=%p, pqObjP=%p",
          tcontObjP, pqObjP);
        return BCMRET_INVALID_ARGUMENTS;
    }

    if (qid >= OMCI_PHY_US_PQ_MAX)
    {
        omciLog_error("invalid qid %d, max %d", qid, OMCI_PHY_US_PQ_MAX);
        return BCMRET_INVALID_ARGUMENTS;
    }

    /* A T-CONT PQ in HW does not exist if the Alloc ID is invalid. */
    if (mibUtil_isAllocIdInitValue(tcontObjP->allocId) == TRUE)
    {
        omciLog_error("Invalid allocId for T-CONT meId %d",
          MEID(tcontObjP));
        return BCMRET_INVALID_ARGUMENTS;
    }

    return BCMRET_SUCCESS;
}

/*****************************************************************************
*  FUNCTION:  setTmEndPtInfo
*  PURPOSE:   Set PAL endPt data based on direction and slotPortId.
*  PARAMETERS:
*      isDirDs - true: downstream, false: upstream.
*      oid - a known object id, or OMCI_DONT_CARE.
*      meId - a DS UNI ME id or a US T-CONT ME id.
*      endPtInfoP - pointer to the TM endpoint.
*  RETURNS:
*      BcmRet.
*  NOTES:
*      None.
*****************************************************************************/
static BcmRet setTmEndPtInfo(UBOOL8 isDirDs, UINT16 oid, UINT16 meId,
  OwPalTmEndPtInfo *endPtInfoP)
{
    UINT32 portIdx;
    UINT16 uniOid;
    OmciPhyInfo_t phyInfo = {0};
    BcmRet ret = BCMRET_SUCCESS;

    memset(endPtInfoP, 0x0, sizeof(OwPalTmEndPtInfo));

    if (isDirDs != TRUE)
    {
        endPtInfoP->endPtType = OWPAL_TM_ENDPT_TYPE_TCONT;
        endPtInfoP->phyPort.phyType = OMCI_PHY_TCONT;
        endPtInfoP->phyPort.phyId = omciGetTcontIdxFromMeId(meId);
    }
    else
    {
        /*
         * In the downstream direction, for various UNI types supported in
         * OMCISDK, only need to consider PPTP_ETHERNET_UNI and VEIP cases
         * for the TM configuration. The reasons to skip other UNI types are:
         * - A POTS port does not have any PQ;
         * - In theory, an IPHOST interface may have PQs, however there is
         *   no real use case, and those PQs are not HW-based.
         */
        if (oid == (UINT16)OMCI_DONT_CARE)
        {
            ret = (omciInv_getEthUniOidByMeIdOnly(meId, &uniOid)
              == TRUE) ? BCMRET_SUCCESS : BCMRET_INTERNAL_ERROR;
        }
        else
        {
            uniOid = oid;
        }

        ret = (ret != BCMRET_SUCCESS) ? ret :
          (BcmRet)mibUtil_getUniPhyInfo(uniOid, meId, &phyInfo);
        if (ret == BCMRET_SUCCESS)
        {
            endPtInfoP->endPtType = OWPAL_TM_ENDPT_TYPE_UNI;
            endPtInfoP->phyPort.phyType = phyInfo.phyType;
            endPtInfoP->phyPort.phyId = phyInfo.phyId;

            /* In case of VEIP, find the first associated ETH UNI. */
            if (phyInfo.phyType == OMCI_PHY_VEIP)
            {
                if ((portIdx = omciInv_getEthPortOamIdxFromEthVeipMeId(
                  meId, FALSE)) < OMCI_PHY_ETH_PORT_MAX)
                {
                    endPtInfoP->linkedPort.phyType = OMCI_PHY_ETHERNET;
                    endPtInfoP->linkedPort.phyId = portIdx;
                }
                else
                {
                    omciLog_error("Invalid portIdx %u, max %u",
                      portIdx, OMCI_PHY_ETH_PORT_MAX);
                    ret = BCMRET_INTERNAL_ERROR;
                }
            }
        }
        else
        {
            omciLog_error("TM config on DS oidMeId(%u,%u) not supported",
              uniOid, meId);
            endPtInfoP->endPtType = OWPAL_TM_ENDPT_TYPE_UNI;
            endPtInfoP->phyPort.phyType = OMCI_PHY_NONE;
            endPtInfoP->phyPort.phyId = 0;
        }
    }

    return ret;
}

/*****************************************************************************
*  FUNCTION:  isUsQueueCreated
*  PURPOSE:   Check whether the upstream queue has been created in hardware.
*  PARAMETERS:
*      tcontIdx - T-CONT index.
*      qid - unique qid within the T-CONT.
*  RETURNS:
*      UBOOL8.
*  NOTES:
*      None.
*****************************************************************************/
static UBOOL8 isUsQueueCreated(UINT16 tcontIdx, UINT16 qid)
{
    UBOOL8 pQCreatedFlag = FALSE;
    OwPalResourceId rcId = {0};
    OwPalGetTmParams pgtParams = {0};

    if (omciDm_getTcontHwQRefCnt(tcontIdx) != 0)
    {
        setTcontTmRcId(rcId, tcontIdx);
        pgtParams.pQStatus.qid = qid;
        if (_owpal_getTm(OWPAL_GETTM_QUEUE, &rcId, &pgtParams)
          == BCMRET_SUCCESS)
        {
            pQCreatedFlag = pgtParams.pQStatus.isQCreated;
        }
    }

    omciMwLLTrace("tcontIdx=%d, qid=%d, flag=%d\n",
      tcontIdx, qid, pQCreatedFlag);

    return pQCreatedFlag;
}

/*****************************************************************************
*  FUNCTION:  setConfigUsQueueTmParams
*  PURPOSE:   Set PAL TM parameters based on OMCI ME attributes.
*  PARAMETERS:
*      qid - unique qid within the T-CONT.
*      tcontObjP - pointer to T-CONT object.
*      pqObjP - pointer to priority queue object.
*      tsObjP - pointer to traffic scheduler object.
*      tdObjP - pointer to traffic descriptor object.
*      tdUpdatedB - TD update flag.
*      pqInfoP - pointer to PAL queue config data.
*  RETURNS:
*      BcmRet.
*  NOTES:
*      Reference: G.988.
*      When traffic scheduler ME is present and referred by PQ ME:
*      - The traffic scheduler policy determines queue scheduling mode.
*      - The priority/weight of PQ ME instance determines the queue
*        priority/weight.
*      When traffic scheduler ME is not referred by PQ ME:
*      - The T-CONT policy determines queue scheduling mode.
*      - The priority/weight of PQ ME instance determines the queue
*        priority/weight.
*****************************************************************************/
static BcmRet setConfigUsQueueTmParams(UINT16 qid, TContObject *tcontObjP,
  PriorityQueueObject *pqObjP, TrafficSchedulerObject *tsObjP,
  TrafficDescriptorObject *tdObjP, UBOOL8 tdUpdatedB,
  OwPalTmPQInfo *pqInfoP)
{
    OmciSchedulePolicy queuePolicy = OMCI_SCHEDULE_POLICY_NONE;

    queuePolicy = (tsObjP == NULL)? tcontObjP->policy : tsObjP->policy;

    memset(pqInfoP, 0x0, sizeof(OwPalTmPQInfo));

    pqInfoP->cfgMask |= OWPAL_SETPQ_MASK_BASIC;
    pqInfoP->tmPolicyQ = queuePolicy;
    pqInfoP->qid = qid;
    pqInfoP->maxQueueSize = pqObjP->maxQueueSize;
    pqInfoP->pqCfg.allocQueueSize = pqObjP->allocatedQueueSize;
    pktDropQThrConvert(pqObjP->packetDropQueueThr,
      &pqInfoP->pqCfg.pktDropQThr);

    /* Shaping rate in kbps. 0 indicates no shaping. */
    if (tdUpdatedB == TRUE)
    {
        if (tdObjP != NULL)
        {
            pqInfoP->cfgMask |= OWPAL_SETPQ_MASK_SHAPER;
            pqInfoP->tdExist = TRUE;
            pqInfoP->tdCfg.cir = tdObjP->CIR;
            pqInfoP->tdCfg.pir = tdObjP->PIR;
            pqInfoP->tdCfg.cbs = tdObjP->CBS;
            pqInfoP->tdCfg.pbs = tdObjP->PBS;
        }
    }

    if (queuePolicy == OMCI_SCHEDULE_POLICY_HOL)
    {
        pqInfoP->pqCfg.priority = getPrioFromPriorityQueue(pqObjP);
    }
    else if (queuePolicy == OMCI_SCHEDULE_POLICY_WRR)
    {
        pqInfoP->pqCfg.weight = getWeightFromPriorityQueue(pqObjP);
    }

    return BCMRET_SUCCESS;
}

/*****************************************************************************
*  FUNCTION:  configUsQueue
*  PURPOSE:   Create or configure an upstream priority queue. The
*             configuration involves the following MEs: priority queue (PQ),
*             traffic scheduler (TS), traffic descriptor (TD) and T-CONT.
*             There are a few possible traffic models and use cases:
*             - PQ + T-CONT
*             - PQ + TS + T-CONT
*             - TD + PQ + T-CONT
*             - TD + PQ + TS + T-CONT
*             - After PQ is configured, update queue weight or priority.
*             - After PQ is configured, add/remove TDs, either
*               PQ + T-CONT -> TD + PQ + T-CONT, or
*               TD + PQ + T-CONT -> PQ + T-CONT
*  PARAMETERS:
*      ctxP - configuration context pointer.
*      hwQConfiguredP - output: set to TRUE if the HW queue was actually
*        configured (created or updated), FALSE if the queue does not yet
*        exist in HW and the configuration was only saved for later
*        application (e.g., in OMCI_USPQ_INIT_TCONT mode when the T-CONT
*        alloc-id has not been assigned yet).
*  RETURNS:
*      BcmRet.
*  NOTES:
*      The following use case should be done outside of this function:
*      - After PQ is configured, update T-CONT or TS policy at OMCI level.
*****************************************************************************/
static BcmRet configUsQueue(OmciPQUpdateContext *ctxP, UBOOL8 *hwQConfiguredP)
{
    UINT16 tcontIdx;
    UINT16 qid = ctxP->qid;
    UBOOL8 hwPQCreated = FALSE;
    TContObject *tcontObjP = ctxP->us.tcontObjP;
    PriorityQueueObject *pqObjP = ctxP->pqObjP;
    TrafficSchedulerObject *tsObjP = ctxP->us.tsObjP;
    TrafficDescriptorObject *tdObjP = ctxP->us.tdObjP;
    UBOOL8 tdUpdatedB = ctxP->us.tdUpdatedB;
    OwPalResourceId rcId = {0};
    OwPalUpdateTmParams putParams = {0};
    BcmRet ret = BCMRET_SUCCESS;

    tcontIdx = omciGetTcontIdxFromMeId(MEID(tcontObjP));
    setTcontTmRcId(rcId, tcontIdx);

    *hwQConfiguredP = FALSE;

    /* Check HW queue existence. Do not rely on ctxP->createQFlag. */
    hwPQCreated = isUsQueueCreated(tcontIdx, qid);

    if ((ctxP->createQFlag != TRUE) && (hwPQCreated != TRUE))
    {
        omciLog_error("Set operation on tcontIdx=%d, qid=%d, hwPQCreated=%d",
          tcontIdx, qid, hwPQCreated);
        /* Return success in order to save the configuration. */
        return BCMRET_SUCCESS;
    }

    (void)_owpal_updateTm(OWPAL_UPDTTM_QUEUECHANGEPRE, &rcId, NULL);

    /* Init TM in case T-CONT does not have any HW queue. */
    if (omciDm_getTcontHwQRefCnt(tcontIdx) == 0)
    {
        memset(&putParams, 0x0, sizeof(putParams));
        putParams.endPt.isComplexTs = ctxP->us.isComplexTs;
        putParams.endPt.tmPolicy = ctxP->us.tmPolicy;
        putParams.endPt.numQueues = ctxP->us.numQueues;

        ret = _owpal_updateTm(OWPAL_UPDTTM_ENDPTINIT, &rcId, &putParams);
        if (ret != BCMRET_SUCCESS)
        {
            omciLog_error("Failed to setup tm for tcontIdx=%d",
              tcontIdx);
            ret = BCMRET_INTERNAL_ERROR;
            goto out1;
        }
    }

    /* Set PAL queue parameters based on OMCI ME attributes values. */
    memset(&putParams, 0x0, sizeof(putParams));
    putParams.multiPqInfo.numQueues = 1;
    ret = setConfigUsQueueTmParams(qid, tcontObjP, pqObjP, tsObjP,
      tdObjP, tdUpdatedB, &putParams.multiPqInfo.pqInfo[0]);
    if (ret != BCMRET_SUCCESS)
    {
        omciLog_error("setConfigUsQueueTmParams() failed, "
          "tcontIdx=%d, qid=%d",
          tcontIdx, qid);
    }

    if (_owpal_updateTm(OWPAL_UPDTTM_QUEUESET, &rcId, &putParams) !=
      BCMRET_SUCCESS)
    {
        omciLog_error("_owpal_updateTm(QUEUESET) failed, tcontIdx=%d, qid=%d",
          tcontIdx, qid);
        ret = BCMRET_INTERNAL_ERROR;
        goto out1;
    }
    else
    {
        /* A new hwPQ is created successfully. Update tcontHwQRefCnt. */
        if (hwPQCreated == FALSE)
        {
            omciDm_incTcontHwQRefCnt(tcontIdx);
        }
    }

out1:

    (void)_owpal_updateTm(OWPAL_UPDTTM_QUEUECHANGEPOST, &rcId, NULL);

    *hwQConfiguredP = (ret == BCMRET_SUCCESS) ? TRUE : FALSE;

    omciMwLLTrace("tcontIdx=%d, qid=%d, createFlag=%d, "
      "tsObjP=%p, tdObjP=%p, ret=%d\n",
      tcontIdx, qid, ctxP->createQFlag, tsObjP, tdObjP, ret);

    return ret;
}

/*****************************************************************************
*  FUNCTION:  configMultiUsQueues
*  PURPOSE:   Configure multi upstream priority queues in a single operation.
*             This extends the single-queue configUsQueue() functionality to
*             support batching multi queue configurations.
*  PARAMETERS:
*      ctxArrayP - array of configuration contexts.
*      numQueues - number of queues to configure.
*  RETURNS:
*      BcmRet.
*  NOTES:
*      All queues must belong to the same T-CONT.
*      Caller must ensure the T-CONT has no existing HW queues
*      (omciDm_getTcontHwQRefCnt() == 0) before calling this function.
*      Unlike configUsQueue() which tracks per-queue creation via
*      isUsQueueCreated(), this function increments tcontHwQRefCnt only when
*      the TM endpoint was initialized in this call.
*****************************************************************************/
BcmRet configMultiUsQueues(OmciPQUpdateContext *ctxArrayP, UINT8 numQueues)
{
    UINT16 tcontIdx;
    OwPalResourceId rcId = {0};
    OwPalUpdateTmParams putParams = {0};
    UINT8 successCount = 0;
    UINT8 i;
    UBOOL8 endpointInitialized = FALSE;
    BcmRet ret = BCMRET_SUCCESS;

    if ((numQueues == 0) || (numQueues > OWPAL_MAX_QUEUES_PER_CONFIG) ||
      (ctxArrayP == NULL))
    {
        omciLog_error("Invalid parameters: numQueues=%u, ctxArrayP=%p",
          numQueues, ctxArrayP);
        return BCMRET_INVALID_ARGUMENTS;
    }

    /* All queues should belong to the same T-CONT. */
    tcontIdx = omciGetTcontIdxFromMeId(MEID(ctxArrayP[0].us.tcontObjP));
    setTcontTmRcId(rcId, tcontIdx);

    if (omciDm_getTcontHwQRefCnt(tcontIdx) != 0)
    {
        omciLog_error("tcontIdx=%u already has active HW "
          "queues (hwQRefCnt=%u); expect hwQRefCnt==0 on entry",
          tcontIdx, (UINT32)omciDm_getTcontHwQRefCnt(tcontIdx));
        return BCMRET_INVALID_ARGUMENTS;
    }

    (void)_owpal_updateTm(OWPAL_UPDTTM_QUEUECHANGEPRE, &rcId, NULL);

    /* Initialize endpoint. */
    {
        memset(&putParams, 0x0, sizeof(putParams));
        putParams.endPt.isComplexTs = ctxArrayP[0].us.isComplexTs;
        putParams.endPt.tmPolicy = ctxArrayP[0].us.tmPolicy;
        putParams.endPt.numQueues = ctxArrayP[0].us.numQueues;

        ret = _owpal_updateTm(OWPAL_UPDTTM_ENDPTINIT, &rcId, &putParams);
        if (ret != BCMRET_SUCCESS)
        {
            omciLog_error("Failed to setup tm for tcontIdx=%u", tcontIdx);
            ret = BCMRET_INTERNAL_ERROR;
            goto out1;
        }
        endpointInitialized = TRUE;
    }

    /* Configure multiple queues. */
    memset(&putParams, 0x0, sizeof(putParams));
    putParams.multiPqInfo.numQueues = numQueues;

    for (i = 0; i < numQueues; i++)
    {
        /* Validate that all queues belong to same T-CONT. */
        UINT16 currentTcontIdx = omciGetTcontIdxFromMeId(
          MEID(ctxArrayP[i].us.tcontObjP));
        if (currentTcontIdx != tcontIdx)
        {
            omciLog_error("Queue %u belongs to different T-CONT: "
              "expected=%u, actual=%u", i, tcontIdx, currentTcontIdx);
            ret = BCMRET_INVALID_ARGUMENTS;
            goto out1;
        }

        /* Set PAL queue parameters for each queue. */
        ret = setConfigUsQueueTmParams(ctxArrayP[i].qid,
          ctxArrayP[i].us.tcontObjP, ctxArrayP[i].pqObjP,
          ctxArrayP[i].us.tsObjP, ctxArrayP[i].us.tdObjP,
          ctxArrayP[i].us.tdUpdatedB, &putParams.multiPqInfo.pqInfo[i]);
        if (ret != BCMRET_SUCCESS)
        {
            omciLog_error("setConfigUsQueueTmParams() failed for "
              "queue %u, qid=%u", i, ctxArrayP[i].qid);
            goto out1;
        }
    }

    /* Multi-queue operation. */
    ret = _owpal_updateTm(OWPAL_UPDTTM_QUEUESET, &rcId, &putParams);
    if (ret != BCMRET_SUCCESS)
    {
        omciLog_error("_owpal_updateTm(QUEUESET) multi-queue failed, "
          "tcontIdx=%u, numQueues=%u", tcontIdx, numQueues);
        goto out1;
    }

    successCount = putParams.multiPqInfo.successCount;

    /*
     * Update reference counts for newly created queues.
     * Increment once per successfully configured queue, but only when the
     * TM endpoint was initialized in this call. This function is designed
     * for the initial batch-create path (tcontHwQRefCnt == 0 on entry),
     * where all queues in the batch are new.
     */
    if (endpointInitialized)
    {
        for (i = 0; i < successCount; i++)
        {
            omciDm_incTcontHwQRefCnt(tcontIdx);
        }
    }

out1:
    (void)_owpal_updateTm(OWPAL_UPDTTM_QUEUECHANGEPOST, &rcId, NULL);

    omciMwLLTrace("Multi-queue config: tcontIdx=%u, numQueues=%u, "
      "successCount=%u, ret=%d\n",
      tcontIdx, numQueues, successCount, ret);
    return ret;
}

/*****************************************************************************
*  FUNCTION:  pktDropQThrConvert
*  PURPOSE:   Convert the packet drop queue thresholds data.
*  PARAMETERS:
*      thrHexStr - threshold in hex string format.
*      pktDropQThr - converted threshold in PktDropQThr_t structure.
*  RETURNS:
*      BcmRet.
*  NOTES:
*      The hexstring in OMCI MIB is stored in network order. The byte order
*      conversion may be needed after omciUtl_hexStringToBinaryBuf(), it is
*      case-by-case based.
*****************************************************************************/
static BcmRet pktDropQThrConvert(const char *thrHexStr, PktDropQThr_t
  *pktDropQThr)
{
    UINT32 size = 0;
    UINT8 *buf = NULL;
    BcmRet ret = BCMRET_SUCCESS;

    if (strlen(thrHexStr) == 0)
    {
        omciLog_debug("thrHexStr len 0");
        return BCMRET_SUCCESS;
    }

    /* Convert thresholds hexString (16 bytes) to a 8-byte buffer. */
    ret = (BcmRet)omciUtl_hexStringToBinaryBuf(thrHexStr, &buf, &size);
    if ((ret == BCMRET_SUCCESS) && (size == OMCI_PKTDROPQTHR_SIZE))
    {
        pktDropQThr->pktDQThrYMin = ((buf[4] << 8) | buf[5]);
        pktDropQThr->pktDQThrYMax = ((buf[6] << 8) | buf[7]);
        pktDropQThr->pktDQThrGMin = ((buf[0] << 8) | buf[1]);
        pktDropQThr->pktDQThrGMax = ((buf[2] << 8) | buf[3]);
    }
    else if (ret == BCMRET_SUCCESS)
    {
        /* Decoded buffer is too small to index buf[0]..buf[7] safely. */
        ret = BCMRET_INTERNAL_ERROR;
        omciLog_error("Invalid packetDropQueueThr size=%u, expecting %u",
          size, OMCI_PKTDROPQTHR_SIZE);
    }
    else
    {
        omciLog_error("omciUtl_hexStringToBinaryBuf() failed, %s, ret=%d",
          thrHexStr, ret);
    }

    omciMem_freeAndNullPtr(buf);

    return ret;
}

/*****************************************************************************
*  FUNCTION:  configDropPrecedence
*  PURPOSE:   Update drop precedence.
*  PARAMETERS:
*      qid - qid.
*      slotPortId - OMCI slot port id.
*      dpcmKey - drop precedence color marking key - DEI/PCP6P2D.
*      isDirDs - true: downstream, false: upstream.
*  RETURNS:
*      BcmRet.
*  NOTES:
*      None.
*****************************************************************************/
static BcmRet configDropPrecedence(UINT16 qid, UINT16 slotPortId,
  UINT8 dpcmKey, UBOOL8 isDirDs)
{
    OwPalResourceId rcId = {0};
    OwPalUpdateTmParams putParams = {0};

    if (setTmEndPtInfo(isDirDs, OMCI_DONT_CARE, slotPortId, &rcId.endPt) !=
      BCMRET_SUCCESS)
    {
        omciLog_error("setTmEndPtInfo() failed, "
          "dir=%d, omcisp=0x%04x, qid=%d",
          isDirDs, slotPortId, qid);
        return BCMRET_INTERNAL_ERROR;
    }

    putParams.multiPqInfo.numQueues = 1;
    putParams.multiPqInfo.pqInfo[0].qid = qid;
    putParams.multiPqInfo.pqInfo[0].pqCfg.dpcmKey = dpcmKey;
    if (_owpal_updateTm(OWPAL_UPDTTM_QUEUEDP, &rcId, &putParams)
      != BCMRET_SUCCESS)
    {
        omciLog_error("_owpal_updateTm(QUEUEDP) failed: "
          "dir=%d, omcisp=0x%04x, qid=%d",
          isDirDs, slotPortId, qid);
        return BCMRET_INTERNAL_ERROR;
    }

    return BCMRET_SUCCESS;
}

/*****************************************************************************
*  FUNCTION:  configPktDropQThr
*  PURPOSE:   Configure packet drop queue thresholds of an us or ds queue.
*  PARAMETERS:
*      qid - qid.
*      slotPortId - OMCI slot port id.
*      pqObjP - pointer to priority queue object.
*      isDirDs - true: downstream, false: upstream.
*  RETURNS:
*      BcmRet.
*  NOTES:
*      None.
*****************************************************************************/
static BcmRet configPktDropQThr(UINT16 qid, UINT16 slotPortId,
  PriorityQueueObject *pqObjP, UBOOL8 isDirDs)
{
    OwPalResourceId rcId = {0};
    OwPalUpdateTmParams putParams = {0};

    if (setTmEndPtInfo(isDirDs, OMCI_DONT_CARE, slotPortId, &rcId.endPt) !=
      BCMRET_SUCCESS)
    {
        omciLog_error("setTmEndPtInfo() failed, "
          "dir=%d, omcisp=0x%04x, qid=%d",
          isDirDs, slotPortId, qid);
        return BCMRET_INTERNAL_ERROR;
    }

    putParams.multiPqInfo.numQueues = 1;
    putParams.multiPqInfo.pqInfo[0].cfgMask |= OWPAL_SETPQ_MASK_DROP;
    putParams.multiPqInfo.pqInfo[0].qid = qid;
    putParams.multiPqInfo.pqInfo[0].maxQueueSize = pqObjP->maxQueueSize;
    putParams.multiPqInfo.pqInfo[0].pqCfg.allocQueueSize =
      pqObjP->allocatedQueueSize;
    pktDropQThrConvert(pqObjP->packetDropQueueThr,
      &(putParams.multiPqInfo.pqInfo[0].pqCfg.pktDropQThr));

    if (_owpal_updateTm(OWPAL_UPDTTM_QUEUEDROPTHR, &rcId, &putParams)
      != BCMRET_SUCCESS)
    {
        omciLog_error("_owpal_updateTm(QUEUEDROPTHR) failed: "
          "dir=%d, omcisp=0x%04x, qid=%d",
          isDirDs, slotPortId, qid);
        return BCMRET_INTERNAL_ERROR;
    }

    return BCMRET_SUCCESS;
}

/*****************************************************************************
*  FUNCTION:  configMultiPktDropQThr
*  PURPOSE:   Configure packet drop queue thresholds for multi queues
*             in a single operation.
*  PARAMETERS:
*      qidArrayP - array of queue IDs.
*      slotPortId - OMCI slot port id.
*      pqObjArrayPP - array of priority queue objects.
*      isDirDs - true: downstream, false: upstream.
*      numQueues - number of queues to configure.
*  RETURNS:
*      BcmRet.
*  NOTES:
*      All queues must belong to the same slot/port.
*****************************************************************************/
static BcmRet configMultiPktDropQThr(UINT16 *qidArrayP, UINT16 slotPortId,
  PriorityQueueObject **pqObjArrayPP, UBOOL8 isDirDs, UINT8 numQueues)
{
    OwPalResourceId rcId = {0};
    OwPalUpdateTmParams putParams = {0};
    UINT8 i;
    BcmRet ret = BCMRET_SUCCESS;

    if ((numQueues == 0) || (numQueues > OWPAL_MAX_QUEUES_PER_CONFIG) ||
      (qidArrayP == NULL) || (pqObjArrayPP == NULL))
    {
        omciLog_error("Invalid parameters: numQueues=%u", numQueues);
        return BCMRET_INVALID_ARGUMENTS;
    }

    if (setTmEndPtInfo(isDirDs, OMCI_DONT_CARE, slotPortId,
      &rcId.endPt) != BCMRET_SUCCESS)
    {
        omciLog_error("setTmEndPtInfo() failed, "
          "dir=%d, omcisp=0x%04x",
          isDirDs, slotPortId);
        return BCMRET_INTERNAL_ERROR;
    }

    putParams.multiPqInfo.numQueues = numQueues;

    /* Configure drop thresholds for each queue. */
    for (i = 0; i < numQueues; i++)
    {
        if (pqObjArrayPP[i] == NULL)
        {
            omciLog_error("pqObjArrayPP[%d] is NULL", i);
            return BCMRET_INVALID_ARGUMENTS;
        }

        putParams.multiPqInfo.pqInfo[i].cfgMask |= OWPAL_SETPQ_MASK_DROP;
        putParams.multiPqInfo.pqInfo[i].qid = qidArrayP[i];
        putParams.multiPqInfo.pqInfo[i].maxQueueSize =
          pqObjArrayPP[i]->maxQueueSize;
        putParams.multiPqInfo.pqInfo[i].pqCfg.allocQueueSize =
          pqObjArrayPP[i]->allocatedQueueSize;

        ret = pktDropQThrConvert(pqObjArrayPP[i]->packetDropQueueThr,
          &(putParams.multiPqInfo.pqInfo[i].pqCfg.pktDropQThr));
        if (ret != BCMRET_SUCCESS)
        {
            omciLog_error("pktDropQThrConvert() failed for queue %d, qid=%d",
              i, qidArrayP[i]);
            return ret;
        }
    }

    /* Multi-queue drop threshold operation. */
    ret = _owpal_updateTm(OWPAL_UPDTTM_QUEUEDROPTHR, &rcId, &putParams);
    if (ret != BCMRET_SUCCESS)
    {
        omciLog_error("_owpal_updateTm(QUEUEDROPTHR) multi-queue failed: "
          "dir=%d, omcisp=0x%04x, numQueues=%u",
          isDirDs, slotPortId, numQueues);
        return BCMRET_INTERNAL_ERROR;
    }

    omciMwLLTrace("Multi-queue drop threshold config: dir=%d, "
      "slotPortId=0x%04x, numQueues=%u\n", isDirDs, slotPortId, numQueues);
    return BCMRET_SUCCESS;
}

/*****************************************************************************
*  FUNCTION:  applyMultiQueueDropThresholds
*  PURPOSE:   Apply packet drop queue thresholds for multiple queues using
*             multi-queue operations for efficiency.
*  PARAMETERS:
*      ctxArrayP - array of configuration contexts.
*      numQueues - number of queues to configure.
*      lastErrorP - pointer to store the last error encountered.
*  RETURNS:
*      BcmRet - BCMRET_SUCCESS if all queues processed successfully,
*               or last error if some failed.
*  NOTES:
*      This function applies drop thresholds using multi-queue operations
*      for better performance. All queues are assumed to have the same
*      slot port.
*****************************************************************************/
static BcmRet applyMultiQueueDropThresholds(OmciPQUpdateContext *ctxArrayP,
  UINT8 numQueues, BcmRet *lastErrorP)
{
    UINT16 qidArray[OWPAL_MAX_QUEUES_PER_CONFIG] = {0};
    PriorityQueueObject *pqObjArray[OWPAL_MAX_QUEUES_PER_CONFIG] = {0};
    UINT8 i;
    UINT16 slotPortId;
    BcmRet ret = BCMRET_SUCCESS;

    if ((ctxArrayP == NULL) || (lastErrorP == NULL) || (numQueues == 0))
    {
        return BCMRET_INVALID_ARGUMENTS;
    }

    /* All queues have the same slot port, so get it from the first queue. */
    slotPortId = GetRelatedPortSlotPort(ctxArrayP[0].pqObjP->relatedPort);

    /* Prepare arrays for multi-queue operation. */
    for (i = 0; i < numQueues; i++)
    {
        qidArray[i] = ctxArrayP[i].qid;
        pqObjArray[i] = ctxArrayP[i].pqObjP;
    }

    /* Apply drop thresholds using multi-queue operation. */
    ret = configMultiPktDropQThr(qidArray, slotPortId, pqObjArray,
      FALSE, numQueues);
    if (ret != BCMRET_SUCCESS)
    {
        omciLog_error("configMultiPktDropQThr() failed, "
          "slotPortId=0x%04x, numQueues=%u, ret=%d",
          slotPortId, numQueues, ret);
        *lastErrorP = ret;
    }

    return ret;
}

/*****************************************************************************
*  FUNCTION:  mwLL_configPriorityQueueUs
*  PURPOSE:   MWLL utility function.
*             Create or configure an upstream priority queue, also apply
*             the packet drop queue thresholds configuration.
*  PARAMETERS:
*      rObjKeyP - reference OMCI object key pointer.
*      ctxP - configuration context pointer.
*  RETURNS:
*      BcmRet.
*  NOTES:
*      None.
*****************************************************************************/
BcmRet mwLL_configPriorityQueueUs(OmciObjKey *rObjKeyP,
  OmciPQUpdateContext *ctxP)
{
    UINT16 slotPortId;
    UBOOL8 hwQConfigured = FALSE;
    BcmRet ret = BCMRET_SUCCESS;

    omciMwRetOnInvalidArg(ctxP);

    ret = validateConfigUsQueueParams(ctxP->qid, ctxP->us.tcontObjP,
      ctxP->pqObjP, ctxP->us.tsObjP, ctxP->us.tdObjP);
    if (ret != BCMRET_SUCCESS)
    {
        return BCMRET_INVALID_ARGUMENTS;
    }

    ret = configUsQueue(ctxP, &hwQConfigured);

    /*
     * configUsQueue() clears the DropQThr and drop precedence
     * configuration; re-apply them here. Skip if the queue was not
     * configured in HW yet.
     */
    if (hwQConfigured == TRUE)
    {
        slotPortId = GetRelatedPortSlotPort(ctxP->pqObjP->relatedPort);

        (void)configPktDropQThr(ctxP->qid, slotPortId, ctxP->pqObjP, FALSE);
        (void)configDropPrecedence(ctxP->qid, slotPortId,
          ctxP->pqObjP->dropPrecedenceColourMarking, FALSE);
    }

    omciMwLLTrace("oidMeId(%u,%u), ctx={qid=%u}, ret=%d\n",
      rObjKeyP->oid, rObjKeyP->meId, ctxP->qid, ret);

    return ret;
}

/*****************************************************************************
*  FUNCTION:  mwLL_configMultiPriorityQueuesUs
*  PURPOSE:   MWLL utility function.
*             Create or configure multi upstream priority queues in batch,
*             also apply packet drop queue thresholds and drop precedence.
*  PARAMETERS:
*      rObjKeyArrayP - array of reference OMCI object keys.
*      ctxArrayP - array of configuration contexts.
*      numQueues - number of queues to configure.
*  RETURNS:
*      BcmRet - BCMRET_SUCCESS if all queues configured successfully,
*               or last error if some failed (continues processing).
*  NOTES:
*      Step 1 (batch queue create) is all-or-nothing and returns immediately
*      on failure; steps 2-3 (drop thresholds/precedence) continue past a
*      per-queue failure, logging errors for failed ones.
*****************************************************************************/
BcmRet mwLL_configMultiPriorityQueuesUs(OmciObjKey *rObjKeyArrayP,
  OmciPQUpdateContext *ctxArrayP, UINT8 numQueues)
{
    BcmRet ret = BCMRET_SUCCESS, lastError = BCMRET_SUCCESS;
    UINT8 i;

    omciMwRetOnInvalidArg(rObjKeyArrayP);
    omciMwRetOnInvalidArg(ctxArrayP);

    if ((numQueues == 0) || (numQueues > OWPAL_MAX_QUEUES_PER_CONFIG))
    {
        omciLog_error("Invalid queue numQueues=%u (max=%u)",
          numQueues, OWPAL_MAX_QUEUES_PER_CONFIG);
        return BCMRET_INVALID_ARGUMENTS;
    }

    omciMwLLTrace("Configuring %d upstream priority queues in batch\n",
      numQueues);

    /* Validate every queue context. */
    for (i = 0; i < numQueues; i++)
    {
        ret = validateConfigUsQueueParams(ctxArrayP[i].qid,
          ctxArrayP[i].us.tcontObjP, ctxArrayP[i].pqObjP,
          ctxArrayP[i].us.tsObjP, ctxArrayP[i].us.tdObjP);
        if (ret != BCMRET_SUCCESS)
        {
            omciLog_error("validateConfigUsQueueParams() failed for "
              "queue %d, qid=%d", i, ctxArrayP[i].qid);
            return BCMRET_INVALID_ARGUMENTS;
        }
    }

    /* Step 1, configure all queues. */

    ret = configMultiUsQueues(ctxArrayP, numQueues);
    if (ret != BCMRET_SUCCESS)
    {
        omciLog_error("configMultiUsQueues() failed for batch, "
          "numQueues=%u, ret=%d", numQueues, ret);
        return ret;
    }

    /* Step 2, apply drop thresholds using multi-queue for efficiency. */

    ret = applyMultiQueueDropThresholds(ctxArrayP, numQueues, &lastError);

    /* Step 3, apply drop precedence individually. */

    for (i = 0; i < numQueues; i++)
    {
        UINT16 slotPortId = GetRelatedPortSlotPort(
          ctxArrayP[i].pqObjP->relatedPort);

        /* Apply drop precedence. */
        ret = configDropPrecedence(ctxArrayP[i].qid, slotPortId,
          ctxArrayP[i].pqObjP->dropPrecedenceColourMarking, FALSE);
        if (ret != BCMRET_SUCCESS)
        {
            omciLog_error("configDropPrecedence() failed for "
              "queue %d, qid=%d, ret=%d",
              i, ctxArrayP[i].qid, ret);
            lastError = ret;
            /* Continue with next queue. */
        }

        omciMwLLTrace("Queue %d: oidMeId(%u,%u), qid=%u\n", i,
          rObjKeyArrayP[i].oid, rObjKeyArrayP[i].meId, ctxArrayP[i].qid);
    }

    omciMwLLTrace("Batch configuration complete: %u queues processed, "
      "ret=%d\n", numQueues, lastError);

    /*
     * lastError is only set when a step fails, so it is still
     * BCMRET_SUCCESS here if every step for every queue succeeded.
     */
    return lastError;
}

/*****************************************************************************
*  FUNCTION:  mwLL_deletePriorityQueueUs
*  PURPOSE:   Delete upstream queue from hardware.
*  PARAMETERS:
*      rObjKeyP - reference OMCI object key pointer.
*      ctxP - configuration context pointer.
*  RETURNS:
*      BcmRet.
*  NOTES:
*      None.
*****************************************************************************/
BcmRet mwLL_deletePriorityQueueUs(OmciObjKey *rObjKeyP
  __attribute__((unused)), OmciUsPQDeleteContext *ctxP)
{
    UINT16 tcontIdx;
    OwPalResourceId rcId = {0};
    OwPalUpdateTmParams putParams = {0};
    BcmRet ret = BCMRET_SUCCESS;

    omciMwRetOnInvalidArg(ctxP);

    /*
     * The given T-CONT does not have any HW queue. It could be the result
     * of T-CONT de-configuration in MIB reset case, i.e., T-CONT is deleted
     * before GEM.
     */
    tcontIdx = omciGetTcontIdxFromMeId(ctxP->tcontMeId);
    if (omciDm_getTcontHwQRefCnt(tcontIdx) == 0)
    {
        omciLog_debug("getTcontHwQRefCnt(%d) = 0", tcontIdx);
        return BCMRET_SUCCESS;
    }

    if (ctxP->qid >= OMCI_PHY_US_PQ_MAX)
    {
        omciLog_error("invalid qid %d, max %d", ctxP->qid,
          OMCI_PHY_US_PQ_MAX);
        return BCMRET_INVALID_ARGUMENTS;
    }

    setTcontTmRcId(rcId, tcontIdx);

    if (isUsQueueCreated(tcontIdx, ctxP->qid) != TRUE)
    {
        omciLog_error("isUsQueueCreated() FALSE, tcont=%d, qid=%d",
          tcontIdx, ctxP->qid);
        return BCMRET_SUCCESS;
    }

    (void)_owpal_updateTm(OWPAL_UPDTTM_QUEUECHANGEPRE, &rcId, NULL);

    putParams.qid = ctxP->qid;
    if (_owpal_updateTm(OWPAL_UPDTTM_QUEUEDEL, &rcId, &putParams)
      != BCMRET_SUCCESS)
    {
        omciLog_error("_owpal_updateTm(QUEUEDEL) failed:tcont=%d, qid=%d",
          tcontIdx, ctxP->qid);
        ret = BCMRET_INTERNAL_ERROR;
        goto out1;
    }

    if (omciDm_decTcontHwQRefCnt(tcontIdx) == 0)
    {
        if (_owpal_updateTm(OWPAL_UPDTTM_ENDPTUNINIT, &rcId, NULL)
          != BCMRET_SUCCESS)
        {
            omciLog_error("Failed to uninit tm for tcontIdx=%d",
              tcontIdx);
            ret = BCMRET_INTERNAL_ERROR;
            goto out1;
        }
    }

out1:
    (void)_owpal_updateTm(OWPAL_UPDTTM_QUEUECHANGEPOST, &rcId, NULL);

    omciMwLLTrace("tcontIdx=%d, qid=%d, ret=%d\n", tcontIdx, ctxP->qid, ret);

    return ret;
}

/*****************************************************************************
*  FUNCTION:  configDsQueue
*  PURPOSE:   Configure a downstream priority queue.
*  PARAMETERS:
*      slotPortId - OMCI slot port id. It refers to a DS UNI ME id.
*      qid - unique qid within the UNI port.
*      pqObjP - pointer to priority queue object.
*  RETURNS:
*      BcmRet.
*  NOTES:
*      None.
*****************************************************************************/
static BcmRet configDsQueue(UINT16 slotPortId, UINT16 qid,
  PriorityQueueObject *pqObjP)
{
    OwPalResourceId rcId = {0};
    OwPalUpdateTmParams putParams = {0};
    BcmRet ret = BCMRET_SUCCESS;

    if (setTmEndPtInfo(TRUE, OMCI_DONT_CARE, slotPortId, &rcId.endPt) !=
      BCMRET_SUCCESS)
    {
        omciLog_error("setTmEndPtInfo() failed, "
          "omcisp=0x%04x, qid=%d",
          slotPortId, qid);
        return BCMRET_INTERNAL_ERROR;
    }

    (void)_owpal_updateTm(OWPAL_UPDTTM_QUEUECHANGEPRE, &rcId, NULL);

    putParams.multiPqInfo.numQueues = 1;
    putParams.multiPqInfo.pqInfo[0].cfgMask |= OWPAL_SETPQ_MASK_BASIC |
      OWPAL_SETPQ_MASK_DROP;
    putParams.multiPqInfo.pqInfo[0].tmPolicyQ = OMCI_SCHEDULE_POLICY_HOL;
    putParams.multiPqInfo.pqInfo[0].qid = qid;
    putParams.multiPqInfo.pqInfo[0].maxQueueSize = pqObjP->maxQueueSize;
    putParams.multiPqInfo.pqInfo[0].pqCfg.allocQueueSize =
      pqObjP->allocatedQueueSize;
    pktDropQThrConvert(pqObjP->packetDropQueueThr,
      &(putParams.multiPqInfo.pqInfo[0].pqCfg.pktDropQThr));

    /* Single queue operation - use unified multiPqInfo format. */
    if (_owpal_updateTm(OWPAL_UPDTTM_QUEUESET, &rcId, &putParams)
      != BCMRET_SUCCESS)
    {
        omciLog_error("_owpal_updateTm(QUEUESET) failed: "
          "omcisp=0x%04x, qid=%d",
          slotPortId, qid);
        ret = BCMRET_INTERNAL_ERROR;
    }

    (void)_owpal_updateTm(OWPAL_UPDTTM_QUEUECHANGEPOST, &rcId, NULL);
    return ret;
}

/*****************************************************************************
*  FUNCTION:  mwLL_priorityQueueObj_set
*  PURPOSE:   MWLL service function.
*  PARAMETERS:
*      iObjInfoP - OMCI object pointer.
*      ctxP - configuration context pointer.
*  RETURNS:
*      BcmRet.
*  NOTES:
*      None.
*****************************************************************************/
BcmRet mwLL_priorityQueueObj_set(OmciMwObjInfo *iObjInfoP,
  OmciPQUpdateContext *ctxP __attribute__((unused)))
{
    PriorityQueueObject *objP =
      (PriorityQueueObject*)iObjInfoP->objP;
    PriorityQueueObject *currObjP =
      (PriorityQueueObject*)iObjInfoP->currObjP;
    PriorityQueueObjectAttr *execFlagsP =
      (PriorityQueueObjectAttr*)(iObjInfoP->attrExecFlagsP);
    PriorityQueueObjectAttr *failFlagsP =
      (PriorityQueueObjectAttr*)(iObjInfoP->attrFailFlagsP);
    UBOOL8 isDirDs = IS_DS_QUEUE(MEID(objP));
    UINT16 qid;
    UINT16 tcontIdx;
    UINT16 newEndPtMeId;
    UINT16 currEndPtMeId;
    UBOOL8 hwPQCreated = TRUE;
    BcmRet ret = BCMRET_SUCCESS;

    omciMwRetOnInvalidArg(ctxP);

    newEndPtMeId = GetRelatedPortSlotPort(objP->relatedPort);
    currEndPtMeId = GetRelatedPortSlotPort(currObjP->relatedPort);
    qid = ctxP->qid;

    /*
     * In some cases, when hwPQCreated is FALSE, just silently skip
     * the action. The attributes in OMCI MIB are still updated,
     * and may be used later when creating the HW PQ.
     * Note hwPQCreated is always TRUE in DS.
     */
    if (isDirDs != TRUE)
    {
        tcontIdx = omciGetTcontIdxFromMeId(newEndPtMeId);

        if (isAnyTcontQueueCreated(tcontIdx) != TRUE)
        {
            hwPQCreated = FALSE;
        }
    }

    if (execFlagsP->relatedPort != 0)
    {
        if (newEndPtMeId != currEndPtMeId)
        {
            if ((isDirDs != TRUE) && (hwPQCreated != TRUE))
            {
                /* Move the PQ from curr T-CONT to new T-CONT. */
                omciDm_removeLinkedMe(MDMOID_T_CONT, currEndPtMeId,
                  OID(objP), MEID(objP));
                omciDm_addLinkedMe(MDMOID_T_CONT, newEndPtMeId,
                  OID(objP), MEID(objP));
            }
            else
            {
                /* Can not move the Q if the HW Q has been created. */
                ret = BCMRET_INVALID_PARAM_VALUE;
                omciLog_error("Invalid parameters: "
                  "meId=0x%04x, qid=%d, cursp=0x%04x, newsp=0x%04x\n",
                  MEID(objP), qid, currEndPtMeId, newEndPtMeId);
                setAttrFailFlagOnErrMsg(failFlagsP, relatedPort,
                  ret, MEID(objP), NULL);
            }
        }
    }

    if (execFlagsP->trafficSchedulerPtr != 0)
    {
        if (hwPQCreated == TRUE)
        {
            /* Can not move the Q if the HW Q has been created. */
            ret = BCMRET_INVALID_PARAM_VALUE;
            omciLog_error("Invalid parameters: "
              "meId=0x%04x, qid=%d, curtsp=0x%04x, newtsp=0x%04x\n",
              MEID(objP), qid,
              currObjP->trafficSchedulerPtr,
              objP->trafficSchedulerPtr);
            setAttrFailFlagOnErrMsg(failFlagsP, trafficSchedulerPtr,
              ret, MEID(objP), NULL);
        }
    }

    if ((execFlagsP->dropPrecedenceColourMarking != 0) &&
      (hwPQCreated == TRUE))
    {
        ret = configDropPrecedence(qid, newEndPtMeId,
          objP->dropPrecedenceColourMarking, isDirDs);
        if (ret != BCMRET_SUCCESS)
        {
            ret = BCMRET_INTERNAL_ERROR;
            setAttrFailFlagOnErrMsg(failFlagsP, dropPrecedenceColourMarking,
              ret, MEID(objP), "configDropPrecedence() failed");
        }
    }

    if ((execFlagsP->packetDropQueueThr != 0) &&
      (hwPQCreated == TRUE))
    {
        ret = configPktDropQThr(qid, newEndPtMeId, objP, isDirDs);
        setAttrFailFlagOnErrMsg(failFlagsP, packetDropQueueThr,
          ret, MEID(objP), "configPktDropQThr() failed");
    }

    if (((execFlagsP->weight != 0) ||
      (execFlagsP->allocatedQueueSize != 0)) &&
      (hwPQCreated == TRUE))
    {
        if (isDirDs != TRUE)
        {
            /* Upstream. */
            OmciObjKey rObjKey = {0};

            setOidMeIdKey(rObjKey, OID(objP), MEID(objP));
            ret = mwLL_configPriorityQueueUs(&rObjKey, ctxP);
        }
        else
        {
            /* Downstream. */
            ret = configDsQueue(newEndPtMeId, qid,
              (PriorityQueueObject*)objP);
        }

        if (ret != BCMRET_SUCCESS)
        {
            if (execFlagsP->weight != 0)
            {
                setAttrFailFlagOnErrMsg(failFlagsP, weight,
                  ret, MEID(objP), "configQueue failed");
            }
            if (execFlagsP->allocatedQueueSize != 0)
            {
                setAttrFailFlagOnErrMsg(failFlagsP, allocatedQueueSize,
                  ret, MEID(objP), "configQueue failed");
            }
        }
    }

    omciMwLLTrace("oidMeId(%u,%u), ret=%d\n", OID(objP), MEID(objP), ret);

    return ret;
}

/*****************************************************************************
*  FUNCTION:  getEthUniPQMaxSize
*  PURPOSE:   Get maximum size of the queue for the given TM endpoint.
*  PARAMETERS:
*      endPtP - pointer to TM endpoint of an ETH UNI.
*  RETURNS:
*      Maximum queue size, scaled by the priority queue scale factor.
*  NOTES:
*      None.
*****************************************************************************/
static UINT16 getEthUniPQMaxSize(OwPalTmEndPtInfo *endPtP)
{
    UINT32 portIdx = OMCI_PHY_ETH_PORT_MAX;
    OmciInvEthPortInfo portInfo = {0};
    UINT32 maxQSize = 0;

    if (endPtP->phyPort.phyType == OMCI_PHY_ETHERNET)
    {
        portIdx = endPtP->phyPort.phyId;
    }
    else if (endPtP->phyPort.phyType == OMCI_PHY_VEIP)
    {
        portIdx = endPtP->linkedPort.phyId;
    }

    if (omciInv_getEthPortInfo(portIdx, &portInfo) == TRUE)
    {
        maxQSize = owpal_tm_getQueueDefaultSize(portInfo.unitType);
    }
    else
    {
        maxQSize = owpal_tm_getQueueDefaultSize(OMCI_CPTYPE_10_100_1000_BT);
    }

    return maxQSize;
}

/*****************************************************************************
*  FUNCTION:  mwLL_resetEthUniTm
*  PURPOSE:   Reset/re-initialize queues on one ETH UNI (PPTP_ETH_UNI or VEIP).
*  PARAMETERS:
*      rObjKeyP - reference OMCI object key pointer.
*  RETURNS:
*      BcmRet.
*  NOTES:
*      None.
*****************************************************************************/
BcmRet mwLL_resetEthUniTm(OmciObjKey *rObjKeyP)
{
    OwPalResourceId rcId = {0};
    OwPalUpdateTmParams putParams = {0};
    UINT16 dsPQMaxSize;
    UINT32 i;
    UINT8 numQueues = omciCfg_getOmciDsQueueNumPerUni();
    BcmRet ret = BCMRET_SUCCESS;

    if (setTmEndPtInfo(TRUE, rObjKeyP->oid, rObjKeyP->meId, &rcId.endPt) !=
      BCMRET_SUCCESS)
    {
        omciLog_error("setTmEndPtInfo() failed, oidMeId(%u,%u)",
          rObjKeyP->oid, rObjKeyP->meId);
        return BCMRET_INTERNAL_ERROR;
    }

    (void)_owpal_updateTm(OWPAL_UPDTTM_QUEUECHANGEPRE, &rcId, NULL);

    (void)_owpal_updateTm(OWPAL_UPDTTM_ENDPTUNINIT, &rcId, NULL);

    memset(&putParams, 0x0, sizeof(putParams));
    putParams.endPt.tmPolicy = OMCI_SCHEDULE_POLICY_HOL;
    putParams.endPt.isComplexTs = FALSE;
    putParams.endPt.numQueues = OMCI_ETH_DS_PQ_MAX;

    ret = _owpal_updateTm(OWPAL_UPDTTM_ENDPTINIT, &rcId, &putParams);
    if (ret != BCMRET_SUCCESS)
    {
        omciLog_error("_owpal_updateTm(ENDPTINIT) failed for oidMeId(%u,%u)",
          rObjKeyP->oid, rObjKeyP->meId);
        goto out1;
    }

    dsPQMaxSize = getEthUniPQMaxSize(&(rcId.endPt));

    memset(&putParams, 0x0, sizeof(putParams));

    /* Multi-queue operation - configure all queues at once. */
    putParams.multiPqInfo.numQueues = numQueues;

    for (i = 0; i < numQueues; ++i)
    {
        putParams.multiPqInfo.pqInfo[i].cfgMask |= OWPAL_SETPQ_MASK_BASIC |
          OWPAL_SETPQ_MASK_DROP;
        putParams.multiPqInfo.pqInfo[i].maxQueueSize = dsPQMaxSize;
        putParams.multiPqInfo.pqInfo[i].tmPolicyQ = OMCI_SCHEDULE_POLICY_HOL;
        putParams.multiPqInfo.pqInfo[i].pqCfg.allocQueueSize = dsPQMaxSize;
        putParams.multiPqInfo.pqInfo[i].pqCfg.pktDropQThr.pktDQThrGMin =
          dsPQMaxSize;
        putParams.multiPqInfo.pqInfo[i].pqCfg.pktDropQThr.pktDQThrGMax =
          dsPQMaxSize;
        putParams.multiPqInfo.pqInfo[i].pqCfg.pktDropQThr.pktDQThrYMin =
          dsPQMaxSize;
        putParams.multiPqInfo.pqInfo[i].pqCfg.pktDropQThr.pktDQThrYMax =
          dsPQMaxSize;
        putParams.multiPqInfo.pqInfo[i].qid = i;
        mapPQIdxToOmciPrio(i, numQueues,
          putParams.multiPqInfo.pqInfo[i].pqCfg.priority);
    }

    /* Configure all queues in a single operation. */
    ret = _owpal_updateTm(OWPAL_UPDTTM_QUEUESET, &rcId, &putParams);
    if (ret != BCMRET_SUCCESS)
    {
        omciLog_error("Failed to setup multi-queue for "
          "oidMeId(%u,%u), numQueues=%u", rObjKeyP->oid, rObjKeyP->meId,
          numQueues);
        (void)_owpal_updateTm(OWPAL_UPDTTM_ENDPTUNINIT, &rcId, NULL);
    }

out1:
    (void)_owpal_updateTm(OWPAL_UPDTTM_QUEUECHANGEPOST, &rcId, NULL);

    omciMwLLTrace("oidMeId(%u,%u), ret=%d\n",
      rObjKeyP->oid, rObjKeyP->meId, ret);

    return ret;
}

/*****************************************************************************
*  FUNCTION:  mwLL_deconfigTcontAllocId
*  PURPOSE:   Deconfigure a T-CONT alloc-id: remove the T-CONT configuration at
*             the GPON layer, tear down the TM endpoint, and delete the RDPA
*             T-CONT object. Operations are bracketed by QUEUECHANGEPRE/POST
*             so the new flow learning is disabled during the updates.
*  PARAMETERS:
*      rObjKeyP - reference OMCI object key pointer (T-CONT object).
*  RETURNS:
*      BcmRet.
*  NOTES:
*      Works in both OMCI_USPQ_INIT_TCONT and OMCI_USPQ_INIT_GEM modes.
*      hwQCount is maintained mode-agnostically; tmctl_portTmUninit() tears
*      down queues regardless of how they were originally created.
*****************************************************************************/
BcmRet mwLL_deconfigTcontAllocId(OmciObjKey *rObjKeyP)
{
    OwPalResourceId gponRcId = {0};
    OwPalResourceId tmRcId = {0};
    UINT16 tcontIdx;
    BcmRet ret = BCMRET_SUCCESS;

    omciMwRetOnInvalidArg(rObjKeyP);

    tcontIdx = omciGetTcontIdxFromMeId(rObjKeyP->meId);

    setTcontRcId(gponRcId, tcontIdx);
    setTcontTmRcId(tmRcId, tcontIdx);

    (void)_owpal_updateTm(OWPAL_UPDTTM_QUEUECHANGEPRE, &tmRcId, NULL);

    /* First disable T-CONT. */
    setTcontAdminState(tcontIdx, FALSE);

    /* Delete T-CONT configuration in PON MAC. */
    ret = _owpal_updateGpon(OWPAL_UPDTGPON_TCONTDELETECONF, &gponRcId, NULL);
    if (ret != BCMRET_SUCCESS)
    {
        omciLog_error("_owpal_updateGpon(TCONTDELETECONF) failed for tcontIdx=%d",
          tcontIdx);
        goto out1;
    }

    /* TM endpoint uninit. */
    ret = _owpal_updateTm(OWPAL_UPDTTM_ENDPTUNINIT, &tmRcId, NULL);
    if (ret != BCMRET_SUCCESS)
    {
        omciLog_error("_owpal_updateTm(ENDPTUNINIT) failed for tcontIdx=%d",
          tcontIdx);
        goto out1;
    }

    /* Reset hardware queue reference count now that TM endpoint is uninitialized. */
    omciDm_resetTcontHwQRefCnt(tcontIdx);

    /* Delete RDPA T-CONT object. */
    ret = _owpal_updateGpon(OWPAL_UPDTGPON_TCONTDELETE, &gponRcId, NULL);
    if (ret != BCMRET_SUCCESS)
    {
        omciLog_error("_owpal_updateGpon(TCONTDELETE) failed for tcontIdx=%d",
          tcontIdx);
        goto out1;
    }

out1:
    (void)_owpal_updateTm(OWPAL_UPDTTM_QUEUECHANGEPOST, &tmRcId, NULL);

    omciMwLLTrace("tcontIdx=%d, ret=%d\n", tcontIdx, ret);

    return ret;
}
