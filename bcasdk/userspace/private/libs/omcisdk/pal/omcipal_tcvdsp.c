/***********************************************************************
 *
 *  Copyright (c) 2026 Broadcom
 *  All Rights Reserved
 *
<:label-BRCM:2026:proprietary:omcid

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
*      OMCI vendor-specific TC rule helpers.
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


/* ---- Public Functions -------------------------------------------------- */

#ifdef OMCIWA_ADD_VENDOR_SPECIFIC_DS_RULES

/*****************************************************************************
*  FUNCTION:  tcVdsp_addDsRulesOnAni
*  PURPOSE:   Add vendor-specific downstream rules for each GEM port:
*             1) Pass downstream untagged traffic.
*             2) Pass downstream priority tagged (VID = 0) traffic.
*  PARAMETERS:
*      aniPortP - pointer to the ANI-side(GEM) port.
*      aniInfoP - pointer to the ANI-side(GEM) data.
*      uniPortP - pointer to the UNI port.
*      uniInfoP - pointer to the UNI-side data.
*      ruleIdxP - pointer to the OMCI rule index. The caller must add these
*        two rules after every other (isDefaultRule = FALSE) ANI-side rule
*        for this GEM port, so their ruleIdx keeps them below explicit
*        classification rules while still ranking above the
*        isDefaultRule = TRUE fwdOper-driven true-default rules.
*  RETURNS:
*      None.
*  NOTES:
*      For OMCIWA_ADD_VENDOR_SPECIFIC_DS_RULES.
*      These two rules are unconditional: forwardOperation-driven discard
*      does not apply to downstream untagged or priority (VID = 0) tagged
*      traffic here.
*      There is no corresponding upstream rule added by this function;
*      addDefaultUsDsFlows() (called separately, per branch) still adds
*      the fwdOper-driven upstream/downstream default rules - including
*      for untagged and tagged frames - but at a lower tc match priority,
*      so it only takes effect for traffic these two rules don't already
*      cover.
*****************************************************************************/
void tcVdsp_addDsRulesOnAni(OmciPhyInfo_t *aniPortP,
  OmciAniInfo_t *aniInfoP, OmciUniTp_t *uniPortP, OmciUniInfo_t *uniInfoP,
  UINT16 *ruleIdxP)
{
    OmciPathFlow_t pathFlow;
    UINT16 ruleIdx = *ruleIdxP;

    /* 1) Pass downstream untagged traffic. */
    initPathFlowData(pathFlow);
    setPathFlowDenyActionOnNbrOfTags(pathFlow, OMCI_FILTER_TYPE_UNTAG, FALSE);
    owpal_tcrule_addDsAniRuleWithPbitQueue(aniPortP, aniInfoP, ruleIdx,
      &pathFlow, uniPortP, uniInfoP, FALSE);
    ruleIdx++;

    /* 2) Pass downstream priority tagged (VID = 0) traffic. */
    initPathFlowData(pathFlow);
    setPathFlowDenyActionOnNbrOfTags(pathFlow, OMCI_FILTER_TYPE_SINGLE_TAG, FALSE);
    pathFlow.filter.vlan.inner.vid = 0;
    owpal_tcrule_addDsAniRuleWithPbitQueue(aniPortP, aniInfoP, ruleIdx,
      &pathFlow, uniPortP, uniInfoP, FALSE);
    ruleIdx++;

    *ruleIdxP = ruleIdx;
}

/*****************************************************************************
*  FUNCTION:  tcVdsp_addDsRulesOnUni
*  PURPOSE:   Insert rules related to downstream EAPOL traffic workaround.
*  PARAMETERS:
*      uniPortP - pointer to the UNI physical port.
*      uniInfoP - pointer to the UNI-side data.
*  RETURNS:
*      None.
*  NOTES:
*      Customer workaround: add rules for downstream EAPOL (0x888e) traffic:
*      1) 1-tagged (prio-tagged/tagged) EAPOL: pop VLAN tag and forward.
*      2) 0-tagged (untagged) EAPOL: forward untagged.
*****************************************************************************/
void tcVdsp_addDsRulesOnUni(OmciUniTp_t *uniPortP, OmciUniInfo_t *uniInfoP)
{
    char *devIfNameP = uniInfoP->devInterface;
    char *virtIfNameP = uniInfoP->vlanInterface;
    OmciPathFlow_t pathFlow;

    /* 1-tagged EAPOL rule: pop VLAN tag. */
    initPathFlowData(pathFlow);
    pathFlow.filter.vlan.nbrOfTags = 1;
    setFlowEthTypeVal(pathFlow, OMCI_FILTER_ETHER_888E);
    OMCI_ADD_ETH_ACTION(&pathFlow, e_ETH_ACTION_POP_TAG);
    tcUtl_addSingleRuleOnUni(uniPortP, devIfNameP, virtIfNameP,
      OMCI_FLOW_DOWNSTREAM, OMCIPAL_RULETYPE_CUSTOM,
      0, &pathFlow);

    /* 0-tagged EAPOL rule: forward untagged. */
    initPathFlowData(pathFlow);
    pathFlow.filter.vlan.nbrOfTags = 0;
    setFlowEthTypeVal(pathFlow, OMCI_FILTER_ETHER_888E);
    tcUtl_addSingleRuleOnUni(uniPortP, devIfNameP, virtIfNameP,
      OMCI_FLOW_DOWNSTREAM, OMCIPAL_RULETYPE_CUSTOM,
      1, &pathFlow);
}
#endif /* OMCIWA_ADD_VENDOR_SPECIFIC_DS_RULES */
