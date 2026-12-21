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
*      Simple/Extended VLAN, 802.1p Mapper and VLAN Tagging Filter ME
*      parsing functions.
*
*****************************************************************************/

/* ---- Include Files ----------------------------------------------------- */

#include <stdlib.h>
#include "owsvc_api.h"
#include "me_handlers.h"


/* ---- Private Constants and Types --------------------------------------- */

/* List of Extended VLAN rules. */
typedef struct
{
    UINT32 ruleNum;                     /* Number of retrieved rules. */
    UINT32 ruleMax;                     /* Max entries in tagRulesP. */
    OmciExtVlanTagOper_t *tagRulesP;    /* Input buffer. */
} OmciExtVlanRuleList;


/* ---- Macro API definitions --------------------------------------------- */

#define getRuleTypeName(t) filterType[t]
#define getPbitStr(p) (p >= OMCI_FILTER_PRIO_NONE) ? "-" : pbitName[p]


/* ---- Private Function Prototypes --------------------------------------- */

static UINT32 getFieldFromWord(UINT32 word, UINT8 startBit, UINT8 len);
static void getTagRuleInfo(const UINT8 *tagRule, OmciExtVlanTagOper_t *tagOper);
static CmsRet getExtVlanOperInfo(UINT32 meId, OmciExtVlanTagOperInfo_t
  *pTagOperInfo);
static CmsRet allocTagTable(void **pTable, UINT32 entrySize,
  UINT32 numberOfEntries);
static int extVlanRfvtoTableCmpFunc(const void *a0P, const void *a1P);
static int extVlanWriteSeqCmpFunc(const void *a0P, const void *a1P);
static CmsRet swapTagRules(OmciExtVlanTagOper_t *tagRules, UINT32 counter,
  UINT32 *defaultRuleNumP);
static CmsRet getTagRules(UINT32 meId, OmciExtVlanTagOper_t *tagRules,
  UINT32 max, UINT32 *defaultRuleNumP);
static UINT32 getFieldFromHalfWord(UINT16 halfWord, UINT8 startBit, UINT8 len);
static CmsRet getTagFilters(VlanTaggingFilterDataObject *vtfObjP,
  OmciVlanTciFilterInfo_t *pVlanTciFilterInfo);
static UBOOL8 isExtVlanDefaultFilterRuleLoose(
  const OmciExtVlanTagOper_t *pExtVlanTag);
static UBOOL8 isExtVlanDefaultFilterRuleStrict(
  const OmciExtVlanTagOper_t *pExtVlanTag);
static UINT8 mapDscpToPbit(const UINT8 *inDscp, UINT32 pos);
static UBOOL8 mapDscpListToPbitList(const UINT8 *inDscp, UINT8 *outPbit);


/* ---- Private Variables ------------------------------------------------- */

static char *filterType[] = {"untagged", "single-tagged", "double-tagged"};
static char *pbitName[] = {"0", "1", "2", "3", "4", "5", "6", "7"};


/* ---- Functions --------------------------------------------------------- */

/*****************************************************************************
*  FUNCTION:  getFieldFromWord
*  PURPOSE:   Get field value.
*  PARAMETERS:
*      word - has bit layout as following: 31.30.29.28.27.26.25.......1.0
*      startBit - field has start bit that can be at any index number from
*        0 to 31.
*      len - number of bits in field.
*  RETURNS:
*      Field value.
*  NOTES:
*      None.
*****************************************************************************/
static UINT32 getFieldFromWord(UINT32 word, UINT8 startBit, UINT8 len)
{
    UINT32 val = 0;

    val = (word << (31 - startBit));
    val = (val >> (32 - len));

    return val;
}

/*****************************************************************************
*  FUNCTION:  getTagRuleInfo
*  PURPOSE:   Get Ext VLAN tagging rule info.
*  PARAMETERS:
*      tagRule - raw tagging rule, array of OMCI_TAGGING_RULE_SIZE (16) bytes.
*      tagOper - pointer to OmciExtVlanTagOper_t with extracted info.
*  RETURNS:
*      None.
*  NOTES:
*      The hexstring in OMCI MIB is stored in network order. The byte order
*      conversion may be needed after omciUtl_hexStringToBinaryBuf(), it is
*      case-by-case based.
*****************************************************************************/
static void getTagRuleInfo(const UINT8 *tagRule, OmciExtVlanTagOper_t *tagOper)
{
    UINT32 outerFilter = 0, innerFilter = 0;
    UINT32 outerTreatment = 0, innerTreatment = 0;

    memcpy(&outerFilter, &tagRule[OMCI_OUTER_FILTER_START], OMCI_FILTER_LEN);
    outerFilter = OMCI_NTOHL(&outerFilter);
    memcpy(&innerFilter, &tagRule[OMCI_INNER_FILTER_START], OMCI_FILTER_LEN);
    innerFilter = OMCI_NTOHL(&innerFilter);
    memcpy(&outerTreatment, &tagRule[OMCI_OUTER_TREATMENT_START],
      OMCI_TREATMENT_LEN);
    outerTreatment = OMCI_NTOHL(&outerTreatment);
    memcpy(&innerTreatment, &tagRule[OMCI_INNER_TREATMENT_START],
      OMCI_TREATMENT_LEN);
    innerTreatment = OMCI_NTOHL(&innerTreatment);

    tagOper->outer.filter.prio = getFieldFromWord(outerFilter,
      OMCI_FILTER_PRIO_START, OMCI_FILTER_PRIO_LEN);
    tagOper->outer.filter.vlanId = getFieldFromWord(outerFilter,
      OMCI_FILTER_VLANID_START, OMCI_FILTER_VLANID_LEN);
    tagOper->outer.filter.tpid_de = getFieldFromWord(outerFilter,
      OMCI_FILTER_TPID_DE_START, OMCI_FILTER_TPID_DE_LEN);

    tagOper->inner.filter.prio = getFieldFromWord(innerFilter,
      OMCI_FILTER_PRIO_START, OMCI_FILTER_PRIO_LEN);
    tagOper->inner.filter.vlanId = getFieldFromWord(innerFilter,
      OMCI_FILTER_VLANID_START, OMCI_FILTER_VLANID_LEN);
    tagOper->inner.filter.tpid_de = getFieldFromWord(innerFilter,
      OMCI_FILTER_TPID_DE_START, OMCI_FILTER_TPID_DE_LEN);
    tagOper->etherType = getFieldFromWord(innerFilter,
      OMCI_FILTER_ETHER_TYPE_START, OMCI_FILTER_ETHER_TYPE_LEN);

    tagOper->removeType = getFieldFromWord(outerTreatment,
      OMCI_TREATMENT_REMOVE_START, OMCI_TREATMENT_REMOVE_LEN);
    tagOper->outer.treatment.prio = getFieldFromWord(outerTreatment,
      OMCI_TREATMENT_PRIO_START, OMCI_TREATMENT_PRIO_LEN);
    tagOper->outer.treatment.vlanId = getFieldFromWord(outerTreatment,
      OMCI_TREATMENT_VLANID_START, OMCI_TREATMENT_VLANID_LEN);
    tagOper->outer.treatment.tpid_de = getFieldFromWord(outerTreatment,
      OMCI_TREATMENT_TPID_DE_START, OMCI_TREATMENT_TPID_DE_LEN);

    tagOper->inner.treatment.prio = getFieldFromWord(innerTreatment,
      OMCI_TREATMENT_PRIO_START, OMCI_TREATMENT_PRIO_LEN);
    tagOper->inner.treatment.vlanId = getFieldFromWord(innerTreatment,
      OMCI_TREATMENT_VLANID_START, OMCI_TREATMENT_VLANID_LEN);
    tagOper->inner.treatment.tpid_de = getFieldFromWord(innerTreatment,
      OMCI_TREATMENT_TPID_DE_START, OMCI_TREATMENT_TPID_DE_LEN);

    if (tagOper->inner.filter.prio == OMCI_FILTER_IGNORE)
        tagOper->filterType = OMCI_FILTER_TYPE_UNTAG;
    else if (tagOper->outer.filter.prio == OMCI_FILTER_IGNORE)
        tagOper->filterType = OMCI_FILTER_TYPE_SINGLE_TAG;
    else
        tagOper->filterType = OMCI_FILTER_TYPE_DOUBLE_TAG;

    /* Check and set whether this is a default filter rule. */
    tagOper->isDefaultFilter = rutMib_isExtVlanDefaultFilterRule(tagOper);

#ifdef OMCIWA_IGNORE_EXTVLANME_DISCARDRULE
    if ((tagOper->isDefaultFilter == TRUE) &&
      (tagOper->removeType == OMCI_TREATMENT_DISCARD_FRAME))
    {
        tagOper->removeType = OMCI_TREATMENT_REMOVE_NONE;
    }
#endif /* OMCIWA_IGNORE_EXTVLANME_DISCARDRULE */

    /* Check and set whether this is a default tagging rule. */
    tagOper->isDefaultTagRule = rutMib_isExtVlanDefaultTagRule(tagOper);

    omciDebugPrint(OMCI_DEBUG_MODULE_VLAN, "===> getTagRuleInfo\n "
      "outer.filter.prio=%d,\touter.filter.vlanId=%d,\touter.filter.tpid_de=%d\n "
      "inner.filter.prio=%d,\tinner.filter.vlanId=%d,\tinner.filter.tpid_de=%d\n "
      "outer.treatment.prio=%d,\touter.treatment.vlanId=%d,\touter.treatment.tpid_de=%d\n "
      "inner.treatment.prio=%d,\tinner.treatment.vlanId=%d,\tinner.treatment.tpid_de=%d\n "
      "etherType=%d,\t\tremoveType=%d,\t\t\tfilterType=%d, isDefaultFilter=%d, "
      "isDefaultTagRule=%d\n\n",
      tagOper->outer.filter.prio, tagOper->outer.filter.vlanId,
      tagOper->outer.filter.tpid_de, tagOper->inner.filter.prio,
      tagOper->inner.filter.vlanId, tagOper->inner.filter.tpid_de,
      tagOper->outer.treatment.prio, tagOper->outer.treatment.vlanId,
      tagOper->outer.treatment.tpid_de, tagOper->inner.treatment.prio,
      tagOper->inner.treatment.vlanId, tagOper->inner.treatment.tpid_de,
      tagOper->etherType, tagOper->removeType, tagOper->filterType,
      tagOper->isDefaultFilter, tagOper->isDefaultTagRule);
}

