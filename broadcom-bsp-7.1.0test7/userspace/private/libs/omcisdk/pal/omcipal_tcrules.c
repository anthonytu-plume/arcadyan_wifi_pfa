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
*      Mapping the OMCI data model into Linux bridge models, VLAN interfaces,
*      and Linux tc rules.
*      A brief overview of the mapping:
*      - OMCI MAC service bridge, or 802.1p mapper without MAC bridge ->
*        Linux bridge.
*      - ANI-side traffic mapping related MEs (GEM port, VLAN tagging filter,
*        802.1p mapper, priority queue, etc.) -> Linux tc rules on ANI-side
*        interfaces.
*      - UNI-side classification and VLAN action related MEs (EXT VLAN) ->
*        Linux tc rules on UNI-side interfaces.
*      - Linux tc rules are configured based on the OMCI layer 2 forwarding
*        model type (x:M, x:P, x:MP, etc.) and UNI type (ETH UNI, VEIP,
*        IP host, etc.)
*      - OMCISDK uses the following approaches to delete Linux tc rules.
*        The choice varies according to the use cases.
*          tc qdisc  del dev <dev> clsact
*          tc chain  del dev <dev> <ingress/egress> chain <chain_id>
*          tc filter del dev <dev> <ingress/egress> pref <pref>
*
*****************************************************************************/

/* ---- Include Files ----------------------------------------------------- */

#include "owsvc_api.h"
#include "omcipal_api.h"
#include "omcipal_util.h"
#include "omcipal_tcutil.h"
#include "omcipal_tcuni.h"
#include "omcipal_tcrules.h"
#include "omcipal_tcvdsp.h"


/* ---- Private Constants and Types --------------------------------------- */


/* ---- Macro API definitions --------------------------------------------- */

#define setUniVlanStateNew(_uniInfoP, _s) ((_uniInfoP)->isVlanIfUpNew = _s)
#define setUniVlanExistNew(_uniInfoP, _e) ((_uniInfoP)->isVlanIfExistNew = _e)

#define addUsDsFlowsOnSuccess(_ret, _aniPortP, _aniInfoP, _uniPortP, \
  _uniInfoP, _ruleIdxP, _pathFlowUs, _pathFlowDs) \
{ \
    if (_ret == BCMRET_SUCCESS) \
    { \
        if ((_pathFlowUs.flowDenied != TRUE) && \
          (_aniPortP->gemPortType == OMCI_SERVICE_UNICAST)) \
        { \
            addAniRuleWithTags(_aniPortP, OMCI_FLOW_UPSTREAM, _aniInfoP, \
              *_ruleIdxP, &_pathFlowUs, _uniPortP, _uniInfoP, FALSE); \
        } \
 \
        if (_pathFlowDs.flowDenied != TRUE) \
        { \
            owpal_tcrule_addDsAniRuleWithPbitQueue(_aniPortP, _aniInfoP, \
              *_ruleIdxP, &_pathFlowDs, _uniPortP, _uniInfoP, FALSE); \
        } \
        (*_ruleIdxP)++; \
    } \
}

#define addUsDsDefaultAniRules(_aniPortP, _aniInfoP, _ruleIdx, _pathFlowP, \
  _uniPortP, _uniInfoP) \
{ \
    if ((_pathFlowP)->flowDenied != TRUE) \
    { \
        if ((_aniPortP)->gemPortType == OMCI_SERVICE_UNICAST) \
        { \
            addAniRuleWithTags((_aniPortP), OMCI_FLOW_UPSTREAM, (_aniInfoP), \
              (_ruleIdx), (_pathFlowP), (_uniPortP), (_uniInfoP), TRUE); \
        } \
  \
        owpal_tcrule_addDsAniRuleWithPbitQueue((_aniPortP), (_aniInfoP), \
          (_ruleIdx), (_pathFlowP), (_uniPortP), (_uniInfoP), TRUE); \
    } \
}

/* Update the PAL data in aniInfo. */
#define setPalDataInAniInfo(_flowDir, _ruleIdx, _isDefault, _aniInfoP) \
{ \
    if (_flowDir == OMCI_FLOW_DOWNSTREAM) \
    { \
        if (_isDefault != TRUE) \
        { \
            if (getAniUniNumOfDsRulesNew(_aniInfoP) < _ruleIdx) \
            { \
                setAniUniNumOfDsRulesNew(_aniInfoP, _ruleIdx); \
            } \
        } \
        else \
        { \
            if (getAniUniNumOfDefDsRulesNew(_aniInfoP) < _ruleIdx) \
            { \
                setAniUniNumOfDefDsRulesNew(_aniInfoP, _ruleIdx); \
            } \
        } \
    } \
}

#define tcUtl_setDefaultRulesOnVeip() \
{ \
    OmciUniTp_t veipPort = {.phyType = OMCI_PHY_VEIP, .phyId = VEIP_DEV_ID}; \
    tcUtl_setDefaultDsDpRuleOnUni(&veipPort, GPON_WAN_IF_NAME); \
}


/* ---- Private Function Prototypes --------------------------------------- */

static void addAniRuleWithTags(OmciPhyInfo_t *aniPortP,
  OmciFLowDirection flowDir, OmciAniInfo_t *aniInfoP, UINT16 ruleIdx,
  OmciPathFlow_t *pathFlowP, OmciUniTp_t *uniPortP, OmciUniInfo_t *uniInfoP,
  UBOOL8 isDefaultRule);
static UBOOL8 isSetDsPbitFilterNeeded(OmciPathFlow_t *pathFlowP,
  OmciAniInfo_t *aniInfoP, UINT16 *pbitQIdStartP, UINT16 *pbitQIdEndP);
static void addDefaultUsDsFlows(UINT8 fwdOper, OmciPhyInfo_t *aniPortP,
  OmciAniInfo_t *aniInfoP, OmciUniTp_t *uniPortP, OmciUniInfo_t *uniInfoP,
  UINT16 *ruleIdxDefaultP);
static BcmRet createPhyUniTagRules(OmciUniTp_t *uniPortP, OmciUniInfo_t *uniInfoP);
static BcmRet createIpHostTagRules(OmciUniTp_t *uniPortP, OmciUniInfo_t *uniInfoP);
static BcmRet createVeipTagRules(OmciUniTp_t *uniPortP, OmciUniInfo_t *uniInfoP);
static BcmRet createBrgVirtIntf(char *devIfNameP, char *virtIfNameP,
  char *brgNameP);
static void clearTcRulesOnDevs(void);
static void initTcRulesOnDevs(void);


/* ---- Private Variables ------------------------------------------------- */


/* ---- Functions --------------------------------------------------------- */

/*****************************************************************************
*  FUNCTION:  addAniRuleWithTags
*  PURPOSE:   nbrOfTags = 1 in an ANI-side filter from OMCISDK means
*             accepting any tagged frames. The following function adds
*             multiple Linux tc rules for this case.
*  PARAMETERS:
*      aniPortP - pointer to the ANI-side(GEM) port.
*      flowDir - upstream or downstream.
*      aniInfoP - pointer to the ANI-side(GEM) data.
*      ruleIdx - OMCI rule index.
*      pathFlowP - pointer to the path flow.
*      uniPortP - pointer to the UNI port.
*      uniInfoP - pointer to the UNI-side data.
*      isDefaultRule - whether this is a default rule on the ANI side. The
*      value is derived from the "Forward operation" attribute.
*  RETURNS:
*      None.
*  NOTES:
*      None.
*****************************************************************************/
static void addAniRuleWithTags(OmciPhyInfo_t *aniPortP,
  OmciFLowDirection flowDir, OmciAniInfo_t *aniInfoP, UINT16 ruleIdx,
  OmciPathFlow_t *pathFlowP, OmciUniTp_t *uniPortP, OmciUniInfo_t *uniInfoP,
  UBOOL8 isDefaultRule)
{
    UINT8 tagNum;
    OmciPathFlow_t pathFlow = {0};

    if (isPathFlowFilterOnTagged(pathFlowP) == TRUE)
    {
        memcpy(&pathFlow, pathFlowP, sizeof(OmciPathFlow_t));

        for (tagNum = 1; tagNum <= OMCI_VLAN_TAGS_ANI_MAX; tagNum++)
        {
            pathFlow.filter.vlan.nbrOfTags = tagNum;
            tcUtl_addSinglRuleOnAni(aniPortP, flowDir, aniInfoP, ruleIdx,
              &pathFlow, uniPortP, uniInfoP, isDefaultRule);
        }
    }
    else
    {
        tcUtl_addSinglRuleOnAni(aniPortP, flowDir, aniInfoP, ruleIdx,
          pathFlowP, uniPortP, uniInfoP, isDefaultRule);
    }

    setPalDataInAniInfo(flowDir, ruleIdx, isDefaultRule, aniInfoP);
}

