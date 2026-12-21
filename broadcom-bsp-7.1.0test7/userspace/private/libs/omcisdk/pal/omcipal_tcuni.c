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
*      OMCI rule helper (simple/extended VLAN and multicast) functions
*      based on the Linux tc utility.
*
*****************************************************************************/

/* ---- Include Files ----------------------------------------------------- */

#include "owsvc_api.h"
#include "omcipal_util.h"
#include "omcipal_tcutil.h"
#include "omcipal_tcuni.h"
#include "omcipal_tcvdsp.h"


/* ---- Private Constants and Types --------------------------------------- */


/* ---- Macro API definitions --------------------------------------------- */

/*
 * Map OMCI rule index to Linux tc rule index. Space out Linux tc rule
 * index, so that extra rules may be added for some special cases.
 */
#define getTcRuleIdx(_i) (2 * _i)


/* ---- Private Function Prototypes --------------------------------------- */

static void addExtVlanTagRules(OmciUniTp_t *phyInfo, char *devIfNameP,
  char *virtIfNameP, OmciExtVlanTagOperInfo_t *extVlanCfgP,
  UINT8 defaultRuleMode, UINT8 appDsMode);


/* ---- Private Variables ------------------------------------------------- */


/* ---- Functions --------------------------------------------------------- */