/*****************************************************************************
*  FUNCTION:  getExtVlanOperInfo
*  PURPOSE:   Get EXT VLAN ME and copy the data to the given pExtTagOperInfo.
*  PARAMETERS:
*      xVlanMeId - Ext VLAN ME id.
*      pExtTagOperInfo - pointer to OmciExtVlanTagOper_t with extracted info.
*  RETURNS:
*      CmsRet.
*  NOTES:
*      None.
*****************************************************************************/
static CmsRet getExtVlanOperInfo(UINT32 xVlanMeId,
  OmciExtVlanTagOperInfo_t *pExtTagOperInfo)
{
    UBOOL8 found = FALSE;
    ExtendedVlanTaggingOperationConfigurationDataObject *xVlan = NULL;
    CmsRet ret = CMSRET_OBJECT_NOT_FOUND;

    /* Initialize numberOfEntries to 0. */
    pExtTagOperInfo->numberOfEntries = 0;

    found = mibWrapper_getObjByOidMeId(
      MDMOID_EXTENDED_VLAN_TAGGING_OPERATION_CONFIGURATION_DATA,
      xVlanMeId, (void**)&xVlan, NULL);
    if (found == TRUE)
    {
        pExtTagOperInfo->inputTpid = xVlan->inputTpid;
        pExtTagOperInfo->outputTpid = xVlan->outputTpid;
        pExtTagOperInfo->downstreamMode = xVlan->downstreamMode;
        pExtTagOperInfo->numberOfEntries =
          mibWrapper_getTableEntryNumByOidMeId(
          OID(xVlan), MEID(xVlan),
          MDMOID_RX_FRAME_VLAN_TAG_OPER_TABLE);
        rutMib_getDscpToPbitFromExtendedVlan(xVlan,
          &(pExtTagOperInfo->dscp2Pbits));
        mibWrapper_checkAndFreeObj(xVlan);
        ret = CMSRET_SUCCESS;
    }

    omciDebugPrint(OMCI_DEBUG_MODULE_VLAN,
      "===> getExtVlanOperInfo, xVlanMeId=%d, numberOfEntries=%d, ret=%d\n",
      xVlanMeId, pExtTagOperInfo->numberOfEntries, ret);

    return ret;
}

/*****************************************************************************
*  FUNCTION:  extVlanRfvtoTableCmpFunc
*  PURPOSE:   Compare two Extended VLAN RFVTO table entries for qsort().
*  PARAMETERS:
*      a0P - pointer to the first argument.
*      a1P - pointer to the second argument.
*  RETURNS:
*      Comparison result, it returns an integer less than, equal to, or
*      greater than zero if the first argument is considered to be
*      respectively less than, equal to, or greater than the second.
*  NOTES:
*      This comparison function uses parsed result in OmciExtVlanTagOper_t
*      instead of the first 8 bytes of the raw table entry content.
*****************************************************************************/
static int extVlanRfvtoTableCmpFunc(const void *a0P, const void *a1P)
{
    OmciExtVlanTagOper_t *p0 = (OmciExtVlanTagOper_t*)a0P;
    OmciExtVlanTagOper_t *p1 = (OmciExtVlanTagOper_t*)a1P;
    int result = 0;

    if (p0->outer.filter.prio != p1->outer.filter.prio)
    {
        result = (int)p0->outer.filter.prio - (int)p1->outer.filter.prio;
    }
    else if (p0->outer.filter.vlanId != p1->outer.filter.vlanId)
    {
        result = (int)p0->outer.filter.vlanId - (int)p1->outer.filter.vlanId;
    }
    else if (p0->outer.filter.tpid_de != p1->outer.filter.tpid_de)
    {
        result = (int)p0->outer.filter.tpid_de - (int)p1->outer.filter.tpid_de;
    }
    else if (p0->inner.filter.prio != p1->inner.filter.prio)
    {
        result = (int)p0->inner.filter.prio - (int)p1->inner.filter.prio;
    }
    else if (p0->inner.filter.vlanId != p1->inner.filter.vlanId)
    {
        result = (int)p0->inner.filter.vlanId - (int)p1->inner.filter.vlanId;
    }
    else if (p0->inner.filter.tpid_de != p1->inner.filter.tpid_de)
    {
        result = (int)p0->inner.filter.tpid_de - (int)p1->inner.filter.tpid_de;
    }
    else if (p0->etherType != p1->etherType)
    {
        result = (int)p0->etherType - (int)p1->etherType;
    }

    return result;
}

/*****************************************************************************
*  FUNCTION:  extVlanWriteSeqCmpFunc
*  PURPOSE:   Compare two Extended VLAN RFVTO table entries by write order
*             for qsort().
*  PARAMETERS:
*      a0P - pointer to the first argument.
*      a1P - pointer to the second argument.
*  RETURNS:
*      Comparison result: negative, zero, or positive if the first entry
*      was written before, at the same time as, or after the second.
*  NOTES:
*      writeSeq is populated via mibWrapper_getTaEntryWriteSeq() during
*      TA traversal.
*****************************************************************************/
static int extVlanWriteSeqCmpFunc(const void *a0P, const void *a1P)
{
    const OmciExtVlanTagOper_t *p0 = (const OmciExtVlanTagOper_t*)a0P;
    const OmciExtVlanTagOper_t *p1 = (const OmciExtVlanTagOper_t*)a1P;

    if (p0->writeSeq < p1->writeSeq)
    {
        return -1;
    }
    else if (p0->writeSeq > p1->writeSeq)
    {
        return 1;
    }

    return 0;
}