/*****************************************************************************
*  FUNCTION:  isSetDsPbitFilterNeeded
*  PURPOSE:   Check if it is necessary to expand a Linux tc rule by
*             adding matching pbits classification and setting pbits queue
*             action. Also get the queue id range.
*  PARAMETERS:
*      pathFlowP - pointer to the path flow.
*      aniInfoP - pointer to the ANI-side(GEM) data.
*      pbitQIdStartiP - pointer to the starting pbit/queue id.
*      pbitQIdEndP - pointer to the ending pbit/queue id.
*  RETURNS:
*      TRUE to expand the rule, FALSE otherwise.
*  NOTES:
*      None.
*****************************************************************************/
static UBOOL8 isSetDsPbitFilterNeeded(OmciPathFlow_t *pathFlowP,
  OmciAniInfo_t *aniInfoP, UINT16 *pbitQIdStartP, UINT16 *pbitQIdEndP)
{
    OmciFlowFilterVlanVal_t *vlanFilterP = &(pathFlowP->filter.vlan.inner);
    OmciL2DataCfgGem_t *gemCfgP = getGemCfg(aniInfoP);
    UBOOL8 setPbitFilter = FALSE;

    *pbitQIdStartP = *pbitQIdEndP = 0;

    if ((gemCfgP->setDsQOption == OMCI_DS_INVALID_QUEUE_ACTION_PBIT_EXT) &&
      (isQidValid(gemCfgP->dsPQId) != TRUE) &&
      (palIsOmciSetQueue() == TRUE))
    {
        if (isPathFlowFilterOnTagged(pathFlowP) == TRUE)
        {
            if (OMCI_IS_DONT_CARE(vlanFilterP->pbits))
            {
                omciLog_debug("Invalid dsPQId %u, set to packet pbit value",
                  gemCfgP->dsPQId);
                *pbitQIdStartP = OMCI_FILTER_PRIO_MIN;
                *pbitQIdEndP = OMCI_FILTER_PRIO_MAX;
                setPbitFilter = TRUE;
            }
            else
            {
                /*
                 * Reuse the pbits filter to set the queue. Note the
                 * aniInfoP content is updated.
                 */
                omciLog_debug("Invalid dsPQId %u, set to pbit filter value %u",
                  gemCfgP->dsPQId, vlanFilterP->pbits);
                gemCfgP->dsPQId = vlanFilterP->pbits;
            }
        }
        else if (OMCI_IS_DONT_CARE(pathFlowP->filter.vlan.nbrOfTags))
        {
            omciLog_debug("Invalid dsPQId %u, set to packet pbit value",
              gemCfgP->dsPQId);
            *pbitQIdStartP = OMCI_FILTER_PRIO_MIN;
            *pbitQIdEndP = OMCI_FILTER_PRIO_MAX;
            setPbitFilter = TRUE;
        }
    }

    return setPbitFilter;
}

/*****************************************************************************
*  FUNCTION:  owpal_tcrule_addDsAniRuleWithPbitQueue
*  PURPOSE:   nbrOfTags = 1 in an ANI-side filter from OMCISDK means
*             accepting any tagged frames. The following function adds
*             multiple Linux tc rules for this case.
*  PARAMETERS:
*      aniPortP - pointer to the ANI-side(GEM) port.
*      aniInfoP - pointer to the ANI-side(GEM) data.
*      ruleIdx - OMCI rule index.
*      pathFlowP - pointer to the path flow.
*      uniPortP - pointer to the UNI port.
*      uniInfoP - pointer to the UNI-side data.
*      isDefaultRule - whether this is a default rule on the ANI side. The
*      value is derived from the "Forward operation" attribute.
*  RETURNS:
*      None.
*  NOTES:
*      None.
*****************************************************************************/
void owpal_tcrule_addDsAniRuleWithPbitQueue(OmciPhyInfo_t *aniPortP,
  OmciAniInfo_t *aniInfoP, UINT16 ruleIdx, OmciPathFlow_t *pathFlowP,
  OmciUniTp_t *uniPortP, OmciUniInfo_t *uniInfoP, UBOOL8 isDefaultRule)
{
    OmciPathFlow_t pathFlow = {0};
    OmciAniInfo_t aniInfo = {0};
    OmciFlowFilterVlanVal_t *vlanFilterP = NULL;
    OmciL2DataCfgGem_t *gemCfgP = NULL;
    UINT16 pbitQId = 0;
    UINT16 pbitQIdStart = 0;
    UINT16 pbitQIdEnd = 0;
    UBOOL8 setPbitFilter = FALSE;

    /* Use the local copy, as the content will be modified. */
    memcpy(&pathFlow, pathFlowP, sizeof(OmciPathFlow_t));
    memcpy(&aniInfo, aniInfoP, sizeof(OmciAniInfo_t));

    setPbitFilter = isSetDsPbitFilterNeeded(&pathFlow, &aniInfo,
      &pbitQIdStart, &pbitQIdEnd);
    if (setPbitFilter != TRUE)
    {
        addAniRuleWithTags(aniPortP, OMCI_FLOW_DOWNSTREAM, &aniInfo,
          ruleIdx, &pathFlow, uniPortP, uniInfoP, isDefaultRule);
    }
    else
    {
        /*
         * In the case of OMCI_DS_INVALID_QUEUE_ACTION_PBIT_EXT,
         * downstream rules are multiplied by 8 (pbits values).
         *
         * If nbrOfTags is DONT_CARE, first add explicit 0-tagged rules,
         * then add explicit n-tagged rules multiplied by pbits values.
         */
        if (OMCI_IS_DONT_CARE(pathFlow.filter.vlan.nbrOfTags))
        {
            pathFlow.filter.vlan.nbrOfTags = 0;
            tcUtl_addSinglRuleOnAni(aniPortP, OMCI_FLOW_DOWNSTREAM, &aniInfo,
              ruleIdx, &pathFlow, uniPortP, uniInfoP, isDefaultRule);
            pathFlow.filter.vlan.nbrOfTags = 1;
        }

        if (isPathFlowFilterOnTagged(&pathFlow) == TRUE)
        {
            vlanFilterP = &(pathFlow.filter.vlan.inner);
            gemCfgP = getGemCfg(&aniInfo);

            for (pbitQId = pbitQIdStart; pbitQId <= pbitQIdEnd; pbitQId++)
            {
                vlanFilterP->pbits = pbitQId;
                gemCfgP->dsPQId = pbitQId;
                addAniRuleWithTags(aniPortP, OMCI_FLOW_DOWNSTREAM, &aniInfo,
                  ruleIdx, &pathFlow, uniPortP, uniInfoP, isDefaultRule);
            }
        }
        else
        {
            omciLog_error("Unexpected nbrOfTags %u",
              pathFlow.filter.vlan.nbrOfTags);
        }
    }

    setPalDataInAniInfo(OMCI_FLOW_DOWNSTREAM, ruleIdx, isDefaultRule, aniInfoP);
}