/*****************************************************************************
*  FUNCTION:  addExtVlanTagRules
*  PURPOSE:   Add rules related to Extended VLAN ME.
*  PARAMETERS:
*      phyInfo - pointer to the physical port information.
*      devIfNameP - "real" device interface name.
*      extVlanCfgP - pointer to EXT VLAN config data.
*      defaultRuleMode - whether default rule is applied in us/ds direction.
*      appDsMode - downstream mode to apply.
*  RETURNS:
*      None.
*  NOTES:
*      None.
*****************************************************************************/
static void addExtVlanTagRules(OmciUniTp_t *phyInfo, char *devIfNameP,
  char *virtIfNameP, OmciExtVlanTagOperInfo_t *extVlanCfgP,
  UINT8 defaultRuleMode, UINT8 appDsMode)
{
    OmciPathFlow_t pathFlowUs = {0}, pathFlowDs = {0}, pathFlowDs2 = {0};
    OmciExtVlanTagOper_t *tagRuleP = NULL;
    UINT32 defaultActionNum = 0;
    UINT8 stdDsMode = getStdDsMode(appDsMode);
    UINT8 extDsMode = getExtDsMode(appDsMode);
    UINT16 ruleIdxStart = 0;
    UINT32 i = 0;
    BcmRet ret = BCMRET_SUCCESS;

    /* Placeholder: setTpidTableWithExtVlanTpid(). */

    for (i = 0; i < extVlanCfgP->numberOfEntries; i++)
    {
        tagRuleP = &(extVlanCfgP->pTagOperTbl[i]);

        /* Do nothing if remove type is to discard frame. */
        if (tagRuleP->removeType == OMCI_TREATMENT_DISCARD_FRAME)
        {
            continue;
        }

        if (tagRuleP->isDefaultTagRule == TRUE)
        {
            defaultActionNum++;

            /*
             * Do nothing in the upstream direction, if the local setting
             * is not to install default rules. The downstream rule depends
             * on the downstreamMode value.
             */
            if (extVlanDefaultRuleModeUsEnabled(defaultRuleMode) != TRUE)
            {
                continue;
            }
        }

        initPathFlowData(pathFlowUs);
        initPathFlowData(pathFlowDs);

        /*
         * Invoke the OMCI rule parser callback function, use stdDsMode that
         * has reflected the local setting.
         */
        ret = palExtractPathFlows(extVlanCfgP->inputTpid,
          extVlanCfgP->outputTpid, stdDsMode, FALSE, tagRuleP,
          OMCI_DONT_CARE, NULL, OMCI_DONT_CARE,
          &pathFlowUs, &pathFlowDs);
        if (ret == BCMRET_SUCCESS)
        {
            /* Config rules in the US direction. */
            tcUtl_addSingleRuleOnUni(phyInfo, devIfNameP, virtIfNameP,
              OMCI_FLOW_UPSTREAM, OMCIPAL_RULETYPE_NORMAL,
              getTcRuleIdx(i), &pathFlowUs);

            /*
             * Special handling for filter on PPPoE case. When OMCI defines
             * filter etherType PPPoE, two Linux tc rules are needed:
             * filter on 0x8863 (done by the above code), and filter on
             * 0x8864 (done by the following code to add an additional rule).
             */
            if (getFlowEthTypeVal(pathFlowUs) == OMCI_FILTER_ETHER_8863)
            {
                /*
                 * OK to modify pathFlowUs directly, as it is not
                 * used afterwards.
                 */
                setFlowEthTypeVal(pathFlowUs, OMCI_FILTER_ETHER_8864);
                tcUtl_addSingleRuleOnUni(phyInfo, devIfNameP, virtIfNameP,
                  OMCI_FLOW_UPSTREAM, OMCIPAL_RULETYPE_NORMAL,
                  getTcRuleIdx(i) + 1, &pathFlowUs);
            }

            /*
             * Config rules in the DS direction. Do nothing if it is an
             * upstream default rule.
             */
            if (tagRuleP->isDefaultTagRule != TRUE)
            {
                tcUtl_addSingleRuleOnUni(phyInfo, devIfNameP, virtIfNameP,
                  OMCI_FLOW_DOWNSTREAM, OMCIPAL_RULETYPE_NORMAL,
                  getTcRuleIdx(i), &pathFlowDs);
            }
        }
    }

    /* VOSF: Config additional rules in the DS direction. */
    if (extDsMode == OMCI_XVLAN_DOWNSTREAM_VIDF)
    {
        ruleIdxStart = 2 * extVlanCfgP->numberOfEntries;

        for (i = 0; i < extVlanCfgP->numberOfEntries; i++)
        {
            tagRuleP = &(extVlanCfgP->pTagOperTbl[i]);

            /* Do nothing for a default or discard upstream rule. */
            if ((tagRuleP->removeType == OMCI_TREATMENT_DISCARD_FRAME) ||
              (tagRuleP->isDefaultTagRule == TRUE))
            {
                continue;
            }

            initPathFlowData(pathFlowUs);
            initPathFlowData(pathFlowDs2);

            ret = palExtractPathFlows(extVlanCfgP->inputTpid,
              extVlanCfgP->outputTpid, extDsMode, FALSE, tagRuleP,
              OMCI_DONT_CARE, NULL, OMCI_DONT_CARE,
              &pathFlowUs, &pathFlowDs2);
            if (ret == BCMRET_SUCCESS)
            {
                tcUtl_addSingleRuleOnUni(phyInfo, devIfNameP,
                  virtIfNameP, OMCI_FLOW_DOWNSTREAM,
                  OMCIPAL_RULETYPE_NORMAL,
                  getTcRuleIdx(i) + ruleIdxStart,
                  &pathFlowDs2);
            }
        }
    }

    /* Set up default downstream rule if enabled in the local setting. */
    if ((extVlanCfgP->numberOfEntries > 0) &&
      ((isExtVlanDsModeDefaultPass(stdDsMode, defaultRuleMode) == TRUE) ||
       (isExtVlanDsModeDefaultPass(extDsMode, defaultRuleMode) == TRUE) ||
      (isExtVlanDsRuleEmptyInInverseMode((*extVlanCfgP), defaultActionNum)
      == TRUE)))
    {
        tcUtl_setBaseChainDefaultRuleOnUni(phyInfo, devIfNameP, virtIfNameP,
          OMCI_FLOW_DOWNSTREAM, OWPAL_FLOW_ACTION_ACCEPT,
          TC_PREF_UNIDS_DEFAULT);
    }
    else
    {
        tcUtl_setBaseChainDefaultRuleOnUni(phyInfo, devIfNameP, virtIfNameP,
          OMCI_FLOW_DOWNSTREAM, OWPAL_FLOW_ACTION_DROP,
          TC_PREF_UNIDS_DEFAULT);
    }

    /*
     * Set up an explicit lowest priority upstream rule to drop
     * unmatched frames.
     */
    tcUtl_setBaseChainDefaultRuleOnUni(phyInfo, devIfNameP, virtIfNameP,
      OMCI_FLOW_UPSTREAM, OWPAL_FLOW_ACTION_DROP, TC_PREF_UNIUS_UNMATCH);

    palRuleTrace("uniPort(%d,%u), devIfc=%s, virtIfc=%s, defaultRuleMode=%u, "
      "appDsMode=%u, stdDsMode=%u, extDsMode=%u\n",
      phyInfo->phyType, phyInfo->phyId,
      CHECK_INTF_PTR(devIfNameP),
      CHECK_INTF_PTR(virtIfNameP),
      defaultRuleMode, appDsMode,
      stdDsMode, extDsMode);
}

