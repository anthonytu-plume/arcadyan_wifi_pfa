/***********************************************************************
 *
 *  Copyright (c) 2019 Broadcom
 *  All Rights Reserved
 *
<:label-BRCM:2019:proprietary:omcid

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
*      The implementation of Platform Adaptation Layer (PAL) for Traffic
*      Management.
*
*      Portions of this code may have been modified by generative ai.
*
*****************************************************************************/

/* ---- Include Files ----------------------------------------------------- */

#include "owsvc_api.h"
#include "ctlutils_api.h"
#include "rdpactl_api.h"
#include "omcicust_defs.h"
#include "omcipal_tm.h"
#include "omcipal_perf.h"
#include "omcipal_util.h"
#include "omcipal_flowwrap.h"
#include "omcipal_l2data.h"
#include "omcipal_sys.h"
#include <linux/ethtool.h>


/* ---- Private Constants and Types --------------------------------------- */


/* ---- Macro API definitions --------------------------------------------- */

/* OMCI to TMCtl parameter conversion. */

#define getEthUniTmDevType() TMCTL_DEV_ETH

/*
 * In TMCtl API, priority value definition is: larger value, higher priority.
 * In OMCI, the priority value definition is: larger value, lower priority.
 */
#define convertToTmctlPrio(omciPrio) (OMCI_PRIO_MAX - omciPrio)
#define convertToTmctlPolicy(omciPolicy) \
  (omciPolicy == OMCI_SCHEDULE_POLICY_WRR) ? \
  TMCTL_SCHED_WRR : TMCTL_SCHED_SP;

#ifdef SUPPORT_NF_TABLES
/* Use 'insert" to place the rule at the beginning of the chain. */
#define disableNewFlowLearningOnIf(_ifName) \
{ \
    char cmd[BUFLEN_256] = {0}; \
 \
    snprintf(cmd, sizeof(cmd), \
      "nft 'insert rule bridge br_filter Postrouting oifname %s* " \
      "skiplog counter comment tmQueueConfig_pre'", \
      (_ifName)); \
    palSystemAction("omci_pal", cmd); \
}

#define enableNewFlowLearningOnIf(_ifName) \
{ \
    omciUtl_removeNftRulesByComment("bridge br_filter", "Postrouting", \
      "tmQueueConfig_pre"); \
}

#else /* SUPPORT_NF_TABLES */

#define disableNewFlowLearningOnIf(_ifName) \
{ \
    char cmd[BUFLEN_256] = {0}; \
 \
    snprintf(cmd, sizeof(cmd), \
      "ebtables --concurrent -t nat -I POSTROUTING -o %s+ -j SKIPLOG", \
      (_ifName)); \
    palSystemAction("omci_pal", cmd); \
}

#define enableNewFlowLearningOnIf(_ifName) \
{ \
    char cmd[BUFLEN_256] = {0}; \
 \
    snprintf(cmd, sizeof(cmd), \
      "ebtables --concurrent -t nat -D POSTROUTING -o %s+ -j SKIPLOG", \
      (_ifName)); \
    palSystemAction("omci_pal", cmd); \
}

#endif /* SUPPORT_NF_TABLES */