/*****************************************************************************
*  FUNCTION:  addDefaultUsDsFlows
*  PURPOSE:   Add default ANI-side rules - initialize pathFlow according to
*             the fwdOper value, and then add the rules.
*  PARAMETERS:
*      fwdOper - Forward operation attribute value.
*      aniPortP - pointer to the ANI-side(GEM) port.
*      aniInfoP - pointer to the ANI-side(GEM) data.
*      uniPortP - pointer to the UNI port.
*      uniInfoP - pointer to the UNI-side data.
*      ruleIdxDefaultP - pointer to the default OMCI rule index.
*  RETURNS:
*      None.
*  NOTES:
*      None.
*****************************************************************************/
static void addDefaultUsDsFlows(UINT8 fwdOper, OmciPhyInfo_t *aniPortP,
  OmciAniInfo_t *aniInfoP, OmciUniTp_t *uniPortP, OmciUniInfo_t *uniInfoP,
  UINT16 *ruleIdxDefaultP)
{
    OmciPathFlow_t pathFlow = {0};
    UINT16 ruleIdx = *ruleIdxDefaultP;
    UBOOL8 toAddRule = FALSE;

    /* Add a default rule for untagged frames in the us/ds direction. */
    initPathFlowData(pathFlow);

    setPathFlowDenyActionOnNbrOfTags(pathFlow, OMCI_FILTER_TYPE_UNTAG,
      (isFwdOperToDiscardUntagged(fwdOper) == TRUE) ? TRUE : FALSE);

    addUsDsDefaultAniRules(aniPortP, aniInfoP, ruleIdx, &pathFlow,
      uniPortP, uniInfoP);

    ruleIdx++;

    /* Add a default rule for tagged frames in the us/ds direction. */
    initPathFlowData(pathFlow);
    if (isFwdOperToDiscardTagged(fwdOper) == TRUE)
    {
        setPathFlowDenyActionOnNbrOfTags(pathFlow,
          OMCI_FILTER_TYPE_SINGLE_TAG, TRUE);
        toAddRule = TRUE;
    }
    else if (isFwdOperToBridgeTagged(fwdOper) == TRUE)
    {
        setPathFlowDenyActionOnNbrOfTags(pathFlow,
          OMCI_FILTER_TYPE_SINGLE_TAG, FALSE);
        toAddRule = TRUE;
    }

    if (toAddRule == TRUE)
    {
        addUsDsDefaultAniRules(aniPortP, aniInfoP, ruleIdx, &pathFlow,
          uniPortP, uniInfoP);
    }

    *ruleIdxDefaultP = ruleIdx;
}

/*****************************************************************************
*  FUNCTION:  createPhyUniTagRules
*  PURPOSE:   Create UNI VLAN rules. Handlings that are specific to
*             physical UNI can be included here.
*  PARAMETERS:
*      uniPortP - pointer to the UNI port.
*      uniInfoP - pointer to the UNI-side data.
*  RETURNS:
*      BcmRet.
*  NOTES:
*      None.
*****************************************************************************/
static BcmRet createPhyUniTagRules(OmciUniTp_t *uniPortP, OmciUniInfo_t *uniInfoP)
{
    char *devInterface = uniInfoP->devInterface;
    char *vlanInterface = uniInfoP->vlanInterface;
    BcmRet ret = BCMRET_SUCCESS;

    gotoOutOnInvalidIfName(devInterface, vlanInterface, ret, out);

    uniInfoP->isVlanIfUpCurr = palUtil_isInterfaceUp(vlanInterface);
    uniInfoP->isVlanIfExistCurr = owpal_if_isInterfaceExisted(vlanInterface);

    if (uniInfoP->isVlanIfExistCurr == FALSE)
    {
        /* Move devInterface out of the default bridge. */
        palUtil_removeIfFromLanBrg(devInterface);

        if (palUtil_isInterfaceUp(devInterface) == FALSE)
        {
            owpal_ifUp(devInterface);
        }

        ret = createBrgVirtIntf(devInterface, vlanInterface, uniInfoP->brgName);
        gotoOutOnErrLogErrNameStrValRc("createBrgVirtIntf",
          "virtIf", vlanInterface, ret, out);
    }
    else
    {
        owpal_ifUp(vlanInterface);
    }

    setUniVlanExistNew(uniInfoP, TRUE);
    setUniVlanStateNew(uniInfoP, TRUE);

    /*
     * Delete existing non-mcast rules on the UNI. Multicast rules are handled
     * separately.
     */
    if (uniInfoP->firstAniLoop)
    {
        tcUtl_delBaseChainRulesOnUni(uniPortP, devInterface);
        tcUtl_addBaseChainsOnRealUni(uniPortP, devInterface);
    }

    /* Insert and save new tag rules. */
    tcRule_addUniTagRules(uniPortP, uniInfoP);

out:
    palRuleTrace("uniPort(%d,%u), devIfc=%s, virtIfc=%s, "
      "isVlanIfExistNew=%d, ret=%d\n",
      uniPortP->phyType, uniPortP->phyId,
      CHECK_INTF_PTR(devInterface), CHECK_INTF_PTR(vlanInterface),
      uniInfoP->isVlanIfExistNew, ret);

    return ret;
}

/*****************************************************************************
*  FUNCTION:  createIpHostTagRules
*  PURPOSE:   Create IP host VLAN rules. Handlings that are specific to
*             IP host can be included here.
*  PARAMETERS:
*      uniPortP - pointer to the UNI port.
*      uniInfoP - pointer to the UNI-side data.
*  RETURNS:
*      BcmRet.
*  NOTES:
*      None.
*****************************************************************************/
static BcmRet createIpHostTagRules(OmciUniTp_t *uniPortP, OmciUniInfo_t *uniInfoP)
{
    char *devInterface = uniInfoP->devInterface;
    char *vlanInterface = uniInfoP->vlanInterface;
    BcmRet ret = BCMRET_SUCCESS;

    gotoOutOnInvalidIfName(devInterface, vlanInterface, ret, out);

    ret = createBrgVirtIntf(devInterface, vlanInterface, uniInfoP->brgName);
    gotoOutOnErrLogErrNameStrValRc("createBrgVirtIntf",
      "virtIf", vlanInterface, ret, out);

    tcUtl_setQdiscModeOnDev(devInterface, TRUE);
    tcUtl_setQdiscModeOnDev(vlanInterface, TRUE);

    owpal_ifUp(vlanInterface);

    /*
     * Delete existing non-mcast rules on the UNI. Multicast rules are handled
     * separately.
     */
    if (uniInfoP->firstAniLoop)
    {
        tcUtl_delBaseChainRulesOnUni(uniPortP, vlanInterface);
        /*
         * vlanInterface = IP host interface, devInterface = Linux bridge
         * that the IP host is linked with. Also refer to NOTES_ON_VIF.
         */
        tcUtl_addBaseChainsOnOtherUni(uniPortP, vlanInterface,
          devInterface);
    }

    /*
     * Set rules on the bridge to redirect received frames to the
     * IP host interface.
     */
    tcUtl_setRedirRulesOnBrgIf(devInterface, vlanInterface,
      TC_EGRESS_NAME, OMCI_FLOW_DOWNSTREAM, TC_PREF_BRG_DEFAULT);

    /* Insert new tag rules. */
    tcRule_addUniTagRules(uniPortP, uniInfoP);

out:
    palRuleTrace("uniPort(%d,%u), devIfc=%s, virtIfc=%s, "
      "isVlanIfExistNew=%d, ret=%d\n",
      uniPortP->phyType, uniPortP->phyId,
      CHECK_INTF_PTR(devInterface), CHECK_INTF_PTR(vlanInterface),
      uniInfoP->isVlanIfExistNew, ret);

    return ret;
}