/*****************************************************************************
*  FUNCTION:  swapTagRules
*  PURPOSE:   Sort the Ext VLAN tagging rules based on the number of tags,
*             and put default rules to the end of the list.
*  PARAMETERS:
*      tagRules - pointer to OmciExtVlanTagOper_t with extracted info.
*      counter - size of tagRules list.
*      defaultRuleNumP - number of default rules parsed.
*  RETURNS:
*      CmsRet.
*  NOTES:
*      The priorities of non-default rules implemented in this function:
*        0-tagged > 1-tagged > 2-tagged.
*      There is no ambiguity or potential issue in the upstream direction,
*      as packets will be first classified based on the number of VLAN tags.
*      What should be noted is in case one 0-tagged rule and one 1-tagged rule
*      result in the same ANI-side VLAN (many-to-one situation), the 0-tagged
*      rule will be the first match, and its inverse operation will be used
*      in the downstream direction. This is an area G.988 may have ambiguity,
*      and there are different interpretations in the OLT implementations.
*      If needed, update this function with different sorting methods.
*
*      OMCI_RFVTO_SORT_NONE (write order):
*        Entries are always re-sorted by writeSeq via extVlanWriteSeqCmpFunc.
*        writeSeq is obtained from mibWrapper_getTaEntryWriteSeq().
*
*      OMCIWA_PRIORITIZE_DS_SINGLETAG_OVER_UNTAG_RULE:
*        Swaps the above priority to 1-tagged > 0-tagged > 2-tagged, for
*        deployments where the OLT expects the inverse of the 1-tagged rule,
*        rather than the 0-tagged rule, to apply in the downstream direction.
*****************************************************************************/
static CmsRet swapTagRules(OmciExtVlanTagOper_t *tagRules, UINT32 counter,
  UINT32 *defaultRuleNumP)
{
    OmciExtVlanTagOper_t *tagRulesSwapP = NULL;
    CmsRet ret = CMSRET_SUCCESS;
    UINT32 topIdx;
    UINT32 defaultRuleIdx;
    UINT32 defaultRuleNum = 0;
    UINT32 i;

    *defaultRuleNumP = 0;

    if (counter == 0)
    {
        omciLog_error("Invalid counter %d", counter);
        return CMSRET_INVALID_ARGUMENTS;
    }

    ret = allocTagTable((void**)&tagRulesSwapP,
      sizeof(OmciExtVlanTagOper_t), counter);
    if (ret != CMSRET_SUCCESS)
    {
        omciLog_error("allocTagTable() failed, counter %d, ret %d",
          counter, ret);
        return ret;
    }

    /* Sort the table according to the configured sort mode. */
    if (omciCfg_getExtVlanSortMode() == OMCI_RFVTO_SORT_FILTER)
    {
        omciLog_debug("Sort xvlan rfvto table by filter fields, counter=%u",
          counter);
        qsort(tagRules, counter, sizeof(OmciExtVlanTagOper_t),
          extVlanRfvtoTableCmpFunc);
    }
    else
    {
        /* OMCI_RFVTO_SORT_NONE: restore the OLT write order. */
        omciLog_debug("Restore xvlan rfvto write order, counter=%u",
          counter);
        qsort(tagRules, counter, sizeof(OmciExtVlanTagOper_t),
          extVlanWriteSeqCmpFunc);
    }

    topIdx = 0;

#if defined(OMCIWA_PRIORITIZE_DS_SINGLETAG_OVER_UNTAG_RULE)
    /*
     * Enable OMCIWA_PRIORITIZE_DS_SINGLETAG_OVER_UNTAG_RULE for certain
     * deployments where the inverse operation of 1-tagged rules needs to
     * have higher priority than 0-tagged rules in the downstream direction.
     */
    /* First check 1-tagged rules. */
    for (i = 0; i < counter; i++)
    {
        /* Count untagged, 1-tagged and 2-tagged default rules. */
        if (rutMib_isExtVlanDefaultFilterRule(&tagRules[i]) == TRUE)
        {
            defaultRuleNum++;
        }

        if (tagRules[i].filterType == OMCI_FILTER_TYPE_SINGLE_TAG)
        {
            memcpy(&tagRulesSwapP[topIdx], &tagRules[i],
              sizeof(OmciExtVlanTagOper_t));
            topIdx++;
        }
    }

    /* Then check untagged rules. */
    for (i = 0; i < counter; i++)
    {
        if (tagRules[i].filterType == OMCI_FILTER_TYPE_UNTAG)
        {
            memcpy(&tagRulesSwapP[topIdx], &tagRules[i],
              sizeof(OmciExtVlanTagOper_t));
            topIdx++;
        }
    }
#else /* OMCIWA_PRIORITIZE_DS_SINGLETAG_OVER_UNTAG_RULE */
    /* First check untagged rules. */
    for (i = 0; i < counter; i++)
    {
        /* Count untagged, 1-tagged and 2-tagged default rules. */
        if (rutMib_isExtVlanDefaultFilterRule(&tagRules[i]) == TRUE)
        {
            defaultRuleNum++;
        }

        if (tagRules[i].filterType == OMCI_FILTER_TYPE_UNTAG)
        {
            memcpy(&tagRulesSwapP[topIdx], &tagRules[i],
              sizeof(OmciExtVlanTagOper_t));
            topIdx++;
        }
    }

    /* Then check 1-tagged rules. */
    for (i = 0; i < counter; i++)
    {
        if (tagRules[i].filterType == OMCI_FILTER_TYPE_SINGLE_TAG)
        {
            memcpy(&tagRulesSwapP[topIdx], &tagRules[i],
              sizeof(OmciExtVlanTagOper_t));
            topIdx++;
        }
    }
#endif /* OMCIWA_PRIORITIZE_DS_SINGLETAG_OVER_UNTAG_RULE */

    /* Last check 2-tagged rules. */
    for (i = 0; i < counter; i++)
    {
        if (tagRules[i].filterType == OMCI_FILTER_TYPE_DOUBLE_TAG)
        {
            memcpy(&tagRulesSwapP[topIdx], &tagRules[i],
              sizeof(OmciExtVlanTagOper_t));
            topIdx++;
        }
    }

    /* Now check default rules and move them to bottom. */
    topIdx = 0;
    defaultRuleIdx = counter - defaultRuleNum;
    for (i = 0; i < counter; i++)
    {
        if (rutMib_isExtVlanDefaultFilterRule(&tagRulesSwapP[i]) != TRUE)
        {
            memcpy(&tagRules[topIdx], &tagRulesSwapP[i],
              sizeof(OmciExtVlanTagOper_t));
            topIdx++;
        }
        else
        {
            memcpy(&tagRules[defaultRuleIdx], &tagRulesSwapP[i],
              sizeof(OmciExtVlanTagOper_t));
            defaultRuleIdx++;
        }
    }

    omciMem_free(tagRulesSwapP);
    *defaultRuleNumP = defaultRuleNum;

    return ret;
}

/*****************************************************************************
*  FUNCTION:  getExtVlanRulesFunc
*  PURPOSE:   Count the table entries.
*  PARAMETERS:
*      objP - pointer to the object.
*      ctxP - pointer to the input data.
*  RETURNS:
*      TRUE on continue, FALSE on stop.
*  NOTES:
*      None.
*****************************************************************************/
static UBOOL8 getExtVlanRulesFunc(void *objP, void *ctxP)
{
    RxFrameVlanTagOperTableObject *entryP =
      (RxFrameVlanTagOperTableObject*)objP;
    OmciExtVlanRuleList *listP = (OmciExtVlanRuleList*)ctxP;
    UINT8 *buf = NULL;
    UINT32 bufSize = 0;

    (void)omciUtl_hexStringToBinaryBuf((char*)entryP->taggingRule, &buf,
      &bufSize);

    if ((bufSize == OMCI_TAGGING_RULE_SIZE) &&
      (listP->ruleNum < listP->ruleMax))
    {
        getTagRuleInfo(buf, &(listP->tagRulesP[listP->ruleNum]));
        listP->tagRulesP[listP->ruleNum].writeSeq =
          mibWrapper_getTaEntryWriteSeq(objP, listP->ruleNum);
        listP->ruleNum += 1;
    }

    omciMem_freeAndNullPtr(buf);

    return TRUE;
}

/*****************************************************************************
*  FUNCTION:  getTagRules
*  PURPOSE:   Get tagging rules of the given Ext VLAN ME.
*  PARAMETERS:
*      xVlanMeId - Ext VLAN ME id.
*      tagRules - pointer to OmciExtVlanTagOper_t with extracted info.
*      max - size of pTagOperTbl in OmciExtVlanTagOper_t.
*      defaultRuleNumP - number of default rules parsed.
*  RETURNS:
*      CmsRet.
*  NOTES:
*      This function puts default rules to the end of the extracted tag
*      rule list.
*****************************************************************************/
static CmsRet getTagRules(UINT32 xVlanMeId,
  OmciExtVlanTagOper_t *tagRules, UINT32 max, UINT32 *defaultRuleNumP)
{
    OmciExtVlanRuleList list = {0};
    CmsRet ret = CMSRET_OBJECT_NOT_FOUND;

    list.ruleMax = max;
    list.tagRulesP = tagRules;
    mibWrapper_traverseTableAttrEntryByOidMeId(
      MDMOID_EXTENDED_VLAN_TAGGING_OPERATION_CONFIGURATION_DATA,
      xVlanMeId,
      MDMOID_RX_FRAME_VLAN_TAG_OPER_TABLE,
      NULL, getExtVlanRulesFunc, &list);

    /* Put default rules to the end. */
    if (list.ruleNum > 0)
    {
        ret = CMSRET_SUCCESS;
        swapTagRules(tagRules, list.ruleNum, defaultRuleNumP);
    }

    omciDebugPrint(OMCI_DEBUG_MODULE_VLAN,
      "===> getTagRules, xVlanMeId=%d, count=%d, max=%d, ret=%d\n",
      xVlanMeId, list.ruleNum, max, ret);

    return ret;
}

/*****************************************************************************
*  FUNCTION:  getFieldFromHalfWord
*  PURPOSE:   Get field value.
*  PARAMETERS:
*      halfWord - has bit layout as following: 15.14.13.12.11.10.9.......1.0
*      startBit - field has start bit that can be at any index number from
*        0 to 15.
*      len - number of bits in field.
*  RETURNS:
*      Field value.
*  NOTES:
*      None.
*****************************************************************************/
static UINT32 getFieldFromHalfWord(UINT16 halfWord, UINT8 startBit, UINT8 len)
{
    UINT16 val = 0;

    val = (halfWord << (15 - startBit));
    val = (val >> (16 - len));

    return val;
}

