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
*      OMCI flow utility definitions.
*
*****************************************************************************/

#ifndef _OMCIPAL_FLOWUTIL_H_
#define _OMCIPAL_FLOWUTIL_H_

/* ---- Include Files ----------------------------------------------------- */

#include "omcisdk_dts.h"
#include "omciflow_defs.h"
#include "omcipal_util.h"


/* ---- Constants and Types ----------------------------------------------- */

#define VLAN_TAG_NUMS_ALL 0xff

typedef enum
{
    OMCI_TAG_DO_NOTHING = 0,
    OMCI_SINGLE_TAG_ADD,
    OMCI_SINGLE_TAG_REMOVE,
    OMCI_SINGLE_TAG_REPLACE,
    OMCI_DOUBLE_TAG_ADD,
    OMCI_DOUBLE_TAG_REMOVE,
    OMCI_DOUBLE_TAG_REPLACE
} OmciTagAction;


/* ---- Macro API definitions --------------------------------------------- */

#define initAnyPbitsArray(pbits) \
{ \
    UINT32 p; \
    for (p = OMCI_FILTER_PRIO_MIN; p <= OMCI_FILTER_PRIO_MAX; p++) \
    { \
        pbits[p] = p; \
    }\
}

#define getUsVlanTagNumFromUsFilterType(filterType) filterType

/* 0 - if any pbit is OMCI_FILTER_PRIO_NONE, 1 otherwise.*/
#define isEveryPbitInUse(pbits) \
 ((pbits[0] == OMCI_FILTER_PRIO_NONE) ? FALSE : \
  (pbits[1] == OMCI_FILTER_PRIO_NONE) ? FALSE : \
  (pbits[2] == OMCI_FILTER_PRIO_NONE) ? FALSE : \
  (pbits[3] == OMCI_FILTER_PRIO_NONE) ? FALSE : \
  (pbits[4] == OMCI_FILTER_PRIO_NONE) ? FALSE : \
  (pbits[5] == OMCI_FILTER_PRIO_NONE) ? FALSE : \
  (pbits[6] == OMCI_FILTER_PRIO_NONE) ? FALSE : \
  (pbits[7] == OMCI_FILTER_PRIO_NONE) ? FALSE : TRUE)

/*
 * EXT VLAN downstream mode code point handling.
 * Clause 9.3.13 states when the downstream mode is 0 (inverse action),
 * the filter and treatment of unmatched frames is left to the ONU
 * implementation. This implementation accepts unmatched downstream frames
 * when the configurable mode is enabled.
 */
#define isExtVlanDsModeDefaultPass(dsMode, ruleMode) \
  ((dsMode == OMCI_XVLAN_DOWNSTREAM_VIDPBITF) || \
  (dsMode == OMCI_XVLAN_DOWNSTREAM_VIDF) || \
  (dsMode == OMCI_XVLAN_DOWNSTREAM_PBITF) || \
  (dsMode == OMCI_XVLAN_DOWNSTREAM_NONE) || \
  ((dsMode == OMCI_XVLAN_DOWNSTREAM_INVERSE) && \
  (extVlanDefaultRuleModeDsEnabled(ruleMode) == TRUE)))

/* Check if there is any DS rule in inverse mode. */
#define isExtVlanDsRuleEmptyInInverseMode(extVlanTagOperInfo, defaultActionNum) \
  ((extVlanTagOperInfo.downstreamMode == OMCI_XVLAN_DOWNSTREAM_INVERSE) && \
  (extVlanTagOperInfo.numberOfEntries == extVlanTagOperInfo.defaultRuleNum) && \
  (extVlanTagOperInfo.numberOfEntries == defaultActionNum))