/*****************************************************************************
*  FUNCTION:  createVeipTagRules
*  PURPOSE:   Create VEIP VLAN rules. Handlings that are specific to
*             VEIP can be included here.
*  PARAMETERS:
*      uniPortP - pointer to the UNI port.
*      uniInfoP - pointer to the UNI-side data.
*  RETURNS:
*      BcmRet.
*  NOTES:
*      None.
*****************************************************************************/
static BcmRet createVeipTagRules(OmciUniTp_t *uniPortP, OmciUniInfo_t *uniInfoP)
{
    char *devInterface = uniInfoP->devInterface;
    char *vlanInterface = uniInfoP->vlanInterface;
    BcmRet ret = BCMRET_SUCCESS;

    gotoOutOnInvalidIfName(devInterface, vlanInterface, ret, out);

    /*
     * Delete existing non-mcast rules on the UNI. Multicast rules are handled
     * separately.
     */
    if (uniInfoP->firstAniLoop)
    {
        tcUtl_delBaseChainRulesOnUni(uniPortP, vlanInterface);
        tcUtl_addBaseChainsOnOtherUni(uniPortP, vlanInterface,
          GPON_DEV_IFNAME);
    }

    /* Insert new tag rules. */
    tcRule_addUniTagRules(uniPortP, uniInfoP);

    owpal_ifUp(vlanInterface);

out:
    palRuleTrace("uniPort(%d,%u), devIfc=%s, virtIfc=%s, "
      "isVlanIfExistNew=%d, ret=%d\n",
      uniPortP->phyType, uniPortP->phyId,
      CHECK_INTF_PTR(devInterface), CHECK_INTF_PTR(vlanInterface),
      uniInfoP->isVlanIfExistNew, ret);

    return ret;
}

/*****************************************************************************
*  FUNCTION:  createBrgVirtIntf
*  PURPOSE:   Create a virtual interface and enslave it under brgNameP.
*  PARAMETERS:
*      devIfNameP - network device interface name.
*      virtIfNameP - virtual interface name related to devIfNameP.
*      brgNameP - Linux bridge name.
*  RETURNS:
*      BcmRet.
*  NOTES:
*      None.
*****************************************************************************/
static BcmRet createBrgVirtIntf(char *devIfNameP, char *virtIfNameP,
  char *brgNameP)
{
    BcmRet ret = BCMRET_SUCCESS;

    if (isIfNameValid(virtIfNameP) != TRUE)
    {
        omciLog_error("Invalid DEV interface name");
        return BCMRET_INVALID_ARGUMENTS;
    }

    if (owpal_if_isInterfaceExisted(virtIfNameP) == TRUE)
    {
        omciLog_debug("Interface %s already exists", virtIfNameP);
        owpal_ifUp(virtIfNameP);
        return BCMRET_SUCCESS;
    }

    /* Create virtIfNameP if it does not exist. */
    tcUtl_configBrgVirtualInterface(devIfNameP, virtIfNameP, TRUE);

    /* Check if the interface is created successfully. */
    if (owpal_if_isInterfaceExisted(virtIfNameP) == TRUE)
    {
        owpal_ifUp(virtIfNameP);

        /* Add virtIfNameP to the bridge. */
        ret = palUtil_addInterfaceToBridge(virtIfNameP, brgNameP);
        if (ret != BCMRET_SUCCESS)
        {
            omciLog_error("addInterfaceToBridge failed, "
              "virtIfNameP=%s, brgNameP=%s", virtIfNameP, brgNameP);
        }
    }
    else
    {
        ret = BCMRET_INTERNAL_ERROR;
        omciLog_error("Failed to create interface %s", virtIfNameP);
    }

    return ret;
}

/*****************************************************************************
*  FUNCTION:  clearTcRulesOnDevs
*  PURPOSE:   Clear TC rules on all OMCI-managed devices.
*  PARAMETERS:
*      None.
*  RETURNS:
*      None.
*  NOTES:
*      None.
*****************************************************************************/
static void clearTcRulesOnDevs(void)
{
    UINT32 i;
    OmciUniTp_t uniPort = {0};
    UINT32 devIfNum = palUtil_getOmciDomainDevNum();
    OmciIfOwnerInfo *devIfNames = palUtil_getOmciDomainDevNames();

    for (i = 0; i < devIfNum; i++)
    {
        if (devIfNames[i].isShared != TRUE)
        {
            tcUtl_setQdiscModeOnDev(devIfNames[i].ifNameP, FALSE);
        }
        else
        {
            if (strcmp(devIfNames[i].ifNameP, GPON_DEV_IFNAME) == 0)
            {
                /*
                 * gpondef is shared. Use chain-selective deletion
                 * to preserve rules on reserved chains.
                 */
                tcUtl_clearOmciManagedChainsOnGponDev();
            }
            else if (strcmp(devIfNames[i].ifNameP, GPON_WAN_IF_NAME) == 0)
            {
                /* veip0 is shared. */
                uniPort.phyType = OMCI_PHY_VEIP;
                uniPort.phyId = VEIP_DEV_ID;
                tcUtl_clearOmciManagedChainsOnUni(&uniPort,
                  devIfNames[i].ifNameP);
            }
            else
            {
                omciLog_error("Unexpected shared interface %s",
                  devIfNames[i].ifNameP);
            }
        }
    }
}

/*****************************************************************************
*  FUNCTION:  initTcRulesOnDevs
*  PURPOSE:   Initialize TC rules on all OMCI-managed devices.
*  PARAMETERS:
*      None.
*  RETURNS:
*      None.
*  NOTES:
*      None.
*****************************************************************************/
static void initTcRulesOnDevs(void)
{
    UINT32 i;
    UINT32 devIfNum = palUtil_getOmciDomainDevNum();
    OmciIfOwnerInfo *devIfNames = palUtil_getOmciDomainDevNames();

    for (i = 0; i < devIfNum; i++)
    {
        if (devIfNames[i].isShared != TRUE)
        {
            tcUtl_setQdiscModeOnDev(devIfNames[i].ifNameP, TRUE);
        }
        else
        {
            if (strcmp(devIfNames[i].ifNameP, GPON_DEV_IFNAME) == 0)
            {
                /*
                 * gpondef's qdisc is shared with startup scripts or other
                 * applications that may install TC filters on reserved chains
                 * that omcid does not own. Before adding filter rules,
                 * ensure qdisc exists by using "tc qdisc add clsact",
                 * it creates the qdisc if absent and returns EEXIST
                 * (suppressed by TC_SILENT_OUTPUT) if it already exists,
                 * leaving all existing chains and rules intact.
                 * US DP/PM chains are initialised below.
                 */
                tcUtl_setQdiscModeOnDev(devIfNames[i].ifNameP, TRUE);
                tcUtl_setDefaultUsDpPmRulesOnGponDev();
            }
            else if (strcmp(devIfNames[i].ifNameP, GPON_WAN_IF_NAME) == 0)
            {
                /*
                 * veip0 is shared with Gateway. Ensure qdisc exists
                 * before adding filter rules.
                 */
                tcUtl_setQdiscModeOnDev(devIfNames[i].ifNameP, TRUE);
                tcUtl_setDefaultRulesOnVeip();
            }
            else
            {
                omciLog_error("Unexpected shared interface %s",
                  devIfNames[i].ifNameP);
            }
        }
    }

    palUtil_traverseOmciManagedEthPorts(tcUtl_setDefaultEthUniCfgOnLanBrg);
}

/*****************************************************************************
*  FUNCTION:  owpal_tcrule_initModule
*  PURPOSE:   PAL rule module initialization.
*  PARAMETERS:
*      None.
*  RETURNS:
*      None.
*  NOTES:
*      None.
*****************************************************************************/
void owpal_tcrule_initModule(void)
{
    palRuleTrace("\n");
}

/*****************************************************************************
*  FUNCTION:  owpal_tcrule_reinit
*  PURPOSE:   PAL rule module re-initialization after the OMCI process
*             obtains settings.
*  PARAMETERS:
*      None.
*  RETURNS:
*      None.
*  NOTES:
*      None.
*****************************************************************************/
void owpal_tcrule_reinit(void)
{
#if (defined(DMP_X_BROADCOM_COM_GPONRG_OMCI_FULL_1) && \
  defined(GPONRG_OMCI_STATICIF_ENABLED))
    tcUtl_configVeipInterface(TRUE);