/*****************************************************************************
*  FUNCTION:  getTagFilters
*  PURPOSE:   Get VLAN tagging filter info based on given ME instance.
*  PARAMETERS:
*      vtfObjP - pointer to the vlan tagging filter instance (input).
*      pVlanTciFilterInfo - pointer to OmciVlanTciFilterInfo_t (result).
*  RETURNS:
*      CmsRet.
*  NOTES:
*      The hexstring in OMCI MIB is stored in network order. The byte order
*      conversion may be needed after omciUtl_hexStringToBinaryBuf(), it is
*      case-by-case based.
*****************************************************************************/
static CmsRet getTagFilters(VlanTaggingFilterDataObject *vtfObjP,
  OmciVlanTciFilterInfo_t *pVlanTciFilterInfo)
{
    UINT16 i = 0, j = 0, val = 0;
    UINT8 *buf = NULL;
    UINT32 bufSize = 0;
    CmsRet ret = CMSRET_SUCCESS;

    if (vtfObjP->numberOfEntries == 0)
    {
        /*
         * numberOfEntries = 0 is valid when the forwardOperation code point
         * is bridging without VID/pbit/tci investigation. Return immediately
         * with the pVlanTciTbl content set to 0. Do not set the pVlanTciTbl
         * content to OMCI_DONT_CARE in this case, otherwise,
         * rutMib_getL2ServiceInfoFromMEs() will return with numberOfEntries
         * in OmciGemServicesInfo_t set to 0 (should be > 0).
         */
        omciLog_debug("VlanTaggingFilter meId(%u) numberOfEntries=0",
          MEID(vtfObjP));
        goto out;
    }

    ret = omciUtl_hexStringToBinaryBuf((char*)vtfObjP->vlanFilterList, &buf,
      &bufSize);
    if (ret != CMSRET_SUCCESS)
    {
        omciMem_freeAndNullPtr(buf);
        omciLog_error("omciUtl_hexStringToBinaryBuf() return error %d", ret);
        goto out;
    }

    i = 0;
#ifdef DEFAULT_VLANFILTER_ENABLED
    /*
     * for our implementation, if VlanTciFilterTbl exists,
     * the default filter must be added as the first entry.
     * All fields in default filter have values as OMCI_DONT_CARE
     */
    pVlanTciFilterInfo->pVlanTciTbl[0].pbits = OMCI_DONT_CARE;
    pVlanTciFilterInfo->pVlanTciTbl[0].cfi = OMCI_DONT_CARE;
    pVlanTciFilterInfo->pVlanTciTbl[0].vlanId = OMCI_DONT_CARE;
    i = 1;
#endif /* DEFAULT_VLANFILTER_ENABLED */

    for (j = 0; i < pVlanTciFilterInfo->numberOfEntries && (j * 2) < bufSize;
      i++, j++)
    {
        val = OMCI_NTOHS(&buf[j*2]);
        pVlanTciFilterInfo->pVlanTciTbl[i].pbits = getFieldFromHalfWord
          (val, OMCI_TCI_PBITS_START, OMCI_TCI_PBITS_LEN);
        pVlanTciFilterInfo->pVlanTciTbl[i].cfi = getFieldFromHalfWord
          (val, OMCI_TCI_CFI_START, OMCI_TCI_CFI_LEN);
        pVlanTciFilterInfo->pVlanTciTbl[i].vlanId = getFieldFromHalfWord
          (val, OMCI_TCI_VLANID_START, OMCI_TCI_VLANID_LEN);

        omciDebugPrint(OMCI_DEBUG_MODULE_VLAN,
          "===> getTagFilters, pbits=%d, cfi=%d, vlanId=%d, index=%d\n",
          pVlanTciFilterInfo->pVlanTciTbl[i].pbits,
          pVlanTciFilterInfo->pVlanTciTbl[i].cfi,
          pVlanTciFilterInfo->pVlanTciTbl[i].vlanId, i);
    }

    if (i < pVlanTciFilterInfo->numberOfEntries)
    {
        omciLog_error("VlanTaggingFilter meId(%u): numberOfEntries=%u but "
          "vlanFilterList only holds %u entries; truncating",
          MEID(vtfObjP), pVlanTciFilterInfo->numberOfEntries, i);
        pVlanTciFilterInfo->numberOfEntries = i;
    }

    omciMem_freeAndNullPtr(buf);
    ret = CMSRET_SUCCESS;

out:

    omciDebugPrint(OMCI_DEBUG_MODULE_VLAN,
      "===> getTagFilters, count=%d, ret=%d\n",
      pVlanTciFilterInfo->numberOfEntries, ret);

    return ret;
}

/*****************************************************************************
*  FUNCTION:  allocTagTable
*  PURPOSE:   Allocate memory for tagging operation table.
*  PARAMETERS:
*      pTable - pointer to allocated memory.
*      entrySize - tagging operation entry size.
*      numberOfEntries - number of entries.
*  RETURNS:
*      CmsRet.
*  NOTES:
*      None.
*****************************************************************************/
static CmsRet allocTagTable(void **pTable, UINT32 entrySize,
  UINT32 numberOfEntries)
{
    CmsRet ret = CMSRET_RESOURCE_EXCEEDED;

    *pTable = omciMem_alloc(entrySize * numberOfEntries);
    if (*pTable == NULL)
    {
        omciLog_error("omciMem_alloc() failed");
    }
    else
    {
        ret = CMSRET_SUCCESS;
    }

    return ret;
}

/*****************************************************************************
*  FUNCTION:  mapDscpToPbit
*  PURPOSE:   Map DSCP to pbit.
*  PARAMETERS:
*      inDscp - a bit string sequence of 64 3-bit groupings.
*      pos - index 0..63.
*  RETURNS:
*      Pbit value.
*  NOTES:
*      None.
*****************************************************************************/
static UINT8 mapDscpToPbit(const UINT8 *inDscp, UINT32 pos)
{
    UINT8  pbit = 0, lpbit = 0, rpbit = 0;
    UINT32 bitPos = 0, bytePos = 0;

    bitPos = (pos % OMCI_PRIO_VAL_MAX);
    bytePos = ((pos / OMCI_PRIO_VAL_MAX) * 3);

    switch (bitPos)
    {
        case 0:
            pbit = (inDscp[bytePos] >> 5);
            break;
        case 1:
            pbit = ((inDscp[bytePos] & 0x1C) >> 2);
            break;
        case 2:
            lpbit = (inDscp[bytePos] & 0x03);
            rpbit = ((inDscp[bytePos+1] & 0x80) >> 7);
            pbit = ((lpbit << 1) | rpbit);
            break;
        case 3:
            pbit = ((inDscp[bytePos+1] & 0x70) >> 4);
            break;
        case 4:
            pbit = ((inDscp[bytePos+1] & 0x0E) >> 1);
            break;
        case 5:
            lpbit = (inDscp[bytePos+1] & 0x01);
            rpbit = ((inDscp[bytePos+2] & 0xC0) >> 6);
            pbit = ((lpbit << 2) | rpbit);
            break;
        case 6:
            pbit = ((inDscp[bytePos+2] & 0x38) >> 3);
            break;
        case 7:
            pbit = (inDscp[bytePos+2] & 0x07);
            break;
        default:
            break;
    }

    return (pbit & 0x07);
}

/*****************************************************************************
*  FUNCTION:  mapDscpListToPbitList
*  PURPOSE:   Map DSCP list to pbit list.
*  PARAMETERS:
*      inDscp - a bit string sequence of 64 3-bit groupings
*               -> array of 24 bytes (24*8 == 64*3 == 192).
*      outPbit - array of 64 unsigned bytes.
*  RETURNS:
*      TRUE if the array is all zero, FALSE otherwise.
*  NOTES:
*      The 64 sequence entries represent the possible values
*      of the 6-bit DSCP field. Each 3-bit grouping specifies
*      the P-bit value to which the associated DSCP value
*      should be mapped.
*****************************************************************************/
static UBOOL8 mapDscpListToPbitList(const UINT8 *inDscp, UINT8 *outPbit)
{
    UINT32 i = 0;
    UBOOL8 isAllZero = TRUE;

    for (i = 0; i < OMCI_DSCP_NUM_MAX; i++)
    {
        outPbit[i] = mapDscpToPbit(inDscp, i);
        if (outPbit[i] != 0)
        {
             isAllZero = FALSE;
        }
    }

    return isAllZero;
}

