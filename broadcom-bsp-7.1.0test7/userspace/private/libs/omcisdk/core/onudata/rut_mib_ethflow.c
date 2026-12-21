/***********************************************************************
 *
 *  Copyright (c) 2021 Broadcom
 *  All Rights Reserved
 *
<:label-BRCM:2021:proprietary:omcid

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
*      OMCI utility for the EthFlow. It is based on the path flow
*      implementation in rut_mib_flow.c.
*      The G.988 OMCI data model is very flexible on the Ethernet flow
*      definition. The following examples are valid in G.988:
*      - Explicitly define all fields (ingress VID, pbit, number of VLAN tags,
*        etc.) in the classification and the VLAN action rules for a flow.
*      - Only define some fields (for example only VID) in the classification
*        and the VLAN action rules for a flow.
*      - Define no field in the classification and the VLAN action rules for
*        a flow. The data model can be as simple as a bridge with one ANI
*        port and one UNI port.
*
*      In some cases, a user (or Gateway application) may want to find out
*      whether an Ethernet flow (defined by ingress VID, pbit, etherType,
*      number of VLAN tags, etc.) can pass through the OMCI domain, without
*      looking into the OMCI MIB details. And if the flow can pass, how the
*      egress frame will look like. The EthFlow implementation is for this
*      purpose. After the ONU is OMCI provisioned, user may define a flow at
*      a UNI port using the EthFlow object, and the OMCI stack will return
*      one or more flows at the ANI port (GEM) as output.
*
*      The EthFlow implementation is also used for debugging purposes and
*      the OMCI Insight service.
*
*****************************************************************************/


/* ---- Include Files ----------------------------------------------------- */

#include "owsvc_api.h"
#include "me_handlers.h"


/* ---- Private Constants and Types --------------------------------------- */


/* ---- Macro API definitions --------------------------------------------- */

#define copyVlanTagParamfromSrcFlow(_dstFlowP, _srcFlowP, _idx, _param) \
{ \
    if (((_dstFlowP)->nbrOfTags > (_idx)) && \
      ((_srcFlowP)->nbrOfTags == (_dstFlowP)->nbrOfTags)) \
    { \
        if ((OMCI_IS_DONT_CARE((_dstFlowP)->vlanTags[(_idx)]._param)) && \
          (!OMCI_IS_DONT_CARE((_srcFlowP)->vlanTags[(_idx)]._param))) \
        { \
            (_dstFlowP)->vlanTags[(_idx)]._param = \
              (_srcFlowP)->vlanTags[(_idx)]._param; \
        } \
    } \
}


/* ---- Private Function Prototypes --------------------------------------- */

static UBOOL8 ethFlowLookupFunc(OmciDmGemUniPairInfo *infoP, void *ctxP);
static UBOOL8 uniCmpFunc(OmciDmGemUniPairInfo *infoP, void *ctxP);
static void printEthFlow(OmciEthFlow *ethflowP);


/* ---- Private Variables ------------------------------------------------- */


/* ---- Functions --------------------------------------------------------- */