#endif

    /*
     * Initialize TC rules on all managed devices. This handles qdisc setup
     * and filter rule installation for all interface types.
     */
    initTcRulesOnDevs();

    flushTcCmds();

    palRuleTrace("\n");
}

/*****************************************************************************
*  FUNCTION:  owpal_tcrule_reset
*  PURPOSE:   Additional actions when OMCI is restored to default.
*  PARAMETERS:
*      None.
*  RETURNS:
*      None.
*  NOTES:
*      In most cases, the underlying configurations are removed/restored
*      by the OMCI CRUD handlers. Only handle exceptions here.
*****************************************************************************/
void owpal_tcrule_reset(void)
{
    palRuleTrace("\n");
}

/*****************************************************************************
*  FUNCTION:  owpal_tcrule_exit
*  PURPOSE:   Additional actions when the OMCI process exits.
*  PARAMETERS:
*      None.
*  RETURNS:
*      None.
*  NOTES:
*      In most cases, the underlying configurations are removed/restored
*      by the OMCI CRUD handlers. Only handle exceptions here.
*****************************************************************************/
void owpal_tcrule_exit(void)
{
#if (defined(DMP_X_BROADCOM_COM_GPONRG_OMCI_FULL_1) && \
  defined(GPONRG_OMCI_STATICIF_ENABLED))
    tcUtl_configVeipInterface(FALSE);
#endif

    /*
     * Use clearTcRulesOnDevs(), so that shared devices (gpondef, veip0)
     * receive chain-selective cleanup rather than a full qdisc delete.
     */
    clearTcRulesOnDevs();

    flushTcCmds();

    palRuleTrace("\n");
}

/*****************************************************************************
*  FUNCTION:  owpal_tcrule_setUniDsIgmpMcastTag
*  PURPOSE:   Handles "Downstream IGMP and multicast TCI" attribute.
*  PARAMETERS:
*      uniPortP - pointer to the UNI port.
*      uniInfoP - pointer to the UNI-side data.
*      aniPortP - pointer to the ANI-side(GEM) port.
*  RETURNS:
*      None.
*  NOTES:
*      The most common use case for multicast service, if not the only valid
*      one, is single-tagged at ANI. Add additional code if need to handle
*      untagged or double-tagged cases.
*****************************************************************************/
void owpal_tcrule_setUniDsIgmpMcastTag(OmciUniTp_t *uniPortP,
  OmciUniInfo_t *uniInfoP, OmciPhyInfo_t *aniPortP)
{
    OmciDsMcastTciInfo_t *dsMcastTciCfgP = NULL;
    UINT8 tagNum = 1;   /* Refer to the above note. */
    UINT16 mcastVid;

    if ((uniPortP == NULL) || (uniInfoP == NULL) || (aniPortP == NULL))
    {
        omciLog_error("Invalid input, uniPortP=%p, uniInfoP=%p, aniPortP=%p",
          uniPortP, uniInfoP, aniPortP);
        return;
    }

    dsMcastTciCfgP = getUniDsMcastTciCfg(uniInfoP);

    if (aniPortP->gemPortType == OMCI_SERVICE_MULTICAST)
    {
        /*
         * First delete existing mcast rules on the UNI. Then, add
         * a downstream chain on the UNI for the multicast GEM, only if
         * dsTagType is not 0 (otherwise, the downstream IGMP/MLD and
         * multicast frames should use Extended VLAN ME rules on the
         * base chain.
         */
        tcUtl_delDsMcastGemRulesOnUni(uniPortP, uniInfoP->devInterface,
          aniPortP);

        if (dsMcastTciCfgP->dsTagType != OMCI_MCAST_DS_TAG_NONE)
        {
            tcUtl_addDsMcastGemRulesOnUni(uniPortP, uniInfoP->devInterface,
              aniPortP);

            /* IGMP rule. */
            tcRule_addUniDsIgmpMcastTagRules(uniPortP, uniInfoP->devInterface,
              uniInfoP->vlanInterface, aniPortP->phyId, tagNum,
              dsMcastTciCfgP->dsTagType, TRUE,
              (UINT16)OMCI_DONT_CARE, dsMcastTciCfgP->dsMcastTci);

            /* Multicast rule. */

            /* Use a specific mcastVid only if vidListNum = 1. */
            mcastVid = (dsMcastTciCfgP->vidListNum == 1) ?
              dsMcastTciCfgP->vidList[0] : (UINT16)OMCI_DONT_CARE;

            tcRule_addUniDsIgmpMcastTagRules(uniPortP, uniInfoP->devInterface,
              uniInfoP->vlanInterface, aniPortP->phyId, tagNum,
              dsMcastTciCfgP->dsTagType, FALSE,
              mcastVid, dsMcastTciCfgP->dsMcastTci);
        }
    }

    flushTcCmds();

    palRuleTrace("uniPort(%d,%u), tagType=%d\n",
      uniPortP->phyType, uniPortP->phyId, dsMcastTciCfgP->dsTagType);
}

/*****************************************************************************
*  FUNCTION:  owpal_tcrule_createUniTagRules
*  PURPOSE:   Create UNI VLAN rules.
*  PARAMETERS:
*      uniPortP - pointer to the UNI port.
*      uniInfoP - pointer to the UNI-side data. It includes the complete OMCI
*        configuration for the given uniPortP. In case this function is
*        invoked multiple times for a given uniPortP, the implementation may
*        first create a new set of tagging rules on the device, then delete
*        the existing tagging rules that have been configured on the device.
*  RETURNS:
*      BcmRet.
*  NOTES:
*      None.
*****************************************************************************/
BcmRet owpal_tcrule_createUniTagRules(OmciUniTp_t *uniPortP,
  OmciUniInfo_t *uniInfoP)
{
    BcmRet ret = BCMRET_SUCCESS;

    if (isPhyUniRealDev(uniPortP->phyType) == TRUE)
    {
        ret = createPhyUniTagRules(uniPortP, uniInfoP);
    }
    else if (isPhyUniVeip(uniPortP->phyType) == TRUE)
    {
        ret = createVeipTagRules(uniPortP, uniInfoP);
    }
    else if (isPhyUniIpHost(uniPortP->phyType) == TRUE)
    {
        ret = createIpHostTagRules(uniPortP, uniInfoP);
    }
    else
    {
        ret = BCMRET_INVALID_ARGUMENTS;
        omciLog_error("Unknown uniPort(%d,%u)}",
          uniPortP->phyType, uniPortP->phyId);
    }

    flushTcCmds();

    palRuleTrace("uniPort(%d,%u), ret=%d\n",
      uniPortP->phyType, uniPortP->phyId, ret);

    dumpUniPortInfoSummary(uniPortP, uniInfoP);

    return ret;
}