/*****************************************************************************
*  FUNCTION:  addUsIgmpRules
*  PURPOSE:   Insert rules related to "upstream IGMP TCI".
*  PARAMETERS:
*      uniPortP - pointer to the UNI physical port.
*      devIfNameP - "real" device interface name.
*      virtIfNameP - virtual interface name related to devIfNameP.
*      usMcastType - Upstream IGMP tag control code point.
*      usMcastTci - Upstream IGMP TCI.
*  RETURNS:
*      None.
*  NOTES:
*      None.
*****************************************************************************/
static void addUsIgmpRules(OmciUniTp_t *uniPortP, char *devIfNameP,
  char *virtIfNameP, UINT8 usMcastType, UINT16 usMcastTci)
{
    OmciPathFlow_t pathFlow = {0};
    UINT8 tagIdx;

    if (usMcastType == OMCI_MCAST_US_TAG_NONE)
    {
        omciLog_debug("uniPort(%d,%u), devIfc=%s. Do nothing",
          uniPortP->phyType, uniPortP->phyId, CHECK_INTF_PTR(devIfNameP));
        return;
    }

    /*
     * Add upstream rules for 0-tagged and 1-tagged IGMP frames. Note that
     * 2-tagged IGMP at UNI is excluded, as such use case is not seen in
     * an IGMP-controlled multicast environment.
     */
    for (tagIdx = 0; tagIdx < OMCI_FILTER_TYPE_DOUBLE_TAG; tagIdx++)
    {
        initPathFlowData(pathFlow);

        if (flowUtl_extractUsIgmpPathFlow(tagIdx, usMcastType, usMcastTci,
          &pathFlow) == BCMRET_SUCCESS)
        {
            tcUtl_addSingleRuleOnUni(uniPortP, devIfNameP, virtIfNameP,
              OMCI_FLOW_UPSTREAM, OMCIPAL_RULETYPE_IGMPMLD,
              tagIdx, &pathFlow);
        }
    }
}

/*****************************************************************************
*  FUNCTION:  addSingleUniDsIgmpMcastTagRule
*  PURPOSE:   Insert rules related to "downstream IGMP and multicast TCI".
*  PARAMETERS:
*      uniPortP - pointer to the UNI physical port.
*      devIfNameP - "real" device interface name.
*      virtIfNameP - virtual interface name related to devIfNameP.
*      ruleType - A "normal" or "multicast" rule.
*      ruleIdx - OMCI rule index.
*      tagNum - Number of VLAN tags.
*      dsTagType - "downstream IGMP and multicast TCI" opcode.
*      isIgmp - the rule is applied to IGMP/MLD (true) or multicast (false).
*      mcastAniVid - ANI VLAN ID from dynamic ACL.
*      dsMcastTci - "downstream IGMP and multicast TCI" VLAN tag value.
*  RETURNS:
*      None.
*  NOTES:
*      None.
*****************************************************************************/
static void addSingleUniDsIgmpMcastTagRule(OmciUniTp_t *uniPortP,
  char *devIfNameP, char *virtIfNameP, OmciPalVlanRuleType ruleType,
  UINT16 ruleIdx, UINT8 tagNum, UINT8 dsTagType, UBOOL8 isIgmp,
  UINT16 mcastAniVid, UINT16 dsMcastTci)
{
    OmciPathFlow_t pathFlowDs = {0};
    BcmRet ret = BCMRET_SUCCESS;

    initPathFlowData(pathFlowDs);

    ret = flowUtl_extractDsIgmpMcastPathFlow(tagNum, dsTagType, isIgmp,
      mcastAniVid, dsMcastTci, &pathFlowDs);
    if (ret == BCMRET_SUCCESS)
    {
        tcUtl_addSingleRuleOnUni(uniPortP, devIfNameP, virtIfNameP,
          OMCI_FLOW_DOWNSTREAM, ruleType, ruleIdx, &pathFlowDs);
    }

    palRuleTrace("uniPort(%d,%u), devIfc=%s, virtIfc=%s\n",
      uniPortP->phyType, uniPortP->phyId, CHECK_INTF_PTR(devIfNameP),
      CHECK_INTF_PTR(virtIfNameP));
}