/* Trace. */
#define palTmTrace(fmt, arg...) \
  omciPalTrace(OMCI_DEBUG_MODULE_PAL, "paltm", __FUNCTION__, fmt, ##arg)


/* ---- Private Function Prototypes --------------------------------------- */


/* ---- Private Variables ------------------------------------------------- */


/* ---- Functions --------------------------------------------------------- */

/*****************************************************************************
*  FUNCTION:  getTmDevIfName
*  PURPOSE:   Get device interface name for TM endpoint.
*  PARAMETERS:
*      endPtInfoP - pointer to the TM endpoint.
*      ifNameP - pointer to the interface name (output).
*  RETURNS:
*      BCMRET_SUCCESS - success.
*      BCMRET_INVALID_ARGUMENTS - invalid parameters.
*  NOTES:
*      This function does not use TMCtl-specific structures.
*****************************************************************************/
static BcmRet getTmDevIfName(OwPalTmEndPtInfo *endPtInfoP,
    OmciIfName *ifNameP)
{
    BcmRet ret = BCMRET_SUCCESS;

    if (endPtInfoP == NULL || ifNameP == NULL)
    {
        omciLog_error("Invalid parameters");
        return BCMRET_INVALID_ARGUMENTS;
    }

    memset(ifNameP, 0, sizeof(OmciIfName));

    if (endPtInfoP->endPtType == OWPAL_TM_ENDPT_TYPE_TCONT)
    {
        /* For T-CONT endpoints, return PON interface name. */
        snprintf(ifNameP->name, sizeof(ifNameP->name), "%s", GPON_DEV_IFNAME);
    }
    else if (endPtInfoP->endPtType == OWPAL_TM_ENDPT_TYPE_UNI)
    {
        /* For UNI endpoints, get interface name based on phyType. */
        if (endPtInfoP->phyPort.phyType == OMCI_PHY_ETHERNET)
        {
            /* Ethernet UNI. */
            ret = palUtil_getEthUniIfName(endPtInfoP->phyPort.phyId, ifNameP);
            if (ret != BCMRET_SUCCESS)
            {
                omciLog_error("Failed to get Ethernet UNI interface name, "
                  "phyId=%u, ret=%d", endPtInfoP->phyPort.phyId, ret);
            }
        }
        else if (endPtInfoP->phyPort.phyType == OMCI_PHY_VEIP)
        {
            /* VEIP - use linked port. */
            ret = palUtil_getEthUniIfName(endPtInfoP->linkedPort.phyId, ifNameP);
            if (ret != BCMRET_SUCCESS)
            {
                omciLog_error("Failed to get VEIP interface name, "
                  "linkedPort.phyId=%u, ret=%d",
                  endPtInfoP->linkedPort.phyId, ret);
            }
        }
        else
        {
            omciLog_error("Unsupported phyType %d for UNI endpoint",
              endPtInfoP->phyPort.phyType);
            ret = BCMRET_INVALID_ARGUMENTS;
        }
    }
    else
    {
        omciLog_error("Unsupported endpoint type %d", endPtInfoP->endPtType);
        ret = BCMRET_INVALID_ARGUMENTS;
    }

    if ((ret == BCMRET_SUCCESS) &&
      (!omciUtl_isValidIfName(ifNameP->name)))
    {
        omciLog_error("Invalid TM device interface name: %s", ifNameP->name);
        ret = BCMRET_INVALID_ARGUMENTS;
    }

    return ret;
}

/*****************************************************************************
*  FUNCTION:  setTmDevIfParams
*  PURPOSE:   OMCI PAL to TMCtl parameter conversion.
*  PARAMETERS:
*      endPtInfoP - pointer to OMCI PAL TM endpoint.
*      ifNameP - pointer to the interface name.
*      tmDevP - pointer to TMCtl device type.
*      tmIfP - pointer to TMCtl port identifier.
*  RETURNS:
*      None.
*  NOTES:
*      None.
*****************************************************************************/
static void setTmDevIfParams(OwPalTmEndPtInfo *endPtInfoP, OmciIfName *ifNameP,
  tmctl_devType_e *tmDevP, tmctl_if_t *tmIfP)
{
    memset(tmIfP, 0, sizeof(tmctl_if_t));

    if (endPtInfoP->endPtType == OWPAL_TM_ENDPT_TYPE_TCONT)
    {
        *tmDevP = TMCTL_DEV_GPON;
        ((tmctl_if_t*)tmIfP)->gponIf.tcontid = endPtInfoP->phyPort.phyId;
    }
    else if (endPtInfoP->endPtType == OWPAL_TM_ENDPT_TYPE_UNI)
    {
        if (endPtInfoP->phyPort.phyType == OMCI_PHY_ETHERNET)
        {
            *tmDevP = getEthUniTmDevType();
            palUtil_getEthUniIfName(endPtInfoP->phyPort.phyId, ifNameP);
            ((tmctl_if_t*)tmIfP)->ethIf.ifname = getOmciIfNameStr(ifNameP);
        }
        else if (endPtInfoP->phyPort.phyType == OMCI_PHY_VEIP)
        {
            *tmDevP = getEthUniTmDevType();
            palUtil_getEthUniIfName(endPtInfoP->linkedPort.phyId, ifNameP);
            ((tmctl_if_t*)tmIfP)->ethIf.ifname = getOmciIfNameStr(ifNameP);
        }
        else
        {
            omciLog_error("Invalid phyType %d", endPtInfoP->phyPort.phyType);
        }
    }
    else
    {
        omciLog_error("Invalid endPtType %d", endPtInfoP->endPtType);
    }
}

/*****************************************************************************
*  FUNCTION:  convertToTmctlInitParams
*  PURPOSE:   OMCI PAL to TMCtl parameter conversion.
*  PARAMETERS:
*      endPtInfoP - pointer to the TM endpoint.
*      endPtCfgP - pointer to the TM endpoint configuration.
*      tmFlagsP - pointer to the scheduling policy for TMCtl.
*      numQueuesP - pointer to numQueues for TMCtl.
*  RETURNS:
*      None.
*  NOTES:
*      None.
*****************************************************************************/
static void convertToTmctlInitParams(OwPalTmEndPtInfo *endPtInfoP,
  OwPalTmEndPtCfg *endPtCfgP, UINT32 *tmFlagsP, SINT32 *numQueuesP)
{
    *tmFlagsP = (endPtCfgP->tmPolicy == OMCI_SCHEDULE_POLICY_WRR) ?
      TMCTL_SCHED_TYPE_WRR : TMCTL_SCHED_TYPE_SP;

    *numQueuesP = endPtCfgP->numQueues;

    if (endPtInfoP->endPtType == OWPAL_TM_ENDPT_TYPE_TCONT)
    {
        if (endPtCfgP->isComplexTs == TRUE)
        {
            *tmFlagsP = TMCTL_SCHED_TYPE_SP_WRR;
        }

        /* Adjust the parameters if tcontPQNum > Baseline or complex scheduling. */
        if ((endPtCfgP->numQueues > MAX_TMCTL_QUEUES_BASELINE) ||
          (endPtCfgP->isComplexTs == TRUE))
        {
#if defined(CONFIG_CRDP)
            *numQueuesP = MAX_TMCTL_QUEUES_BASELINE;
#else
            *numQueuesP = MAX_TMCTL_QUEUES_EXTENDED;
#endif
        }
        else
        {
            *numQueuesP = MAX_TMCTL_QUEUES_BASELINE;
        }
    }
}

/*****************************************************************************
*  FUNCTION:  convertToTmctlQueueParams
*  PURPOSE:   PAL to TMCtl parameter conversion.
*  PARAMETERS:
*      endPtInfoP - pointer to the TM endpoint.
*      pqInfoP - pointer to the PAL queue configuration.
*      tmctlQCfgP - TMCtl queue configuration.
*  RETURNS:
*      None.
*  NOTES:
*      None.
*****************************************************************************/
static void convertToTmctlQueueParams(OwPalTmEndPtInfo *endPtInfoP
  __attribute__((unused)), OwPalTmPQInfo *pqInfoP,
  tmctl_queueCfg_t *tmctlQCfgP)
{
    memset(tmctlQCfgP, 0, sizeof(tmctl_queueCfg_t));

    tmctlQCfgP->qid = pqInfoP->qid;
    tmctlQCfgP->qsize = pqInfoP->pqCfg.allocQueueSize;
    tmctlQCfgP->priority = convertToTmctlPrio(pqInfoP->pqCfg.priority);
    tmctlQCfgP->schedMode = convertToTmctlPolicy(pqInfoP->tmPolicyQ);
    if (tmctlQCfgP->schedMode == TMCTL_SCHED_WRR)
    {
        tmctlQCfgP->weight = pqInfoP->pqCfg.weight;
        /* WRR case: set priority value to 0. */
        tmctlQCfgP->priority = 0;
    }
    /*
     * Note: the bestEffort flag needs to only be set if US SQs are supported
     *       and only for the queue that is meant to carry the
     *       non-prioritized "best effort" traffic.
     *
     *       If bestEffort is set when US SQ support is not compiled in,
     *       there should not be side effects but 3 extra queues
     *       will be consumed for no benefit
     */
    tmctlQCfgP->bestEffort = 0;
#ifdef SUPPORT_US_SQ
    if (endPtInfoP->endPtType == OWPAL_TM_ENDPT_TYPE_TCONT)
    {
        if (tmctlQCfgP->priority == 1)
        {
            tmctlQCfgP->bestEffort = 1;
        }
    }
#endif /* SUPPORT_US_SQ */

    if (pqInfoP->tdExist == TRUE)
    {
        if ((pqInfoP->tdCfg.cir == 0) && (pqInfoP->tdCfg.pir > 0))
        {
            tmctlQCfgP->shaper.shapingRate = convertBpsToKbps(pqInfoP->tdCfg.pir);
        }
        else
        {
            tmctlQCfgP->shaper.shapingRate = convertBpsToKbps(pqInfoP->tdCfg.cir);
        }

        tmctlQCfgP->shaper.shapingBurstSize = pqInfoP->tdCfg.cbs;
    }
    else
    {
        tmctlQCfgP->shaper.shapingRate = 0;
        tmctlQCfgP->shaper.shapingBurstSize = 0;
        tmctlQCfgP->shaper.minRate = 0;
    }
}

/*****************************************************************************
*  FUNCTION:  convertRateLimitParams
*  PURPOSE:   Convert OMCI rate limit params to TMCtl params.
*  PARAMETERS:
*      tdCfgP - pointer to OMCI rate limit configuration.
*      tmShaperCfgP - pointer to TMCtl rate limit configuration.
*  RETURNS:
*      None.
*  NOTES:
*      None.
*****************************************************************************/
static void convertRateLimitParams(OwPalTdCfg *tdCfgP,
  tmctl_shaper_t *tmShaperCfgP)
{
    UINT32 maxRate = 0;
    UINT32 maxBlockSize = 0;

    if (tdCfgP->reset != TRUE)
    {
        /* Select the bigger value of PIR/CIR as the max rate. */
        maxRate = (tdCfgP->pir > tdCfgP->cir) ? tdCfgP->pir : tdCfgP->cir;
        if (tdCfgP->pir > tdCfgP->cir)
        {
            maxBlockSize = tdCfgP->pbs;
        }
        else
        {
            maxBlockSize = tdCfgP->cbs;
        }

        tmShaperCfgP->shapingRate = convertBpsToKbps(maxRate);
        tmShaperCfgP->shapingBurstSize = convertBpsToKbps(maxBlockSize);
        tmShaperCfgP->minRate = 0;
    }
    else
    {
        tmShaperCfgP->shapingRate = 0;
        tmShaperCfgP->shapingBurstSize = 0;
        tmShaperCfgP->minRate = 0;
    }
    tmShaperCfgP->overhead = TMCTL_SHAPER_OH_UNKNOWN;
}

/*****************************************************************************
*  FUNCTION:  owpal_tm_initTmEndPt
*  PURPOSE:   Initialize TM endpoint (T-CONT or UNI).
*  PARAMETERS:
*      endPtInfoP - pointer to the TM endpoint.
*      endPtCfgP - pointer to the TM endpoint configuration.
*  RETURNS:
*      BcmRet.
*  NOTES:
*      None.
*****************************************************************************/
BcmRet owpal_tm_initTmEndPt(OwPalTmEndPtInfo *endPtInfoP,
  OwPalTmEndPtCfg *endPtCfgP)
{
    tmctl_devType_e dev;
    tmctl_if_t tmIf = {0};
    OmciIfName ifName = OMCI_IFNAME_INITIALIZER;
    UINT32 tmFlags;
    int numQueues;
    BcmRet ret = BCMRET_SUCCESS;

    retOnCondLogErrMsgRc(((endPtInfoP == NULL) || (endPtCfgP == NULL)),
      "Invalid input", BCMRET_INVALID_ARGUMENTS);

    if (owpal_tm_applyTmCfg(endPtInfoP) != TRUE)
    {
        omciLog_debug("Skip TM configuration");
        return BCMRET_SUCCESS;
    }

#if SUPPORT_US_SQ
    endPtCfgP->isComplexTs = TRUE;
#endif /* SUPPORT_US_SQ */

    /* PAL to TMCtl parameter conversion. */
    setTmDevIfParams(endPtInfoP, &ifName, &dev, &tmIf);
    convertToTmctlInitParams(endPtInfoP, endPtCfgP, &tmFlags, &numQueues);

    if (tmctl_portTmInit(dev, &tmIf, tmFlags, numQueues) != TMCTL_SUCCESS)
    {
        omciLog_error("tmctl_portTmInit() failed for "
          "endPt(type=%d, idx=%d)",
          endPtInfoP->endPtType, endPtInfoP->phyPort.phyId);
        ret = BCMRET_INTERNAL_ERROR;
    }

    palTmTrace("endPt(type=%d, idx=%d), \n"
      "  cfg(policy=%d, complexTs=%d, numQueues=%u), ret=%u\n",
      endPtInfoP->endPtType, endPtInfoP->phyPort.phyId,
      endPtCfgP->tmPolicy, endPtCfgP->isComplexTs,
      endPtCfgP->numQueues, ret);

    return ret;
}

/*****************************************************************************
*  FUNCTION:  owpal_tm_unInitTmEndPt
*  PURPOSE:   Destroy TM endpoint (T-CONT or UNI).
*  PARAMETERS:
*      endPtInfoP - pointer to the TM endpoint.
*  RETURNS:
*      BcmRet.
*  NOTES:
*      None.
*****************************************************************************/
BcmRet owpal_tm_unInitTmEndPt(OwPalTmEndPtInfo *endPtInfoP)
{
    tmctl_devType_e dev;
    tmctl_if_t tmIf = {0};
    OmciIfName ifName = OMCI_IFNAME_INITIALIZER;
    BcmRet ret = BCMRET_SUCCESS;

    retOnCondLogErrMsgRc((endPtInfoP == NULL), "endPtInfoP is NULL",
      BCMRET_INVALID_ARGUMENTS);

    if (owpal_tm_applyTmCfg(endPtInfoP) != TRUE)
    {
        omciLog_debug("Skip TM configuration");
        return BCMRET_SUCCESS;
    }

    /* Reset Drop precedence. */
    owpal_rule_setDropPrecedence(endPtInfoP, -1, OMCI_COLOUR_MARK_NONE);

    /* PAL to TMCtl parameter conversion. */
    setTmDevIfParams(endPtInfoP, &ifName, &dev, &tmIf);

    if (tmctl_portTmUninit(dev, &tmIf) != TMCTL_SUCCESS)
    {
        omciLog_error("tmctl_portTmUninit() failed for "
          "endPt(type=%d, idx=%d)",
          endPtInfoP->endPtType, endPtInfoP->phyPort.phyId);
        ret = BCMRET_INTERNAL_ERROR;
    }

    palTmTrace("endPt(type=%d, idx=%d), ret=%u\n",
      endPtInfoP->endPtType, endPtInfoP->phyPort.phyId, ret);

    return ret;
}

/*****************************************************************************
*  FUNCTION:  owpal_tm_setQueue
*  PURPOSE:   Configure a queue.
*  PARAMETERS:
*      endPtInfoP - pointer to the TM endpoint.
*      pqInfoP - pointer to the queue configuration.
*  RETURNS:
*      BcmRet.
*  NOTES:
*      None.
*****************************************************************************/
BcmRet owpal_tm_setQueue(OwPalTmEndPtInfo *endPtInfoP, OwPalTmPQInfo *pqInfoP)
{
    tmctl_devType_e dev;
    tmctl_if_t tmIf = {0};
    OmciIfName ifName = OMCI_IFNAME_INITIALIZER;
    tmctl_queueCfg_t tmctlQCfg = {0};
    BcmRet ret = BCMRET_SUCCESS;

    retOnCondLogErrMsgRc(((endPtInfoP == NULL) || (pqInfoP == NULL)),
      "Invalid input", BCMRET_INVALID_ARGUMENTS);

    if (owpal_tm_applyTmCfg(endPtInfoP) != TRUE)
    {
        omciLog_debug("Skip TM configuration");
        return BCMRET_SUCCESS;
    }

    /* PAL to TMCtl parameters conversion. */
    setTmDevIfParams(endPtInfoP, &ifName, &dev, &tmIf);
    convertToTmctlQueueParams(endPtInfoP, pqInfoP, &tmctlQCfg);

    tmctl_adapt_prio(dev, &tmIf, &tmctlQCfg.priority);

    if (tmctl_setQueueCfg(dev, &tmIf, &tmctlQCfg) != TMCTL_SUCCESS)
    {
        omciLog_error("tmctl_setQueueCfg() failed for "
          "endPt(type=%d, idx=%d), qid=%d",
          endPtInfoP->endPtType, endPtInfoP->phyPort.phyId, pqInfoP->qid);
        ret = BCMRET_INTERNAL_ERROR;
    }

    palTmTrace("endPt(type=%d, idx=%d), pqInfoP(qid=%d, tmPolicy=%d),\n"
      "  pqCfg(allocQueueSize=%d, priority=%d, weight=%d, dpcmKey=%d),\n"
      "  tdExist=%d, td(cir=%d, pir=%d, cbs=%d, pbs=%d), ret=%u\n",
      endPtInfoP->endPtType, endPtInfoP->phyPort.phyId,
      pqInfoP->qid, pqInfoP->tmPolicyQ,
      pqInfoP->pqCfg.allocQueueSize, pqInfoP->pqCfg.priority,
      pqInfoP->pqCfg.weight, pqInfoP->pqCfg.dpcmKey,
      pqInfoP->tdExist, pqInfoP->tdCfg.cir, pqInfoP->tdCfg.pir,
      pqInfoP->tdCfg.cbs, pqInfoP->tdCfg.pbs, ret);

    return ret;
}

/*****************************************************************************
*  FUNCTION:  owpal_tm_setMultiQueues
*  PURPOSE:   Configure multi queues in a single operation using TMCtl APIs.
*  PARAMETERS:
*      endPtInfoP - pointer to the TM endpoint.
*      multiPqInfoP - pointer to the multi-queue configuration.
*  RETURNS:
*      BcmRet.
*  NOTES:
*      This function handles multi queue configurations by calling
*      individual TMCtl APIs for each queue.
*****************************************************************************/
BcmRet owpal_tm_setMultiQueues(OwPalTmEndPtInfo *endPtInfoP,
  OwPalTmMultiPQInfo *multiPqInfoP)
{
    BcmRet ret = BCMRET_SUCCESS;
    UINT8 i;
    UINT8 successCount = 0;

    retOnCondLogErrMsgRc(((endPtInfoP == NULL) || (multiPqInfoP == NULL)),
      "Invalid input", BCMRET_INVALID_ARGUMENTS);

    if ((multiPqInfoP->numQueues == 0) ||
      (multiPqInfoP->numQueues > OWPAL_MAX_QUEUES_PER_CONFIG))
    {
        omciLog_error("Invalid numQueues=%u, max allowed=%u",
          multiPqInfoP->numQueues, OWPAL_MAX_QUEUES_PER_CONFIG);
        return BCMRET_INVALID_ARGUMENTS;
    }

    if (owpal_tm_applyTmCfg(endPtInfoP) != TRUE)
    {
        omciLog_debug("Skip TM configuration");
        return BCMRET_SUCCESS;
    }

    /* Configure each queue individually using TMCtl APIs. */
    for (i = 0; i < multiPqInfoP->numQueues; i++)
    {
        ret = owpal_tm_setQueue(endPtInfoP, &multiPqInfoP->pqInfo[i]);
        if (ret == BCMRET_SUCCESS)
        {
            successCount++;
        }
        else
        {
            omciLog_error("Multi-queue setQueue failed for "
              "queue %d, qid=%d, ret=%d",
              i, multiPqInfoP->pqInfo[i].qid, ret);
            /* Continue with other queues. */
        }
    }

    multiPqInfoP->successCount = successCount;

    /* Return success if at least one queue was configured successfully. */
    return (successCount > 0) ? BCMRET_SUCCESS : ret;
}

/*****************************************************************************
*  FUNCTION:  owpal_tm_delQueue
*  PURPOSE:   Delete a queue.
*  PARAMETERS:
*      endPtInfoP - pointer to the TM endpoint.
*      qid - queue id.
*  RETURNS:
*      BcmRet.
*  NOTES:
*      None.
*****************************************************************************/
BcmRet owpal_tm_delQueue(OwPalTmEndPtInfo *endPtInfoP, UINT16 qid)
{
    tmctl_devType_e dev;
    tmctl_if_t tmIf = {0};
    OmciIfName ifName = OMCI_IFNAME_INITIALIZER;
    BcmRet ret = BCMRET_SUCCESS;

    retOnCondLogErrMsgRc((endPtInfoP == NULL), "endPtInfoP is NULL",
      BCMRET_INVALID_ARGUMENTS);

    if (owpal_tm_applyTmCfg(endPtInfoP) != TRUE)
    {
        omciLog_debug("Skip TM configuration");
        return BCMRET_SUCCESS;
    }

    /* PAL to TMCtl parameter conversion. */
    setTmDevIfParams(endPtInfoP, &ifName, &dev, &tmIf);

    if (tmctl_delQueueCfg(TMCTL_DEV_GPON, &tmIf, qid) != TMCTL_SUCCESS)
    {
        omciLog_error("tmctl_delQueueCfg() failed for "
          "endPt(type=%d, idx=%d), qid=%d",
          endPtInfoP->endPtType, endPtInfoP->phyPort.phyId, qid);
        ret = BCMRET_INTERNAL_ERROR;
    }

    palTmTrace("endPt(type=%d, idx=%d), qid=%d, ret=%u\n",
      endPtInfoP->endPtType, endPtInfoP->phyPort.phyId, qid, ret);

    return ret;
}

/*****************************************************************************
*  FUNCTION:  owpal_tm_isQueueCreated
*  PURPOSE:   Check whether the queue has been created in hardware.
*  PARAMETERS:
*      endPtInfoP - pointer to the TM endpoint.
*      qid - queue id.
*  RETURNS:
*      UBOOL8.
*  NOTES:
*      None.
*****************************************************************************/
UBOOL8 owpal_tm_isQueueCreated(OwPalTmEndPtInfo *endPtInfoP, UINT16 qid)
{
    tmctl_devType_e dev;
    tmctl_if_t tmIf = {0};
    OmciIfName ifName = OMCI_IFNAME_INITIALIZER;
    UBOOL8 createdFlag = FALSE;

    retOnCondLogErrMsgRc((endPtInfoP == NULL), "endPtInfoP is NULL",
      FALSE);

    if (owpal_tm_applyTmCfg(endPtInfoP) != TRUE)
    {
        omciLog_debug("Skip TM configuration");
        return TRUE;
    }

    /* PAL to TMCtl parameter conversion. */
    setTmDevIfParams(endPtInfoP, &ifName, &dev, &tmIf);

    {
        tmctl_queueCfg_t tmctlQCfg = {0};

        if (tmctl_getQueueCfg(dev, &tmIf, qid, &tmctlQCfg) == TMCTL_SUCCESS)
        {
            createdFlag = TRUE;
        }
    }

    palTmTrace("endPt(type=%d, idx=%d), qid=%d, createdFlag=%d\n",
      endPtInfoP->endPtType, endPtInfoP->phyPort.phyId, qid, createdFlag);

    return createdFlag;
}

/*****************************************************************************
*  FUNCTION:  owpal_tm_setQueueDropQThr
*  PURPOSE:   Configure queue drop precedence thresholds.
*  PARAMETERS:
*      endPtInfoP - pointer to the TM endpoint.
*      pqInfoP - pointer to the queue configuration.
*  RETURNS:
*      BcmRet.
*  NOTES:
*      None.
*****************************************************************************/
BcmRet owpal_tm_setQueueDropQThr(OwPalTmEndPtInfo *endPtInfoP,
  OwPalTmPQInfo *pqInfoP)
{
    tmctl_devType_e dev;
    tmctl_if_t tmIf = {0};
    OmciIfName ifName = OMCI_IFNAME_INITIALIZER;
    PktDropQThr_t *pktDropQThrP = NULL;
    tmctl_ret_e tmctlRet = TMCTL_SUCCESS;
    tmctl_queueDropAlg_t tmctlDropAlgData = {0};
    BcmRet ret = BCMRET_SUCCESS;

    retOnCondLogErrMsgRc(((endPtInfoP == NULL) || (pqInfoP == NULL)),
      "Invalid input", BCMRET_INVALID_ARGUMENTS);

    if (owpal_tm_applyTmCfg(endPtInfoP) != TRUE)
    {
        omciLog_debug("Skip TM configuration");
        return BCMRET_SUCCESS;
    }

    pktDropQThrP = &pqInfoP->pqCfg.pktDropQThr;

    /* PAL to TMCtl parameter conversion. */
    setTmDevIfParams(endPtInfoP, &ifName, &dev, &tmIf);

    if ((pktDropQThrP->pktDQThrYMin == pqInfoP->maxQueueSize) &&
      (pktDropQThrP->pktDQThrYMax == pqInfoP->maxQueueSize) &&
      (pktDropQThrP->pktDQThrGMin == pqInfoP->maxQueueSize) &&
      (pktDropQThrP->pktDQThrGMax == pqInfoP->maxQueueSize))
    {
        tmctlDropAlgData.dropAlgorithm = TMCTL_DROP_DT;
        tmctlRet = tmctl_setQueueDropAlgExt(dev, &tmIf,
          pqInfoP->qid, &tmctlDropAlgData);
    }
    else
    {
        tmctlDropAlgData.dropAlgorithm = TMCTL_DROP_WRED;
        tmctlDropAlgData.dropAlgLo.redMinThreshold =
          MIN(pktDropQThrP->pktDQThrYMin, pqInfoP->pqCfg.allocQueueSize);
        tmctlDropAlgData.dropAlgLo.redMaxThreshold =
          MIN(pktDropQThrP->pktDQThrYMax, pqInfoP->pqCfg.allocQueueSize);
        tmctlDropAlgData.dropAlgHi.redMinThreshold =
          MIN(pktDropQThrP->pktDQThrGMin, pqInfoP->pqCfg.allocQueueSize);
        tmctlDropAlgData.dropAlgHi.redMaxThreshold =
          MIN(pktDropQThrP->pktDQThrGMax, pqInfoP->pqCfg.allocQueueSize);

        tmctlRet = tmctl_setQueueDropAlgExt(dev, &tmIf,
          pqInfoP->qid, &tmctlDropAlgData);
    }

    if (tmctlRet != TMCTL_SUCCESS)
    {
        omciLog_error("tmctl_setQueueDropAlgExt() failed for "
          "endPt(type=%d, idx=%d), qid=%d, algo=%d",
          endPtInfoP->endPtType, endPtInfoP->phyPort.phyId, pqInfoP->qid,
          tmctlDropAlgData.dropAlgorithm);
        ret = BCMRET_INTERNAL_ERROR;
    }

    palTmTrace("endPt(type=%d, idx=%d), \n"
      "  pqInfoP(qid=%d, maxQueueSize=%d, \n"
      "  pqCfg(allocQueueSize=%d, YMin=%d, YMin=%d, GMin=%d, GMax=%d), ret=%u\n",
      endPtInfoP->endPtType, endPtInfoP->phyPort.phyId,
      pqInfoP->qid, pqInfoP->maxQueueSize,
      pqInfoP->pqCfg.allocQueueSize,
      pktDropQThrP->pktDQThrYMin, pktDropQThrP->pktDQThrYMax,
      pktDropQThrP->pktDQThrGMin, pktDropQThrP->pktDQThrGMax, ret);

    return ret;
}

/*****************************************************************************
*  FUNCTION:  owpal_tm_setMultiQueueDropQThr
*  PURPOSE:   Configure queue drop precedence thresholds for multi queues
*             in a single operation using TMCtl APIs.
*  PARAMETERS:
*      endPtInfoP - pointer to the TM endpoint.
*      multiPqInfoP - pointer to the multi-queue configuration.
*  RETURNS:
*      BcmRet.
*  NOTES:
*      This function handles multi queue drop threshold configurations
*      by calling individual TMCtl APIs for each queue.
*****************************************************************************/
BcmRet owpal_tm_setMultiQueueDropQThr(OwPalTmEndPtInfo *endPtInfoP,
  OwPalTmMultiPQInfo *multiPqInfoP)
{
    UINT8 i;
    UINT8 successCount = 0;
    BcmRet ret = BCMRET_SUCCESS;

    retOnCondLogErrMsgRc(((endPtInfoP == NULL) || (multiPqInfoP == NULL)),
      "Invalid input", BCMRET_INVALID_ARGUMENTS);

    if ((multiPqInfoP->numQueues == 0) ||
      (multiPqInfoP->numQueues > OWPAL_MAX_QUEUES_PER_CONFIG))
    {
        omciLog_error("Invalid numQueues=%u, max allowed=%u",
          multiPqInfoP->numQueues, OWPAL_MAX_QUEUES_PER_CONFIG);
        return BCMRET_INVALID_ARGUMENTS;
    }

    if (owpal_tm_applyTmCfg(endPtInfoP) != TRUE)
    {
        omciLog_debug("Skip TM configuration");
        return BCMRET_SUCCESS;
    }

    /* Configure queue drop thresholds individually using TMCtl APIs. */
    for (i = 0; i < multiPqInfoP->numQueues; i++)
    {
        ret = owpal_tm_setQueueDropQThr(endPtInfoP, &multiPqInfoP->pqInfo[i]);
        if (ret == BCMRET_SUCCESS)
        {
            successCount++;
        }
        else
        {
            omciLog_error("Multi-queue setQueueDropQThr failed for "
              "queue %d, qid=%d, ret=%d",
              i, multiPqInfoP->pqInfo[i].qid, ret);
            /* Continue with other queues. */
        }
    }

    multiPqInfoP->successCount = successCount;

    /* Return success if at least one queue was configured successfully. */
    return (successCount > 0) ? BCMRET_SUCCESS : ret;
}

/*****************************************************************************
*  FUNCTION:  owpal_tm_setPortShaping
*  PURPOSE:   Configure US/DS rate limit on a port.
*  PARAMETERS:
*      endPtInfoP - pointer to the TM endpoint.
*      dir - upstream or downstream.
*      tdCfgP - pointer to rate limit configuration.
*  RETURNS:
*      BcmRet.
*  NOTES:
*      None.
*****************************************************************************/
BcmRet owpal_tm_setPortShaping(OwPalTmEndPtInfo *endPtInfoP,
  OmciFLowDirection dir, OwPalTdCfg *tdCfgP)
{
    tmctl_devType_e dev;
    tmctl_if_t tmIf = {0};
    OmciIfName ifName = OMCI_IFNAME_INITIALIZER;
    tmctl_shaper_t tmShaper = {0};
    BcmRet ret = BCMRET_SUCCESS;

    retOnCondLogErrMsgRc(((endPtInfoP == NULL) || (tdCfgP == NULL)),
      "Invalid input", BCMRET_INVALID_ARGUMENTS);

    if (owpal_tm_applyTmCfg(endPtInfoP) != TRUE)
    {
        omciLog_debug("Skip TM configuration");
        return BCMRET_SUCCESS;
    }

    /* PAL to TMCtl parameter conversion. */
    setTmDevIfParams(endPtInfoP, &ifName, &dev, &tmIf);

    convertRateLimitParams(tdCfgP, &tmShaper);

    if (dir == OMCI_FLOW_UPSTREAM)
    {
        if (tmctl_setPortRxRate(dev, &tmIf, &tmShaper) != TMCTL_SUCCESS)
        {
            omciLog_error("tmctl_setPortRxRate() failed for "
              "endPt(type=%d, idx=%d)",
              endPtInfoP->endPtType, endPtInfoP->phyPort.phyId);
            ret = BCMRET_INTERNAL_ERROR;
        }
    }
    else if (dir == OMCI_FLOW_DOWNSTREAM)
    {
        if (tmctl_setPortShaper(dev, &tmIf, &tmShaper) != TMCTL_SUCCESS)
        {
            omciLog_error("tmctl_setPortShaper() failed for "
              "endPt(type=%d, idx=%d)",
              endPtInfoP->endPtType, endPtInfoP->phyPort.phyId);
            ret = BCMRET_INTERNAL_ERROR;
        }
    }

    palTmTrace("endPt(type=%d, idx=%d), dir=%d, \n"
      "  tdCfg(cir=%u, pir=%u, cbs=%u, pbs=%u, reset=%u), ret=%u\n",
      endPtInfoP->endPtType, endPtInfoP->phyPort.phyId, dir,
      tdCfgP->cir, tdCfgP->pir, tdCfgP->cbs,
      tdCfgP->pbs, tdCfgP->reset, ret);

    return ret;
}

/*****************************************************************************
*  FUNCTION:  owpal_tm_initModule
*  PURPOSE:   PAL TM module initialization.
*  PARAMETERS:
*      None.
*  RETURNS:
*      None.
*  NOTES:
*      None.
*****************************************************************************/
void owpal_tm_initModule(void)
{
    palTmTrace("\n");
}

/*****************************************************************************
*  FUNCTION:  owpal_tm_reset
*  PURPOSE:   Additional actions when OMCI is restored to default.
*  PARAMETERS:
*      None.
*  RETURNS:
*      None.
*  NOTES:
*      In most cases, the underlying configurations are removed/restored
*      by the OMCI CRUD handlers. Only handle exceptions here.
*****************************************************************************/
void owpal_tm_reset(void)
{
    palTmTrace("\n");
}

/*****************************************************************************
*  FUNCTION:  owpal_tm_exit
*  PURPOSE:   Additional actions when the OMCI process exits.
*  PARAMETERS:
*      None.
*  RETURNS:
*      None.
*  NOTES:
*      In most cases, the underlying configurations are removed/restored
*      by the OMCI CRUD handlers. Only handle exceptions here.
*****************************************************************************/
void owpal_tm_exit(void)
{
    palTmTrace("\n");
}

/*****************************************************************************
*  FUNCTION:  owpal_tm_getQueueMap
*  PURPOSE:   Get qid-priority mapping scheme.
*  PARAMETERS:
*      None.
*  RETURNS:
*      UINT32.
*  NOTES:
*      None.
*****************************************************************************/
UINT32 owpal_tm_getQueueMap(void)
{
    return palGetQueueIdMap();
}

/*****************************************************************************
*  FUNCTION:  owpal_tm_setQueueDropPrecedence
*  PURPOSE:   Configure queue drop precedence.
*  PARAMETERS:
*      endPtInfoP - pointer to the TM endpoint.
*      qid - queue id.
*      dpcmKey - drop precedence color marking key.
*  RETURNS:
*      BcmRet.
*  NOTES:
*      None.
*****************************************************************************/
BcmRet owpal_tm_setQueueDropPrecedence(OwPalTmEndPtInfo *endPtInfoP,
  UINT16 qid __attribute__((unused)), UINT8 dpcmKey)
{
    retOnCondLogErrMsgRc((endPtInfoP == NULL), "endPtInfoP is NULL",
      BCMRET_INVALID_ARGUMENTS);

    if (owpal_tm_applyTmCfg(endPtInfoP) != TRUE)
    {
        omciLog_debug("Skip TM configuration");
        return BCMRET_SUCCESS;
    }

    if (dpcmKey == OMCI_COLOUR_MARK_DSCPAF)
    {
        omciLog_error("dpcmKey value %u not supported", dpcmKey);
        return BCMRET_METHOD_NOT_SUPPORTED;
    }

    owpal_rule_setDropPrecedence(endPtInfoP, (int)qid, dpcmKey);

    palTmTrace("endPt(type=%d, idx=%d), qid=%d, dpcmKey=%u\n",
      endPtInfoP->endPtType, endPtInfoP->phyPort.phyId, qid, dpcmKey);

    return BCMRET_SUCCESS;
}

/*****************************************************************************
*  FUNCTION:  owpal_tm_setMcastQueue
*  PURPOSE:   Special handling for the multicast GEM port.
*  PARAMETERS:
*      portId - Multicast GEM port id value.
*      dsPQId - downstream queue id. Set to -1 to restore default.
*  RETURNS:
*      BcmRet.
*  NOTES:
*      There are two types of multicast acceleration mechanisms:
*      - Learning mode: the hardware iptv entry creation is triggered by
*         the downstream multicast packet traversing through the slow path,
*         the egress queue information is obtained from the SKB mark.
*       - Static mode: the hardware iptv entry creation is triggered by
*         the upstream IGMP packet, the egress queue needs to be configured
*         separately. This API is useful for the static mode.
*****************************************************************************/
BcmRet owpal_tm_setMcastQueue(UINT32 portId __attribute__((unused)),
  SINT16 dsPQId)
{
    if (applyTmCfg() != TRUE)
    {
        omciLog_debug("Skip TM configuration");
        return BCMRET_SUCCESS;
    }

    /* Fallback any unassigned or out-of-range queue to default queue (-1). */
    if ((dsPQId < 0) || (dsPQId >= OMCI_ETH_DS_PQ_MAX))
    {
        if (dsPQId != -1)
        {
            omciLog_debug("dsPQId=%d out of range [0..%d), "
              "fallback to default queue -1",
              dsPQId, OMCI_ETH_DS_PQ_MAX);
        }
        dsPQId = -1;
    }

#if defined(DMP_X_BROADCOM_COM_MCAST_1)
    if (bcm_mcast_api_set_priority_queue(-1, dsPQId) < 0)
    {
        omciLog_error("Invalid queue %d", dsPQId);
    }
#endif

    palTmTrace("portId=%d, dsPQId=%d\n", portId, dsPQId);

    return BCMRET_SUCCESS;
}

/*****************************************************************************
*  FUNCTION:  owpal_tm_queueConfigPre
*  PURPOSE:   To do actions target to avoid hardware flow
*             pointing to an queue which is under config.
*  PARAMETERS:
*      endPtInfoP - pointer to the TM endpoint.
*  RETURNS:
*      BcmRet.
*  NOTES:
*      Only ethernet device is covered.
*****************************************************************************/
BcmRet owpal_tm_queueConfigPre(OwPalTmEndPtInfo *endPtInfoP)
{
    OmciIfName ifName = OMCI_IFNAME_INITIALIZER;
    BcmRet ret = BCMRET_SUCCESS;

    if (owpal_tm_applyTmCfg(endPtInfoP) != TRUE)
    {
        omciLog_debug("Skip TM configuration");
        return BCMRET_SUCCESS;
    }

    /* Get device interface name. */
    ret = getTmDevIfName(endPtInfoP, &ifName);
    if (ret != BCMRET_SUCCESS)
    {
        omciLog_error("Failed to get device interface name, ret=%d", ret);
        return ret;
    }

    /*
     * 1. Make sure no new flow is learned.
     *
     * T-CONT: No per-T-CONT mechanism exists (only one gpondef for
     *         all T-CONTs). Disable flow learning globally via
     *         fcCtlDisable() (more efficient) rather than applying
     *         per-interface SKIPLOG rules which would still affect
     *         all T-CONTs.
     * Other:  Each endpoint has dedicated interface, disable flow
     *         learning on specific interface only.
     */
    if (endPtInfoP->endPtType == OWPAL_TM_ENDPT_TYPE_TCONT)
    {
#if defined(SUPPORT_FCCTL)
        fcCtlDisable();
#endif /* SUPPORT_FCCTL */
    }
    else
    {
        disableNewFlowLearningOnIf(ifName.name);
    }

    /* 2. Flush existing flows (per T-CONT for GPON, per UNI for Ethernet). */
    ret = owpal_l2data_flushFlows(&endPtInfoP->phyPort, ifName.name);
    if (ret != BCMRET_SUCCESS)
    {
        omciLog_error("Failed to flush flows, ret=%d", ret);
    }

    palTmTrace("endPt(type=%d, idx=%d), ret=%u\n",
      endPtInfoP->endPtType, endPtInfoP->phyPort.phyId, ret);

    return ret;
}

/*****************************************************************************
*  FUNCTION:  owpal_tm_queueConfigPost
*  PURPOSE:   To undo the actions done in function owpal_tm_queueConfigPre.
*  PARAMETERS:
*      endPtInfoP - pointer to the TM endpoint.
*  RETURNS:
*      BcmRet.
*  NOTES:
*      Only ethernet device is covered.
*****************************************************************************/
BcmRet owpal_tm_queueConfigPost(OwPalTmEndPtInfo *endPtInfoP)
{
    OmciIfName ifName = OMCI_IFNAME_INITIALIZER;
    BcmRet ret = BCMRET_SUCCESS;

    if (owpal_tm_applyTmCfg(endPtInfoP) != TRUE)
    {
        omciLog_debug("Skip TM configuration");
        return BCMRET_SUCCESS;
    }

    /* Get device interface name. */
    ret = getTmDevIfName(endPtInfoP, &ifName);
    if (ret != BCMRET_SUCCESS)
    {
        omciLog_error("Failed to get device interface name, ret=%d", ret);
        return ret;
    }

    /* Re-enable new flow learning. */
    if (endPtInfoP->endPtType == OWPAL_TM_ENDPT_TYPE_TCONT)
    {
#if defined(SUPPORT_FCCTL)
        fcCtlEnable();
#endif /* SUPPORT_FCCTL */
    }
    else
    {
        enableNewFlowLearningOnIf(ifName.name);
    }

    palTmTrace("endPt(type=%d, idx=%d), ret=%u\n",
      endPtInfoP->endPtType, endPtInfoP->phyPort.phyId, ret);

    return BCMRET_SUCCESS;
}

/*****************************************************************************
*  FUNCTION:  owpal_tm_getQueueDefaultSize
*  PURPOSE:   Get default/maximum queue size based on link type.
*  PARAMETERS:
*      linkType - link type.
*  RETURNS:
*      Default/maximum queue size, scaled by OMCI_QUEUE_SCALE_FACTOR.
*  NOTES:
*      Unlike other PAL TM APIs, this function is not under _owpal_getTm().
*****************************************************************************/
UINT32 owpal_tm_getQueueDefaultSize(OmciCircuitPackType linkType)
{
    UINT32 linkSpeed = SPEED_1000;
    UINT32 queueSize = 0;

    switch (linkType)
    {
        case OMCI_CPTYPE_10_100_BT:
        {
            linkSpeed = SPEED_100;
            break;
        }
        case OMCI_CPTYPE_10_100_1000_BT:
        case OMCI_CPTYPE_VEIP:
        case OMCI_CPTYPE_GPON_2488_1244:
        {
            linkSpeed = SPEED_1000;
            break;
        }
        case OMCI_CPTYPE_TWDMPON_10G2:
        case OMCI_CPTYPE_TWDMPON_2G2:
        case OMCI_CPTYPE_XGPON_10G2488:
        case OMCI_CPTYPE_2P5G_ETH:
        {
            linkSpeed = SPEED_2500;
            break;
        }
        case OMCI_CPTYPE_5G_ETH:
        {
            linkSpeed = SPEED_5000;
            break;
        }
        case OMCI_CPTYPE_10G_ETH:
        case OMCI_CPTYPE_XGPON_10G10:
        case OMCI_CPTYPE_TWDMPON_10G10:
        {
            linkSpeed = SPEED_10000;
            break;
        }
        case OMCI_CPTYPE_HSP50G50:
        case OMCI_CPTYPE_HSP50G25:
        case OMCI_CPTYPE_MSA25G25:
        {
            /*
             * For HSP and 25GS-PON, use the same queue size as SPEED_10000,
             * until the TMCtl queue sizes for HSP and 25GS-PON are updated,
             * HSP_TODO.
             */
            linkSpeed = SPEED_10000;
            break;
        }
        case OMCI_CPTYPE_UNKNOWN:
        default:
        {
            omciLog_error("Unknown linkType=%u", linkType);
            break;
        }
    }

    queueSize = isCircuitPackTypeGpon(linkType) ?
      tmctl_getPriorityQueueSize(TMCTL_DEV_GPON, linkSpeed, 0) :
      tmctl_getPriorityQueueSize(TMCTL_DEV_ETH, linkSpeed, 0);

    return queueSize;
}

/*****************************************************************************
*  FUNCTION:  owpal_tm_applyTmCfg
*  PURPOSE:   Verify whether the OMCI config should be applied to the device.
*  PARAMETERS:
*      endPtInfoP - pointer to OMCI PAL TM endpoint.
*  RETURNS:
*      TRUE to apply, FALSE otherwise.
*  NOTES:
*      None.
*****************************************************************************/
UBOOL8 owpal_tm_applyTmCfg(OwPalTmEndPtInfo *endPtInfoP)
{
    if (palGetQueueOwner() == TMCTL_OWNER_FE)
    {
        omciLog_debug("Skip TM configuration (FE mode)");
        return FALSE;
    }

    /*
     * In the ONU/RG (HGU) mode, determine whether to skip processing
     * an Ethernet UNI port based on its management domain.
     *
     * 1) - Port type: ONT (corresponding phyType OMCI_PHY_ETHERNET).
     *    - OMCI domain.
     *    - Always apply.
     *
     * 2) - Port type: RG or RG_ONT (corresponding phyType OMCI_PHY_VEIP).
     *    - CWMP/USP domain.
     *    - Eligible to skip.
     */
    if ((endPtInfoP->endPtType == OWPAL_TM_ENDPT_TYPE_UNI) &&
      (endPtInfoP->phyPort.phyType == OMCI_PHY_VEIP) &&
      (skipTmCfgOnUni() == TRUE))
    {
        omciLog_debug("Skip TM configuration on uniPort(type=%d, idx=%u)",
          endPtInfoP->phyPort.phyType, endPtInfoP->phyPort.phyId);
        return FALSE;
    }

    return TRUE;
}

/*****************************************************************************
*  FUNCTION:  _owpal_updateTm
*  PURPOSE:   OMCI PAL update operations.
*  PARAMETERS:
*      updateType - update type.
*      rcIdP - pointer to resource id.
*      paramsP - pointer to update parameters.
*  RETURNS:
*      BcmRet.
*  NOTES:
*      None.
*****************************************************************************/
BcmRet _owpal_updateTm(eOwPalUpdateTmType updateType,
  OwPalResourceId *rcIdP,
  OwPalUpdateTmParams *paramsP)
{
    BcmRet ret = BCMRET_SUCCESS;
    OMCIPAL_PERF_START();

    retOnInvalidArg(rcIdP);

    switch (updateType)
    {
        case OWPAL_UPDTTM_ENDPTINIT:
        {
            retOnInvalidArg(paramsP);
            ret = owpal_tm_initTmEndPt(&(rcIdP->endPt), &(paramsP->endPt));
            break;
        }
        case OWPAL_UPDTTM_ENDPTUNINIT:
        {
            ret = owpal_tm_unInitTmEndPt(&(rcIdP->endPt));
            break;
        }
        case OWPAL_UPDTTM_QUEUESET:
        {
            retOnInvalidArg(paramsP);

            if (paramsP->multiPqInfo.numQueues > 1)
            {
                /* Multi-queue operation. */
                ret = owpal_tm_setMultiQueues(&(rcIdP->endPt),
                  &(paramsP->multiPqInfo));
            }
            else if (paramsP->multiPqInfo.numQueues == 1)
            {
                /* Single queue operation. */
                ret = owpal_tm_setQueue(&(rcIdP->endPt),
                  &(paramsP->multiPqInfo.pqInfo[0]));
                if (ret == BCMRET_SUCCESS)
                {
                    paramsP->multiPqInfo.successCount = 1;
                }
            }
            else
            {
                omciLog_error("Invalid numQueues=%u",
                  paramsP->multiPqInfo.numQueues);
                ret = BCMRET_INVALID_ARGUMENTS;
            }
            break;
        }
        case OWPAL_UPDTTM_QUEUEDEL:
        {
            retOnInvalidArg(paramsP);
            ret = owpal_tm_delQueue(&(rcIdP->endPt), paramsP->qid);
            break;
        }
        case OWPAL_UPDTTM_QUEUEDP:
        {
            retOnInvalidArg(paramsP);

            if (paramsP->multiPqInfo.numQueues == 1)
            {
                ret = owpal_tm_setQueueDropPrecedence(&(rcIdP->endPt),
                  paramsP->multiPqInfo.pqInfo[0].qid,
                  paramsP->multiPqInfo.pqInfo[0].pqCfg.dpcmKey);
                if (ret == BCMRET_SUCCESS)
                {
                    paramsP->multiPqInfo.successCount = 1;
                }
            }
            else
            {
                omciLog_error("QUEUEDP only supports single queue, "
                  "numQueues=%u", paramsP->multiPqInfo.numQueues);
                ret = BCMRET_INVALID_ARGUMENTS;
            }
            break;
        }
        case OWPAL_UPDTTM_QUEUEDROPTHR:
        {
            retOnInvalidArg(paramsP);

            if (paramsP->multiPqInfo.numQueues > 1)
            {
                /* Multi-queue operation. */
                ret = owpal_tm_setMultiQueueDropQThr(&(rcIdP->endPt),
                  &(paramsP->multiPqInfo));
            }
            else if (paramsP->multiPqInfo.numQueues == 1)
            {
                /* Single queue operation. */
                ret = owpal_tm_setQueueDropQThr(&(rcIdP->endPt),
                  &(paramsP->multiPqInfo.pqInfo[0]));
                if (ret == BCMRET_SUCCESS)
                {
                    paramsP->multiPqInfo.successCount = 1;
                }
            }
            else
            {
                omciLog_error("Invalid numQueues=%u",
                  paramsP->multiPqInfo.numQueues);
                ret = BCMRET_INVALID_ARGUMENTS;
            }
            break;
        }
        case OWPAL_UPDTTM_MCASTQUEUE:
        {
            retOnInvalidArg(paramsP);
            ret = owpal_tm_setMcastQueue(rcIdP->ani.rcId, paramsP->qid);
            break;
        }
        case OWPAL_UPDTTM_PORTSHAPING:
        {
            retOnInvalidArg(paramsP);
            ret = owpal_tm_setPortShaping(&(rcIdP->endPt),
              paramsP->shaping.dir, &(paramsP->shaping.tdCfg));
            break;
        }
        case OWPAL_UPDTTM_QUEUECHANGEPRE:
        {
            /*
             * [MIB_RESET_PERF] In OMCI MIB reset case, flow deletion
             * is also triggered by other functions. Skip here for
             * better performance.
             */
            if (isPalOmciMibResetInProgress() != TRUE)
            {
                ret = owpal_tm_queueConfigPre(&(rcIdP->endPt));
            }
            break;
        }
        case OWPAL_UPDTTM_QUEUECHANGEPOST:
        {
            /*
             * [MIB_RESET_PERF] In OMCI MIB reset case, flow deletion
             * is also triggered by other functions. Skip here for
             * better performance.
             */
            if (isPalOmciMibResetInProgress() != TRUE)
            {
                ret = owpal_tm_queueConfigPost(&(rcIdP->endPt));
            }
            break;
        }
        default:
        {
            omciLog_error("Unknown updateType=%d", updateType);
            ret = BCMRET_INVALID_ARGUMENTS;
            break;
        }
    }

    OMCIPAL_PERF_END(OMCIPAL_MOD_TM);
    return ret;
}

/*****************************************************************************
*  FUNCTION:  _owpal_getTm
*  PURPOSE:   OMCI PAL get operations.
*  PARAMETERS:
*      getType - get type.
*      rcIdP - pointer to resource id.
*      paramsP - pointer to get parameters.
*  RETURNS:
*      BcmRet.
*  NOTES:
*      None.
*****************************************************************************/
BcmRet _owpal_getTm(eOwPalGetTmType getType,
  OwPalResourceId *rcIdP __attribute__((unused)),
  OwPalGetTmParams *paramsP)
{
    BcmRet ret = BCMRET_SUCCESS;
    OMCIPAL_PERF_START();

    retOnInvalidArg(paramsP);

    switch (getType)
    {
        case OWPAL_GETTM_QUEUE:
        {
            retOnInvalidArg(rcIdP);
            paramsP->pQStatus.isQCreated = owpal_tm_isQueueCreated(
              &(rcIdP->endPt), paramsP->pQStatus.qid);
            break;
        }
        case OWPAL_GETTM_QUEUEMAP:
        {
            paramsP->qidPrioMapScheme = owpal_tm_getQueueMap();
            break;
        }
        default:
        {
            omciLog_error("Unknown getType=%d", getType);
            ret = BCMRET_INVALID_ARGUMENTS;
            break;
        }
    }

    OMCIPAL_PERF_END(OMCIPAL_MOD_TM);
    return ret;
}