/*****************************************************************************
*  FUNCTION:  owpal_tcrule_createAniTagRules
*  PURPOSE:   Create ANI-side classification rules.
*  PARAMETERS:
*      aniPortP - pointer to the ANI-side(GEM) port.
*      aniInfoP - pointer to the ANI-side(GEM) data. It includes the complete
*        OMCI configuration for the given aniPortP. In case this function is
*        invoked multiple times for the same GEM, the implementation may
*        first create a new set of tagging rules on the device, then delete
*        the existing tagging rules that have been configured on the device.
*      uniPortP - pointer to the UNI port.
*      uniInfoP - pointer to the UNI-side data.
*  RETURNS:
*      BcmRet.
*  NOTES:
*      None.
*****************************************************************************/
BcmRet owpal_tcrule_createAniTagRules(OmciPhyInfo_t *aniPortP,
  OmciAniInfo_t *aniInfoP, OmciUniTp_t *uniPortP __attribute__((unused)),
  OmciUniInfo_t *uniInfoP)
{
    OmciVlanTciFilterInfo_t *tagFilterInfoP = getGemTciFilter(aniInfoP);
    OmciVlanTciFilter_t *vlanTciFilterP = NULL;
    UINT8 *pbitsP = getGemPbits(aniInfoP);
    UBOOL8 mapperDsMode = getOnuMapperDsMode(aniInfoP);
    UINT8 mapperPbits = 0;
    UINT8 i, k;
    OmciPathFlow_t pathFlowUs = {0}, pathFlowDs = {0};
    UINT8 fwdOper = 0;  /* 0: bridging. */
    UINT16 ruleIdx = 0;
    UINT16 ruleIdxDefault = 0;
    UBOOL8 invalidTagFilterData = FALSE;
    BcmRet ret = BCMRET_SUCCESS;

    retOnCondLogErrMsgRc(((aniPortP == NULL) || (aniInfoP == NULL) ||
      (uniPortP == NULL) || (uniInfoP == NULL)), "Invalid input",
      BCMRET_INVALID_ARGUMENTS);

    /* Create an ANI interface for non-VEIP cases. */
    if (isUniVeipUni(uniInfoP) == FALSE)
    {
        setAniVlanStateCurr(aniInfoP,
          palUtil_isInterfaceUp(getAniDevInterface(aniInfoP)));
        setAniVlanExistCurr(aniInfoP,
          owpal_if_isInterfaceExisted(getAniDevInterface(aniInfoP)));

        ret = createBrgVirtIntf(GPON_DEV_IFNAME, getAniDevInterface(aniInfoP),
          uniInfoP->brgName);
        gotoOutOnCondLogErrNameStrVal((ret != BCMRET_SUCCESS),
          "createBrgVirtIntf", "brgName", uniInfoP->brgName, out);

        setAniVlanStateNew(aniInfoP, TRUE);
        setAniVlanExistNew(aniInfoP, TRUE);
    }

    if (tagFilterInfoP != NULL)
    {
        fwdOper = tagFilterInfoP->forwardOperation;
    }

    tcUtl_resetDsGemRulesOnGponDev(aniPortP, aniInfoP, uniPortP, uniInfoP);

    /* Add an upstream bridge chain. */
    tcUtl_addUsBrgChainOnGponDev(aniPortP, aniInfoP, uniPortP, uniInfoP);

    /*
     * Suppress the number of filter rules when everyPbitInUse
     * is TRUE and associated with the same GEM (aniPortP).
     */
    if ((pbitsP != NULL) && (isEveryPbitInUse(pbitsP) == TRUE))
    {
        pbitsP = NULL;
    }

    /* Case: VLAN tagging filter + 802.1p mapper combination. */
    if ((pbitsP != NULL) && ((tagFilterInfoP != NULL) &&
      (tagFilterInfoP->numberOfEntries > 0)))
    {
        for (i = OMCI_FILTER_PRIO_MIN; i <= OMCI_FILTER_PRIO_MAX; i++)
        {
            if (pbitsP[i] >= OMCI_FILTER_PRIO_NONE)
            {
                continue;
            }

            mapperPbits = pbitsP[i];

            for (k = 0; k < tagFilterInfoP->numberOfEntries; k++)
            {
                vlanTciFilterP = &tagFilterInfoP->pVlanTciTbl[k];

                initPathFlowData(pathFlowUs);
                initPathFlowData(pathFlowDs);

                ret = palExtractPathFlows(OMCI_DONT_CARE, OMCI_DONT_CARE,
                  OMCI_DONT_CARE, mapperDsMode, NULL, fwdOper, vlanTciFilterP,
                  mapperPbits, &pathFlowUs, &pathFlowDs);
                addUsDsFlowsOnSuccess(ret, aniPortP, aniInfoP, uniPortP,
                  uniInfoP, &ruleIdx, pathFlowUs, pathFlowDs);
            }
        }

        if (tagFilterInfoP != NULL)
        {
            addDefaultUsDsFlows(fwdOper, aniPortP, aniInfoP, uniPortP,
              uniInfoP, &ruleIdxDefault);
        }
    }
    /* Case: 802.1p mapper only. */
    else if ((pbitsP != NULL) && ((tagFilterInfoP == NULL) ||
      (tagFilterInfoP->numberOfEntries == 0)))
    {
        for (i = OMCI_FILTER_PRIO_MIN; i <= OMCI_FILTER_PRIO_MAX; i++)
        {
            if (pbitsP[i] >= OMCI_FILTER_PRIO_NONE)
            {
                continue;
            }

            mapperPbits = pbitsP[i];

            initPathFlowData(pathFlowUs);
            initPathFlowData(pathFlowDs);

            ret = palExtractPathFlows(OMCI_DONT_CARE, OMCI_DONT_CARE,
              OMCI_DONT_CARE, mapperDsMode, NULL, fwdOper, NULL,
              mapperPbits, &pathFlowUs, &pathFlowDs);
            addUsDsFlowsOnSuccess(ret, aniPortP, aniInfoP, uniPortP,
              uniInfoP, &ruleIdx, pathFlowUs, pathFlowDs);
        }
    }
    /* Case: VLAN tagging filter only. */
    else if ((pbitsP == NULL) && ((tagFilterInfoP != NULL) &&
      (tagFilterInfoP->numberOfEntries > 0)))
    {
#ifdef OMCIWA_BYPASS_INVALID_VTFME
        if ((aniPortP->gemPortType == OMCI_SERVICE_MULTICAST) &&
          (isTciFilterInvalid(tagFilterInfoP) == TRUE))
        {
            omciLog_error("Invalid TciFilter, fwdOper=%u, "
              "force fwdOper to 0x15",
              tagFilterInfoP->forwardOperation);
            /* This is to allow addDefaultUsDsFlows() add default rules. */
            invalidTagFilterData = TRUE;
            fwdOper = 0x15;
        }
#endif /* OMCIWA_BYPASS_INVALID_VTFME */

        if (invalidTagFilterData != TRUE)
        {
            for (k = 0; k < tagFilterInfoP->numberOfEntries; k++)
            {
                vlanTciFilterP = &tagFilterInfoP->pVlanTciTbl[k];

                initPathFlowData(pathFlowUs);
                initPathFlowData(pathFlowDs);

                ret = palExtractPathFlows(OMCI_DONT_CARE, OMCI_DONT_CARE,
                  OMCI_DONT_CARE, FALSE, NULL, fwdOper, vlanTciFilterP,
                  OMCI_DONT_CARE, &pathFlowUs, &pathFlowDs);
                addUsDsFlowsOnSuccess(ret, aniPortP, aniInfoP, uniPortP,
                  uniInfoP, &ruleIdx, pathFlowUs, pathFlowDs);
            }
        }

        if (tagFilterInfoP != NULL)
        {
            addDefaultUsDsFlows(fwdOper, aniPortP, aniInfoP, uniPortP,
              uniInfoP, &ruleIdxDefault);
        }
    }
    /* Case: None. */
    else if ((pbitsP == NULL) && ((tagFilterInfoP == NULL) ||
      (tagFilterInfoP->numberOfEntries == 0)))
    {
        initPathFlowData(pathFlowUs);
        initPathFlowData(pathFlowDs);

        ret = palExtractPathFlows(OMCI_DONT_CARE, OMCI_DONT_CARE,
          OMCI_DONT_CARE, FALSE, NULL, OMCI_DONT_CARE, NULL,
          OMCI_DONT_CARE, &pathFlowUs, &pathFlowDs);
        addUsDsFlowsOnSuccess(ret, aniPortP, aniInfoP, uniPortP,
          uniInfoP, &ruleIdx, pathFlowUs, pathFlowDs);
        if (tagFilterInfoP != NULL)
        {
            addDefaultUsDsFlows(fwdOper, aniPortP, aniInfoP, uniPortP,
              uniInfoP, &ruleIdxDefault);
        }
    }

#ifdef OMCIWA_ADD_VENDOR_SPECIFIC_DS_RULES
    /*
     * Add vendor-specific downstream pass-through rules after every
     * OMCI-configured classification rule for this GEM port,
     * so their ruleIdx - and therefore tc preference - ranks below all
     * explicit classification rules.
     */
    tcVdsp_addDsRulesOnAni(aniPortP, aniInfoP, uniPortP, uniInfoP, &ruleIdx);
#endif /* OMCIWA_ADD_VENDOR_SPECIFIC_DS_RULES */

    /*
     * Set up an explicit lowest priority upstream rule to drop
     * unmatched frames.
     */
    ruleIdxDefault++;
    tcUtl_addDefaultUsDropRuleOnAni(aniPortP, aniInfoP, ruleIdxDefault,
      uniPortP, uniInfoP);

out:
    flushTcCmds();

    return ret;
}