/*****************************************************************************
*  FUNCTION:  setEthFlowData
*  PURPOSE:   Set the dst ethFlow data based on pathFlow and src ethFlow.
*  PARAMETERS:
*      pathFlowP - pointer to the OMCI path flow.
*      srcFlowP - pointer to the ethFlow.
*      dstFlowP - pointer to the ethFlow.
*  RETURNS:
*      None.
*  NOTES:
*      Given a path flow (the rule, see OmciPathFlow_t in omciflow_defs.h)
*      and the ethFlow on the side the caller already knows, build the
*      ethFlow for the other side by copying pathFlowP->filter.vlan values
*      directly -- this only produces the correct result because filter.vlan
*      for a given direction always describes the side the caller does NOT
*      already know (see the OmciPathFlow_t comment). Called after
*      rutMib_isPathFlowMatched() ("match") has confirmed the srcFlowP side
*      actually matches this path flow.
*****************************************************************************/
void setEthFlowData(OmciPathFlow_t *pathFlowP, OmciEthFlow *srcFlowP,
  OmciEthFlow *dstFlowP)
{
    /* Initialize the dstFlow. */
    initEthFlowData(*dstFlowP);

    dstFlowP->dir = (srcFlowP->dir == OMCI_ETHFLOW_INGRESS) ?
      OMCI_ETHFLOW_EGRESS : OMCI_ETHFLOW_INGRESS;

    dstFlowP->nbrOfTags = pathFlowP->filter.vlan.nbrOfTags;

    if (OMCI_IS_DONT_CARE(dstFlowP->nbrOfTags))
    {
        /* Use nbrOfTags from the uniFlow. */
        dstFlowP->nbrOfTags = srcFlowP->nbrOfTags;
    }
    else if (dstFlowP->nbrOfTags == 1)
    {
        /* Single tagged frame has inner only. */
        dstFlowP->vlanTags[0].pbits = pathFlowP->filter.vlan.inner.pbits;
        dstFlowP->vlanTags[0].dei = pathFlowP->filter.vlan.inner.dei;
        dstFlowP->vlanTags[0].vlanId = pathFlowP->filter.vlan.inner.vid;
    }
    else if (dstFlowP->nbrOfTags >= 2)
    {
        dstFlowP->vlanTags[0].pbits = pathFlowP->filter.vlan.outer.pbits;
        dstFlowP->vlanTags[0].dei = pathFlowP->filter.vlan.outer.dei;
        dstFlowP->vlanTags[0].vlanId = pathFlowP->filter.vlan.outer.vid;
        dstFlowP->vlanTags[1].pbits = pathFlowP->filter.vlan.inner.pbits;
        dstFlowP->vlanTags[1].dei = pathFlowP->filter.vlan.inner.dei;
        dstFlowP->vlanTags[1].vlanId = pathFlowP->filter.vlan.inner.vid;
    }
    else
    {
        /* Not a real error. */
        omciLog_debug("dstFlow.nbrOfTags %d", dstFlowP->nbrOfTags);
    }

    /*
     * If dstFlowP->vlanTags is still empty, check whether uniFlow.vlanTags
     * can be applied.
     */
    copyVlanTagParamfromSrcFlow(dstFlowP, srcFlowP, 0, vlanId);
    copyVlanTagParamfromSrcFlow(dstFlowP, srcFlowP, 0, pbits);
    copyVlanTagParamfromSrcFlow(dstFlowP, srcFlowP, 0, dei);
    copyVlanTagParamfromSrcFlow(dstFlowP, srcFlowP, 1, vlanId);
    copyVlanTagParamfromSrcFlow(dstFlowP, srcFlowP, 1, pbits);
    copyVlanTagParamfromSrcFlow(dstFlowP, srcFlowP, 1, dei);

    /* The G.988 data model never modifies packet etherType or DSCP. */
    dstFlowP->etherType = srcFlowP->etherType;
    dstFlowP->dscp = srcFlowP->dscp;
}