/*****************************************************************************
*  FUNCTION:  addDsIgmpRules
*  PURPOSE:   Insert rules related to "downstream IGMP and multicast TCI".
*  PARAMETERS:
*      uniPortP - pointer to the UNI physical port.
*      devIfNameP - "real" device interface name.
*      virtIfNameP - virtual interface name related to devIfNameP.
*      dsTagType - "downstream IGMP and multicast TCI" opcode.
*      dsMcastTci - "downstream IGMP and multicast TCI" VLAN tag value.
*  RETURNS:
*      None.
*  NOTES:
*      None.
*****************************************************************************/
static void addDsIgmpRules(OmciUniTp_t *uniPortP, char *devIfNameP,
  char *virtIfNameP, UINT8 dsTagType, UINT16 dsMcastTci)
{
    UINT8 tagIdx;

    if (dsTagType == OMCI_MCAST_DS_TAG_NONE)
    {
        omciLog_debug("uniPort(%d,%u), devIfc=%s. Do nothing",
          uniPortP->phyType, uniPortP->phyId, CHECK_INTF_PTR(devIfNameP));
        return;
    }

    /*
     * Add downstream rules for 0-tagged and 1-tagged IGMP frames. Note that
     * 2-tagged IGMP at UNI is excluded, as such use case is not seen in
     * an IGMP-controlled multicast environment.
     */
    for (tagIdx = 0; tagIdx < OMCI_FILTER_TYPE_DOUBLE_TAG; tagIdx++)
    {
        addSingleUniDsIgmpMcastTagRule(uniPortP, devIfNameP, virtIfNameP,
          OMCIPAL_RULETYPE_IGMPMLD, tagIdx, tagIdx, dsTagType, TRUE,
          (UINT16)OMCI_DONT_CARE, dsMcastTci);
    }
}

/*****************************************************************************
*  FUNCTION:  tcRule_addUniDsIgmpMcastTagRules
*  PURPOSE:   Insert rules related to "downstream IGMP and multicast TCI".
*  PARAMETERS:
*      uniPortP - pointer to the UNI physical port.
*      devIfNameP - "real" device interface name.
*      virtIfNameP - virtual interface name related to devIfNameP.
*      ruleIdx - OMCI rule index.
*      tagNum - Number of VLAN tags.
*      dsTagType - "downstream IGMP and multicast TCI" opcode.
*      isIgmp - the rule is applied to IGMP/MLD (true) or multicast (false).
*      mcastAniVid - ANI VLAN ID from dynamic ACL.
*      dsMcastTci - "downstream IGMP and multicast TCI" VLAN tag value.
*  RETURNS:
*      None.
*  NOTES:
*      None.
*****************************************************************************/
void tcRule_addUniDsIgmpMcastTagRules(OmciUniTp_t *uniPortP, char *devIfNameP,
  char *virtIfNameP, UINT16 ruleIdx, UINT8 tagNum, UINT8 dsTagType,
  UBOOL8 isIgmp, UINT16 mcastAniVid, UINT16 dsMcastTci)
{
    if (dsTagType == OMCI_MCAST_DS_TAG_NONE)
    {
        omciLog_debug("uniPort(%d,%u), devIfc=%s. Do nothing",
          uniPortP->phyType, uniPortP->phyId, CHECK_INTF_PTR(devIfNameP));
        return;
    }

    addSingleUniDsIgmpMcastTagRule(uniPortP, devIfNameP, virtIfNameP,
      OMCIPAL_RULETYPE_MCAST, ruleIdx, tagNum, dsTagType, isIgmp,
      mcastAniVid, dsMcastTci);

    flushTcCmds();
}