/*****************************************************************************
*  FUNCTION:  rutMib_allocExtTagOperInfo
*  PURPOSE:   Allocate memory for array of Ext VLAN tagging rules.
*  PARAMETERS:
*      meOid - oid of the object linked to Ext VLAN.
*      meId - meId of the object linked to Ext VLAN.
*      pTagOperInfo - pointer to OmciExtVlanTagOperInfo_t.
*  RETURNS:
*      CmsRet. Note it returns CMSRET_SUCCESS if EXT VLAN does not exist.
*  NOTES:
*      None.
*****************************************************************************/
CmsRet rutMib_allocExtTagOperInfo(UINT16 meOid, UINT32 meId,
  OmciExtVlanTagOperInfo_t *pExtTagOperInfo)
{
    UINT32 xVlanMeId = 0;
    CmsRet ret = CMSRET_SUCCESS;

    if (mibUtil_getExtVlanOperMeIdFromUniMeId(meOid, meId, &xVlanMeId)
      != CMSRET_SUCCESS)
    {
        pExtTagOperInfo->tagIsExisted = FALSE;
        goto out;
    }

    /* Get number of tag rules in tag operation table. */
    getExtVlanOperInfo(xVlanMeId, pExtTagOperInfo);
    pExtTagOperInfo->tagIsExisted = TRUE;

    if (pExtTagOperInfo->numberOfEntries > 0)
    {
        /* Allocate memory for tag operation table. */
        ret = allocTagTable((void**)&(pExtTagOperInfo->pTagOperTbl),
          sizeof(OmciExtVlanTagOper_t), pExtTagOperInfo->numberOfEntries);

        if (ret == CMSRET_SUCCESS)
        {
            /* Convert tag rules and store them to tag operation table. */
            ret = getTagRules(xVlanMeId, pExtTagOperInfo->pTagOperTbl,
              pExtTagOperInfo->numberOfEntries,
              &(pExtTagOperInfo->defaultRuleNum));
            if (ret != CMSRET_SUCCESS)
            {
                omciMem_freeAndNullPtr(pExtTagOperInfo->pTagOperTbl);
                pExtTagOperInfo->numberOfEntries = 0;
                if (ret != CMSRET_METHOD_NOT_SUPPORTED)
                {
                    omciLog_error("Cannot retrieve values for Tagging Rule "
                      "Operation Table meId=%d", xVlanMeId);
                }
            }
        }
        else
        {
            omciLog_error("Cannot allocate memory for Tagging Rule "
              "Operation Table meId=%d", xVlanMeId);
            ret = CMSRET_RESOURCE_EXCEEDED;
        }
    }

out:
    omciDebugPrint(OMCI_DEBUG_MODULE_VLAN,
      "===> rutMib_allocExtTagOperInfo, meOid=%d, meId=%d, xVlanMeId=%d, "
      "existed=%d, count=%d, defaulRuleNum=%d, ret=%d\n",
      meOid, meId, xVlanMeId, pExtTagOperInfo->tagIsExisted,
      pExtTagOperInfo->numberOfEntries,
      pExtTagOperInfo->defaultRuleNum, ret);

    return ret;
}

/*****************************************************************************
*  FUNCTION:  rutMib_allocTagFilterInfoFromGem
*  PURPOSE:   Allocate memory for array of VLAN TCI filter.
*  PARAMETERS:
*      gemMeId - GEM port ME id.
*      bridgeMeId - bridge ME id.
*      pVlanTciFilterInfo - pointer to OmciVlanTciFilterInfo_t.
*  RETURNS:
*      CmsRet.
*  NOTES:
*      None.
*****************************************************************************/
CmsRet rutMib_allocTagFilterInfoFromGem(UINT32 gemMeId, UINT32
  bridgeMeId, UINT32 *vtfMeIdP, OmciVlanTciFilterInfo_t *pVlanTciFilterInfo)
{
    VlanTaggingFilterDataObject *vtfObjP = NULL;
    CmsRet ret = CMSRET_SUCCESS;

    /* Get number of tag filters in tag filter table. */
    pVlanTciFilterInfo->numberOfEntries = 0;

    /* Get VLAN tagging filter object from the given GEM and bridge ME ID. */
    ret = mibUtil_getVlanFilterFromGem(gemMeId, bridgeMeId, (void**)&vtfObjP);
    if (ret == CMSRET_SUCCESS)
    {
        testSetPtr(vtfMeIdP, MEID(vtfObjP));

        /* numberOfEntries may equal 0, ex. forwardOperation is 0, 1, or 2. */
        pVlanTciFilterInfo->numberOfEntries = vtfObjP->numberOfEntries;
        pVlanTciFilterInfo->forwardOperation = vtfObjP->forwardOperation;
#ifdef DEFAULT_VLANFILTER_ENABLED
        /*
         * For our implementation, if VlanTciFilterTbl exists,
         * the default filter must be added as the first entry.
         * So its numberOfEntries must be numberOfEntries in
         * VlanTaggingFilterDataObject + 1.
         */
        pVlanTciFilterInfo->numberOfEntries += 1;
#endif /* DEFAULT_VLANFILTER_ENABLED */
    }

    if (pVlanTciFilterInfo->numberOfEntries > 0)
    {
        /* Allocate memory for tag filter table. */
        ret = allocTagTable((void**)&(pVlanTciFilterInfo->pVlanTciTbl),
          sizeof(OmciVlanTciFilter_t), pVlanTciFilterInfo->numberOfEntries);

        if (pVlanTciFilterInfo->pVlanTciTbl != NULL)
        {
            /* Convert tag filters and store them to tag filter table. */
            ret = getTagFilters(vtfObjP, pVlanTciFilterInfo);
            if (ret != CMSRET_SUCCESS)
            {
                omciMem_freeAndNullPtr(pVlanTciFilterInfo->pVlanTciTbl);
                pVlanTciFilterInfo->numberOfEntries = 0;
                omciLog_error("getTagFilters() failed, gemMeId=%u, bridgeMeId=%u",
                  gemMeId, bridgeMeId);
            }
        }
        else
        {
            omciLog_error("allocTagTable() failed, gemMeId=%u, bridgeMeId=%u",
              gemMeId, bridgeMeId);
            ret = CMSRET_RESOURCE_EXCEEDED;
        }
    }

    mibWrapper_checkAndFreeObj(vtfObjP);

    omciDebugPrint(OMCI_DEBUG_MODULE_VLAN,
      "===> rutMib_allocTagFilterInfoFromGem, "
      "meId=%d, numberOfEntries=%d, ret=%d\n",
      gemMeId, pVlanTciFilterInfo->numberOfEntries, ret);

    return ret;
}

/*****************************************************************************
*  FUNCTION:  rutMib_getTagOperInfo
*  PURPOSE:   get VlanTaggingOperationConfigurationData information.
*  PARAMETERS:
*      uniOid - UNI oid linked to Simple VLAN.
*      uniMeId - UNI ME id linked to Simple VLAN.
*      pVlanTagOperInfo - pointer to OmciVlanTagOperInfo_t.
*  RETURNS:
*      CmsRet.
*  NOTES:
*      None.
*****************************************************************************/
CmsRet rutMib_getTagOperInfo(UINT16 uniOid, UINT32 uniMeId,
  OmciVlanTagOperInfo_t *pVlanTagOperInfo)
{
    UINT16 val;
    UINT32 operMeId = 0;
    VlanTaggingOperationConfigurationDataObject *vlan = NULL;
    CmsRet ret = CMSRET_OBJECT_NOT_FOUND;

    /*
     * Initialize tagIsExisted to FALSE just in case
     * there is no VlanTaggingOperationConfigurationDataObject.
     */
    pVlanTagOperInfo->tagIsExisted = FALSE;

    if ((mibUtil_getVlanOperMeIdFromUniMeId(uniOid, uniMeId, &operMeId)
      == CMSRET_SUCCESS) &&
      (rutMib_getObjByOidMeId(MDMOID_VLAN_TAGGING_OPERATION_CONFIGURATION_DATA,
      operMeId, (void**)&vlan) == TRUE))
    {
        pVlanTagOperInfo->tagIsExisted = TRUE;
        pVlanTagOperInfo->upstreamMode =
          vlan->usVlanTagOperMode;
        val = (UINT16)vlan->usVlanTagTciValue;
        pVlanTagOperInfo->upstreamTci.pbits = getFieldFromHalfWord
          (val, OMCI_TCI_PBITS_START, OMCI_TCI_PBITS_LEN);
        pVlanTagOperInfo->upstreamTci.cfi = getFieldFromHalfWord
          (val, OMCI_TCI_CFI_START, OMCI_TCI_CFI_LEN);
        pVlanTagOperInfo->upstreamTci.vlanId = getFieldFromHalfWord
          (val, OMCI_TCI_VLANID_START, OMCI_TCI_VLANID_LEN);
        pVlanTagOperInfo->downstreamMode =
          vlan->dsVlanTagOperMode;

        ret = CMSRET_SUCCESS;
        mibWrapper_checkAndFreeObj(vlan);
    }

    omciDebugPrint(OMCI_DEBUG_MODULE_VLAN,
      "===> rutMib_getTagOperInfo, uniOid=%d, uniMeId=%d, operMeId=%d, "
      "tagIsExisted=%d, upstreamMode=%d, pbits=%d, cfi=%d, vlan=%d, "
      "downstreamMode=%d, ret=%d\n",
      uniOid, uniMeId, operMeId, pVlanTagOperInfo->tagIsExisted,
      pVlanTagOperInfo->upstreamMode, pVlanTagOperInfo->upstreamTci.pbits,
      pVlanTagOperInfo->upstreamTci.cfi, pVlanTagOperInfo->upstreamTci.vlanId,
      pVlanTagOperInfo->downstreamMode, ret);

    return ret;
}