#define palRuleTrace(fmt, arg...) \
  omciPalTrace(OMCI_DEBUG_MODULE_PAL, "palrule", __FUNCTION__, fmt, ##arg)

#define extVlanDefaultRuleModeUsEnabled(m) \
  ((m == OMCI_FLOW_UPSTREAM) || (m == OMCI_FLOW_BOTH))
#define extVlanDefaultRuleModeDsEnabled(m) \
  ((m == OMCI_FLOW_DOWNSTREAM) || (m == OMCI_FLOW_BOTH))

#define gotoOutOnInvalidIfName(_devIf, _vlanIf, _ret, _out) \
  if ((isIfNameValid(_devIf) != TRUE) || (isIfNameValid(_vlanIf) != TRUE)) \
  { \
      _ret = BCMRET_INVALID_ARGUMENTS; \
      omciLog_error("Invalid DEV or VLAN interface name"); \
      goto _out; \
  } \

#define gotoOutOnInvalidPbits(_pbits, _ret, _out) \
  if (_pbits == NULL) \
  { \
      _ret = BCMRET_INVALID_ARGUMENTS;  \
      omciLog_error("Invalid pbits");  \
      goto _out;  \
  }

/* #define SUPPORT_PBIT_COPY_BY_MULTIPLY */
#ifdef SUPPORT_PBIT_COPY_BY_MULTIPLY
#define getPbitMultiplyFlag(pExtVlanTag, tagAction) \
  (((pExtVlanTag->filterType == OMCI_FILTER_TYPE_SINGLE_TAG) || \
  (pExtVlanTag->filterType == OMCI_FILTER_TYPE_DOUBLE_TAG)) && \
  ((tagAction == OMCI_SINGLE_TAG_ADD) && \
  (pExtVlanTag->inner.treatment.prio == \
  OMCI_TREATMENT_PRIO_COPY_FROM_INNER)))
#else /* SUPPORT_PBIT_COPY_BY_MULTIPLY */
#define getPbitMultiplyFlag(pExtVlanTag, tagAction) FALSE
#endif /* SUPPORT_PBIT_COPY_BY_MULTIPLY */

/* Debug prints. */

#define dumpUniPortInfoSummary(_up, _ui) \
{ \
  palRuleTrace("\nUNI port (phyType=%d, phyId=%u)\n" \
    "  Related MEs: uniOid=%u, uniMeId=%u, bridgeOid=%u, bridgeMeId=%u, " \
       "bpcdMeId=%u, brgName=%s\n" \
    "  UNI OMCI config flags: veipUni=%d, dscpToPbit=%d, simpleVlan=%d, " \
       "extVlan=%d, usMcastTci=%d, dsMcastTci=%d, igmpRatelimit=%d, " \
       "macLearningDepth=%d\n" \
    "  PAL info: devIf=%s, vlanIf=%s, isVlanIfExistNew=%d\n\n", \
    (_up)->phyType, (_up)->phyId, (_ui)->uniOid, (_ui)->uniMeId, (_ui)->bridgeOid, \
    (_ui)->bridgeMeId, (_ui)->bpcdMeId, (_ui)->brgName, \
    isUniVeipUni(_ui), isUniDscpToPbitExist(_ui), isUniSimpleVlanExist(_ui), \
    isUniExtVlanExist(_ui), isUniUsMcastTciExist(_ui), \
    isUniDsMcastTciExist(_ui), isUniIgmpRateLimitExist(_ui), \
    isUniMacLimitExist(_ui), CHECK_INTF_PTR(getUniDevInterface(_ui)), \
    CHECK_INTF_PTR(getUniVlanInterface(_ui)), (_ui)->isVlanIfExistNew); \
}

#define dumpAniPortInfoSummary(_ap, _ai) \
{ \
  palRuleTrace("\nANI port (phyType=%d, phyId=%u, gemPortType=%u)\n" \
    "  GEM config: gemMeId=%u, portId=%u, dir=%u, portType=%u, drvIdx=%u, " \
       "usPQId=%u, dsPQId=%u, dsQOption=%u\n" \
    "  GEM OMCI config flags: dscpToPbit=%d, pbits=%d, tciFilter=%d, " \
       "tmOption=%d, mapperDsMode=%d\n" \
    "  ANI/UNI info: modelType=%u, brgMapperId=%u\n" \
    "  PAL info: devIf=%s, vlanIf=%s, isVlanIfExistNew=%d\n\n", \
    (_ap)->phyType, (_ap)->phyId, (_ap)->gemPortType, \
    getGemCfg(_ai)->gemMeId, getGemCfg(_ai)->portId, getGemCfg(_ai)->dir, \
    getGemCfg(_ai)->portType, getGemCfg(_ai)->drvIdx, getGemCfg(_ai)->usPQId, \
    getGemCfg(_ai)->dsPQId, getGemCfg(_ai)->setDsQOption, \
    getAniCfg(_ai)->hasDscpToPbit, getAniCfg(_ai)->hasPbits, \
    getAniCfg(_ai)->hasTciFilter, getOnuTmOption(_ai), \
    getOnuMapperDsMode(_ai), getGemModelType(_ai), getGemBrgMapperId(_ai), \
    CHECK_INTF_PTR(getAniDevInterface(_ai)), \
    CHECK_INTF_PTR(getAniVlanInterface(_ai)), \
    (_ai)->palAniInfo.isVlanIfExistNew); \
}


/* ---- Function Prototypes ----------------------------------------------- */

OmciTagAction flowUtl_getExtVlanTagAction(OmciExtVlanTagOper_t *pExtVlanTag);
UINT32 flowUtl_getDsVlanTagNumFromUsFilterType(OmciExtVlanTagOper_t
  *pExtVlanTag);
BcmRet flowUtl_extractUsIgmpPathFlow(UINT8 tagNum, UINT8 tagType,
  UINT16 mcastTci, OmciPathFlow_t *pathFlowP);
BcmRet flowUtl_extractDsIgmpMcastPathFlow(UINT8 tagNum, UINT8 tagType,
  UBOOL8 isIgmp, UINT16 mcastAniVid, UINT16 mcastTci,
  OmciPathFlow_t *pathFlowP);


#endif /* _OMCIPAL_FLOWUTIL_H_ */