/*****************************************************************************
*  FUNCTION:  rutMib_isPathFlowMatched
*  PURPOSE:   Check if an ethFlow matches with an OMCI path flow.
*  PARAMETERS:
*      serviceType - ucast/mcast/bcast.
*      dir - direction.
*      pathFlowP - pointer to the OMCI path flow.
*      srcFlowP - pointer to the ethFlow.
*  RETURNS:
*      UBOOL8.
*  NOTES:
*      This is the "match" step: pathFlowP is a rule derived from OMCI
*      configuration (see OmciPathFlow_t definition); srcFlowP is a
*      concrete frame description on the same side that pathFlowP's filter
*      describes (see the OmciPathFlow_t comment for which side that is,
*      per direction). Only srcFlowP->nbrOfTags == 1 is checked against
*      filter VID/pbits below -- see the comment at that check for why the
*      nbrOfTags == 2 case is a known, currently-inconsequential gap.
*****************************************************************************/
UBOOL8 rutMib_isPathFlowMatched(OmciGponWanServiceType serviceType,
  OmciFLowDirection dir, OmciPathFlow_t *pathFlowP, OmciEthFlow *srcFlowP)
{
    UBOOL8 isMatched = FALSE;

    /* Not a match if US flow but the service is uni-directional. */
    if ((dir == OMCI_FLOW_UPSTREAM) && (serviceType != OMCI_SERVICE_UNICAST))
    {
        goto out1;
    }

    /* Match nbrOfTags. */
    {
        UINT8 inputTagNum, pathTagNum;

        inputTagNum = srcFlowP->nbrOfTags;
        pathTagNum = pathFlowP->filter.vlan.nbrOfTags;
        if (!(OMCI_IS_DONT_CARE(inputTagNum)) &&
          !(OMCI_IS_DONT_CARE(pathTagNum)) &&
          (inputTagNum != pathTagNum))
        {
            /* Not matched. */
            goto out1;
        }
    }

    /*
     * Match vid and pbit for a single-tagged ethFlow. A double-tagged
     * (nbrOfTags == 2) ethFlow deliberately skips this per-tag VID/pbit
     * check below and is accepted on tag-count + etherType alone.
     * If osapi_getOmciL2EthFlows() (or any future caller) starts accepting
     * real double-tagged (QinQ) queries, update this function with
     * proper per-tag comparison.
     */
    if (srcFlowP->nbrOfTags == 1)
    {
        UINT16 inputVid, pathVid;
        UINT8 inputPbit, pathPbit;

        inputVid = srcFlowP->vlanTags[0].vlanId;
        pathVid = pathFlowP->filter.vlan.inner.vid;
        if (!(OMCI_IS_DONT_CARE(pathVid)) &&
          !(OMCI_IS_DONT_CARE(inputVid)) &&
          (inputVid != pathVid))
        {
            /* Not matched. */
            goto out1;
        }

        inputPbit = srcFlowP->vlanTags[0].pbits;
        pathPbit = pathFlowP->filter.vlan.inner.pbits;
        if (!(OMCI_IS_DONT_CARE(inputPbit)) &&
          !(OMCI_IS_DONT_CARE(pathPbit)) &&
          (inputPbit != pathPbit))
        {
            /* Not matched. */
            goto out1;
        }
    }

    /* Match etherType. */
    {
        UINT16 inputEtherType, pathEtherType;

        inputEtherType = srcFlowP->etherType;
        pathEtherType = pathFlowP->filter.ethType.val;
        if (!(OMCI_IS_DONT_CARE(pathEtherType)) &&
          !(OMCI_IS_DONT_CARE(inputEtherType)) &&
          (inputEtherType != pathEtherType))
        {
            /* Not matched. */
            goto out1;
        }
    }

    isMatched = TRUE;

out1:
    omciLog_debug("isMatched=%d", isMatched);

    return isMatched;
}