/*****************************************************************************
*  FUNCTION:  rutMib_getTagFilters
*  PURPOSE:   Convert vlanFilterList in VlanTaggingFilterDataObject to
*             array of VLAN TCIs.
*  PARAMETERS:
*      vlan - pointer to VlanTaggingFilterDataObject.
*      pVlanTciFilter - pointer to OmciVlanTciFilter_t.
*  RETURNS:
*      CmsRet.
*  NOTES:
*      The hexstring in OMCI MIB is stored in network order. The byte order
*      conversion may be needed after omciUtl_hexStringToBinaryBuf(), it is
*      case-by-case based.
*****************************************************************************/
CmsRet rutMib_getTagFilters(const VlanTaggingFilterDataObject *vlan,
  OmciVlanTciFilter_t *pVlanTciFilter)
{
    UINT8 *buf = NULL;
    UINT16 i = 0, j = 0, val = 0;
    UINT32 bufSize = 0;
    CmsRet ret = CMSRET_SUCCESS;

    ret = omciUtl_hexStringToBinaryBuf((char *)vlan->vlanFilterList,
      &buf, &bufSize);
    if (ret != CMSRET_SUCCESS)
    {
        omciLog_error("omciUtl_hexStringToBinaryBuf() return error %d", ret);
        goto out;
    }

    for (i = 0, j = 0; i < vlan->numberOfEntries && i < OMCI_TCI_VLANID_LEN &&
      (j * 2) < bufSize; i++, j++)
    {
        val = OMCI_NTOHS(&buf[j * 2]);
        pVlanTciFilter[i].pbits = getFieldFromHalfWord
          (val, OMCI_TCI_PBITS_START, OMCI_TCI_PBITS_LEN);
        pVlanTciFilter[i].cfi = getFieldFromHalfWord
          (val, OMCI_TCI_CFI_START, OMCI_TCI_CFI_LEN);
        pVlanTciFilter[i].vlanId = getFieldFromHalfWord
          (val, OMCI_TCI_VLANID_START, OMCI_TCI_VLANID_LEN);

        omciDebugPrint(OMCI_DEBUG_MODULE_VLAN,
          "===> rutMib_getTagFilters, pbits=%d, cfi=%d, vlanId=%d, index=%d\n",
          pVlanTciFilter[i].pbits, pVlanTciFilter[i].cfi,
          pVlanTciFilter[i].vlanId, i);
    }

out:
    omciMem_freeAndNullPtr(buf);

    omciDebugPrint(OMCI_DEBUG_MODULE_VLAN,
      "===> rutMib_getTagFilters, vlanMeId=%d, numberOfEntries=%d, ret=%d\n",
      MEID(vlan), vlan->numberOfEntries, ret);

    return ret;
}

/*****************************************************************************
*  FUNCTION:  rutMib_getDscpToPbitFromMapper
*  PURPOSE:   Extract info from MapperServiceProfileObject, convert
*             dscpToPBitMapping to array of 64 Pbits (unsigned bytes), and
*             store them to dscpToPbitInfo.
*  PARAMETERS:
*      mapper - pointer to MapperServiceProfileObject.
*      dscpToPbitInfo - pointer to OmciDscpPbitMappingInfo_t.
*  RETURNS:
*      CmsRet.
*  NOTES:
*      None.
*****************************************************************************/
CmsRet rutMib_getDscpToPbitFromMapper(const MapperServiceProfileObject *mapper,
  OmciDscpPbitMappingInfo_t *dscpToPbitInfo)
{
    CmsRet ret = CMSRET_SUCCESS;
    UINT8 *buf = NULL;
    UINT32 bufSize = 0;

    dscpToPbitInfo->unmarkedFrameOption = mapper->unmarkedFrameOption;
    dscpToPbitInfo->defaultPBitMarking = mapper->defaultPBitMarking;
    dscpToPbitInfo->isDscpToPbitAllZero = TRUE;

    ret = omciUtl_hexStringToBinaryBuf((char*)mapper->dscpToPBitMapping,
      &buf, &bufSize);
    if (ret == CMSRET_SUCCESS)
    {
        if (bufSize == OMCI_DSCP_PBIT_MAPPING_SIZE)
        {
            dscpToPbitInfo->isDscpToPbitAllZero =
              mapDscpListToPbitList(buf, dscpToPbitInfo->dscpToPbit);
        }
        else
        {
            dscpToPbitInfo->unmarkedFrameOption = OMCI_UNMARKED_FRAME_NONE;
            ret = CMSRET_INVALID_PARAM_VALUE;
        }
    }

    omciMem_freeAndNullPtr(buf);
    return ret;
}

/*****************************************************************************
*  FUNCTION:  rutMib_getDscpToPbitFromExtendedVlan
*  PURPOSE:   Extract info from the Ext VLAN object, convert dscpToPBitMapping
*             to array of 64 Pbits (unsigned bytes), and store them to
*             dscpToPbitInfo.
*  PARAMETERS:
*      xVlan - pointer to Ext VLAN rule.
*      dscpToPbitInfo - pointer to OmciDscpPbitMappingInfo_t.
*  RETURNS:
*      CmsRet.
*  NOTES:
*      None.
*****************************************************************************/
CmsRet rutMib_getDscpToPbitFromExtendedVlan(
  const ExtendedVlanTaggingOperationConfigurationDataObject *xVlan,
  OmciDscpPbitMappingInfo_t *dscpToPbitInfo)
{
    CmsRet ret = CMSRET_SUCCESS;
    UINT8 *buf = NULL;
    UINT32 bufSize = 0;

    dscpToPbitInfo->unmarkedFrameOption = OMCI_UNMARKED_FRAME_DSCP_TO_PBIT;
    dscpToPbitInfo->defaultPBitMarking = OMCI_PRIO_VAL_MAX;
    dscpToPbitInfo->isDscpToPbitAllZero = TRUE;

    ret = omciUtl_hexStringToBinaryBuf((char*)xVlan->dscpToPBitMapping,
      &buf, &bufSize);
    if (ret == CMSRET_SUCCESS)
    {
        if (bufSize == OMCI_DSCP_PBIT_MAPPING_SIZE)
        {
            dscpToPbitInfo->isDscpToPbitAllZero =
              mapDscpListToPbitList(buf, dscpToPbitInfo->dscpToPbit);
        }
        else
        {
            dscpToPbitInfo->unmarkedFrameOption = OMCI_UNMARKED_FRAME_NONE;
            ret = CMSRET_INVALID_PARAM_VALUE;
        }
    }

    omciMem_freeAndNullPtr(buf);

    return ret;
}

/*****************************************************************************
*  FUNCTION:  isExtVlanDefaultFilterRuleLoose
*  PURPOSE:   Check whether the given Ext VLAN rule is a default filter rule.
*  PARAMETERS:
*      pExtVlanTag - pointer to Ext VLAN rule.
*  RETURNS:
*      TRUE: default rule, FALSE: not default rule.
*  NOTES:
*      None.
*****************************************************************************/
static UBOOL8 isExtVlanDefaultFilterRuleLoose(
  const OmciExtVlanTagOper_t *pExtVlanTag)
{
    UBOOL8 ret = FALSE;

    /* Untagged. */
    if ((pExtVlanTag->outer.filter.prio == OMCI_FILTER_IGNORE) &&
      (pExtVlanTag->inner.filter.prio == OMCI_FILTER_IGNORE) &&
      (pExtVlanTag->etherType == OMCI_FILTER_ETHER_NONE))
    {
        ret = TRUE;
    }
    /* Single tagged. */
    else if ((pExtVlanTag->outer.filter.prio == OMCI_FILTER_IGNORE) &&
      (pExtVlanTag->inner.filter.prio == OMCI_FILTER_PRIO_DEFAULT))
    {
        ret = TRUE;
    }
    /* Double tagged. */
    else if ((pExtVlanTag->outer.filter.prio == OMCI_FILTER_PRIO_DEFAULT) &&
      (pExtVlanTag->inner.filter.prio == OMCI_FILTER_PRIO_DEFAULT))
    {
        ret = TRUE;
    }

    return ret;
}

/*****************************************************************************
*  FUNCTION:  isExtVlanDefaultFilterRuleStrict
*  PURPOSE:   Check whether the given Ext VLAN rule is a default filter rule.
*  PARAMETERS:
*      pExtVlanTag - pointer to Ext VLAN rule.
*  RETURNS:
*      TRUE: defaut rule, FALSE: not default rule.
*  NOTES:
*      None.
*****************************************************************************/
static UBOOL8 isExtVlanDefaultFilterRuleStrict(
  const OmciExtVlanTagOper_t *pExtVlanTag)
{
    UBOOL8 ret = FALSE;

    /* Untagged. */
    if ((pExtVlanTag->outer.filter.prio == OMCI_FILTER_IGNORE) &&
        (pExtVlanTag->outer.filter.vlanId == OMCI_FILTER_VLANID_NONE) &&
        (pExtVlanTag->outer.filter.tpid_de == OMCI_FILTER_TPID_DE_NONE) &&
        (pExtVlanTag->inner.filter.prio == OMCI_FILTER_IGNORE) &&
        (pExtVlanTag->inner.filter.vlanId == OMCI_FILTER_VLANID_NONE) &&
        (pExtVlanTag->inner.filter.tpid_de == OMCI_FILTER_TPID_DE_NONE) &&
        (pExtVlanTag->etherType == OMCI_FILTER_ETHER_NONE))
    {
        ret = TRUE;
    }
    /* Single tagged. */
    else if ((pExtVlanTag->outer.filter.prio == OMCI_FILTER_IGNORE) &&
        (pExtVlanTag->outer.filter.vlanId == OMCI_FILTER_VLANID_NONE) &&
        (pExtVlanTag->outer.filter.tpid_de == OMCI_FILTER_TPID_DE_NONE) &&
        (pExtVlanTag->inner.filter.prio == OMCI_FILTER_PRIO_DEFAULT) &&
        (pExtVlanTag->inner.filter.vlanId == OMCI_FILTER_VLANID_NONE) &&
        (pExtVlanTag->inner.filter.tpid_de == OMCI_FILTER_TPID_DE_NONE) &&
        (pExtVlanTag->etherType == OMCI_FILTER_ETHER_NONE))
    {
        ret = TRUE;
    }
    /* Double tagged. */
    else if ((pExtVlanTag->outer.filter.prio == OMCI_FILTER_PRIO_DEFAULT) &&
        (pExtVlanTag->outer.filter.vlanId == OMCI_FILTER_VLANID_NONE) &&
        (pExtVlanTag->outer.filter.tpid_de == OMCI_FILTER_TPID_DE_NONE) &&
        (pExtVlanTag->inner.filter.prio == OMCI_FILTER_PRIO_DEFAULT) &&
        (pExtVlanTag->inner.filter.vlanId == OMCI_FILTER_VLANID_NONE) &&
        (pExtVlanTag->inner.filter.tpid_de == OMCI_FILTER_TPID_DE_NONE) &&
        (pExtVlanTag->etherType == OMCI_FILTER_ETHER_NONE))
    {
        ret = TRUE;
    }

    return ret;
}