/*****************************************************************************
*  FUNCTION:  tcRule_addUniTagRules
*  PURPOSE:   Insert tagging rules on an UNI-type interface (ETH, VEIP,
*             IP host, etc.)
*  PARAMETERS:
*      uniPortP - pointer to the UNI physical port.
*      uniInfoP - pointer to the UNI-side data.
*  RETURNS:
*      None.
*  NOTES:
*      None.
*****************************************************************************/
void tcRule_addUniTagRules(OmciUniTp_t *uniPortP, OmciUniInfo_t *uniInfoP)
{
    char *devIfNameP = uniInfoP->devInterface;
    char *virtIfNameP = uniInfoP->vlanInterface;

    if ((isIfNameValid(devIfNameP) != TRUE) ||
      (isIfNameValid(virtIfNameP) != TRUE))
    {
        omciLog_error("Invalid DEV or VLAN interface name");
        goto out;
    }

    /*
     * Create upstream IGMP rules with higher priority than the Extended
     * VLAN rules.
     */
    if (isUniUsMcastTciExist(uniInfoP) == TRUE)
    {
        UINT8 usMcastType = getUniUsMcastType(uniInfoP);
        UINT16 usMcastTci = getUniUsMcastTci(uniInfoP);

        if (usMcastType != OMCI_MCAST_US_TAG_NONE)
        {
            addUsIgmpRules(uniPortP, devIfNameP, virtIfNameP,
              usMcastType, usMcastTci);
        }
    }

    /*
     * Create downstream IGMP rules (not associated with multicast GEM).
     */
    if (isUniDsMcastTciExist(uniInfoP) == TRUE)
    {
        OmciDsMcastTciInfo_t *dsMcastTciCfgP = getUniDsMcastTciCfg(uniInfoP);

        addDsIgmpRules(uniPortP, devIfNameP, virtIfNameP,
          dsMcastTciCfgP->dsTagType, dsMcastTciCfgP->dsMcastTci);
    }

    /* Set up DSCP to Pbit mapping table rules. */
    if (isUniDscpToPbitExist(uniInfoP) == TRUE)
    {
        tcUtl_setUsDscp2PbitRulesOnUni(uniPortP, uniInfoP);
    }
    else
    {
        tcUtl_clearUsDscp2PbitRulesOnUni(uniPortP, uniInfoP);
    }

    if (isUniExtVlanExist(uniInfoP) == TRUE)
    {
        UINT8 defaultRuleMode;
        OmciExtVlanTagOperInfo_t *extVlanCfgP = NULL;
        UINT8 appDsMode;

        extVlanCfgP = &(uniInfoP->omciUniCfg.extVlanCfg);
        defaultRuleMode = getUniExtVlanDefaultRuleModeCfg(uniInfoP);
        appDsMode = getExtVlanApplyDsMode(extVlanCfgP->downstreamMode,
          getUniExtVlanLocalDsModeCfg(uniInfoP));

        /* Create Extended VLAN rules. */
        addExtVlanTagRules(uniPortP, devIfNameP, virtIfNameP,
          extVlanCfgP, defaultRuleMode, appDsMode);
    }
    else if (isUniSimpleVlanExist(uniInfoP) == TRUE)
    {
        /* Placeholder: to configure simple VLAN ME rules. */
    }
    else
    {
        /*
         * In case neither Extended or Simple VLAN exists on the UNI, create
         * default rules to accept traffic on both directions.
         */
        tcUtl_setBaseChainDefaultRuleOnUni(uniPortP, devIfNameP, virtIfNameP,
          OMCI_FLOW_UPSTREAM, OWPAL_FLOW_ACTION_ACCEPT,
          TC_PREF_UNIUS_DEFAULT);
        tcUtl_setBaseChainDefaultRuleOnUni(uniPortP, devIfNameP, virtIfNameP,
          OMCI_FLOW_DOWNSTREAM, OWPAL_FLOW_ACTION_ACCEPT,
          TC_PREF_UNIDS_DEFAULT);
    }

#ifdef OMCIWA_ADD_VENDOR_SPECIFIC_DS_RULES
    /* Add downstream vendor-specific rules. */
    tcVdsp_addDsRulesOnUni(uniPortP, uniInfoP);
#endif /* OMCIWA_ADD_VENDOR_SPECIFIC_DS_RULES */

out:
    palRuleTrace("uniPort(%d,%u), devIfc=%s, virtIfc=%s\n",
      uniPortP->phyType, uniPortP->phyId, CHECK_INTF_PTR(devIfNameP),
      CHECK_INTF_PTR(virtIfNameP));

    flushTcCmds();
}