/*****************************************************************************
*  FUNCTION:  rutMib_updateAniEthFlow
*  PURPOSE:   Update the ani ethFlow with the input linkParams and the
*             downstream OMCI path flow.
*  PARAMETERS:
*      linkParamsP - pointer to the link (GEM) parameter.
*      pathFlowDsP - pointer to the OMCI path flow.
*      ethFlowsP - pointer to the ethFlows.
*  RETURNS:
*      None.
*  NOTES:
*      Only called after rutMib_isPathFlowMatched() has confirmed
*      ethFlowsP->uniFlow (known) matches pathFlowDsP's filter; derives the
*      resulting ANI-side ethFlow via setEthFlowData() and records it
*      (with its GEM port) into ethFlowsP->aniFlows[].
*****************************************************************************/
void rutMib_updateAniEthFlow(GponWanLinkParams *linkParamsP,
  OmciPathFlow_t *pathFlowDsP, OmciEthFlows *ethFlowsP)
{
    OmciEthFlow aniFlow = {0};
    OmciEthFlow *aniFlowP = NULL;
    UINT32 entryId = 0;

    setEthFlowData(pathFlowDsP, &ethFlowsP->uniFlow, &aniFlow);

    for (entryId = 0; entryId < ethFlowsP->matchedAniFlowNum; entryId++)
    {
        aniFlowP = &ethFlowsP->aniFlows[entryId];
        if ((memcmp(aniFlowP, &aniFlow, sizeof(aniFlow)) == 0) &&
          (ethFlowsP->gemPorts[entryId] == linkParamsP->portID))
        {
            /* Same entry (same aniFlow and GEM) already exists. */
            omciLog_debug("Same entry already exists");
            return;
        }
    }

    entryId = ethFlowsP->matchedAniFlowNum;
    if (entryId < OMCI_ETHFLOW_ANI_MAX)
    {
        /* Now construct the aniFlow with the path flow data. */
        ethFlowsP->gemPorts[entryId] = linkParamsP->portID;
        aniFlowP = &ethFlowsP->aniFlows[entryId];
        memcpy(aniFlowP, &aniFlow, sizeof(aniFlow));

        ethFlowsP->matchedAniFlowNum++;
    }
    else
    {
        omciLog_error("ANI flow entry %d overflow, max %d",
          entryId, OMCI_ETHFLOW_ANI_MAX);
        rutMib_dumpEthFlows(ethFlowsP);
    }

    omciLog_debug("out, nbrOfTags=%d, aniFlowNum=%d",
      ethFlowsP->uniFlow.nbrOfTags, ethFlowsP->matchedAniFlowNum);
}

/*****************************************************************************
*  FUNCTION:  rutMib_updateUniEthFlow
*  PURPOSE:   Update the UNI ethFlow with the input upstream OMCI path flow.
*  PARAMETERS:
*      pathFlowUsP - pointer to the OMCI path flow.
*      uniEthFlowP - pointer to the UNI ethFlow.
*  RETURNS:
*      None.
*  NOTES:
*      Only called after rutMib_isPathFlowMatched() has confirmed
*      uniEthFlowP->aniFlow (known) matches pathFlowUsP's filter; derives
*      the resulting UNI-side ethFlow via setEthFlowData() into
*      uniEthFlowP->uniFlow.
*****************************************************************************/
void rutMib_updateUniEthFlow(OmciPathFlow_t *pathFlowUsP,
  OmciUniEthFlow *uniEthFlowP)
{
    OmciEthFlow uniFlow = {0};

    setEthFlowData(pathFlowUsP, &(uniEthFlowP->aniFlow), &uniFlow);

    memcpy(&(uniEthFlowP->uniFlow), &uniFlow, sizeof(uniFlow));

    uniEthFlowP->isFlowMatched = TRUE;

    omciLog_debug("out, nbrOfTags=%d, isFlowMatched=%d",
      uniEthFlowP->uniFlow.nbrOfTags,
      uniEthFlowP->isFlowMatched);
}

/*****************************************************************************
*  FUNCTION:  ethFlowLookupFunc
*  PURPOSE:   The action to parse the OMCI MIB and save the ethFlow info.
*  PARAMETERS:
*      infoP - pointer to the GEM/UNI pair data.
*      ctxP - pointer to the user-provided data.
*  RETURNS:
*      TRUE for keepgoing, FALSE otherwise.
*  NOTES:
*      None.
*****************************************************************************/
static UBOOL8 ethFlowLookupFunc(OmciDmGemUniPairInfo *infoP, void *ctxP)
{
    OmciEthFlows *ethFlowsP = (OmciEthFlows*)ctxP;
    OmciGemServicesInfo_t *serviceInfoP = NULL;
    GemPortNetworkCtpObject *gemCtpObjP = NULL;
    UBOOL8 found = FALSE;
    CmsRet ret = CMSRET_SUCCESS;

    found = rutMib_getObjByOidMeId(MDMOID_GEM_PORT_NETWORK_CTP,
      infoP->gemMeId, (void**)&gemCtpObjP);
    if (found != TRUE)
    {
        omciLog_error("Could not get gemMeId %d", infoP->gemMeId);
        return TRUE;
    }

    serviceInfoP = omciMem_alloc(sizeof(OmciGemServicesInfo_t));
    if (serviceInfoP != NULL)
    {
        ret = rutMib_getL2ServiceInfoFromMEs(gemCtpObjP, infoP->uniOid,
          infoP->uniMeId, infoP->modelType, serviceInfoP, ethFlowsP,
          NULL, FALSE);
        if (ret != CMSRET_SUCCESS)
        {
            omciLog_error("getServiceInfoFromMEs() failed, gemMeId=%u"
              "uni(%u,%u)", infoP->gemMeId, infoP->uniOid, infoP->uniMeId);
        }

        omciMem_freeAndNullPtr(serviceInfoP);
    }
    else
    {
        omciLog_error("omciMem_alloc() failed");
    }

    mibWrapper_checkAndFreeObj(gemCtpObjP);

    return TRUE;
}