/*****************************************************************************
*  FUNCTION:  rutMib_isExtVlanDefaultFilterRule
*  PURPOSE:   Check whether the given Ext VLAN rule is a default filter rule.
*  PARAMETERS:
*      pExtVlanTag - pointer to Ext VLAN rule.
*  RETURNS:
*      TRUE: default rule, FALSE: not default rule.
*  NOTES:
*      G.988 (Clause 9.3.13) states the following:
*      1) The ONU should autonomously predefine three entries that list the
*         default treatment 0/1/2 tagged frames.
*         These default rules are always considered as a last resort for
*          frames that do not match any other rule.
*          15, 4096, x, 15, 4096, x, 0, (0, 15, x, x, 15, x, x)  no tags
*          15, 4096, x, 14, 4096, x, 0, (0, 15, x, x, 15, x, x)  1 tag
*          14, 4096, x, 14, 4096, x, 0, (0, 15, x, x, 15, x, x)  2 tags
*      2) When the Filter outer priority is 15, this rule entry is not a
*         double-tag rule; ignore all other outer tag filter fields.
*         When the Filter inner priority is 15, this entry is a no-tag rule;
*         ignore all other VLAN tag filter fields.
*
*      There are some issues/ambiguity in the definition. One example is
*      whether the following entry a default rule (lowest priority),
*      or a non-default rule.
*
*         15, 4096, x, 15, VID-A, x, 0, (0, 15, x, x, 15, 0, VID-B)  no tags.
*
*      Other examples are how the downstream rule is determined in the
*      many-to-one mapping case, add how to support use cases that need to
*      use a non-first matching rule in the downstream direction.
*
*      G.988-202109-Amd4 addresses some limitations/ambiguity by adding
*      a new attribute "Enhanced received frame classification and processing
*      table". Before this attribute is widely implemented and deployed,
*      need to work around the ambiguity as well as different interpretations
*      in the OLT implementations.
*****************************************************************************/
UBOOL8 rutMib_isExtVlanDefaultFilterRule(const OmciExtVlanTagOper_t *pExtVlanTag)
{
    if (rutMib_isExtVlanParseModeStrict() == TRUE)
    {
        return isExtVlanDefaultFilterRuleStrict(pExtVlanTag);
    }
    else
    {
        return isExtVlanDefaultFilterRuleLoose(pExtVlanTag);
    }
}

/*****************************************************************************
*  FUNCTION:  rutMib_isExtVlanDefaultTagRule
*  PURPOSE:   Check whether the given Ext VLAN rule is a default tag rule.
*  PARAMETERS:
*      pExtVlanTag - pointer to Ext VLAN rule.
*  RETURNS:
*      TRUE: default rule, FALSE: not default rule.
*  NOTES:
*      None.
*****************************************************************************/
UBOOL8 rutMib_isExtVlanDefaultTagRule(const OmciExtVlanTagOper_t *pExtVlanTag)
{
    if (((pExtVlanTag->removeType == OMCI_TREATMENT_REMOVE_NONE) &&
      (pExtVlanTag->outer.treatment.prio == OMCI_TREATMENT_PRIO_DONT_ADD) &&
      (pExtVlanTag->inner.treatment.prio == OMCI_TREATMENT_PRIO_DONT_ADD)) &&
      (rutMib_isExtVlanDefaultFilterRule(pExtVlanTag) == TRUE))
    {
        return TRUE;
    }

    return FALSE;
}

/*****************************************************************************
*  FUNCTION:  rutMib_convertVlanToXVlan
*  PURPOSE:   Convert Simple VLAN info from OmciVlanTagOperInfo_t to Ext VLAN
*             info OmciExtVlanTagOper_t.
*  PARAMETERS:
*      pTagOperInfo - pointer to OmciVlanTagOperInfo_t.
*      pExtVlanTagOper - pointer to OmciExtVlanTagOper_t.
*  RETURNS:
*      None.
*  NOTES:
*      None.
*****************************************************************************/
void rutMib_convertVlanToXVlan(const OmciVlanTagOperInfo_t *pTagOperInfo,
  OmciExtVlanTagOper_t *pExtVlanTagOper)
{
    UINT32 idx = 0;

    /* If untagged frame then insert 1 full tag. */
    memset(&pExtVlanTagOper[idx], 0, sizeof(OmciExtVlanTagOper_t));
    pExtVlanTagOper[idx].outer.filter.prio = 15;
    pExtVlanTagOper[idx].outer.filter.vlanId = 4096;
    pExtVlanTagOper[idx].inner.filter.prio = 15;
    pExtVlanTagOper[idx].inner.filter.vlanId = 4096;
    pExtVlanTagOper[idx].etherType = OMCI_FILTER_ETHER_NONE;
    pExtVlanTagOper[idx].removeType = OMCI_TREATMENT_REMOVE_NONE;
    pExtVlanTagOper[idx].outer.treatment.prio = 15;
    pExtVlanTagOper[idx].inner.treatment.prio = pTagOperInfo->upstreamTci.pbits;
    pExtVlanTagOper[idx].inner.treatment.vlanId = pTagOperInfo->upstreamTci.vlanId;
    if (pTagOperInfo->upstreamTci.cfi == 0)
    {
        /* Set inner tpid = output tpid, de = 0. */
        pExtVlanTagOper[idx].inner.treatment.tpid_de = 6;
    }
    else
    {
        /* Set inner tpid = output tpid, de = 1. */
        pExtVlanTagOper[idx].inner.treatment.tpid_de = 7;
    }
    pExtVlanTagOper[idx].filterType = OMCI_FILTER_TYPE_UNTAG;

    idx++;

    memset(&pExtVlanTagOper[idx], 0, sizeof(OmciExtVlanTagOper_t));
    pExtVlanTagOper[idx].outer.filter.prio = 15;
    pExtVlanTagOper[idx].outer.filter.vlanId = 4096;
    pExtVlanTagOper[idx].inner.filter.prio = 8;
    pExtVlanTagOper[idx].inner.filter.vlanId = 4096;
    pExtVlanTagOper[idx].etherType = OMCI_FILTER_ETHER_NONE;
    if (pTagOperInfo->upstreamMode == OMCI_VLAN_UPSTREAM_TAG)
    {
        /* If single tagged frame then modify 1 full tag. */
        pExtVlanTagOper[idx].removeType = OMCI_TREATMENT_REMOVE_OUTER;
    }
    else
    {
        /* If single tagged frame then insert 1 full tag. */
        pExtVlanTagOper[idx].removeType = OMCI_TREATMENT_REMOVE_NONE;
    }

    pExtVlanTagOper[idx].outer.treatment.prio = 15;
    pExtVlanTagOper[idx].inner.treatment.prio = pTagOperInfo->upstreamTci.pbits;
    pExtVlanTagOper[idx].inner.treatment.vlanId = pTagOperInfo->upstreamTci.vlanId;
    if (pTagOperInfo->upstreamTci.cfi == 0)
    {
        /* Set inner tpid = output tpid, de = 0. */
        pExtVlanTagOper[idx].inner.treatment.tpid_de = 6;
    }
    else
    {
        /* Set inner tpid = output tpid, de = 1. */
        pExtVlanTagOper[idx].inner.treatment.tpid_de = 7;
    }
    pExtVlanTagOper[idx].filterType = OMCI_FILTER_TYPE_SINGLE_TAG;
}

/*****************************************************************************
*  FUNCTION:  dumpSingleUniExtVlanInfo
*  PURPOSE:   Dump the Extended VLAN ME configuration on a single UNI port.
*  PARAMETERS:
*      objP - pointer to the object.
*      ctxP - pointer to the input data.
*  RETURNS:
*      TRUE to continue.
*  NOTES:
*      None.
*****************************************************************************/
static UBOOL8 dumpSingleUniExtVlanInfo(void *objP, void *ctxP __attribute__((unused)))
{
    OmciGenObject *genObjP = (OmciGenObject*)objP;

    omciDebug_dumpLinkedExtVlan(genObjP->_oid, MEID(genObjP));

    return TRUE;
}