/*****************************************************************************
*  FUNCTION:  owpal_tcrule_deleteAniTagRules
*  PURPOSE:   Delete rules on gpon.x ANI interface for the given GEM port.
*  PARAMETERS:
*      aniPortP - pointer to the ANI-side(GEM) port.
*      aniIfNamesP - pointer to the ANI port interface names.
*  RETURNS:
*      BcmRet.
*  NOTES:
*      This API is not required in Linux tc-based implementation.
*****************************************************************************/
BcmRet owpal_tcrule_deleteAniTagRules(OmciPhyInfo_t *aniPortP,
  OmciDmVlanIfNames *aniIfNamesP)
{
    palRuleTrace("aniPort(%d,%u), devIfc=%s, do nothing, ret=%d\n",
      aniPortP->phyType, aniPortP->phyId,
      CHECK_INTF_PTR(aniIfNamesP->devInterface),
      BCMRET_SUCCESS);

    return BCMRET_SUCCESS;
}

/*****************************************************************************
*  FUNCTION:  owpal_tcrule_deleteUniTagRulesAndIf
*  PURPOSE:   Delete a UNI VLAN interface.
*  PARAMETERS:
*      uniPortP - pointer to the UNI port.
*      uniIfNamesP - pointer to the UNI port interface names.
*  RETURNS:
*      BcmRet.
*  NOTES:
*      None.
*****************************************************************************/
BcmRet owpal_tcrule_deleteUniTagRulesAndIf(OmciUniTp_t *uniPortP,
  OmciDmVlanIfNames *uniIfNamesP)
{
    char *devInterface = NULL;
    char *vlanInterface = NULL;
    UBOOL8 toLanBrg = FALSE;

    retOnCondLogErrMsgRc(((uniPortP == NULL) || (uniIfNamesP == NULL)),
      "uniPortP or uniIfNamesP is NULL", BCMRET_INVALID_ARGUMENTS);

    devInterface = uniIfNamesP->devInterface;
    vlanInterface = uniIfNamesP->vlanInterface;
    if ((isIfNameValid(devInterface) != TRUE) ||
      (isIfNameValid(vlanInterface) != TRUE))
    {
        omciLog_error("Invalid interface, devIfc=%p, virtIfc=%p",
          devInterface, vlanInterface);
        return BCMRET_INVALID_ARGUMENTS;
    }

    if (isPhyUniVeip(uniPortP->phyType) == TRUE)
    {
        if (owpal_if_isInterfaceExisted(vlanInterface) == TRUE)
        {
            owpal_ifDown(vlanInterface);
        }
    }
    else if (isPhyUniRealDev(uniPortP->phyType) == TRUE)
    {
        /* Delete the UNI virtual interface. */
        if (owpal_if_isInterfaceExisted(vlanInterface) == TRUE)
        {
            tcUtl_configBrgVirtualInterface(devInterface,
              vlanInterface, FALSE);
        }

        /*
         * [MIB_RESET_PERF] During MIB reset the per-pair bridge-add
         * and default TC rule reinstall are deferred:
         * owpal_tcrule_restoreEthUniBridgeMembership() handles the
         * bridge-add once per physical port after the full GEM/UNI
         * traversal, and owpal_tcrule_deleteAllRules() (called once
         * at the start of mwLL_deleteAllRules()) already reinstalled
         * the default TC rules on all managed ETH ports. Per-pair
         * repetition (up to N_gem times per port) is avoided.
         *
         * NOTE: do NOT skip palUtil_addIfToLanBrg() entirely.
         * createPhyUniTagRules() calls palUtil_removeIfFromLanBrg()
         * when the first pair for a port is provisioned, so the
         * physical interface is NOT in the default bridge during
         * an active OMCI session.
         */
        if (isPalOmciMibResetInProgress() != TRUE)
        {
            palUtil_addIfToLanBrg(devInterface);
            toLanBrg = TRUE;
        }
    }
    else if (isPhyUniIpHost(uniPortP->phyType) == TRUE)
    {
        /* Delete the UNI virtual interface. */
        if (owpal_if_isInterfaceExisted(vlanInterface) == TRUE)
        {
            tcUtl_configBrgVirtualInterface(devInterface,
              vlanInterface, FALSE);
        }
    }
    else
    {
        omciLog_error("Unknown uniPort(%d,%u)}",
          uniPortP->phyType, uniPortP->phyId);
        return BCMRET_INVALID_ARGUMENTS;
    }

    /*
     * [MIB_RESET_PERF] Delete all rules by disabling then enabling
     * qdisc on that UNI. In OMCI MIB reset, rules are also deleted
     * by owpal_tcrule_deleteAllRules(); skip here for better
     * performance.
     */
    if (isPalOmciMibResetInProgress() != TRUE)
    {
        if (isPhyUniVeip(uniPortP->phyType) != TRUE)
        {
            tcUtl_setQdiscModeOnDev(devInterface, FALSE);
            tcUtl_setQdiscModeOnDev(devInterface, TRUE);
        }
        else
        {
            tcUtl_clearOmciManagedChainsOnUni(uniPortP, devInterface);
        }
    }

    if (toLanBrg == TRUE)
    {
        tcUtl_setDefaultEthUniCfgOnLanBrg(uniPortP, devInterface);
    }

    palRuleTrace("uniPort(%d,%u), devIfc=%s, virtIfc=%s, ret=%d\n",
      uniPortP->phyType, uniPortP->phyId,
      CHECK_INTF_PTR(devInterface), CHECK_INTF_PTR(vlanInterface),
      BCMRET_SUCCESS);

    /*
     * [MIB_RESET_PERF] During MIB reset, TC/IP commands from all
     * UNI teardowns are batched and flushed once by
     * owpal_tcrule_flushAllCmds() after the full traversal.
     */
    if (isPalOmciMibResetInProgress() != TRUE)
    {
        flushTcCmds();
    }

    return BCMRET_SUCCESS;
}

/*****************************************************************************
*  FUNCTION:  owpal_tcrule_teardownAniIf
*  PURPOSE:   Delete ANI virtual interfaces.
*  PARAMETERS:
*      ifNamesP - pointer to the ANI interface names.
*  RETURNS:
*      None.
*  NOTES:
*      None.
*****************************************************************************/
void owpal_tcrule_teardownAniIf(OmciDmVlanIfNames *ifNamesP)
{
    if (ifNamesP == NULL)
    {
        omciLog_error("ifNameP is NULL");
        return;
    }

    if ((isIfNameValid(ifNamesP->devInterface) != TRUE) ||
      (isIfNameValid(ifNamesP->vlanInterface) != TRUE))
    {
        omciLog_error("Invalid interface, devIfc=%p, virtIfc=%p",
          ifNamesP->devInterface, ifNamesP->vlanInterface);
        return;
    }

    /*
     * Delete the bridge ANI interface if it exists. In the VEIP case,
     * since the bridge ANI interface is never created, it is equivalent
     * to do nothing.
     */
    if (owpal_if_isInterfaceExisted(ifNamesP->devInterface) == TRUE)
    {
        tcUtl_configBrgVirtualInterface(GPON_DEV_IFNAME,
          ifNamesP->devInterface, FALSE);
    }

    palRuleTrace("devIfc=%s, virtIfc=%s\n",
      ifNamesP->devInterface, ifNamesP->vlanInterface);

    /*
     * [MIB_RESET_PERF] During MIB reset, the deferred flush is
     * issued by owpal_tcrule_flushAllCmds() after deleteOmciMib()
     * completes. owpal_tcrule_teardownAniIf() adds no TC commands
     * — only an ip link del (via the IP batch) — so this guard has
     * no TC effect but prevents an empty tc -f process fork per GEM.
     */
    if (isPalOmciMibResetInProgress() != TRUE)
    {
        flushTcCmds();
    }
}