/*****************************************************************************
*  FUNCTION:  uniCmpFunc
*  PURPOSE:   Check whether an GEM/UNI pair matches with the given UNI
              oid and ME id.
*  PARAMETERS:
*      infoP - pointer to the GEM/UNI pair data.
*      ctxP - pointer to the user-provided data.
*  RETURNS:
*      TRUE if match, FALSE otherwise.
*  NOTES:
*      None.
*****************************************************************************/
static UBOOL8 uniCmpFunc(OmciDmGemUniPairInfo *infoP, void *ctxP)
{
    OmciEthFlows *ethFlowsP = (OmciEthFlows*)ctxP;
    UBOOL8 found = FALSE;

    found = ((infoP->uniOid == ethFlowsP->uniPort.oid) &&
      (infoP->uniMeId == ethFlowsP->uniPort.meId));

    return found;
}

/*****************************************************************************
*  FUNCTION:  printEthFlow
*  PURPOSE:   Dump ethFlow content.
*  PARAMETERS:
*      ethflowP - pointer to the ethFlow.
*  RETURNS:
*      None.
*  NOTES:
*      None.
*****************************************************************************/
static void printEthFlow(OmciEthFlow *ethflowP)
{
    UINT32 idx;

    omciPrintf("nbrOfTags=%d, dscp=<%2d>/<0x%02X>, etherType=<%d>/<0x%04X>\n",
      (SINT8)ethflowP->nbrOfTags, (SINT8)ethflowP->dscp, ethflowP->dscp,
      ((ethflowP->etherType == (UINT16)OMCI_DONT_CARE) ?
      (SINT16)OMCI_DONT_CARE : ethflowP->etherType), ethflowP->etherType);

    if (!(OMCI_IS_DONT_CARE(ethflowP->nbrOfTags)))
    {
        for (idx = 0; idx < ethflowP->nbrOfTags; idx++)
        {
            omciPrintf("    TAG[%d], vid/pbit/dei=%4d:%2d:%2d\n",
              idx, (SINT16)ethflowP->vlanTags[idx].vlanId,
              (SINT8)ethflowP->vlanTags[idx].pbits,
              (SINT8)ethflowP->vlanTags[idx].dei);
        }
    }
}

/*****************************************************************************
*  FUNCTION:  rutMib_dumpEthFlows
*  PURPOSE:   Dump ethFlows content.
*  PARAMETERS:
*      ethFlowsP - pointer to OmciEthFlows.
*  RETURNS:
*      None.
*  NOTES:
*      None.
*****************************************************************************/
void rutMib_dumpEthFlows(OmciEthFlows *ethFlowsP)
{
    OmciEthFlow *flowP = NULL;
    UINT32 idx = 0;

    flowP = &ethFlowsP->uniFlow;

    omciPrintf("\nuni(%4d, %4d), %7s, ",
      ethFlowsP->uniPort.oid, ethFlowsP->uniPort.meId,
      (flowP->dir == OMCI_ETHFLOW_INGRESS) ?  "ingress" : "egress");
    printEthFlow(flowP);

    for (idx = 0; idx < ethFlowsP->matchedAniFlowNum; idx++)
    {
        flowP = &ethFlowsP->aniFlows[idx];
        omciPrintf("gemPort=%7d, %7s, ", ethFlowsP->gemPorts[idx],
          (flowP->dir == OMCI_ETHFLOW_INGRESS) ? "ingress" : "egress");
        printEthFlow(flowP);
    }
    omciPrintf("\n");
}