/*****************************************************************************
*  FUNCTION:  omciDebug_dumpLinkedExtVlan
*  PURPOSE:   Debug function to display extended VLAN rules.
*  PARAMETERS:
*      meOid - oid of the object linked to Ext VLAN.
*      meId - meId of the object linked to Ext VLAN.
*  RETURNS:
*      None.
*  NOTES:
*      None.
*****************************************************************************/
void omciDebug_dumpLinkedExtVlan(UINT16 meOid, UINT32 meId)
{
    OmciExtVlanTagOperInfo_t extTagOperInfo = {0};
    CmsRet ret = CMSRET_SUCCESS;

    ret = rutMib_allocExtTagOperInfo(meOid, meId, &extTagOperInfo);
    if (ret != CMSRET_SUCCESS)
    {
        return;
    }

    omciDebug_dumpExtVlanInfo(meOid, meId, &extTagOperInfo);

    if ((extTagOperInfo.numberOfEntries > 0) &&
      (extTagOperInfo.pTagOperTbl != NULL))
    {
        omciMem_freeAndNullPtr(extTagOperInfo.pTagOperTbl);
    }
}

/*****************************************************************************
*  FUNCTION:  omciDebug_dumpExtVlanInfo
*  PURPOSE:   Debug function to display extended VLAN rules.
*  PARAMETERS:
*      meOid - oid of the object linked to Ext VLAN.
*      meId - meId of the object linked to Ext VLAN.
*      extTagOperInfoP - pointer to Ext VLAN info.
*  RETURNS:
*      None.
*  NOTES:
*      None.
*****************************************************************************/
void omciDebug_dumpExtVlanInfo(UINT16 meOid, UINT32 meId,
  OmciExtVlanTagOperInfo_t *extTagOperInfoP)
{
    OmciExtVlanTagOper_t *tagOperP = NULL;
    UINT32 idx;

    if (extTagOperInfoP == NULL || extTagOperInfoP->pTagOperTbl == NULL)
    {
        return;
    }

    tagOperP = extTagOperInfoP->pTagOperTbl;

    omciPrintf("-----------------------------------------------------\n");
    omciPrintf("Ext VLAN rule num:   %d (linked ME: oid = %u, meId = %u)\n",
      extTagOperInfoP->numberOfEntries, meOid, meId);
    omciPrintf("RFVTO sort mode:     %s\n",
      (omciCfg_getExtVlanSortMode() == OMCI_RFVTO_SORT_FILTER) ?
      "SORT_FILTER (filter-sorted order)" :
      "SORT_NONE (write/OLT-provisioning order)");
    omciPrintf("Input TPID:          0x%04x\n", extTagOperInfoP->inputTpid);
    omciPrintf("Output TPID:         0x%04x\n", extTagOperInfoP->outputTpid);
    omciPrintf("Downstream mode:     %d\n", extTagOperInfoP->downstreamMode);
    if (extTagOperInfoP->dscp2Pbits.isDscpToPbitAllZero == TRUE)
    {
        omciPrintf("DSCP2PBIT:           Allzero\n");
    }
    else
    {
        omciPrintf("DSCP2PBIT:\n");
        for (idx = 0; idx < OMCI_DSCP_NUM_MAX; idx++)
        {
            if ((idx % 8) == 0)
            {
                omciPrintf("\n    ");
            }

            omciPrintf("%02d->%d  ", idx,
              extTagOperInfoP->dscp2Pbits.dscpToPbit[idx]);
        }
        omciPrintf("\n");
    }

    for (idx = 0; idx < extTagOperInfoP->numberOfEntries; idx++, tagOperP++)
    {
        omciPrintf("\n-----------------------------------------------------\n");
        omciPrintf("Rule index:          %d\n", idx);
        omciPrintf("Rule type:           %d(%s%s)\n",
          tagOperP->filterType, getRuleTypeName(tagOperP->filterType),
          tagOperP->isDefaultFilter ? " DEFAULT" : "");
        omciPrintf("Filter etherType:    %d\n",
          tagOperP->etherType);
        omciPrintf("Outer.filter         "
          "(prio = %-2d, vlanId = %-4d, tpid_de = %d)\n",
          tagOperP->outer.filter.prio, tagOperP->outer.filter.vlanId,
          tagOperP->outer.filter.tpid_de);
        omciPrintf("Inner.filter         "
          "(prio = %-2d, vlanId = %-4d, tpid_de = %d)\n",
          tagOperP->inner.filter.prio, tagOperP->inner.filter.vlanId,
          tagOperP->inner.filter.tpid_de);
        omciPrintf("Outer.treatment      "
          "(prio = %-2d, vlanId = %-4d, tpid_de = %d)\n",
          tagOperP->outer.treatment.prio, tagOperP->outer.treatment.vlanId,
          tagOperP->outer.treatment.tpid_de);
        omciPrintf("Inner.treatment      "
          "(prio = %-2d, vlanId = %-4d, tpid_de = %d)\n",
          tagOperP->inner.treatment.prio, tagOperP->inner.treatment.vlanId,
          tagOperP->inner.treatment.tpid_de);
        omciPrintf("Tags to remove:      %d %s\n",
          tagOperP->removeType,
          (tagOperP->removeType == OMCI_TREATMENT_DISCARD_FRAME) ?
          "(Discard the frame)" : "");

        omciDebug_dumpExtVlanPathFlow(extTagOperInfoP, tagOperP);
    }
}

/*****************************************************************************
*  FUNCTION:  omciDebug_dumpVlanFilterInfo
*  PURPOSE:   Debug function to display VLAN tagging filter info.
*  PARAMETERS:
*      bridgeMeId - related bridge ME id.
*      vlanFilterInfoP - pointer to VLAN tagging filter info.
*  RETURNS:
*      None.
*  NOTES:
*      None.
*****************************************************************************/
void omciDebug_dumpVlanFilterInfo(UINT32 bridgeMeId,
  OmciVlanTciFilterInfo_t *vlanFilterInfoP)
{
    OmciVlanTciFilter_t *vlanTciP = NULL;
    UINT32 idx;

    if ((vlanFilterInfoP == NULL) || (vlanFilterInfoP->pVlanTciTbl == NULL))
    {
        return;
    }

    omciPrintf("VLAN filter num:     %d  (forwardOperation = 0x%x, "
      "bridgeMeId = %u), %s\n",
      vlanFilterInfoP->numberOfEntries, vlanFilterInfoP->forwardOperation,
      bridgeMeId, isTciFilterInvalid(vlanFilterInfoP) ? "INVALID" :"");

    vlanTciP = vlanFilterInfoP->pVlanTciTbl;

    for (idx = 0; idx < vlanFilterInfoP->numberOfEntries; idx++, vlanTciP++)
    {
        /* Use signed type to print "-1" for OMCI_DONT_CARE. */
        omciPrintf("%-4d                 (pbits = %-3d, vlanId = %-5d, cfi = %d)\n",
          idx, (SINT8)vlanTciP->pbits, (SINT16)vlanTciP->vlanId,
          (SINT8)vlanTciP->cfi);
    }
}

/*****************************************************************************
*  FUNCTION:  omciDebug_dumpGemMapperInfo
*  PURPOSE:   Debug function to display 802.1p mapper for a GEM port.
*  PARAMETERS:
*      mapperMeId - related mapper ME id.
*      pbits - array of 802.1p mapper pbit info.
*  RETURNS:
*      None.
*  NOTES:
*      None.
*****************************************************************************/
void omciDebug_dumpGemMapperInfo(UINT32 mapperMeId, UINT8 pbits[])
{
    omciPrintf("-----------------------------------------------------\n");
    omciPrintf("GEM pbits:           %s%s%s%s%s%s%s%s (mapperMeId = %u)\n",
      getPbitStr(pbits[0]), getPbitStr(pbits[1]), getPbitStr(pbits[2]),
      getPbitStr(pbits[3]), getPbitStr(pbits[4]), getPbitStr(pbits[5]),
      getPbitStr(pbits[6]), getPbitStr(pbits[7]), mapperMeId);
}

/*****************************************************************************
*  FUNCTION:  omciDebug_dumpExtVlanInfoAll
*  PURPOSE:   Dump Extended VLAN ME configuration.
*  PARAMETERS:
*      None.
*  RETURNS:
*      None.
*  NOTES:
*      None.
*****************************************************************************/
void omciDebug_dumpExtVlanInfoAll(void)
{
    omciPrintf("\n-----------------------------------------------------\n");
    omciPrintf("Extended VLAN ME configuration:\n\n");

    mibWrapper_traverseObj(MDMOID_PPTP_ETHERNET_UNI, NULL,
      dumpSingleUniExtVlanInfo, NULL);
    mibWrapper_traverseObj(MDMOID_VIRTUAL_ETHERNET_INTERFACE_POINT, NULL,
      dumpSingleUniExtVlanInfo, NULL);
    mibWrapper_traverseObj(MDMOID_IP_HOST_CONFIG_DATA, NULL,
      dumpSingleUniExtVlanInfo, NULL);

    omciPrintf("\n");
}