/*****************************************************************************
*  FUNCTION:  owpal_tcrule_flushAllCmds
*  PURPOSE:   Flush all TC and IP commands deferred during MIB reset.
*  PARAMETERS:
*      None.
*  RETURNS:
*      None.
*  NOTES:
*      [MIB_RESET_PERF] Called twice per MIB reset, each time draining
*      a different IP batch:
*
*      1st call (end of mwLL_deleteAllRules()):
*        - Flushes 'ip link del ethX.Y' commands batched during the
*          GEM/UNI teardown traversal (UNI virtual sub-interfaces).
*        - Re-adds all physical ETH UNI ports to br0, replacing the
*          per-pair palUtil_addIfToLanBrg() calls guarded out in
*          owpal_tcrule_deleteUniTagRulesAndIf().
*
*      2nd call (after deleteOmciMib() in mwLL_mibreset()):
*        - Flushes 'ip link del gpon0.X' commands batched during ANI
*          teardowns in owpal_tcrule_teardownAniIf().
*        - Bridge restore runs again but is a no-op: ports are already
*          in br0 from the 1st call, so brctl addif returns an error
*          but leaves the bridge state unchanged.
*
*      TC is always flushed before IP: TC rules referencing virtual
*      interfaces must be removed before those interfaces are deleted.
*      On the MIB reset path the TC batch is empty (cleared by
*      owpal_tcrule_deleteAllRules() at the start of
*      mwLL_deleteAllRules()), so flushTcCmds() is a no-op but the
*      TC-before-IP ordering must be preserved.
*****************************************************************************/
void owpal_tcrule_flushAllCmds(void)
{
    if (isPalOmciMibResetInProgress() == TRUE)
    {
        owpal_tcrule_restoreEthUniBridgeMembership();
    }

    /* Always flush TC before IP. */
    flushTcCmds();
    flushIpCmds();
}

/*****************************************************************************
*  FUNCTION:  restoreEthUniToBridge
*  PURPOSE:   Callback for palUtil_traverseOmciManagedEthPorts().
*             Re-add one physical ETH UNI interface to the default LAN bridge.
*  PARAMETERS:
*      uniPortP - UNI port descriptor (unused).
*      ifNameP - interface name, e.g. "eth0".
*  RETURNS:
*      None.
*  NOTES:
*      None.
*****************************************************************************/
static void restoreEthUniToBridge(OmciUniTp_t *uniPortP __attribute__((unused)),
  char *ifNameP)
{
    palUtil_addIfToLanBrg(ifNameP);
}

/*****************************************************************************
*  FUNCTION:  owpal_tcrule_restoreEthUniBridgeMembership
*  PURPOSE:   Re-add every physical ETH UNI port to the default LAN bridge
*             after a MIB reset teardown traversal.
*  PARAMETERS:
*      None.
*  RETURNS:
*      None.
*  NOTES:
*      During provisioning, createPhyUniTagRules() removes each physical ETH
*      port from the default bridge (palUtil_removeIfFromLanBrg) when the
*      first GEM/UNI pair is created for that port. The per-pair
*      palUtil_addIfToLanBrg() calls inside owpal_tcrule_deleteUniTagRulesAndIf()
*      are therefore not redundant — they restore the ports during individual
*      pair deletion. During MIB reset those per-pair calls are guarded out
*      to avoid N_gem repeated system() calls per port; this function issues
*      exactly one brctl addif per physical port instead.
*****************************************************************************/
void owpal_tcrule_restoreEthUniBridgeMembership(void)
{
    palUtil_traverseOmciManagedEthPorts(restoreEthUniToBridge);
}

/*****************************************************************************
*  FUNCTION:  owpal_tcrule_deleteAniTagRulesByGem
*  PURPOSE:   Delete ANI-side rules (both GPON_DEV_IFNAME and other chains)
*             for the given GEM.
*  PARAMETERS:
*      aniPortP - pointer to the ANI-side(GEM) port.
*  RETURNS:
*      BcmRet.
*  NOTES:
*      None.
*****************************************************************************/
BcmRet owpal_tcrule_deleteAniTagRulesByGem(OmciPhyInfo_t *aniPortP)
{
    /*
     * [MIB_RESET_PERF] In MIB reset, rules are also deleted by
     * owpal_tcrule_deleteAllRules(); skip here for better
     * performance.
     */
    if (isPalOmciMibResetInProgress() != TRUE)
    {
        tcUtl_delAniTagRulesByGem(aniPortP);

        flushTcCmds();
    }

    return BCMRET_SUCCESS;
}

/*****************************************************************************
*  FUNCTION:  owpal_tcrule_createVlanFlowsAction
*  PURPOSE:   Create actual VLAN flows.
*  PARAMETERS:
*      infoP - rx/tx VLAN interface pair.
*  RETURNS:
*      None.
*  NOTES:
*      None.
*****************************************************************************/
void owpal_tcrule_createVlanFlowsAction(const OmciAniUniIfPair *infoP)
{
    palRuleTrace("%p\n", infoP);

    flushTcCmds();
    setOffloadTrigger();
}

/*****************************************************************************
*  FUNCTION:  owpal_tcrule_deleteAllRules
*  PURPOSE:   Delete all OMCI-maintained rules.
*  PARAMETERS:
*      None.
*  RETURNS:
*      None.
*  NOTES:
*      None.
*****************************************************************************/
void owpal_tcrule_deleteAllRules(void)
{
#ifdef DMP_X_BROADCOM_COM_GPONRG_OMCI_FULL_1
    /*
     * Tear down the veip interface first, so that the ongoing traffic will
     * not leak into the network during the de-configuration process.
     * This can be also applied to the Ethernet UNI ports in the SFU mode.
     * But a better approach is to have a separate function (not mixed with
     * rule handling) that handles ifDown (before MIB Reset) and ifUp
     * (according to the default behavior after MIB Reset).
     */
    owpal_ifDown(GPON_WAN_IF_NAME);
#endif /* DMP_X_BROADCOM_COM_GPONRG_OMCI_FULL_1 */

    /* Also tear down the gpon interface for the same reason above. */
    owpal_ifDown(GPON_DEF_IFNAME);

    clearTcRulesOnDevs();
    initTcRulesOnDevs();

    flushTcCmds();
    setOffloadTrigger();

    palRuleTrace("\n");
}

/*****************************************************************************
*  FUNCTION:  owpal_tcrule_printSummary
*  PURPOSE:   Dump a summary of OMCI-maintained rules.
*  PARAMETERS:
*      None.
*  RETURNS:
*      None.
*  NOTES:
*      A dummy function, as there is no need for OMCISDK to track and
*      maintain Linux tc-based rules.
*****************************************************************************/
void owpal_tcrule_printSummary(void)
{
    palRuleTrace("\n");
}

/*****************************************************************************
*  FUNCTION:  owpal_tcrule_printDetails
*  PURPOSE:   Dump details of OMCI-maintained rules.
*  PARAMETERS:
*      None.
*  RETURNS:
*      None.
*  NOTES:
*      None.
*****************************************************************************/
void owpal_tcrule_printDetails(void)
{
    tcUtl_dumpAllRules();
}