/*****************************************************************************
*  FUNCTION:  rutMib_getOmciL2EthFlows
*  PURPOSE:   Print OMCI L2 data service model info.
*  PARAMETERS:
*      ethFlowsP - pointer to the input ethFlows.
*  RETURNS:
*      Number of matched ANI-side GEM ports.
*  NOTES:
*      For accurate result, use specific values instead of OMCI_DONT_CARE in
*      ethFlowsP->uniFlow parameters.
*****************************************************************************/
UINT32 rutMib_getOmciL2EthFlows(OmciEthFlows *ethFlowsP)
{
    omciLog_debug("uniFlow: dir=%d, nbrOfTags=%d, vlanId=%d, pbits=%d, dei=%d",
      ethFlowsP->uniFlow.dir, ethFlowsP->uniFlow.nbrOfTags,
      ethFlowsP->uniFlow.vlanTags[0].vlanId,
      ethFlowsP->uniFlow.vlanTags[0].pbits,
      ethFlowsP->uniFlow.vlanTags[0].dei);

    /* Initialize the ethFlows except uniPort and uniFlow (inputs). */
    ethFlowsP->matchedAniFlowNum = 0;
    memset(ethFlowsP->gemPorts, 0x0, sizeof(ethFlowsP->gemPorts));
    memset(ethFlowsP->aniFlows, 0x0, sizeof(ethFlowsP->aniFlows));

    omciDm_travCompActGemUniLList(ethFlowLookupFunc, uniCmpFunc,
      ethFlowsP);

    return ethFlowsP->matchedAniFlowNum;
}

/*****************************************************************************
*  FUNCTION:  omciDebug_getOmciL2EthFlows
*  PURPOSE:   Debug function to parse Ethernet flows from the OMCI MIB.
*  PARAMETERS:
*      ...
*  RETURNS:
*      None.
*  NOTES:
*      None.
*****************************************************************************/
void omciDebug_getOmciL2EthFlows(UINT16 uniOid, UINT16 uniMeId,
  OmciEthFlowDir dir, UINT16 etherType, UINT16 dscp, UINT8 nbrOfTags,
  UINT8 pbits0, UINT8 dei0, UINT16 vid0, UINT8 pbits1, UINT8 dei1, UINT16 vid1)
{
    OmciEthFlows ethFlows = {0};
    UINT32 idx;
    UINT32 count = 0;

    ethFlows.uniPort.oid = uniOid;
    ethFlows.uniPort.meId = uniMeId;

    ethFlows.uniFlow.dir = dir;
    ethFlows.uniFlow.etherType = etherType;
    ethFlows.uniFlow.dscp = dscp;
    ethFlows.uniFlow.nbrOfTags = nbrOfTags;
    if (nbrOfTags >= 1)
    {
        ethFlows.uniFlow.vlanTags[0].pbits = pbits0;
        ethFlows.uniFlow.vlanTags[0].dei = dei0;
        ethFlows.uniFlow.vlanTags[0].vlanId = vid0;
    }

    if (nbrOfTags == 2)
    {
        ethFlows.uniFlow.vlanTags[1].pbits = pbits1;
        ethFlows.uniFlow.vlanTags[1].dei = dei1;
        ethFlows.uniFlow.vlanTags[1].vlanId = vid1;
    }

    /* Initialize the result. */
    for (idx = 0; idx < OMCI_ETHFLOW_ANI_MAX; idx++)
    {
        ethFlows.gemPorts[idx] = OMCI_DONT_CARE;
        initEthFlowData(ethFlows.aniFlows[idx]);
    }

    count = rutMib_getOmciL2EthFlows(&ethFlows);
    rutMib_dumpEthFlows(&ethFlows);

    omciLog_debug("Matched count=%d", count);
}
