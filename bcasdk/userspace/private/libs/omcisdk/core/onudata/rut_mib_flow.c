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
*      Functions in this file extract the data flow information from the
*      OMCI data model. A flow in OMCI data model is defined by three MEs:
*      Simple/Extended VLAN Tagging Operations, 802.1p Mapper, and VLAN
*      Tagging Filter.
*
*****************************************************************************/

/* ---- Include Files ----------------------------------------------------- */

#include "owsvc_api.h"
#include "rut_mib_flow.h"


/* ---- Private Constants and Types --------------------------------------- */


/* ---- Macro API definitions --------------------------------------------- */

#define outerTreatPrio(_ruleP) ((_ruleP)->outer.treatment.prio)
#define innerTreatPrio(_ruleP) ((_ruleP)->inner.treatment.prio)

#define isVlanFilterEmpty(_vfP)  \
  ((_vfP) != NULL && OMCI_IS_DONT_CARE((_vfP)->tpid) && \
  OMCI_IS_DONT_CARE((_vfP)->pbits) && OMCI_IS_DONT_CARE((_vfP)->dei) && \
  OMCI_IS_DONT_CARE((_vfP)->vid))

/* Definitions related to setting e_ETH_ACTION_MODIFY_TAG for each VLAN tag. */
#define clrNewVlanActions(_pathFlowP) \
  ((_pathFlowP)->action.newVlanActions = 0)
#define getNewVlanActions(_pathFlowP) \
  ((_pathFlowP)->action.newVlanActions)
#define addModifyTagEthActionIfVlanActionExist(_pathFlowP) \
{ \
    if (getNewVlanActions(_pathFlowP) != 0) \
    { \
        OMCI_ADD_ETH_ACTION((_pathFlowP), e_ETH_ACTION_MODIFY_TAG); \
        clrNewVlanActions(_pathFlowP); \
    } \
}
#define isVlanActionEmpty(_pathFlowP) ((_pathFlowP)->action.vlanActionIx == 0)


/* ---- Private Function Prototypes --------------------------------------- */

static CmsRet extVlan2PathFlowEtherType(OmciExtVlanTagOper_t *tagRuleP,
  OmciPathFlow_t *pathFlowP);
static CmsRet parseExtendedVlanOper(UINT16 inputTpid, UINT16 outputTpid,
  OmciExtVlanTagOper_t *tagRuleP, OmciPathFlow_t *pPathFlow,
  UINT8 *pIsDefaultRule);
static void printPathVlanFilter(const OmciFlowFilterVlanVal_t *pVlanTag);
static UINT32 searchEthAction(OmciPathFlow_t *pPathFlow,
  OmciEthActionType_t type);
static CmsRet processVlanFilter(UINT8 fwdOper, OmciVlanTciFilter_t *vlanTciP,
  OmciPathFlow_t *pathFlowP);
static CmsRet processTagOperations(UINT16 inputTpid, UINT16 outputTpid,
  UINT8 vlanDsMode, OmciExtVlanTagOper_t *tagRuleP,
  OmciPathFlow_t *pathFlowUsP, OmciPathFlow_t *pathFlowDsP);
static CmsRet processPbitsMapper(UINT8 mapperPbits, OmciPathFlow_t *pathFlowUsP);


/* ---- Private Variables ------------------------------------------------- */

static char *omciEthActionName[] = OMCI_ETH_ACTION_NAME;
static char *omciVlanActionName[] = OMCI_VLAN_ACTION_NAME;


/* ---- Functions --------------------------------------------------------- */

/*****************************************************************************
*  FUNCTION:  extVlan2PathFlowEtherType
*  PURPOSE:   Translate Extended VLAN tag rule to path flow etherType filter.
*  PARAMETERS:
*      tagRuleP - pointer to OmciExtVlanTagOper_t.
*      pathFlowP - pointer to the path flow.
*  RETURNS:
*      CmsRet.
*  NOTES:
*      None.
*****************************************************************************/
static CmsRet extVlan2PathFlowEtherType(OmciExtVlanTagOper_t *tagRuleP,
  OmciPathFlow_t *pathFlowP)
{
    CmsRet ret = CMSRET_SUCCESS;

    switch (tagRuleP->etherType)
    {
        case OMCI_FILTER_ETHER_IPOE:
            pathFlowP->filter.ethType.cmpOp = e_CMP_EQ;
            pathFlowP->filter.ethType.val = OMCI_FILTER_ETHER_0800;
            break;
        case OMCI_FILTER_ETHER_PPPOE:
            pathFlowP->filter.ethType.cmpOp = e_CMP_EQ;
            pathFlowP->filter.ethType.val = OMCI_FILTER_ETHER_8863;
            break;
        case OMCI_FILTER_ETHER_ARP:
            pathFlowP->filter.ethType.cmpOp = e_CMP_EQ;
            pathFlowP->filter.ethType.val = OMCI_FILTER_ETHER_0806;
            break;
        case OMCI_FILTER_ETHER_IPV6:
            pathFlowP->filter.ethType.cmpOp = e_CMP_EQ;
            pathFlowP->filter.ethType.val = OMCI_FILTER_ETHER_86DD;
            break;
        case OMCI_FILTER_ETHER_EAPOL:
            pathFlowP->filter.ethType.cmpOp = e_CMP_EQ;
            pathFlowP->filter.ethType.val = OMCI_FILTER_ETHER_888E;
            break;
        case OMCI_FILTER_ETHER_NONE:
            pathFlowP->filter.ethType.cmpOp = e_CMP_EQ;
            pathFlowP->filter.ethType.val = OMCI_DONT_CARE;
            break;
        default:
            omciLog_error("Invalid etherType filter: <%d>",
              tagRuleP->etherType);
            ret = CMSRET_INVALID_ARGUMENTS;
    }

    return ret;
}

/*****************************************************************************
*  FUNCTION:  rutMib_insertTagOnSingleOrDoubleTaggedVidTpidDeiAction
*  PURPOSE:   Add a VLAN tag on a single or double tagged flow. This function
*             determines the VID, TPID, and DEI values of a newly inserted tag.
*             Applicable to (C-F)->(X-C-F), (F)->(X-F), (C-F)->(Y-X-F), or
*             (S-C-F)->(X-S-C-F).
*  PARAMETERS:
*      outputTpid - output TPID in EXT VLAN ME.
*      pVlanTagRule - pointer to an VLAN tag rule (filter and action).
*      pPathFlow - pointer to the path flow (result).
*  RETURNS:
*      CmsRet.
*  NOTES:
*      None.
*****************************************************************************/
static CmsRet rutMib_insertTagOnSingleOrDoubleTaggedVidTpidDeiAction(
  UINT16 outputTpid, OmciVlanTagRule_t *pVlanTagRule,
  OmciPathFlow_t *pPathFlow)
{
    CmsRet ret = CMSRET_SUCCESS;

    /* vid treatment. */

    if (pVlanTagRule->treatment.vlanId <= OMCI_TREATMENT_VLANID_MAX)
    {
        OMCI_ADD_VLAN_ACTION(pPathFlow, e_VLAN_ACTION_SET_VID,
          pVlanTagRule->treatment.vlanId, 0, 0);
    }
    else if (pVlanTagRule->treatment.vlanId ==
      OMCI_TREATMENT_VLANID_COPY_FROM_INNER)
    {
        OMCI_ADD_VLAN_ACTION(pPathFlow, e_VLAN_ACTION_COPY_VID_FROM_TAG,
          0, 0, 1);
    }
    else if (pVlanTagRule->treatment.vlanId ==
      OMCI_TREATMENT_VLANID_COPY_FROM_OUTER)
    {
        omciLog_error("Cannot copy outer VID from single-tagged frame");

        ret = CMSRET_INVALID_ARGUMENTS;
        goto out;
    }
    else
    {
        omciLog_error("Invalid inner.treatment.vlanId: <%d>",
          pVlanTagRule->treatment.vlanId);

        ret = CMSRET_INVALID_ARGUMENTS;
        goto out;
    }

    /* tpid/dei treatment. */

    switch (pVlanTagRule->treatment.tpid_de)
    {
        case OMCI_TREATMENT_TPID_DE_COPY_FROM_INNER:
            OMCI_ADD_VLAN_ACTION(pPathFlow, e_VLAN_ACTION_COPY_TPID_FROM_TAG,
              0, 0, 1);
            OMCI_ADD_VLAN_ACTION(pPathFlow, e_VLAN_ACTION_COPY_DEI_FROM_TAG,
              0, 0, 1);
            break;

        case OMCI_TREATMENT_TPID_OUTPUT_DE_COPY_FROM_INNER:
            OMCI_ADD_VLAN_ACTION(pPathFlow, e_VLAN_ACTION_SET_TPID,
              outputTpid, 0, 0);
            OMCI_ADD_VLAN_ACTION(pPathFlow, e_VLAN_ACTION_COPY_DEI_FROM_TAG,
              0, 0, 1);
            break;

        case OMCI_TREATMENT_TPID_DE_COPY_FROM_OUTER:
        case OMCI_TREATMENT_TPID_OUTPUT_DE_COPY_FROM_OUTER:
            omciLog_error("Cannot copy outer TPID/DE from single-tagged frame: <%d>",
              pVlanTagRule->treatment.tpid_de);
            ret = CMSRET_INVALID_ARGUMENTS;
            goto out;

        case OMCI_TREATMENT_TPID_8100_DE_X:
            OMCI_ADD_VLAN_ACTION(pPathFlow, e_VLAN_ACTION_SET_TPID,
              C_TAG_TPID, 0, 0);
            /* Not expected for adding a tag. Set DEI to 0. */
            omciLog_notice("Unexpected inner.treatment.tpid_de: <%d>",
              pVlanTagRule->treatment.tpid_de);
            OMCI_ADD_VLAN_ACTION(pPathFlow, e_VLAN_ACTION_SET_DEI, 0, 0, 0);
            break;

        case OMCI_TREATMENT_TPID_OUTPUT_DE_0:
            OMCI_ADD_VLAN_ACTION(pPathFlow, e_VLAN_ACTION_SET_TPID,
              outputTpid, 0, 0);
            OMCI_ADD_VLAN_ACTION(pPathFlow, e_VLAN_ACTION_SET_DEI,
              0, 0, 0);
            break;

        case OMCI_TREATMENT_TPID_OUTPUT_DE_1:
            OMCI_ADD_VLAN_ACTION(pPathFlow, e_VLAN_ACTION_SET_TPID,
              outputTpid, 0, 0);
            OMCI_ADD_VLAN_ACTION(pPathFlow, e_VLAN_ACTION_SET_DEI,
              1, 0, 0);
            break;

        case OMCI_TREATMENT_TPID_DE_RESERVED:
        default:
            omciLog_error("Invalid inner.treatment.tpid_de: <%d>",
              pVlanTagRule->treatment.tpid_de);
            ret = CMSRET_INVALID_ARGUMENTS;
            goto out;
    }

out:
    return ret;
}

/*****************************************************************************
*  FUNCTION:  rutMib_modifySingleTaggedVidTpidDeiAction
*  PURPOSE:   Modify the VID, TPID, and DEI values of an existing tag.
*             Applicable to (C-F) -> (X-F).
*  PARAMETERS:
*      outputTpid - output TPID in EXT VLAN ME.
*      tagRuleP - pointer to an Extended VLAN tag rule.
*      pPathFlow - pointer to the path flow (result).
*      toTag - 0 for outer tag, 1 for inner tag.
*  RETURNS:
*      CmsRet.
*  NOTES:
*      None.
*****************************************************************************/
static CmsRet rutMib_modifySingleTaggedVidTpidDeiAction(UINT16 outputTpid,
  OmciExtVlanTagOper_t *tagRuleP, OmciPathFlow_t *pPathFlow, UINT8 toTag)
{
    CmsRet ret = CMSRET_SUCCESS;

    /* vid treatment. */

    if (tagRuleP->inner.treatment.vlanId <= OMCI_TREATMENT_VLANID_MAX)
    {
        OMCI_ADD_VLAN_ACTION(pPathFlow, e_VLAN_ACTION_SET_VID,
          tagRuleP->inner.treatment.vlanId, toTag, 0);
    }
    else if (tagRuleP->inner.treatment.vlanId ==
      OMCI_TREATMENT_VLANID_COPY_FROM_INNER)
    {
        /* Keep the inner VID. */
    }
    else if (tagRuleP->inner.treatment.vlanId ==
      OMCI_TREATMENT_VLANID_COPY_FROM_OUTER)
    {
        omciLog_error("Cannot copy outer VID from single-tagged frame");

        ret = CMSRET_INVALID_ARGUMENTS;
        goto out;
    }
    else
    {
        omciLog_error("Invalid inner.treatment.vlanId: <%d>",
          tagRuleP->inner.treatment.vlanId);

        ret = CMSRET_INVALID_ARGUMENTS;
        goto out;
    }

    /* tpid/dei treatment. */

    switch (tagRuleP->inner.treatment.tpid_de)
    {
        case OMCI_TREATMENT_TPID_DE_COPY_FROM_INNER:
            /* Keep both the inner TPID and DEI. */
            break;

        case OMCI_TREATMENT_TPID_OUTPUT_DE_COPY_FROM_INNER:
            OMCI_ADD_VLAN_ACTION(pPathFlow, e_VLAN_ACTION_SET_TPID,
              outputTpid, toTag, 0);
            /* Keep the inner DEI. */
            break;

        case OMCI_TREATMENT_TPID_DE_COPY_FROM_OUTER:
        case OMCI_TREATMENT_TPID_OUTPUT_DE_COPY_FROM_OUTER:
            omciLog_error("Cannot copy outer TPID/DE from single-tagged "
              "frame: <%d>",
              tagRuleP->inner.treatment.tpid_de);
            ret = CMSRET_INVALID_ARGUMENTS;
            break;

        case OMCI_TREATMENT_TPID_8100_DE_X:
            OMCI_ADD_VLAN_ACTION(pPathFlow, e_VLAN_ACTION_SET_TPID,
              C_TAG_TPID, toTag, 0);
            /* Keep the inner DEI. */
            break;

        case OMCI_TREATMENT_TPID_OUTPUT_DE_0:
            OMCI_ADD_VLAN_ACTION(pPathFlow, e_VLAN_ACTION_SET_TPID,
              outputTpid, toTag, 0);
            OMCI_ADD_VLAN_ACTION(pPathFlow, e_VLAN_ACTION_SET_DEI,
              0, toTag, 0);
            break;

        case OMCI_TREATMENT_TPID_OUTPUT_DE_1:
            OMCI_ADD_VLAN_ACTION(pPathFlow, e_VLAN_ACTION_SET_TPID,
              outputTpid, toTag, 0);
            OMCI_ADD_VLAN_ACTION(pPathFlow, e_VLAN_ACTION_SET_DEI,
              1, toTag, 0);
            break;

        case OMCI_TREATMENT_TPID_DE_RESERVED:
        default:
            omciLog_error("Invalid inner.treatment.tpid_de: <%d>",
              tagRuleP->inner.treatment.tpid_de);
            ret = CMSRET_INVALID_ARGUMENTS;
            break;
    }

out:
    return ret;
}

/*****************************************************************************
*  FUNCTION:  rutMib_insertModifyTagOnSingleTagged
*  PURPOSE:   Modify the VID, TPID, and DEI values of an existing tag, and
*             add a new tag.
*             Applicable to (C-F)->(Y-X-F).
*  PARAMETERS:
*      outputTpid - output TPID in EXT VLAN ME.
*      tagRuleP - pointer to an Extended VLAN tag rule.
*      pPathFlow - pointer to the path flow (result).
*  RETURNS:
*      CmsRet.
*  NOTES:
*      None.
*****************************************************************************/
static CmsRet rutMib_insertModifyTagOnSingleTagged(UINT16 outputTpid,
  OmciExtVlanTagOper_t *tagRuleP, OmciPathFlow_t *pPathFlow)
{
    CmsRet ret = CMSRET_SUCCESS;

    if (tagRuleP->inner.treatment.prio == OMCI_TREATMENT_PRIO_DONT_ADD)
    {
        omciLog_error("Cannot remove inner tag and add outer tag");

        ret = CMSRET_INVALID_ARGUMENTS;
        goto out;
    }
    else if ((innerTreatPrio(tagRuleP) <= OMCI_TREATMENT_PRIO_MAX) ||
      (innerTreatPrio(tagRuleP) == OMCI_TREATMENT_PRIO_COPY_FROM_INNER) ||
      (innerTreatPrio(tagRuleP) == OMCI_TREATMENT_PRIO_COPY_FROM_OUTER) ||
      (innerTreatPrio(tagRuleP) == OMCI_TREATMENT_PRIO_DERIVE_FROM_DSCP))
    {
        /* Insert outer tag. */
        OMCI_ADD_ETH_ACTION(pPathFlow, e_ETH_ACTION_PUSH_TAG);

        if (outerTreatPrio(tagRuleP) <= OMCI_TREATMENT_PRIO_MAX)
        {
            /* Set outer pbits to Py. */
            OMCI_ADD_VLAN_ACTION(pPathFlow, e_VLAN_ACTION_SET_PBITS,
              outerTreatPrio(tagRuleP), 0, 0);
        }
        else if (outerTreatPrio(tagRuleP) ==
          OMCI_TREATMENT_PRIO_COPY_FROM_INNER)
        {
            /* Copy pbits from inner tag. */
            OMCI_ADD_VLAN_ACTION(pPathFlow,
              e_VLAN_ACTION_COPY_PBITS_FROM_TAG,
              0, 0, 1);
        }
        else if (outerTreatPrio(tagRuleP) ==
          OMCI_TREATMENT_PRIO_DERIVE_FROM_DSCP)
        {
            /* dscp to pbits from outer tag. */
            OMCI_ADD_VLAN_ACTION(pPathFlow,
              e_VLAN_ACTION_XLATE_PBITS_FROM_DSCP,
              0, 0, 0);
        }

        /* Process outer VID, TPID, and DEI. */
        ret = rutMib_insertTagOnSingleOrDoubleTaggedVidTpidDeiAction(
          outputTpid, &tagRuleP->outer, pPathFlow);
        if (ret != CMSRET_SUCCESS)
        {
            goto out;
        }

        /* Modify existing tag. */

        if (tagRuleP->inner.treatment.prio <= OMCI_TREATMENT_PRIO_MAX)
        {
            /* Set inner pbits to Px. */
            OMCI_ADD_VLAN_ACTION(pPathFlow, e_VLAN_ACTION_SET_PBITS,
              tagRuleP->inner.treatment.prio, 1, 0);
        }
        else if (tagRuleP->inner.treatment.prio ==
          OMCI_TREATMENT_PRIO_COPY_FROM_OUTER)
        {
            /* Copy pbits from outer tag. */
            OMCI_ADD_VLAN_ACTION(pPathFlow,
              e_VLAN_ACTION_COPY_PBITS_FROM_TAG,
              0, 1, 0);
        }
        else if (tagRuleP->inner.treatment.prio ==
          OMCI_TREATMENT_PRIO_DERIVE_FROM_DSCP)
        {
            /* dscp to pbits from inner tag. */
            OMCI_ADD_VLAN_ACTION(pPathFlow,
              e_VLAN_ACTION_XLATE_PBITS_FROM_DSCP,
              0, 1, 1);
        }

        /* Process inner VID, TPID, and DEI. */
        ret = rutMib_modifySingleTaggedVidTpidDeiAction(outputTpid,
          tagRuleP, pPathFlow, 1);
        if (ret != CMSRET_SUCCESS)
        {
            goto out;
        }
    }
    else
    {
        omciLog_error("Invalid inner.treatment.prio: <%d>",
          tagRuleP->inner.treatment.prio);

        ret = CMSRET_INVALID_ARGUMENTS;
        goto out;
    }

out:
    return ret;
}

/*****************************************************************************
*  FUNCTION:  rutMib_modifyInnerTaggedFlowActions
*  PURPOSE:   Modify the VID, TPID, and DEI values of an inner tag.
*             Applicable to (S-C-F)->(Y-X-F).
*  PARAMETERS:
*      outputTpid - output TPID in EXT VLAN ME.
*      tagRuleP - pointer to an Extended VLAN tag rule.
*      pPathFlow - pointer to the path flow (result).
*  RETURNS:
*      CmsRet.
*  NOTES:
       outer of OmciPathFlow_t is outer of OmciExtVlanTagOper_t (e_VLAN_TAG0).
*      inner of OmciPathFlow_t is inner of OmciExtVlanTagOper_t (e_VLAN_TAG1),
*****************************************************************************/
static CmsRet rutMib_modifyInnerTaggedFlowActions(UINT16 outputTpid,
  OmciVlanTagRule_t *tagRuleP, OmciPathFlow_t *pPathFlow)
{
    CmsRet ret = CMSRET_SUCCESS;

    /* Inner pbits treatment. */

    if (tagRuleP->treatment.prio <= OMCI_TREATMENT_PRIO_MAX)
    {
        OMCI_ADD_VLAN_ACTION(pPathFlow, e_VLAN_ACTION_SET_PBITS,
          tagRuleP->treatment.prio, e_VLAN_TAG1, OMCI_DONT_CARE);
    }
    else if (tagRuleP->treatment.prio == OMCI_TREATMENT_PRIO_COPY_FROM_INNER)
    {
        /* Keep pbits from inner tag. */
    }
    else if (tagRuleP->treatment.prio == OMCI_TREATMENT_PRIO_DERIVE_FROM_DSCP)
    {
        pPathFlow->filter.ipv4.cmpOp = e_CMP_EQ;
        pPathFlow->filter.ipv4.type = e_IPV4_FILT_DSCP_1P;
        OMCI_ADD_VLAN_ACTION(pPathFlow, e_VLAN_ACTION_XLATE_PBITS_FROM_DSCP,
          0, e_VLAN_TAG1, OMCI_DONT_CARE);
    }
    else if (tagRuleP->treatment.prio == OMCI_TREATMENT_PRIO_COPY_FROM_OUTER)
    {
        OMCI_ADD_VLAN_ACTION(pPathFlow, e_VLAN_ACTION_COPY_PBITS_FROM_TAG,
          0, e_VLAN_TAG1, e_VLAN_TAG0);
    }
    else if (tagRuleP->treatment.prio != OMCI_TREATMENT_PRIO_DONT_ADD)
    {
        omciLog_error("Invalid inner.treatment.prio: <%d>",
          tagRuleP->treatment.prio);
        ret = CMSRET_INVALID_ARGUMENTS;
        goto out;
    }

    /* Inner vid treatment. */

    if (tagRuleP->treatment.vlanId <= OMCI_TREATMENT_VLANID_MAX)
    {
        OMCI_ADD_VLAN_ACTION(pPathFlow, e_VLAN_ACTION_SET_VID,
          tagRuleP->treatment.vlanId, e_VLAN_TAG1, OMCI_DONT_CARE);
    }
    else if (tagRuleP->treatment.vlanId == OMCI_TREATMENT_VLANID_COPY_FROM_INNER)
    {
        /* Keep the inner vid. */
    }
    else if (tagRuleP->treatment.vlanId == OMCI_TREATMENT_VLANID_COPY_FROM_OUTER)
    {
        OMCI_ADD_VLAN_ACTION(pPathFlow, e_VLAN_ACTION_COPY_VID_FROM_TAG,
          0, e_VLAN_TAG1, e_VLAN_TAG0);
    }
    else
    {
        omciLog_error("Invalid inner.treatment.vlanId: <%d>",
          tagRuleP->treatment.vlanId);
        ret = CMSRET_INVALID_ARGUMENTS;
        goto out;
    }

    /* Inner tpid/dei treatment. */

    switch (tagRuleP->treatment.tpid_de)
    {
        case OMCI_TREATMENT_TPID_DE_COPY_FROM_INNER:
            /* Keep both the inner TPID and DEI. */
            break;

        case OMCI_TREATMENT_TPID_DE_COPY_FROM_OUTER:
            OMCI_ADD_VLAN_ACTION(pPathFlow, e_VLAN_ACTION_COPY_TPID_FROM_TAG,
              0, e_VLAN_TAG1, e_VLAN_TAG0);
            OMCI_ADD_VLAN_ACTION(pPathFlow, e_VLAN_ACTION_COPY_DEI_FROM_TAG,
              0, e_VLAN_TAG1, e_VLAN_TAG0);
            break;

        case OMCI_TREATMENT_TPID_OUTPUT_DE_COPY_FROM_INNER:
            OMCI_ADD_VLAN_ACTION(pPathFlow, e_VLAN_ACTION_SET_TPID,
              outputTpid, e_VLAN_TAG1, OMCI_DONT_CARE);
            break;

        case OMCI_TREATMENT_TPID_OUTPUT_DE_COPY_FROM_OUTER:
            OMCI_ADD_VLAN_ACTION(pPathFlow, e_VLAN_ACTION_SET_TPID,
              outputTpid, e_VLAN_TAG1, OMCI_DONT_CARE);
            OMCI_ADD_VLAN_ACTION(pPathFlow, e_VLAN_ACTION_COPY_DEI_FROM_TAG,
              0, e_VLAN_TAG1, e_VLAN_TAG0);
            break;

        case OMCI_TREATMENT_TPID_8100_DE_X:
            OMCI_ADD_VLAN_ACTION(pPathFlow, e_VLAN_ACTION_SET_TPID,
              C_TAG_TPID, e_VLAN_TAG1, OMCI_DONT_CARE);
            OMCI_ADD_VLAN_ACTION(pPathFlow, e_VLAN_ACTION_SET_DEI,
              0, e_VLAN_TAG1, OMCI_DONT_CARE);
            break;

        case OMCI_TREATMENT_TPID_OUTPUT_DE_0:
            OMCI_ADD_VLAN_ACTION(pPathFlow, e_VLAN_ACTION_SET_TPID,
              outputTpid, e_VLAN_TAG1, OMCI_DONT_CARE);
            OMCI_ADD_VLAN_ACTION(pPathFlow, e_VLAN_ACTION_SET_DEI,
              0, e_VLAN_TAG1, OMCI_DONT_CARE);
            break;

        case OMCI_TREATMENT_TPID_OUTPUT_DE_1:
            OMCI_ADD_VLAN_ACTION(pPathFlow, e_VLAN_ACTION_SET_TPID,
              outputTpid, e_VLAN_TAG1, OMCI_DONT_CARE);
            OMCI_ADD_VLAN_ACTION(pPathFlow, e_VLAN_ACTION_SET_DEI,
              1, e_VLAN_TAG1, OMCI_DONT_CARE);
            break;

        case OMCI_TREATMENT_TPID_DE_RESERVED:
        default:
            omciLog_error("Invalid inner.treatment.tpid_de: <%d>",
              tagRuleP->treatment.tpid_de);
            ret = CMSRET_INVALID_ARGUMENTS;
            break;
    }

out:
    return ret;
}

/*****************************************************************************
*  FUNCTION:  rutMib_modifyOuterTaggedFlowActions
*  PURPOSE:   Modify the VID, TPID, and DEI values of an outer tag.
*             Applicable to (S-C-F)->(Y-X-F).
*  PARAMETERS:
*      outputTpid - output TPID in EXT VLAN ME.
*      tagRuleP - pointer to an Extended VLAN tag rule.
*      pPathFlow - pointer to the path flow (result).
*  RETURNS:
*      CmsRet.
*  NOTES:
       outer of OmciPathFlow_t is outer of OmciExtVlanTagOper_t (e_VLAN_TAG0).
*      inner of OmciPathFlow_t is inner of OmciExtVlanTagOper_t (e_VLAN_TAG1),
*****************************************************************************/
static CmsRet rutMib_modifyOuterTaggedFlowActions(UINT16 outputTpid,
  OmciVlanTagRule_t *tagRuleP, OmciPathFlow_t *pPathFlow)
{
    CmsRet ret = CMSRET_SUCCESS;

    /* Outer pbits treatment. */

    if (tagRuleP->treatment.prio <= OMCI_TREATMENT_PRIO_MAX)
    {
        OMCI_ADD_VLAN_ACTION(pPathFlow, e_VLAN_ACTION_SET_PBITS,
          tagRuleP->treatment.prio, e_VLAN_TAG0, OMCI_DONT_CARE);
    }
    else if (tagRuleP->treatment.prio == OMCI_TREATMENT_PRIO_COPY_FROM_INNER)
    {
        OMCI_ADD_VLAN_ACTION(pPathFlow, e_VLAN_ACTION_COPY_PBITS_FROM_TAG,
          0, e_VLAN_TAG0, e_VLAN_TAG1);
    }
    else if (tagRuleP->treatment.prio == OMCI_TREATMENT_PRIO_DERIVE_FROM_DSCP)
    {
        pPathFlow->filter.ipv4.cmpOp = e_CMP_EQ;
        pPathFlow->filter.ipv4.type = e_IPV4_FILT_DSCP_1P;
        OMCI_ADD_VLAN_ACTION(pPathFlow, e_VLAN_ACTION_XLATE_PBITS_FROM_DSCP,
          0, e_VLAN_TAG0, OMCI_DONT_CARE);
    }
    else if (tagRuleP->treatment.prio == OMCI_TREATMENT_PRIO_COPY_FROM_OUTER)
    {
        /* Keep pbits from outer tag. */
    }
    else if (tagRuleP->treatment.prio != OMCI_TREATMENT_PRIO_DONT_ADD)
    {
        omciLog_error("Invalid outer.treatment.prio: <%d>",
          tagRuleP->treatment.prio);
        ret = CMSRET_INVALID_ARGUMENTS;
        goto out;
    }

    /* Outer vid treatment. */

    if (tagRuleP->treatment.vlanId <= OMCI_TREATMENT_VLANID_MAX)
    {
        OMCI_ADD_VLAN_ACTION(pPathFlow, e_VLAN_ACTION_SET_VID,
          tagRuleP->treatment.vlanId, e_VLAN_TAG0, OMCI_DONT_CARE);
    }
    else if (tagRuleP->treatment.vlanId == OMCI_TREATMENT_VLANID_COPY_FROM_INNER)
    {
        OMCI_ADD_VLAN_ACTION(pPathFlow, e_VLAN_ACTION_COPY_VID_FROM_TAG,
          0, e_VLAN_TAG0, e_VLAN_TAG1);
    }
    else if (tagRuleP->treatment.vlanId == OMCI_TREATMENT_VLANID_COPY_FROM_OUTER)
    {
        /* keep the outer VID. */
    }
    else
    {
        omciLog_error("Invalid outer.treatment.vlanId: <%d>",
          tagRuleP->treatment.vlanId);
        ret = CMSRET_INVALID_ARGUMENTS;
        goto out;
    }

    /* Outer tpid/dei treatment. */

    switch (tagRuleP->treatment.tpid_de)
    {
        case OMCI_TREATMENT_TPID_DE_COPY_FROM_INNER:
            OMCI_ADD_VLAN_ACTION(pPathFlow, e_VLAN_ACTION_COPY_TPID_FROM_TAG,
              0, e_VLAN_TAG0, e_VLAN_TAG1);
            OMCI_ADD_VLAN_ACTION(pPathFlow, e_VLAN_ACTION_COPY_DEI_FROM_TAG,
              0, e_VLAN_TAG0, e_VLAN_TAG1);
            break;

        case OMCI_TREATMENT_TPID_DE_COPY_FROM_OUTER:
            /* Keep both the outer TPID and DEI. */
            break;

        case OMCI_TREATMENT_TPID_OUTPUT_DE_COPY_FROM_INNER:
            OMCI_ADD_VLAN_ACTION(pPathFlow, e_VLAN_ACTION_SET_TPID,
              outputTpid, e_VLAN_TAG0, OMCI_DONT_CARE);
            OMCI_ADD_VLAN_ACTION(pPathFlow, e_VLAN_ACTION_COPY_DEI_FROM_TAG,
              0, e_VLAN_TAG0, e_VLAN_TAG1);
            break;

        case OMCI_TREATMENT_TPID_OUTPUT_DE_COPY_FROM_OUTER:
            OMCI_ADD_VLAN_ACTION(pPathFlow, e_VLAN_ACTION_SET_TPID,
              outputTpid, e_VLAN_TAG0, OMCI_DONT_CARE);
            break;

        case OMCI_TREATMENT_TPID_8100_DE_X:
            OMCI_ADD_VLAN_ACTION(pPathFlow, e_VLAN_ACTION_SET_TPID,
              C_TAG_TPID, e_VLAN_TAG0, OMCI_DONT_CARE);
            OMCI_ADD_VLAN_ACTION(pPathFlow, e_VLAN_ACTION_SET_DEI,
              0, e_VLAN_TAG0, OMCI_DONT_CARE);
            break;

        case OMCI_TREATMENT_TPID_OUTPUT_DE_0:
            OMCI_ADD_VLAN_ACTION(pPathFlow, e_VLAN_ACTION_SET_TPID,
              outputTpid, e_VLAN_TAG0, OMCI_DONT_CARE);
            OMCI_ADD_VLAN_ACTION(pPathFlow, e_VLAN_ACTION_SET_DEI,
              0, e_VLAN_TAG0, OMCI_DONT_CARE);
            break;

        case OMCI_TREATMENT_TPID_OUTPUT_DE_1:
            OMCI_ADD_VLAN_ACTION(pPathFlow, e_VLAN_ACTION_SET_TPID,
              outputTpid, e_VLAN_TAG0, OMCI_DONT_CARE);
            OMCI_ADD_VLAN_ACTION(pPathFlow, e_VLAN_ACTION_SET_DEI,
              1, e_VLAN_TAG0, OMCI_DONT_CARE);
            break;

        case OMCI_TREATMENT_TPID_DE_RESERVED:
        default:
            omciLog_error("Invalid outer.treatment.tpid_de: <%d>",
              tagRuleP->treatment.tpid_de);
            ret = CMSRET_INVALID_ARGUMENTS;
            break;
    }

out:
    return ret;
}

/*****************************************************************************
*  FUNCTION:  rutMib_modifyDoubleTaggedFlowActions
*  PURPOSE:   Modify the VID, TPID, and DEI values of a tag.
*             Applicable to (F)->(Y-X-F), (S-C-F)->(X-C-F), (S-C-F)->(Y-X-F).
*  PARAMETERS:
*      outputTpid - output TPID in EXT VLAN ME.
*      pExtVlanInner - pointer to an inner VLAN tag rule.
*      pExtVlanOuter - pointer to an outer VLAN tag rule.
*      pPathFlow - pointer to the path flow (result).
*      setEthAction - TRUE: also set ethAction in pPathFlow. FALSE otherwise.
*  RETURNS:
*      CmsRet.
*  NOTES:
*      outer of OmciPathFlow_t is outer of OmciExtVlanTagOper_t (e_VLAN_TAG0).
*      inner of OmciPathFlow_t is inner of OmciExtVlanTagOper_t (e_VLAN_TAG1),
*****************************************************************************/
static CmsRet rutMib_modifyDoubleTaggedFlowActions(UINT16 outputTpid,
  OmciVlanTagRule_t *pExtVlanInner, OmciVlanTagRule_t *pExtVlanOuter,
  OmciPathFlow_t *pPathFlow, UBOOL8 setEthAction)
{
    CmsRet ret = CMSRET_SUCCESS;

    if (pExtVlanInner != NULL)
    {
        clrNewVlanActions(pPathFlow);
        ret = rutMib_modifyInnerTaggedFlowActions(outputTpid, pExtVlanInner,
          pPathFlow);
        if (ret != CMSRET_SUCCESS)
        {
            goto out;
        }
        else if (setEthAction == TRUE)
        {
            addModifyTagEthActionIfVlanActionExist(pPathFlow);
        }
    }

    if (pExtVlanOuter != NULL)
    {
        clrNewVlanActions(pPathFlow);
        ret = rutMib_modifyOuterTaggedFlowActions(outputTpid, pExtVlanOuter,
          pPathFlow);
        if (ret != CMSRET_SUCCESS)
        {
            goto out;
        }
        else if (setEthAction == TRUE)
        {
            addModifyTagEthActionIfVlanActionExist(pPathFlow);
        }
    }

out:
    return ret;
}

/*****************************************************************************
*  FUNCTION:  rutMib_processDoubleTaggedFlowActions
*  PURPOSE:   Derive VLAN actions for double tagged frame.
*  PARAMETERS:
*      outputTpid - output TPID in EXT VLAN ME.
*      tagRuleP - pointer to an Extended VLAN tag rule.
*      pPathFlow - pointer to the path flow (result).
*  RETURNS:
*      CmsRet.
*  NOTES:
*      outer of OmciPathFlow_t is outer of OmciExtVlanTagOper_t (e_VLAN_TAG0).
*      inner of OmciPathFlow_t is inner of OmciExtVlanTagOper_t (e_VLAN_TAG1),
*****************************************************************************/
static CmsRet rutMib_processDoubleTaggedFlowActions(UINT16 outputTpid,
     OmciExtVlanTagOper_t *tagRuleP, OmciPathFlow_t *pPathFlow)
{
    CmsRet ret = CMSRET_SUCCESS;

    if (tagRuleP->removeType == OMCI_TREATMENT_REMOVE_NONE)
    {
        /* Tags to remove = 0 */
        if (outerTreatPrio(tagRuleP) == OMCI_TREATMENT_PRIO_DONT_ADD &&
           innerTreatPrio(tagRuleP) == OMCI_TREATMENT_PRIO_DONT_ADD)
        {
            /* Both outer and inner treatments are 15 ==> no actions. */
        }
        else if (outerTreatPrio(tagRuleP) == OMCI_TREATMENT_PRIO_DONT_ADD &&
          innerTreatPrio(tagRuleP) != OMCI_TREATMENT_PRIO_DONT_ADD)
        {
            if (innerTreatPrio(tagRuleP) <= OMCI_TREATMENT_PRIO_MAX)
            {
                /* <= 7 -> insert 1 tag using Px. */
                OMCI_ADD_ETH_ACTION(pPathFlow, e_ETH_ACTION_PUSH_TAG);
                OMCI_ADD_VLAN_ACTION(pPathFlow, e_VLAN_ACTION_SET_PBITS,
                  innerTreatPrio(tagRuleP), 0, 0);
            }
            else if (innerTreatPrio(tagRuleP) ==
              OMCI_TREATMENT_PRIO_COPY_FROM_INNER)
            {
                /* 8 -> insert 1 tag, copying pbits from inner tag. */
                OMCI_ADD_ETH_ACTION(pPathFlow, e_ETH_ACTION_PUSH_TAG);
                OMCI_ADD_VLAN_ACTION(pPathFlow,
                  e_VLAN_ACTION_COPY_PBITS_FROM_TAG,
                  0, 0, 2);
            }
            else if (innerTreatPrio(tagRuleP) ==
              OMCI_TREATMENT_PRIO_COPY_FROM_OUTER)
            {
                /* 9 -> insert 1 tag, copying pbits from outer tag. */
                OMCI_ADD_ETH_ACTION(pPathFlow, e_ETH_ACTION_PUSH_TAG);
                OMCI_ADD_VLAN_ACTION(pPathFlow,
                  e_VLAN_ACTION_COPY_PBITS_FROM_TAG,
                  0, 0, 1);
            }
            else if (innerTreatPrio(tagRuleP) ==
              OMCI_TREATMENT_PRIO_DERIVE_FROM_DSCP)
            {
                omciLog_error("No DSCP2PBIT support for double-tagged frame");
                ret = CMSRET_INVALID_ARGUMENTS;
                goto out;
            }
            else
            {
                omciLog_error("Invalid inner.treatment.prio: <%d>",
                  innerTreatPrio(tagRuleP));
                ret = CMSRET_INVALID_ARGUMENTS;
                goto out;
            }

            ret = rutMib_insertTagOnSingleOrDoubleTaggedVidTpidDeiAction(
              outputTpid, &tagRuleP->inner, pPathFlow);
            if (ret != CMSRET_SUCCESS)
            {
                goto out;
            }
        }
        else if (outerTreatPrio(tagRuleP) <= OMCI_TREATMENT_PRIO_COPY_FROM_OUTER &&
          innerTreatPrio(tagRuleP) <= OMCI_TREATMENT_PRIO_COPY_FROM_OUTER)
        {
            /* Outer = Px, Inner = Px */
            ret = rutMib_modifyDoubleTaggedFlowActions(outputTpid,
              &tagRuleP->inner, &tagRuleP->outer, pPathFlow, TRUE);
            if (ret != CMSRET_SUCCESS)
            {
                goto out;
            }
        }
        else
        {
            omciLog_error("Invalid inner.treatment.prio: <%d>, "
              "or outer.treatment.prio: <%d>",
              innerTreatPrio(tagRuleP), outerTreatPrio(tagRuleP));

            ret = CMSRET_INVALID_ARGUMENTS;
            goto out;
        }
    }
    else if (tagRuleP->removeType == OMCI_TREATMENT_REMOVE_OUTER)
    {
        /* Tags to remove = 1 */
        if (outerTreatPrio(tagRuleP) == OMCI_TREATMENT_PRIO_DONT_ADD &&
           innerTreatPrio(tagRuleP) == OMCI_TREATMENT_PRIO_DONT_ADD)
        {
            /* Outer = 15, Inner = 15 -> remove existing tag. */
            OMCI_ADD_ETH_ACTION(pPathFlow, e_ETH_ACTION_POP_TAG);
        }
        else if (outerTreatPrio(tagRuleP) == OMCI_TREATMENT_PRIO_DONT_ADD &&
           innerTreatPrio(tagRuleP) <= OMCI_TREATMENT_PRIO_DERIVE_FROM_DSCP)
        {
            /* Outer = 15, Inner = Px. */
            ret = rutMib_modifyOuterTaggedFlowActions(outputTpid,
              &tagRuleP->inner, pPathFlow);
            if (ret != CMSRET_SUCCESS)
            {
                goto out;
            }

            OMCI_ADD_ETH_ACTION(pPathFlow, e_ETH_ACTION_MODIFY_TAG);
        }
        else if (innerTreatPrio(tagRuleP) == OMCI_TREATMENT_PRIO_DONT_ADD &&
           outerTreatPrio(tagRuleP) <= OMCI_TREATMENT_PRIO_COPY_FROM_OUTER)
        {
            /*
             * Outer = Px, Inner = 15. Not a valid rule per ITU-T G.988
             * Table 9.3.13-1 (which specifies outer=15, inner=Px for
             * "Modify outer tag: S-C-F -> X-C-F"). Kept for backward
             * compatibility with non-compliant OLTs that specify the new
             * tag attributes in outer.treatment instead of inner.treatment.
             */
            omciLog_notice("Invalid codepoints, outerTreatPrio=%u, "
              "innerTreatPrio=%u.",
              outerTreatPrio(tagRuleP), innerTreatPrio(tagRuleP));

            ret = rutMib_modifyOuterTaggedFlowActions(outputTpid,
              &tagRuleP->outer, pPathFlow);
            if (ret != CMSRET_SUCCESS)
            {
                goto out;
            }

            OMCI_ADD_ETH_ACTION(pPathFlow, e_ETH_ACTION_MODIFY_TAG);
        }
        else
        {
            /* Outer = Px, Inner = Px */
            omciLog_notice("Invalid or unsupported codepoints, "
              "outerTreatPrio=%u, innerTreatPrio=%u.",
              outerTreatPrio(tagRuleP), innerTreatPrio(tagRuleP));

            ret = CMSRET_INVALID_ARGUMENTS;
            goto out;
        }
    }
    else if (tagRuleP->removeType == OMCI_TREATMENT_REMOVE_BOTH)
    {
        /* Tags to remove = 2 */
        if (outerTreatPrio(tagRuleP) == OMCI_TREATMENT_PRIO_DONT_ADD &&
           innerTreatPrio(tagRuleP) == OMCI_TREATMENT_PRIO_DONT_ADD)
        {
            /* Outer = 15, Inner = 15 -> remove both tags. */
            OMCI_ADD_ETH_ACTION(pPathFlow, e_ETH_ACTION_POP_TAG);
            OMCI_ADD_ETH_ACTION(pPathFlow, e_ETH_ACTION_POP_TAG);
        }
        else if (outerTreatPrio(tagRuleP) == OMCI_TREATMENT_PRIO_DONT_ADD &&
           innerTreatPrio(tagRuleP) <= OMCI_TREATMENT_PRIO_COPY_FROM_OUTER)
        {
            /* Outer = 15, Inner = Px -> remove outer tag. */
            ret = rutMib_modifyOuterTaggedFlowActions(outputTpid,
              &tagRuleP->inner, pPathFlow);
            if (ret != CMSRET_SUCCESS)
            {
                goto out;
            }
            OMCI_ADD_ETH_ACTION(pPathFlow, e_ETH_ACTION_POP_TAG);
        }
        else if (innerTreatPrio(tagRuleP) == OMCI_TREATMENT_PRIO_DONT_ADD &&
           outerTreatPrio(tagRuleP) <= OMCI_TREATMENT_PRIO_COPY_FROM_OUTER)
        {
            /* Outer = Px, Inner = 15 -> remove outer tag. */
            ret = rutMib_modifyOuterTaggedFlowActions(outputTpid,
              &tagRuleP->outer, pPathFlow);
            if (ret != CMSRET_SUCCESS)
            {
                goto out;
            }
            OMCI_ADD_ETH_ACTION(pPathFlow, e_ETH_ACTION_POP_TAG);
        }
        else
        {
            /*
             * Outer = Py, Inner = Px -- Per ITU-T G.988 Table 9.3.13-1,
             * "Modify both tags: S-C-F -> Y-X-F" (as well as keep-priorities
             * and swap-both-tags) is modeled with Tags to remove = 2
             * (REMOVE_BOTH) along with Outer and Inner treatment priorities/VIDs
             * specifying the resulting tags. In the datapath, this is
             * implemented by modifying both tags in place rather than
             * stripping two tags and pushing two new ones.
             */
            ret = rutMib_modifyDoubleTaggedFlowActions(outputTpid,
              &tagRuleP->inner, &tagRuleP->outer, pPathFlow, TRUE);
            if (ret != CMSRET_SUCCESS)
            {
                goto out;
            }
        }
    }
    else if (tagRuleP->removeType == OMCI_TREATMENT_DISCARD_FRAME)
    {
        /* flowDenied is set in parseExtendedVlanOper(). */
        goto out;
    }
    else
    {
        omciLog_error("Invalid number of tags to remove: <%d>",
          tagRuleP->removeType);

        ret = CMSRET_INVALID_ARGUMENTS;
        goto out;
    }

out:
    return ret;
}

/*****************************************************************************
*  FUNCTION:  rutMib_processSingleTaggedFlowActions
*  PURPOSE:   Derive VLAN actions for single tagged frame.
*  PARAMETERS:
*      outputTpid - output TPID in EXT VLAN ME.
*      tagRuleP - pointer to an Extended VLAN tag rule.
*      pPathFlow - pointer to the path flow (result).
*  RETURNS:
*      CmsRet.
*  NOTES:
*      outer of OmciPathFlow_t is outer of OmciExtVlanTagOper_t (e_VLAN_TAG0).
*      inner of OmciPathFlow_t is inner of OmciExtVlanTagOper_t (e_VLAN_TAG1),
*****************************************************************************/
static CmsRet rutMib_processSingleTaggedFlowActions(UINT16 outputTpid,
  OmciExtVlanTagOper_t *tagRuleP, OmciPathFlow_t *pPathFlow)
{
    CmsRet ret = CMSRET_SUCCESS;

    if (tagRuleP->removeType == OMCI_TREATMENT_REMOVE_NONE)
    {
        /* Tags to remove = 0 */
        if (outerTreatPrio(tagRuleP) == OMCI_TREATMENT_PRIO_DONT_ADD)
        {
            /* Treatment outer pri = 15 -> do not add outer tag. */

            if (tagRuleP->inner.treatment.prio <= OMCI_TREATMENT_PRIO_MAX)
            {
                /* <= 7 -> insert 1 tag using Px. */
                OMCI_ADD_ETH_ACTION(pPathFlow, e_ETH_ACTION_PUSH_TAG);
                OMCI_ADD_VLAN_ACTION(pPathFlow, e_VLAN_ACTION_SET_PBITS,
                  tagRuleP->inner.treatment.prio, 0, 0);

                ret = rutMib_insertTagOnSingleOrDoubleTaggedVidTpidDeiAction(
                  outputTpid, &tagRuleP->inner, pPathFlow);
                if (ret != CMSRET_SUCCESS)
                {
                    goto out;
                }
            }
            else if (tagRuleP->inner.treatment.prio ==
              OMCI_TREATMENT_PRIO_COPY_FROM_INNER)
            {
                /* 8 -> insert 1 tag, copying pbits from inner tag. */
                OMCI_ADD_ETH_ACTION(pPathFlow, e_ETH_ACTION_PUSH_TAG);
                OMCI_ADD_VLAN_ACTION(pPathFlow,
                  e_VLAN_ACTION_COPY_PBITS_FROM_TAG,
                  0, 0, 1);

                ret = rutMib_insertTagOnSingleOrDoubleTaggedVidTpidDeiAction(
                  outputTpid, &tagRuleP->inner, pPathFlow);
                if (ret != CMSRET_SUCCESS)
                {
                    goto out;
                }
            }
            else if (tagRuleP->inner.treatment.prio ==
              OMCI_TREATMENT_PRIO_DERIVE_FROM_DSCP)
            {
                /* 10 -> insert 1 tag, dscp to pbits. */
                pPathFlow->filter.ipv4.cmpOp = e_CMP_EQ;
                pPathFlow->filter.ipv4.type = e_IPV4_FILT_DSCP_1P;

                OMCI_ADD_ETH_ACTION(pPathFlow, e_ETH_ACTION_PUSH_TAG);
                OMCI_ADD_VLAN_ACTION(pPathFlow, e_VLAN_ACTION_XLATE_PBITS_FROM_DSCP,
                  0, 0, 0);

                ret = rutMib_insertTagOnSingleOrDoubleTaggedVidTpidDeiAction(
                  outputTpid, &tagRuleP->inner, pPathFlow);
                if (ret != CMSRET_SUCCESS)
                {
                    goto out;
                }
            }
            else if (tagRuleP->inner.treatment.prio ==
              OMCI_TREATMENT_PRIO_COPY_FROM_OUTER)
            {
                /* 9 -> invalid. */
                omciLog_error("Cannot copy outer PBITS from single-tagged frame");
                ret = CMSRET_INVALID_ARGUMENTS;
                goto out;
            }
            else if (tagRuleP->inner.treatment.prio !=
              OMCI_TREATMENT_PRIO_DONT_ADD)
            {
                /* != 15. */
                omciLog_error("Invalid inner.treatment.prio: <%d>",
                  tagRuleP->inner.treatment.prio);
                ret = CMSRET_INVALID_ARGUMENTS;
                goto out;
            }
        }
        else if ((outerTreatPrio(tagRuleP) <= OMCI_TREATMENT_PRIO_MAX) ||
          (outerTreatPrio(tagRuleP) == OMCI_TREATMENT_PRIO_COPY_FROM_INNER) ||
          (outerTreatPrio(tagRuleP) == OMCI_TREATMENT_PRIO_COPY_FROM_OUTER) ||
          (outerTreatPrio(tagRuleP) == OMCI_TREATMENT_PRIO_DERIVE_FROM_DSCP))
        {
            omciLog_error("Double-tag insertion is not supported: <%d>",
              outerTreatPrio(tagRuleP));

            ret = CMSRET_METHOD_NOT_SUPPORTED;
            goto out;
        }
        else
        {
            omciLog_error("Invalid outer.treatment.prio: <%d>",
              outerTreatPrio(tagRuleP));

            ret = CMSRET_INVALID_ARGUMENTS;
            goto out;
        }
    }
    else if (tagRuleP->removeType == OMCI_TREATMENT_REMOVE_OUTER)
    {
        /* Tags to remove = 1 */
        if (outerTreatPrio(tagRuleP) == OMCI_TREATMENT_PRIO_DONT_ADD)
        {
            /* Treatment outer pri = 15 -> do not add outer tag. */

            if (tagRuleP->inner.treatment.prio == OMCI_TREATMENT_PRIO_DONT_ADD)
            {
                /* 15 -> remove existing tag. */
                OMCI_ADD_ETH_ACTION(pPathFlow, e_ETH_ACTION_POP_TAG);
            }
            else if (tagRuleP->inner.treatment.prio <= OMCI_TREATMENT_PRIO_MAX)
            {
                clrNewVlanActions(pPathFlow);

                /* Px -> modify existing tag, set pbits. */
                OMCI_ADD_VLAN_ACTION(pPathFlow, e_VLAN_ACTION_SET_PBITS,
                  tagRuleP->inner.treatment.prio, 0, 0);

                ret = rutMib_modifySingleTaggedVidTpidDeiAction(
                  outputTpid, tagRuleP, pPathFlow, 0);
                if (ret != CMSRET_SUCCESS)
                {
                    goto out;
                }

                addModifyTagEthActionIfVlanActionExist(pPathFlow);
            }
            else if (tagRuleP->inner.treatment.prio ==
              OMCI_TREATMENT_PRIO_COPY_FROM_INNER)
            {
                clrNewVlanActions(pPathFlow);

                /* 8 -> modify existing tag, keep original pbits. */
                ret = rutMib_modifySingleTaggedVidTpidDeiAction(
                  outputTpid, tagRuleP, pPathFlow, 0);
                if (ret != CMSRET_SUCCESS)
                {
                    goto out;
                }
                addModifyTagEthActionIfVlanActionExist(pPathFlow);
            }
            else if (tagRuleP->inner.treatment.prio ==
              OMCI_TREATMENT_PRIO_DERIVE_FROM_DSCP)
            {
                clrNewVlanActions(pPathFlow);

                /* 10 -> modify existing tag, dscp to pbits. */
                pPathFlow->filter.ipv4.cmpOp = e_CMP_EQ;
                pPathFlow->filter.ipv4.type = e_IPV4_FILT_DSCP_1P;
                OMCI_ADD_VLAN_ACTION(pPathFlow, e_VLAN_ACTION_XLATE_PBITS_FROM_DSCP,
                  0, 0, 0);

                ret = rutMib_modifySingleTaggedVidTpidDeiAction(
                  outputTpid, tagRuleP, pPathFlow, 0);
                if (ret != CMSRET_SUCCESS)
                {
                    goto out;
                }

                addModifyTagEthActionIfVlanActionExist(pPathFlow);
            }
            else if (tagRuleP->inner.treatment.prio ==
              OMCI_TREATMENT_PRIO_COPY_FROM_OUTER)
            {
                omciLog_error("Cannot copy outer PBITS from single-tagged frame");

                ret = CMSRET_INVALID_ARGUMENTS;
                goto out;
            }
            else
            {
                omciLog_error("Invalid inner.treatment.prio: <%d>",
                  tagRuleP->inner.treatment.prio);

                ret = CMSRET_INVALID_ARGUMENTS;
                goto out;
            }
        }
        else if ((outerTreatPrio(tagRuleP) <= OMCI_TREATMENT_PRIO_MAX) ||
          (outerTreatPrio(tagRuleP) == OMCI_TREATMENT_PRIO_COPY_FROM_INNER) ||
          (outerTreatPrio(tagRuleP) == OMCI_TREATMENT_PRIO_DERIVE_FROM_DSCP))
        {
            /* Tags to remove = 1, Outer treatment prio = Py/8 */
            ret = rutMib_insertModifyTagOnSingleTagged(outputTpid,
              tagRuleP, pPathFlow);
            if (ret != CMSRET_SUCCESS)
            {
                goto out;
            }
            addModifyTagEthActionIfVlanActionExist(pPathFlow);
        }
        else if (outerTreatPrio(tagRuleP) == OMCI_TREATMENT_PRIO_COPY_FROM_OUTER)
        {
            omciLog_error("Cannot copy outer PBITS from single-tagged frame");

            ret = CMSRET_INVALID_ARGUMENTS;
            goto out;
        }
        else
        {
            omciLog_error("Invalid outer.treatment.prio: <%d>",
              outerTreatPrio(tagRuleP));

            ret = CMSRET_INVALID_ARGUMENTS;
            goto out;
        }
    }
    else if (tagRuleP->removeType == OMCI_TREATMENT_REMOVE_BOTH)
    {
        omciLog_error("Cannot remove 2 tags from single tagged frame");

        ret = CMSRET_INVALID_ARGUMENTS;
        goto out;
    }
    else if (tagRuleP->removeType == OMCI_TREATMENT_DISCARD_FRAME)
    {
        /* flowDenied is set in parseExtendedVlanOper(). */
        goto out;
    }
    else
    {
        omciLog_error("Invalid number of tags to remove: <%d>",
          tagRuleP->removeType);

        ret = CMSRET_INVALID_ARGUMENTS;
        goto out;
    }

out:
    return ret;
}

/*****************************************************************************
*  FUNCTION:  rutMib_processDoubleTaggedFlow
*  PURPOSE:   Translate Extended VLAN tag rule to path flow.
*  PARAMETERS:
*      inputTpid - input TPID in EXT VLAN ME.
*      outputTpid - output TPID in EXT VLAN ME.
*      tagRuleP - pointer to an Extended VLAN tag rule.
*      pPathFlow - pointer to the path flow (result).
*      pIsDefaultRule - whether this is a default rule (result).
*  RETURNS:
*      CmsRet.
*  NOTES:
*      outer of OmciPathFlow_t is outer of OmciExtVlanTagOper_t (e_VLAN_TAG0).
*      inner of OmciPathFlow_t is inner of OmciExtVlanTagOper_t (e_VLAN_TAG1),
*****************************************************************************/
static CmsRet rutMib_processDoubleTaggedFlow(UINT16 inputTpid,
  UINT16 outputTpid, OmciExtVlanTagOper_t *pExtVlanTagOper,
  OmciPathFlow_t *pPathFlow, UINT8 *pIsDefaultRule)
{
    CmsRet ret = CMSRET_SUCCESS;

    *pIsDefaultRule = 0;

    /* Check if this is the default rule. */
    if (rutMib_isExtVlanDefaultFilterRule(pExtVlanTagOper) == TRUE)
    {
        if (rutMib_isExtVlanDefaultTagRule(pExtVlanTagOper) == TRUE)
        {
            omciFlowTrace("Double-Tagged Flow: DEFAULT Filter/Treatment\n");
            /* Default rule, do nothing. */
            *pIsDefaultRule = 1;
        }
        else
        {
            omciFlowTrace("Double-Tagged Flow: DEFAULT Filter\n");

            /* Let's parse the treatments. */
            ret = rutMib_processDoubleTaggedFlowActions(outputTpid,
              pExtVlanTagOper, pPathFlow);
            if (ret != CMSRET_SUCCESS)
            {
                omciLog_error("rutMib_processDoubleTaggedFlowActions() failed, "
                  "ret=%d", ret);
                goto out;
            }
        }
    }
    else
    {
        omciFlowTrace("Double-Tagged Flow\n");

        /* pbits filtering */

        if (pExtVlanTagOper->inner.filter.prio <= OMCI_FILTER_PRIO_MAX)
        {
            /* create a pbits filter */
            pPathFlow->filter.vlan.inner.pbits = pExtVlanTagOper->inner.filter.prio;
        }
        else if (pExtVlanTagOper->inner.filter.prio != OMCI_FILTER_PRIO_NONE)
        {
            omciLog_error("Invalid inner.filter.prio: <%d>",
              pExtVlanTagOper->inner.filter.prio);

            ret = CMSRET_INVALID_ARGUMENTS;
            goto out;
        }

        if (pExtVlanTagOper->outer.filter.prio <= OMCI_FILTER_PRIO_MAX)
        {
            /* create a pbits filter */
            pPathFlow->filter.vlan.outer.pbits = pExtVlanTagOper->outer.filter.prio;
        }
        else if (pExtVlanTagOper->outer.filter.prio != OMCI_FILTER_PRIO_NONE)
        {
            omciLog_error("Invalid outer.filter.prio: <%d>",
              pExtVlanTagOper->outer.filter.prio);

            ret = CMSRET_INVALID_ARGUMENTS;
            goto out;
        }

        /* vid filtering */

        if (pExtVlanTagOper->inner.filter.vlanId <= OMCI_FILTER_VLANID_MAX)
        {
            /* create a vid filter */
            pPathFlow->filter.vlan.inner.vid = pExtVlanTagOper->inner.filter.vlanId;
        }
        else if (pExtVlanTagOper->inner.filter.vlanId != OMCI_FILTER_VLANID_NONE)
        {
            omciLog_error("Invalid inner.filter.vlanId: <%d>",
              pExtVlanTagOper->inner.filter.vlanId);

            ret = CMSRET_INVALID_ARGUMENTS;
            goto out;
        }

        if (pExtVlanTagOper->outer.filter.vlanId <= OMCI_FILTER_VLANID_MAX)
        {
            /* create a vid filter */
            pPathFlow->filter.vlan.outer.vid = pExtVlanTagOper->outer.filter.vlanId;
        }
        else if (pExtVlanTagOper->outer.filter.vlanId != OMCI_FILTER_VLANID_NONE)
        {
            omciLog_error("Invalid outer.filter.vlanId: <%d>",
              pExtVlanTagOper->outer.filter.vlanId);

            ret = CMSRET_INVALID_ARGUMENTS;
            goto out;
        }

        /* tpid/dei filtering */

        if (pExtVlanTagOper->inner.filter.tpid_de == OMCI_FILTER_TPID_8100_DE_X)
        {
            /* create tpid filter */
            pPathFlow->filter.vlan.inner.tpid = Q_TAG_TPID;
            /* create dei filter */
            pPathFlow->filter.vlan.inner.dei = 0;
        }
        else if (pExtVlanTagOper->inner.filter.tpid_de == OMCI_FILTER_TPID_INPUT_DE_X)
        {
            /* create tpid filter */
            pPathFlow->filter.vlan.inner.tpid = inputTpid;
        }
        else if (pExtVlanTagOper->inner.filter.tpid_de == OMCI_FILTER_TPID_INPUT_DE_0)
        {
            /* create tpid filter */
            pPathFlow->filter.vlan.inner.tpid = inputTpid;
            /* create dei filter */
            pPathFlow->filter.vlan.inner.dei = 0;
        }
        else if (pExtVlanTagOper->inner.filter.tpid_de == OMCI_FILTER_TPID_INPUT_DE_1)
        {
            /* create tpid filter */
            pPathFlow->filter.vlan.inner.tpid = inputTpid;
            /* create dei filter */
            pPathFlow->filter.vlan.inner.dei = 1;
        }
        else if (pExtVlanTagOper->inner.filter.tpid_de != OMCI_FILTER_TPID_DE_NONE)
        {
            omciLog_error("Invalid inner.filter.tpid_de: <%d>",
              pExtVlanTagOper->inner.filter.tpid_de);

            ret = CMSRET_INVALID_ARGUMENTS;
            goto out;
        }

        if (pExtVlanTagOper->outer.filter.tpid_de == OMCI_FILTER_TPID_8100_DE_X)
        {
            /* create tpid filter */
            pPathFlow->filter.vlan.outer.tpid = Q_TAG_TPID;
            /* create dei filter */
        }
        else if (pExtVlanTagOper->outer.filter.tpid_de == OMCI_FILTER_TPID_INPUT_DE_X)
        {
            /* create tpid filter */
            pPathFlow->filter.vlan.outer.tpid = inputTpid;
        }
        else if (pExtVlanTagOper->outer.filter.tpid_de == OMCI_FILTER_TPID_INPUT_DE_0)
        {
            /* create tpid filter */
            pPathFlow->filter.vlan.outer.tpid = inputTpid;
            /* create dei filter */
            pPathFlow->filter.vlan.outer.dei = 0;
        }
        else if (pExtVlanTagOper->outer.filter.tpid_de == OMCI_FILTER_TPID_INPUT_DE_1)
        {
            /* create tpid filter */
            pPathFlow->filter.vlan.outer.tpid = inputTpid;
            /* create dei filter */
            pPathFlow->filter.vlan.outer.dei = 1;
        }
        else if (pExtVlanTagOper->outer.filter.tpid_de != OMCI_FILTER_TPID_DE_NONE)
        {
            omciLog_error("Invalid outer.filter.tpid_de: <%d>",
              pExtVlanTagOper->outer.filter.tpid_de);

            ret = CMSRET_INVALID_ARGUMENTS;
            goto out;
        }

        /* ethertype filtering */
        ret = extVlan2PathFlowEtherType(pExtVlanTagOper, pPathFlow);
        if (ret != CMSRET_SUCCESS)
        {
            goto out;
        }

        /*
         * if we reach here, all filters have been processed successfully.
         * Let's parse the treatments.
         */
        ret = rutMib_processDoubleTaggedFlowActions(outputTpid,
          pExtVlanTagOper, pPathFlow);
        if (ret != CMSRET_SUCCESS)
        {
            goto out;
        }
    }

out:
    return ret;
}

/*****************************************************************************
*  FUNCTION:  rutMib_processSingleTaggedFlow
*  PURPOSE:   Translate Extended VLAN tag rule to path flow.
*  PARAMETERS:
*      inputTpid - input TPID in EXT VLAN ME.
*      outputTpid - output TPID in EXT VLAN ME.
*      tagRuleP - pointer to an Extended VLAN tag rule.
*      pPathFlow - pointer to the path flow (result).
*      pIsDefaultRule - whether this is a default rule (result).
*  RETURNS:
*      CmsRet.
*  NOTES:
*      None.
*****************************************************************************/
static CmsRet rutMib_processSingleTaggedFlow(UINT16 inputTpid,
   UINT16 outputTpid, OmciExtVlanTagOper_t *pExtVlanTagOper,
   OmciPathFlow_t *pPathFlow, UINT8 *pIsDefaultRule)
{
    CmsRet ret = CMSRET_SUCCESS;

    *pIsDefaultRule = 0;

    /* Check if this is the default rule. */
    if (rutMib_isExtVlanDefaultFilterRule(pExtVlanTagOper) == TRUE)
    {
        if (rutMib_isExtVlanDefaultTagRule(pExtVlanTagOper) == TRUE)
        {
            omciFlowTrace("Single-Tagged Flow: DEFAULT Filter/Treatment\n");
            /* Default rule, do nothing. */
            *pIsDefaultRule = 1;
        }
        else
        {
            omciFlowTrace("Single-Tagged Flow: DEFAULT Filter\n");

            /* Let's parse the treatments. */
            ret = rutMib_processSingleTaggedFlowActions(outputTpid,
              pExtVlanTagOper, pPathFlow);
            if (ret != CMSRET_SUCCESS)
            {
                omciLog_error("rutMib_processSingleTaggedFlowActions() failed, "
                  "ret=%d", ret);
                goto out;
            }
        }
    }
    else
    {
        omciFlowTrace("Single-Tagged Flow\n");

        /* pbits filtering */

        if (pExtVlanTagOper->inner.filter.prio <= OMCI_FILTER_PRIO_MAX)
        {
            /* create a pbits filter */
            pPathFlow->filter.vlan.inner.pbits = pExtVlanTagOper->inner.filter.prio;
        }
        else if (pExtVlanTagOper->inner.filter.prio != OMCI_FILTER_PRIO_NONE)
        {
            omciLog_error("Invalid inner.filter.prio: <%d>",
              pExtVlanTagOper->inner.filter.prio);

            ret = CMSRET_INVALID_ARGUMENTS;
            goto out;
        }

        /* vid filtering */

        if (pExtVlanTagOper->inner.filter.vlanId <= OMCI_FILTER_VLANID_MAX)
        {
            /* create a vid filter */
            pPathFlow->filter.vlan.inner.vid = pExtVlanTagOper->inner.filter.vlanId;
        }
        else if (pExtVlanTagOper->inner.filter.vlanId != OMCI_FILTER_VLANID_NONE)
        {
            omciLog_error("Invalid inner.filter.vlanId: <%d>",
              pExtVlanTagOper->inner.filter.vlanId);

            ret = CMSRET_INVALID_ARGUMENTS;
            goto out;
        }

        /* tpid/dei filtering */

        if (pExtVlanTagOper->inner.filter.tpid_de == OMCI_FILTER_TPID_8100_DE_X)
        {
            /* create tpid filter */
            pPathFlow->filter.vlan.inner.tpid = Q_TAG_TPID;
        }
        else if (pExtVlanTagOper->inner.filter.tpid_de == OMCI_FILTER_TPID_INPUT_DE_X)
        {
            /* create tpid filter */
            pPathFlow->filter.vlan.inner.tpid = inputTpid;
        }
        else if (pExtVlanTagOper->inner.filter.tpid_de == OMCI_FILTER_TPID_INPUT_DE_0)
        {
            /* create tpid filter */
            pPathFlow->filter.vlan.inner.tpid = inputTpid;
            /* create dei filter */
            pPathFlow->filter.vlan.inner.dei = 0;
        }
        else if (pExtVlanTagOper->inner.filter.tpid_de == OMCI_FILTER_TPID_INPUT_DE_1)
        {
            /* create tpid filter */
            pPathFlow->filter.vlan.inner.tpid = inputTpid;
            /* create dei filter */
            pPathFlow->filter.vlan.inner.dei = 1;
        }
        else if (pExtVlanTagOper->inner.filter.tpid_de != OMCI_FILTER_TPID_DE_NONE)
        {
            omciLog_error("Invalid inner.filter.tpid_de: <%d>",
              pExtVlanTagOper->inner.filter.tpid_de);

            ret = CMSRET_INVALID_ARGUMENTS;
            goto out;
        }

        /* ethertype filtering */
        ret = extVlan2PathFlowEtherType(pExtVlanTagOper, pPathFlow);
        if (ret != CMSRET_SUCCESS)
        {
            goto out;
        }

        /*
         * if we reach here, all filters have been processed successfully.
         * Let's parse the treatments.
         */
        ret = rutMib_processSingleTaggedFlowActions(outputTpid,
          pExtVlanTagOper, pPathFlow);
        if (ret != CMSRET_SUCCESS)
        {
            goto out;
        }
    }

out:
    return ret;
}

/*****************************************************************************
*  FUNCTION:  rutMib_processUntaggedFlow
*  PURPOSE:   Translate Extended VLAN tag rule to path flow.
*  PARAMETERS:
*      outputTpid - output TPID in EXT VLAN ME.
*      tagRuleP - pointer to an Extended VLAN tag rule.
*      pPathFlow - pointer to the path flow (result).
*      pIsDefaultRule - whether this is a default rule (result).
*  RETURNS:
*      CmsRet.
*  NOTES:
*      None.
*****************************************************************************/
static CmsRet rutMib_processUntaggedFlow(UINT16 outputTpid,
  OmciExtVlanTagOper_t *tagRuleP, OmciPathFlow_t *pPathFlow,
  UINT8 *pIsDefaultRule)
{
    CmsRet ret = CMSRET_SUCCESS;

    *pIsDefaultRule = 0;

    ret = extVlan2PathFlowEtherType(tagRuleP, pPathFlow);
    if (ret != CMSRET_SUCCESS)
    {
        goto out;
    }

    if (outerTreatPrio(tagRuleP) == OMCI_TREATMENT_PRIO_DONT_ADD)
    {
        if (innerTreatPrio(tagRuleP) == OMCI_TREATMENT_PRIO_DONT_ADD)
        {
            /* etherType is valid criterion of no-tag rule. */
            if (tagRuleP->etherType == 0)
            {
                omciFlowTrace("Untagged Flow: DEFAULT\n");
                *pIsDefaultRule = 1;
                /* default rule, do nothing */
            }
        }
        else if (innerTreatPrio(tagRuleP) <= OMCI_TREATMENT_PRIO_MAX)
        {
            /* insert 1 VLAN tag */
            omciFlowTrace("Untagged Flow\n");

            if (tagRuleP->inner.treatment.vlanId > OMCI_TREATMENT_VLANID_MAX)
            {
                omciLog_error("Invalid inner.treatment.vlanId value <%d> "
                  "for untagged frame",
                  tagRuleP->inner.treatment.vlanId);

                ret = CMSRET_INVALID_ARGUMENTS;
                goto out;
            }

            omciFlowTrace("Insert Tag\n");

            OMCI_ADD_ETH_ACTION(pPathFlow, e_ETH_ACTION_PUSH_TAG);

            switch (tagRuleP->inner.treatment.tpid_de)
            {
                case OMCI_TREATMENT_TPID_8100_DE_X:
                    OMCI_ADD_VLAN_ACTION(pPathFlow, e_VLAN_ACTION_SET_TPID,
                      C_TAG_TPID, 0, 0);
                    /* Not expected for adding a tag. Set DEI to 0. */
                    omciLog_notice("Unexpected inner.treatment.tpid_de: <%d>",
                      tagRuleP->inner.treatment.tpid_de);
                    OMCI_ADD_VLAN_ACTION(pPathFlow, e_VLAN_ACTION_SET_DEI,
                      0, 0, 0);
                    break;

                case OMCI_TREATMENT_TPID_DE_COPY_FROM_INNER: /* Workaround only. */
                case OMCI_TREATMENT_TPID_OUTPUT_DE_COPY_FROM_INNER:
                case OMCI_TREATMENT_TPID_OUTPUT_DE_0:
                    OMCI_ADD_VLAN_ACTION(pPathFlow, e_VLAN_ACTION_SET_TPID,
                      outputTpid, 0, 0);
                    OMCI_ADD_VLAN_ACTION(pPathFlow, e_VLAN_ACTION_SET_DEI,
                      0, 0, 0);
                    break;

                case OMCI_TREATMENT_TPID_OUTPUT_DE_1:
                    OMCI_ADD_VLAN_ACTION(pPathFlow, e_VLAN_ACTION_SET_TPID,
                      outputTpid, 0, 0);
                    OMCI_ADD_VLAN_ACTION(pPathFlow, e_VLAN_ACTION_SET_DEI,
                      1, 0, 0);
                    break;

                default:
                    omciLog_error("Must provide TPID and DEI values on tag "
                      "insertion <%d>",
                      tagRuleP->inner.treatment.tpid_de);

                    ret = CMSRET_INVALID_ARGUMENTS;
                    goto out;
            }

            OMCI_ADD_VLAN_ACTION(pPathFlow, e_VLAN_ACTION_SET_PBITS,
              tagRuleP->inner.treatment.prio, 0, 0);

            OMCI_ADD_VLAN_ACTION(pPathFlow, e_VLAN_ACTION_SET_VID,
              tagRuleP->inner.treatment.vlanId, 0, 0);
        }
        else if (innerTreatPrio(tagRuleP) ==
          OMCI_TREATMENT_PRIO_DERIVE_FROM_DSCP)
        {
            omciFlowTrace("Untagged Flow\n");

            pPathFlow->filter.ipv4.cmpOp = e_CMP_EQ;
            pPathFlow->filter.ipv4.type = e_IPV4_FILT_DSCP_1P;
            OMCI_ADD_ETH_ACTION(pPathFlow, e_ETH_ACTION_PUSH_TAG);

            OMCI_ADD_VLAN_ACTION(pPathFlow, e_VLAN_ACTION_XLATE_PBITS_FROM_DSCP,
              0, 0, 0);

            switch (tagRuleP->inner.treatment.tpid_de)
            {
                case OMCI_TREATMENT_TPID_8100_DE_X:
                    OMCI_ADD_VLAN_ACTION(pPathFlow, e_VLAN_ACTION_SET_TPID,
                      C_TAG_TPID, 0, 0);
                    /* Not expected for adding a tag. Set DEI to 0. */
                    omciLog_notice("Unexpected inner.treatment.tpid_de: <%d>",
                      tagRuleP->inner.treatment.tpid_de);
                    OMCI_ADD_VLAN_ACTION(pPathFlow, e_VLAN_ACTION_SET_DEI,
                      0, 0, 0);
                    break;

                case OMCI_TREATMENT_TPID_DE_COPY_FROM_INNER: /* Workaround only. */
                case OMCI_TREATMENT_TPID_OUTPUT_DE_COPY_FROM_INNER:
                case OMCI_TREATMENT_TPID_OUTPUT_DE_0:
                    OMCI_ADD_VLAN_ACTION(pPathFlow, e_VLAN_ACTION_SET_TPID,
                      outputTpid, 0, 0);
                    OMCI_ADD_VLAN_ACTION(pPathFlow, e_VLAN_ACTION_SET_DEI,
                      0, 0, 0);
                    break;

                case OMCI_TREATMENT_TPID_OUTPUT_DE_1:
                    OMCI_ADD_VLAN_ACTION(pPathFlow, e_VLAN_ACTION_SET_TPID,
                      outputTpid, 0, 0);
                    OMCI_ADD_VLAN_ACTION(pPathFlow, e_VLAN_ACTION_SET_DEI,
                      1, 0, 0);
                    break;

                default:
                    omciLog_error("Must provide TPID and DEI values on "
                      "tag insertion <%d>",
                      tagRuleP->inner.treatment.tpid_de);
                    ret = CMSRET_INVALID_ARGUMENTS;
                    goto out;
            }

            OMCI_ADD_VLAN_ACTION(pPathFlow, e_VLAN_ACTION_SET_VID,
              tagRuleP->inner.treatment.vlanId, 0, 0);

        }
        else if (tagRuleP->inner.treatment.prio ==
          OMCI_TREATMENT_PRIO_DONT_ADD)
        {
            /* don't insert tag, do nothing */
        }
        else
        {
            omciLog_error("Invalid inner.treatment.prio value <%d> "
              "for untagged frame",
              tagRuleP->inner.treatment.prio);

            ret = CMSRET_INVALID_ARGUMENTS;
            goto out;
        }
    }
    else
    {
        if (outerTreatPrio(tagRuleP) <= OMCI_TREATMENT_PRIO_DERIVE_FROM_DSCP &&
           innerTreatPrio(tagRuleP) <= OMCI_TREATMENT_PRIO_DERIVE_FROM_DSCP)
        {
            OMCI_ADD_ETH_ACTION(pPathFlow, e_ETH_ACTION_PUSH_TAG);
            OMCI_ADD_ETH_ACTION(pPathFlow, e_ETH_ACTION_PUSH_TAG);

            ret = rutMib_modifyDoubleTaggedFlowActions(outputTpid,
              &tagRuleP->inner, &tagRuleP->outer, pPathFlow, FALSE);
            if (ret != CMSRET_SUCCESS)
            {
                goto out;
            }
        }
        else
        {		
            omciLog_error("Vlan tagging operation is not supported");
            ret = CMSRET_METHOD_NOT_SUPPORTED;
            goto out;
        }
    }

out:
    return ret;
}

/*****************************************************************************
*  FUNCTION:  parseExtendedVlanOper
*  PURPOSE:   Translate Extended VLAN tag rule to path flow.
*  PARAMETERS:
*      inputTpid - input TPID in EXT VLAN ME.
*      outputTpid - output TPID in EXT VLAN ME.
*      tagRuleP - pointer to OmciExtVlanTagOper_t.
*      pPathFlow - pointer to the path flow (result).
*      pIsDefaultRule - whether this is a default rule (result).
*  RETURNS:
*      CmsRet.
*  NOTES:
*      None.
*****************************************************************************/
static CmsRet parseExtendedVlanOper(UINT16 inputTpid, UINT16 outputTpid,
  OmciExtVlanTagOper_t *tagRuleP, OmciPathFlow_t *pPathFlow,
  UINT8 *pIsDefaultRule)
{
    CmsRet ret = CMSRET_SUCCESS;

    pPathFlow->filter.vlan.nbrOfTags = tagRuleP->filterType;
    pPathFlow->vlanExist = TRUE;
    pPathFlow->flowDenied = (tagRuleP->removeType ==
      OMCI_TREATMENT_DISCARD_FRAME) ? TRUE : FALSE;

    switch (pPathFlow->filter.vlan.nbrOfTags)
    {
        case OMCI_FILTER_TYPE_UNTAG:
            /* Un-tagged frame rule. */
            ret = rutMib_processUntaggedFlow(outputTpid, tagRuleP,
              pPathFlow, pIsDefaultRule);
            break;

        case OMCI_FILTER_TYPE_SINGLE_TAG:
            /* Single-tagged frame rule. */
            ret = rutMib_processSingleTaggedFlow(inputTpid, outputTpid,
              tagRuleP, pPathFlow, pIsDefaultRule);
            break;

        case OMCI_FILTER_TYPE_DOUBLE_TAG:
            /* Double-tagged frame rule. */
            pPathFlow->filter.vlan.nbrOfTags = OMCI_FILTER_TYPE_DOUBLE_TAG;
            ret = rutMib_processDoubleTaggedFlow(inputTpid, outputTpid,
              tagRuleP, pPathFlow, pIsDefaultRule);
            break;
        default:
            omciLog_error("%d-tagged rules are not supported",
              pPathFlow->filter.vlan.nbrOfTags);
            ret = CMSRET_METHOD_NOT_SUPPORTED;
            break;
    }

    return ret;
}

/*****************************************************************************
*  FUNCTION:  printPathVlanFilter
*  PURPOSE:   Print the filter part of an OMCI path flow.
*  PARAMETERS:
*      pVlanTag - pointer to the OMCI flow filter.
*  RETURNS:
*      None.
*  NOTES:
*      None.
*****************************************************************************/
static void printPathVlanFilter(const OmciFlowFilterVlanVal_t *pVlanTag)
{
    if (OMCI_IS_DONT_CARE(pVlanTag->tpid))
    {
        omciPrintf("tpid <X>, ");
    }
    else
    {
        omciPrintf("tpid <0x%04X>, ", pVlanTag->tpid);
    }

    if (OMCI_IS_DONT_CARE(pVlanTag->pbits))
    {
        omciPrintf("pbits<X>, ");
    }
    else
    {
        omciPrintf("pbits<%d>, ", pVlanTag->pbits);
    }

    if (OMCI_IS_DONT_CARE(pVlanTag->dei))
    {
        omciPrintf("dei<X>, ");
    }
    else
    {
        omciPrintf("dei<%d>, ", pVlanTag->dei);
    }

    if (OMCI_IS_DONT_CARE(pVlanTag->vid))
    {
        omciPrintf("vid<X>\n");
    }
    else
    {
        omciPrintf("vid<%d>\n", pVlanTag->vid);
    }
}

/*****************************************************************************
*  FUNCTION:  rutMib_printPathFlow
*  PURPOSE:   Print an OMCI path flow.
*  PARAMETERS:
*      pPathFlow - pointer to the OMCI path flow.
*  RETURNS:
*      None.
*  NOTES:
*      None.
*****************************************************************************/
void rutMib_printPathFlow(char *nameP, OmciPathFlow_t *pPathFlow)
{
    OmciVlanAction_t *vlanAction = NULL;
    UINT32 i = 0;

    omciPrintf("%-10s:          %s\n",
      nameP, pPathFlow->flowDenied ? "Denied" : "Accepted");

    if (OMCI_IS_DONT_CARE(pPathFlow->filter.vlan.nbrOfTags))
    {
        omciPrintf("VLAN Tag filters:    <X>\n");
    }
    else
    {
        omciPrintf("VLAN Tag filters:    <%d>\n",
          pPathFlow->filter.vlan.nbrOfTags);
    }

    omciPrintf("Outer VLAN filter:   ");
    printPathVlanFilter(&pPathFlow->filter.vlan.outer);

    omciPrintf("Inner VLAN filter:   ");
    printPathVlanFilter(&pPathFlow->filter.vlan.inner);

    if (OMCI_IS_DONT_CARE(pPathFlow->filter.ethType.val))
    {
        omciPrintf("EtherType filter:    <X>\n");
    }
    else
    {
        omciPrintf("EtherType filter:    val <0x%04X> cmpOp <%d>\n",
          pPathFlow->filter.ethType.val, pPathFlow->filter.ethType.cmpOp);
    }

    for (i = 0; i < pPathFlow->action.ethActionIx; ++i)
    {
        omciPrintf("ETH action[%d]:       <%s>\n",
          i, omciEthActionName[pPathFlow->action.ethAction[i]]);
    }

    if (pPathFlow->action.vlanActionIx > 0)
    {
        omciPrintf("VLAN action:         Action      Value         fromTag toTag\n");
        omciPrintf("                     ----------- ------------- ------- -----\n");
    }

    for (i = 0; i < pPathFlow->action.vlanActionIx; ++i)
    {
        vlanAction = &pPathFlow->action.vlanAction[i];

        /* Use signed type to print "-1" for OMCI_DONT_CARE. */
        omciPrintf("[%d]:                 %-11s 0x%04X/%-5d  %d       %d\n",
          i, omciVlanActionName[vlanAction->type],
          vlanAction->val, vlanAction->val,
          (SINT8)vlanAction->fromTag, (SINT8)vlanAction->toTag);
    }
}

/*****************************************************************************
*  FUNCTION:  searchEthAction
*  PURPOSE:   Find the number of Ethernet actions for the given action type.
*  PARAMETERS:
*      pathFlowP - pointer to the path flow.
*      type - Ethernet modify action type (VLAN PUSH or POP).
*  RETURNS:
*      Number of the actions (such as 2 for add two tags).
*  NOTES:
*      None.
*****************************************************************************/
static UINT32 searchEthAction(OmciPathFlow_t *pPathFlow,
  OmciEthActionType_t type)
{
    UINT32 count = 0;
    int i;

    for (i = 0; i < pPathFlow->action.ethActionIx; ++i)
    {
        if (pPathFlow->action.ethAction[i] == type)
        {
            count++;
        }
    }

    return count;
}

/*****************************************************************************
*  FUNCTION:  searchVlanAction
*  PURPOSE:   Find the VLAN action for the given path flow.
*  PARAMETERS:
*      pathFlowP - pointer to the path flow.
*      type - VLAN action action type.
*      toTag - VLAN tag index.
*      fromTag - VLAN tag index.
*  RETURNS:
*      VLAN action.
*  NOTES:
*      None.
*****************************************************************************/
static OmciVlanAction_t *searchVlanAction(OmciPathFlow_t *pPathFlow,
  OmciVlanActionType_t type, UINT8 toTag, UINT8 fromTag)
{
    OmciVlanAction_t *vlanAction = NULL;
    int i;

    for (i = 0; i < pPathFlow->action.vlanActionIx; ++i)
    {
        vlanAction = &pPathFlow->action.vlanAction[i];

        if (vlanAction->type == type)
        {
            if ((OMCI_IS_DONT_CARE(toTag) || vlanAction->toTag == toTag) &&
               (OMCI_IS_DONT_CARE(fromTag) || vlanAction->fromTag == fromTag))
            {
                return vlanAction;
            }
        }
    }

    return NULL;
}

/*****************************************************************************
*  FUNCTION:  getNumberOfPushTag
*  PURPOSE:   Find the number of VLAN PUSH actions.
*  PARAMETERS:
*      pathFlowP - pointer to the path flow.
*  RETURNS:
*      Number of the PUSH actions.
*  NOTES:
*      None.
*****************************************************************************/
static UINT32 getNumberOfPushTag(OmciPathFlow_t *pPathFlow)
{
    UINT32 i = 0, num = 0;

    for (i = 0; i < pPathFlow->action.ethActionIx; i++)
    {
        if (pPathFlow->action.ethAction[i] == e_ETH_ACTION_PUSH_TAG)
        {
            num++;
        }
    }

    return num;
}

/*****************************************************************************
*  FUNCTION:  rutMib_createPbitsFilter
*  PURPOSE:   Create path flow filter using pbits.
*  PARAMETERS:
*      fwdOptions - forward option for untagged/tagged frames.
*      pathFlowP - pointer to the path flow.
*      pbits - pbit value.
*  RETURNS:
*      CmsRet.
*  NOTES:
*      None.
*****************************************************************************/
static CmsRet rutMib_createPbitsFilter(OmciVlanForwardOption_t fwdOptions,
  OmciPathFlow_t *pPathFlow, UINT8 pbits)
{
    CmsRet ret = CMSRET_SUCCESS;
    OmciVlanAction_t *vlanAction = NULL;

    /* FIXME: Dual-tag filtering NOT supported */

    /*
     * The e_VLAN_ACTION_COPY_PBITS_FROM_TAG action can only be created
     * when the pbits value of a single tagged frames is copied into the
     * pbits on a newly inserted outer tag. Since the pbits filter will
     * exist for the original tag, there is nothing else needed.
     */

    /*
     * Search for VLAN action. We only care if the action applies to the
     * outer tag, which is checked by the Mapper and the VLAN Filter MEs.
     */
    if ((vlanAction = searchVlanAction(pPathFlow, e_VLAN_ACTION_SET_PBITS,
      e_VLAN_TAG0, OMCI_DONT_CARE)) != NULL)
    {
        /* Match SET_PBITS result with pbits. */
        if (vlanAction->val != pbits)
        {
            pPathFlow->flowDenied = TRUE;
            omciFlowTrace("MISMATCH: pbits <%d>, e_VLAN_ACTION_SET_PBITS <%d>\n",
              pbits, vlanAction->val);

            ret = CMSRET_REQUEST_DENIED;
            goto out;
        }
    }
    else if ((vlanAction = searchVlanAction(pPathFlow,
      e_VLAN_ACTION_XLATE_PBITS_FROM_DSCP, e_VLAN_TAG0,
      OMCI_DONT_CARE)) != NULL)
    {
        pPathFlow->filter.ipv4.val = pbits;
    }
    else
    {
        /*
         * There are NO actions that change the pbits in the flow. Check if
         * mapper filter matches the path pbits.
         */
        if (!OMCI_IS_DONT_CARE(pPathFlow->filter.vlan.inner.pbits))
        {
            if (pPathFlow->filter.vlan.inner.pbits != pbits)
            {
                pPathFlow->flowDenied = TRUE;
                omciFlowTrace("MISMATCH: pbits <%d>, "
                  "filter.vlan.inner.pbits <%d>\n",
                  pbits, pPathFlow->filter.vlan.inner.pbits);

                ret = CMSRET_REQUEST_DENIED;
                goto out;
            }
        }
        else
        {
            /* The flow does not have a PBITS filter, let's create it */

            if (((OMCI_IS_DONT_CARE(pPathFlow->filter.vlan.nbrOfTags) ||
              pPathFlow->filter.vlan.nbrOfTags == OMCI_FILTER_TYPE_UNTAG)) &&
              (pPathFlow->vlanExist == FALSE))
            {
                /* Set nbrOfTags only if VLAN ME does not exist. */
                pPathFlow->filter.vlan.nbrOfTags = OMCI_FILTER_TYPE_SINGLE_TAG;
            }

            if (pPathFlow->filter.vlan.nbrOfTags == OMCI_FILTER_TYPE_DOUBLE_TAG)
                pPathFlow->filter.vlan.outer.pbits = pbits;
            else
                pPathFlow->filter.vlan.inner.pbits = pbits;
        }
    }

    /*
     * Deny the flow if ingress frame on UNI is untagged, and there is no
     * VLAN action, and ANI-side only accepts tagged frames.
     */
    if ((pPathFlow->filter.vlan.nbrOfTags == OMCI_FILTER_TYPE_UNTAG) &&
      (isVlanActionEmpty(pPathFlow) == TRUE) &&
      (fwdOptions.untaggedFwd == FALSE))
    {
        pPathFlow->flowDenied = TRUE;
        omciFlowTrace("MISMATCH: Untagged frame with no VLAN tagging operation\n");
        ret = CMSRET_REQUEST_DENIED;
        goto out;
    }

out:
    return ret;
}

/*****************************************************************************
*  FUNCTION:  rutMib_createVidFilter
*  PURPOSE:   Create path flow filter using VID.
*  PARAMETERS:
*      fwdOptions - forward option for untagged/tagged frames.
*      pathFlowP - pointer to the path flow.
*      vid - VLAN id value.
*  RETURNS:
*      CmsRet.
*  NOTES:
*      None.
*****************************************************************************/
static CmsRet rutMib_createVidFilter(OmciVlanForwardOption_t fwdOptions,
  OmciPathFlow_t *pPathFlow, UINT16 vid)
{
    CmsRet ret = CMSRET_SUCCESS;
    OmciVlanAction_t *vlanAction = NULL;

    /* FIXME: Dual-tag filtering NOT supported */

    /* The e_VLAN_ACTION_COPY_VID_FROM_TAG action can only be created when
     * the vid value of a single tagged frames is copied into the vid on a
     * newly inserted outer tag. Since the vid filter will exist for the
     * original tag, there is nothing else needed.
     */

    /*
     * Search for VLAN action. We only care if the action applies to the
     * outer tag, which is checked by the Mapper and the VLAN Filter MEs.
     */
    if ((vlanAction = searchVlanAction(pPathFlow,
      e_VLAN_ACTION_SET_VID, 0, OMCI_DONT_CARE)) != NULL)
    {
        /* Match SET_VID result with vid. */
        if (vlanAction->val != vid)
        {
            pPathFlow->flowDenied = TRUE;
            omciFlowTrace("MISMATCH: vid <%d>, e_VLAN_ACTION_SET_VID <%d>\n",
              vid, vlanAction->val);

            ret = CMSRET_REQUEST_DENIED;
            goto out;
        }
    }
    else
    {
        /*
         * There are NO actions that change the VID in the flow. Check if
         * vid filter matches the path VID.
         */

        if (!OMCI_IS_DONT_CARE(pPathFlow->filter.vlan.inner.vid))
        {
            if (pPathFlow->filter.vlan.inner.vid != vid)
            {
                pPathFlow->flowDenied = TRUE;
                omciFlowTrace("MISMATCH: vid <%d>, filter.vlan.inner.vid <%d>\n",
                  vid, pPathFlow->filter.vlan.inner.vid);

                ret = CMSRET_REQUEST_DENIED;
                goto out;
            }
        }
        else
        {
            /* The flow does not have a VID filter, let's create it */

            if (((OMCI_IS_DONT_CARE(pPathFlow->filter.vlan.nbrOfTags) ||
              pPathFlow->filter.vlan.nbrOfTags == OMCI_FILTER_TYPE_UNTAG)) &&
              (pPathFlow->vlanExist == FALSE))
            {
                /* Set nbrOfTags only if VLAN ME does not exist. */
                pPathFlow->filter.vlan.nbrOfTags = OMCI_FILTER_TYPE_SINGLE_TAG;
            }

            if (pPathFlow->filter.vlan.nbrOfTags == OMCI_FILTER_TYPE_DOUBLE_TAG)
                pPathFlow->filter.vlan.outer.vid = vid;
            else
                pPathFlow->filter.vlan.inner.vid = vid;
        }
    }

    /*
     * Deny the flow if ingress frame on UNI is untagged, and there is no
     * VLAN action, and ANI-side only accepts tagged frames.
     */
    if ((pPathFlow->filter.vlan.nbrOfTags == OMCI_FILTER_TYPE_UNTAG) &&
      (searchEthAction(pPathFlow, e_ETH_ACTION_PUSH_TAG) == 0) &&
      fwdOptions.untaggedFwd == FALSE)
    {
        pPathFlow->flowDenied = TRUE;
        omciFlowTrace("MISMATCH: Untagged frame with no VLAN tagging operation\n");
        ret = CMSRET_REQUEST_DENIED;
        goto out;
    }

out:
    return ret;
}

/*****************************************************************************
*  FUNCTION:  rutMib_createDeiFilter
*  PURPOSE:   Create path flow filter using dei.
*  PARAMETERS:
*      pathFlowP - pointer to the path flow.
*      dei - DEI value.
*  RETURNS:
*      CmsRet.
*  NOTES:
*      None.
*****************************************************************************/
static CmsRet rutMib_createDeiFilter(OmciPathFlow_t *pPathFlow, UINT8 dei)
{
    CmsRet ret = CMSRET_SUCCESS;
    OmciVlanAction_t *vlanAction = NULL;

    /* FIXME: Dual-tag filtering NOT supported */

    /*
     * The e_VLAN_ACTION_COPY_DEI_FROM_TAG action can only be created when
     * the dei value of a single tagged frames is copied into the dei on a
     * newly inserted outer tag. Since the dei filter will exist for the
     * original tag, there is nothing else needed.
     */

    /* Search for existing action. We only care if the action applies to
       the outer tag, which is seen by the Mapper and the VLAN Filter objects */
    if ((vlanAction = searchVlanAction(pPathFlow,
      e_VLAN_ACTION_SET_DEI, 0, OMCI_DONT_CARE)) != NULL)
    {
        if (vlanAction->val != dei)
        {
            pPathFlow->flowDenied = TRUE;
            omciFlowTrace("MISMATCH: dei <%d>, e_VLAN_ACTION_SET_DEI <%d>\n",
              dei, vlanAction->val);

            ret = CMSRET_REQUEST_DENIED;
            goto out;
        }
    }
    else
    {
        /*
         * There are NO actions that change the DEI in the flow. We now need to
         * check if there is a dei filter that matches the path DEI.
         */

        if (!OMCI_IS_DONT_CARE(pPathFlow->filter.vlan.inner.dei))
        {
            if (pPathFlow->filter.vlan.inner.dei != dei)
            {
                pPathFlow->flowDenied = TRUE;
                omciFlowTrace("MISMATCH: dei <%d>, filter.vlan.inner.dei <%d>\n",
                  dei, pPathFlow->filter.vlan.inner.dei);

                ret = CMSRET_REQUEST_DENIED;
                goto out;
            }
        }
        else
        {
            /* The flow does not have a DEI filter, let's create it */
            if (((OMCI_IS_DONT_CARE(pPathFlow->filter.vlan.nbrOfTags) ||
              pPathFlow->filter.vlan.nbrOfTags == OMCI_FILTER_TYPE_UNTAG)) &&
              (pPathFlow->vlanExist == FALSE))
            {
                /* Set nbrOfTags only if VLAN ME does not exist. */
                pPathFlow->filter.vlan.nbrOfTags = OMCI_FILTER_TYPE_SINGLE_TAG;
            }

            if (pPathFlow->filter.vlan.nbrOfTags == OMCI_FILTER_TYPE_DOUBLE_TAG)
                pPathFlow->filter.vlan.outer.dei = dei;
            else
                pPathFlow->filter.vlan.inner.dei = dei;
        }
    }

out:
    return ret;
}

/*****************************************************************************
*  FUNCTION:  setDsFlowFilters
*  PURPOSE:   Setting VLAN filters in a downstream flow.
*  PARAMETERS:
*      pPathFlowUs - pointer to the upstream path flow.
*      vlanDsMode - Downstream mode in EXT VLAN ME.
*      isDefaultRule - whether this is a default rule.
*      pPathFlowDs - pointer to the downstream path flow (result).
*      moreActionP - whether further action is needed (result).
*  RETURNS:
*      CmsRet.
*  NOTES:
*      None.
*****************************************************************************/
static CmsRet setDsFlowFilters(OmciPathFlow_t *pPathFlowUs, UINT8 vlanDsMode,
  UINT8 isDefaultRule, OmciPathFlow_t *pPathFlowDs, UBOOL8 *moreActionP)
{
    OmciFlowFilterVlanVal_t *pInnerFilterVlanVal = NULL;
    OmciFlowFilterVlanVal_t *pOuterFilterVlanVal = NULL;
    UINT32 nbrUsPushTags = getNumberOfPushTag(pPathFlowUs);
    OmciVlanAction_t *vlanAction = NULL;
    CmsRet ret = CMSRET_SUCCESS;

    *moreActionP = TRUE;

    /* Skip the DS flow filter/action setting for particular vlanDsMode. */
    if (vlanDsMode == OMCI_XVLAN_DOWNSTREAM_NONE)
    {
        /* Forward unmodified. */
        if (isDefaultRule)
        {
            pPathFlowDs->filter.vlan.nbrOfTags = OMCI_DONT_CARE;
        }

        *moreActionP = FALSE;
        goto out;
    }
    else if (vlanDsMode == OMCI_XVLAN_DOWNSTREAM_DISCARD)
    {
        /* Discard. */
        *moreActionP = FALSE;
        pPathFlowDs->flowDenied = TRUE;
        goto out;
    }
    else if ((isDsModeDiscardOnNoMatch(vlanDsMode)) && (isDefaultRule == TRUE))
    {
        /* Discard on default rules (no match). */
        *moreActionP = FALSE;
        pPathFlowDs->flowDenied = TRUE;
        goto out;
    }
    else if (vlanDsMode >= OMCI_XVLAN_DOWNSTREAM_MAX)
    {
        omciLog_error("Invalid Extended VLAN Downstream Mode: <%d>",
          vlanDsMode);

        *moreActionP = FALSE;
        pPathFlowDs->flowDenied = TRUE;
        ret = CMSRET_INVALID_ARGUMENTS;
        goto out;
    }

    /*
     * Setting downstream filters. In most cases, filtering on one tag is
     * sufficient (OuterFilterVlanVal in this function), and upstream actions
     * can be used as downstream filters. However, there are exceptions, one
     * example is case #3 below and assuming filtering on both tags are needed
     * in the downstream direction. C is likely defined in the upstream filter,
     * but not in the upstream action. Similar for case #8 and #9.
     *
     *    Upstream:                      Downstream:
     * 1. F->X-F                         Filter on X
     * 2. F->Y-X-F                       Filter on Y, or Y-X
     * 3. C-F->X-C-F                     Filter on X, or X-C
     * 4. C-F->X-F                       Filter on X
     * 5. C-F->Y-X-F                     Filter on Y, or Y-X
     * 6. S-C-F->X-C-F                   Filter on X, or X-C
     * 7. S-C-F->Y-X-F                   Filter on Y, or Y-X
     * 8. S-F->S-F                       Filter on S
     * 9. S-C-F->S-C-F                   Filter on S, or S-C
     *
     * Additional notes on the downstream filtering:
     * - EtherType filter is not required (except for IGMP in the multicast).
     */

    pPathFlowDs->filter.vlan.nbrOfTags =
      (pPathFlowUs->filter.vlan.nbrOfTags + nbrUsPushTags);

    /*
     * Double (or more) tagged frame has outer and inner:
     *   outer uses e_VLAN_TAG0
     *   inner uses e_VLAN_TAG1
     * Single tagged frame has inner only and uses e_VLAN_TAG0.
     */

    if (pPathFlowDs->filter.vlan.nbrOfTags >= OMCI_FILTER_TYPE_DOUBLE_TAG)
    {
        pOuterFilterVlanVal = &pPathFlowDs->filter.vlan.outer;
        pInnerFilterVlanVal = &pPathFlowDs->filter.vlan.inner;
    }
    else if (pPathFlowDs->filter.vlan.nbrOfTags == OMCI_FILTER_TYPE_SINGLE_TAG)
    {
        pOuterFilterVlanVal = &pPathFlowDs->filter.vlan.inner;
    }
    else if (pPathFlowDs->filter.vlan.nbrOfTags != OMCI_FILTER_TYPE_UNTAG)
    {
        omciLog_error("DS Flow has <%d> VLAN Tag filters!",
          pPathFlowDs->filter.vlan.nbrOfTags);

        ret = CMSRET_INTERNAL_ERROR;
        goto out;
    }

    /* Fill InnerFilterVlanVal. */

    if (pPathFlowDs->filter.vlan.nbrOfTags >= OMCI_FILTER_TYPE_DOUBLE_TAG)
    {
        /* tpid */
        if ((vlanAction = searchVlanAction(pPathFlowUs,
          e_VLAN_ACTION_SET_TPID, e_VLAN_TAG1, OMCI_DONT_CARE)) != NULL)
        {
            pInnerFilterVlanVal->tpid = vlanAction->val;
        }
        else if ((vlanAction = searchVlanAction(pPathFlowUs,
          e_VLAN_ACTION_COPY_TPID_FROM_TAG, e_VLAN_TAG1, e_VLAN_TAG0)) != NULL)
        {
            /*
             * Should use values in the upstream filter.
             * For simplicity, set to OMCI_DONT_CARE.
             */
            pInnerFilterVlanVal->tpid = OMCI_DONT_CARE;
        }
        else
        {
            // Default value should be OMCI_DONT_CARE to accept any TPID value
            pInnerFilterVlanVal->tpid = OMCI_DONT_CARE;
        }

        /* pbits */
        if ((vlanAction = searchVlanAction(pPathFlowUs,
          e_VLAN_ACTION_SET_PBITS, e_VLAN_TAG1, OMCI_DONT_CARE)) != NULL)
        {
            pInnerFilterVlanVal->pbits = vlanAction->val;
        }
        else if ((vlanAction = searchVlanAction(pPathFlowUs,
          e_VLAN_ACTION_COPY_PBITS_FROM_TAG, e_VLAN_TAG1, e_VLAN_TAG0)) != NULL)
        {
            /*
             * Should use values in the upstream filter.
             * For simplicity, set to OMCI_DONT_CARE.
             */
            pInnerFilterVlanVal->pbits = OMCI_DONT_CARE;
        }
        else if ((vlanAction = searchVlanAction(pPathFlowUs,
          e_VLAN_ACTION_XLATE_PBITS_FROM_DSCP, e_VLAN_TAG1, OMCI_DONT_CARE)) != NULL)
        {
            //pInnerFilterVlanVal->ipv4.cmpOp = e_CMP_EQ;
            //pInnerFilterVlanVal->ipv4.type = e_IPV4_FILT_DSCP_1P;
            //pInnerFilterVlanVal->pbits = vlanAction->val;
        }

        /* dei */
        if ((vlanAction = searchVlanAction(pPathFlowUs,
          e_VLAN_ACTION_SET_DEI, e_VLAN_TAG1, OMCI_DONT_CARE)) != NULL)
        {
            pInnerFilterVlanVal->dei = vlanAction->val;
        }
        else if ((vlanAction = searchVlanAction(pPathFlowUs,
          e_VLAN_ACTION_COPY_DEI_FROM_TAG, e_VLAN_TAG1, e_VLAN_TAG0)) != NULL)
        {
            /*
             * Should use values in the upstream filter.
             * For simplicity, set to OMCI_DONT_CARE.
             */
            pInnerFilterVlanVal->dei = OMCI_DONT_CARE;
        }

        /* vlan id */
        if ((vlanAction = searchVlanAction(pPathFlowUs,
          e_VLAN_ACTION_SET_VID, e_VLAN_TAG1, OMCI_DONT_CARE)) != NULL)
        {
            pInnerFilterVlanVal->vid = vlanAction->val;
        }
        else if ((vlanAction = searchVlanAction(pPathFlowUs,
         e_VLAN_ACTION_COPY_VID_FROM_TAG, e_VLAN_TAG1, e_VLAN_TAG0)) != NULL)
        {
            /*
             * Should use values in the upstream filter.
             * For simplicity, set to OMCI_DONT_CARE.
             */
            pInnerFilterVlanVal->vid = OMCI_DONT_CARE;
        }
    }

    /*
     * If InnerFilterVlanVal is still empty, check whether upstream filters
     * can be applied.
     */
    if (isVlanFilterEmpty(pInnerFilterVlanVal) == TRUE)
    {
        OmciFlowFilterVlanVal_t *usFilterVlanP = NULL;

        /* The C-F->X-C-F case and the S-C-F->S-C-F case. */
        if ((pPathFlowDs->filter.vlan.nbrOfTags == OMCI_FILTER_TYPE_DOUBLE_TAG) &&
          ((pPathFlowUs->filter.vlan.nbrOfTags == OMCI_FILTER_TYPE_SINGLE_TAG) ||
            ((pPathFlowUs->action.vlanActionIx == 0) &&
            (pPathFlowUs->filter.vlan.nbrOfTags == OMCI_FILTER_TYPE_DOUBLE_TAG))))
        {
            usFilterVlanP = &pPathFlowUs->filter.vlan.inner;
        }
        /* The S-C-F->X-S-C-F case. */
        else if ((pPathFlowDs->filter.vlan.nbrOfTags == OMCI_FILTER_TYPE_TRIPLE_TAG) &&
          (pPathFlowUs->filter.vlan.nbrOfTags == OMCI_FILTER_TYPE_DOUBLE_TAG))
        {
            usFilterVlanP = &pPathFlowUs->filter.vlan.outer;
        }

        if (usFilterVlanP != NULL)
        {
            /* Use upstream filters to fill InnerFilterVlanVal. */

            if (!OMCI_IS_DONT_CARE(usFilterVlanP->vid))
            {
                pInnerFilterVlanVal->vid = usFilterVlanP->vid;
            }
            if (!OMCI_IS_DONT_CARE(pPathFlowUs->filter.vlan.inner.pbits))
            {
                pInnerFilterVlanVal->pbits = usFilterVlanP->pbits;
            }
            if (!OMCI_IS_DONT_CARE(usFilterVlanP->dei))
            {
                pInnerFilterVlanVal->dei = usFilterVlanP->dei;
            }
            if (!OMCI_IS_DONT_CARE(usFilterVlanP->tpid))
            {
                pInnerFilterVlanVal->tpid = usFilterVlanP->tpid;
            }
        }
    }

    /* Fill OuterFilterVlanVal. */
    if (pPathFlowDs->filter.vlan.nbrOfTags >= OMCI_FILTER_TYPE_DOUBLE_TAG ||
        pPathFlowDs->filter.vlan.nbrOfTags == OMCI_FILTER_TYPE_SINGLE_TAG)
    {
        /* tpid */
        if ((vlanAction = searchVlanAction(pPathFlowUs,
          e_VLAN_ACTION_SET_TPID, e_VLAN_TAG0, OMCI_DONT_CARE)) != NULL)
        {
            pOuterFilterVlanVal->tpid = vlanAction->val;
        }
        else if ((vlanAction = searchVlanAction(pPathFlowUs,
          e_VLAN_ACTION_COPY_TPID_FROM_TAG, e_VLAN_TAG0, e_VLAN_TAG1)) != NULL)
        {
            /*
             * Should use values in the upstream filter.
             * For simplicity, set to OMCI_DONT_CARE.
             */
            pOuterFilterVlanVal->tpid = OMCI_DONT_CARE;
        }
        else
        {
            // Default value should be OMCI_DONT_CARE to accept any TPID value
            pOuterFilterVlanVal->tpid = OMCI_DONT_CARE;
        }

        /* pbits */
        if ((vlanAction = searchVlanAction(pPathFlowUs,
          e_VLAN_ACTION_SET_PBITS, e_VLAN_TAG0, OMCI_DONT_CARE)) != NULL)
        {
            pOuterFilterVlanVal->pbits = vlanAction->val;
        }
        else if ((vlanAction = searchVlanAction(pPathFlowUs,
          e_VLAN_ACTION_COPY_PBITS_FROM_TAG, e_VLAN_TAG0, e_VLAN_TAG1)) != NULL)
        {
            /*
             * Should use values in the upstream filter.
             * For simplicity, set to OMCI_DONT_CARE.
             */
            pOuterFilterVlanVal->pbits = OMCI_DONT_CARE;
        }
        else if ((vlanAction = searchVlanAction(pPathFlowUs,
          e_VLAN_ACTION_XLATE_PBITS_FROM_DSCP, e_VLAN_TAG0, OMCI_DONT_CARE)) != NULL)
        {
            //pOuterFilterVlanVal->ipv4.cmpOp = e_CMP_EQ;
            //pOuterFilterVlanVal->ipv4.type = e_IPV4_FILT_DSCP_1P;
            //pOuterFilterVlanVal->pbits = vlanAction->val;
        }

        /* dei */
        if ((vlanAction = searchVlanAction(pPathFlowUs,
          e_VLAN_ACTION_SET_DEI, e_VLAN_TAG0, OMCI_DONT_CARE)) != NULL)
        {
            pOuterFilterVlanVal->dei = vlanAction->val;
        }
        else if ((vlanAction = searchVlanAction(pPathFlowUs,
          e_VLAN_ACTION_COPY_DEI_FROM_TAG, e_VLAN_TAG0, e_VLAN_TAG1)) != NULL)
        {
            /*
             * Should use values in the upstream filter.
             * For simplicity, set to OMCI_DONT_CARE.
             */
            pOuterFilterVlanVal->dei = OMCI_DONT_CARE;
        }

        /* vlan id */
        if ((vlanAction = searchVlanAction(pPathFlowUs,
          e_VLAN_ACTION_SET_VID, e_VLAN_TAG0, OMCI_DONT_CARE)) != NULL)
        {
            pOuterFilterVlanVal->vid = vlanAction->val;
        }
        else if ((vlanAction = searchVlanAction(pPathFlowUs,
          e_VLAN_ACTION_COPY_VID_FROM_TAG, e_VLAN_TAG0, e_VLAN_TAG1)) != NULL)
        {
            /*
             * Should use values in the upstream filter.
             * For simplicity, set to OMCI_DONT_CARE.
             */
            pOuterFilterVlanVal->vid = OMCI_DONT_CARE;
        }
    }

    /*
     * If OuterFilterVlanVal is still empty, check whether upstream filters
     * can be applied.
     */
    if (isVlanFilterEmpty(pOuterFilterVlanVal) == TRUE)
    {
        /* Fill pOuterFilterVlanVal for the S-F->S-F case. */
        if (pPathFlowUs->action.vlanActionIx == 0)
        {
            OmciFlowFilterVlanVal_t *usFilterVlanP = NULL;

            usFilterVlanP =
              (pPathFlowUs->filter.vlan.nbrOfTags == OMCI_FILTER_TYPE_SINGLE_TAG) ?
              &pPathFlowUs->filter.vlan.inner :
              ((pPathFlowUs->filter.vlan.nbrOfTags == OMCI_FILTER_TYPE_DOUBLE_TAG) ?
              &pPathFlowUs->filter.vlan.outer : NULL);

            if (usFilterVlanP != NULL)
            {
                if (!OMCI_IS_DONT_CARE(usFilterVlanP->vid))
                {
                    pOuterFilterVlanVal->vid = usFilterVlanP->vid;
                }
                if (!OMCI_IS_DONT_CARE(pPathFlowUs->filter.vlan.inner.pbits))
                {
                    pOuterFilterVlanVal->pbits = usFilterVlanP->pbits;
                }
                if (!OMCI_IS_DONT_CARE(usFilterVlanP->dei))
                {
                    pOuterFilterVlanVal->dei = usFilterVlanP->dei;
                }
            }
        }
    }

    /* Update the DS flow filter based on the vlanDsMode value. */
    switch (vlanDsMode)
    {
        case OMCI_XVLAN_DOWNSTREAM_INVERSE:
            break;
        case OMCI_XVLAN_DOWNSTREAM_NONE:
            /* Will not get here. */
            break;
        case OMCI_XVLAN_DOWNSTREAM_VIDPBITF:
        case OMCI_XVLAN_DOWNSTREAM_VIDPBITD:
            /* Filter on VID and pbit value. */
            if (pOuterFilterVlanVal != NULL)
            {
                pOuterFilterVlanVal->tpid = OMCI_DONT_CARE;
                pOuterFilterVlanVal->dei = OMCI_DONT_CARE;
            }
            if (pInnerFilterVlanVal != NULL)
            {
                pInnerFilterVlanVal->tpid = OMCI_DONT_CARE;
                pInnerFilterVlanVal->dei = OMCI_DONT_CARE;
            }
            break;
        case OMCI_XVLAN_DOWNSTREAM_VIDF:
        case OMCI_XVLAN_DOWNSTREAM_VIDD:
            /* Filter on VID only. */
            if (pOuterFilterVlanVal != NULL)
            {
                pOuterFilterVlanVal->tpid = OMCI_DONT_CARE;
                pOuterFilterVlanVal->pbits = OMCI_DONT_CARE;
                pOuterFilterVlanVal->dei = OMCI_DONT_CARE;
            }
            if (pInnerFilterVlanVal != NULL)
            {
                pInnerFilterVlanVal->tpid = OMCI_DONT_CARE;
                pInnerFilterVlanVal->pbits = OMCI_DONT_CARE;
                pInnerFilterVlanVal->dei = OMCI_DONT_CARE;
            }
            break;
        case OMCI_XVLAN_DOWNSTREAM_PBITF:
        case OMCI_XVLAN_DOWNSTREAM_PBITD:
            /* Filter on pbit only. */
            if (pOuterFilterVlanVal != NULL)
            {
                pOuterFilterVlanVal->tpid = OMCI_DONT_CARE;
                pOuterFilterVlanVal->vid = OMCI_DONT_CARE;
                pOuterFilterVlanVal->dei = OMCI_DONT_CARE;
            }
            if (pInnerFilterVlanVal != NULL)
            {
                pInnerFilterVlanVal->tpid = OMCI_DONT_CARE;
                pInnerFilterVlanVal->vid = OMCI_DONT_CARE;
                pInnerFilterVlanVal->dei = OMCI_DONT_CARE;
            }
            break;
        case OMCI_XVLAN_DOWNSTREAM_DISCARD:
            /* Will not get here. */
            break;
        default:
            break;
    }

out:
    return ret;
}

/*****************************************************************************
*  FUNCTION:  setDsFlowActions
*  PURPOSE:   Setting VLAN actions in a downstream flow.
*  PARAMETERS:
*      tagRuleP - pointer to an EXT VLAN tagging rule.
*      vlanDsMode - Downstream mode in EXT VLAN ME.
*      pPathFlowUs - pointer to the upstream path flow.
*      pPathFlowDs - pointer to the downstream path flow (result).
*  RETURNS:
*      CmsRet.
*  NOTES:
*      None.
*****************************************************************************/
static CmsRet setDsFlowActions(OmciExtVlanTagOper_t *tagRuleP, UINT8 vlanDsMode,
  OmciPathFlow_t *pPathFlowUs, OmciPathFlow_t *pPathFlowDs)
{
    UINT32 nbrUsPushTags = getNumberOfPushTag(pPathFlowUs);
    OmciFlowFilterVlan_t *usFilterP = &pPathFlowUs->filter.vlan;
    OmciFlowFilterVlan_t *dsFilterP = &pPathFlowDs->filter.vlan;
    OmciFlowFilterVlanVal_t *usOuterFilterP = &usFilterP->outer;
    OmciFlowFilterVlanVal_t *usInnerFilterP = &usFilterP->inner;
    OmciFlowFilterVlanVal_t *usFilterInUseP = NULL;

    if (nbrUsPushTags)
    {
        UINT32 i = 0;

        for (i = 0; i < nbrUsPushTags; i++)
        {
            OMCI_ADD_ETH_ACTION(pPathFlowDs, e_ETH_ACTION_POP_TAG);
        }

	if ((dsFilterP->nbrOfTags == OMCI_FILTER_TYPE_DOUBLE_TAG) &&
          (usFilterP->nbrOfTags == OMCI_FILTER_TYPE_SINGLE_TAG))
        {
            usFilterInUseP = usInnerFilterP;
        }
        else if ((dsFilterP->nbrOfTags == OMCI_FILTER_TYPE_TRIPLE_TAG) &&
          (usFilterP->nbrOfTags == OMCI_FILTER_TYPE_DOUBLE_TAG))
        {
            usFilterInUseP = usOuterFilterP;
        }

        if (usFilterInUseP != NULL)
        {
            /* Tags pop: Outer Tag Remove, Inner Tag Replacement */
            /* turn filters into actions */
            clrNewVlanActions(pPathFlowDs);

            if (!OMCI_IS_DONT_CARE(usFilterInUseP->tpid))
            {
                OMCI_ADD_VLAN_ACTION(pPathFlowDs, e_VLAN_ACTION_SET_TPID,
                  usFilterInUseP->tpid, e_VLAN_TAG1, OMCI_DONT_CARE);
            }
            if (!OMCI_IS_DONT_CARE(usFilterInUseP->pbits) &&
              (isDsModeSetPbits(vlanDsMode) == TRUE))
            {
                OMCI_ADD_VLAN_ACTION(pPathFlowDs, e_VLAN_ACTION_SET_PBITS,
                  usFilterInUseP->pbits, e_VLAN_TAG1, OMCI_DONT_CARE);
            }
            if (!OMCI_IS_DONT_CARE(usFilterInUseP->dei))
            {
                OMCI_ADD_VLAN_ACTION(pPathFlowDs, e_VLAN_ACTION_SET_DEI,
                  usFilterInUseP->dei, e_VLAN_TAG1, OMCI_DONT_CARE);
            }
            if (!OMCI_IS_DONT_CARE(usFilterInUseP->vid) &&
              (isDsModeSetVid(vlanDsMode) == TRUE))
            {
                OMCI_ADD_VLAN_ACTION(pPathFlowDs, e_VLAN_ACTION_SET_VID,
                  usFilterInUseP->vid, e_VLAN_TAG1, OMCI_DONT_CARE);
            }

            addModifyTagEthActionIfVlanActionExist(pPathFlowDs);
        }
    }
    else
    {
        /* double tagged frame has outer and inner:
                * outer uses e_VLAN_TAG0
                * inner uses e_VLAN_TAG1
            single tagged frame has inner only and uses e_VLAN_TAG0 */

        if (dsFilterP->nbrOfTags == OMCI_FILTER_TYPE_DOUBLE_TAG &&
            usFilterP->nbrOfTags == OMCI_FILTER_TYPE_DOUBLE_TAG)
        {
            /* No tags pushed: Outer Tag Replacement */
            /* turn filters into actions */

            if (tagRuleP->outer.treatment.prio != OMCI_TREATMENT_PRIO_DONT_ADD)
            {
                clrNewVlanActions(pPathFlowDs);

                /*
                 * There is outer action upstream ==> turn outer filters into
                 * actions for outer tag tag0.
                 */
                if (!OMCI_IS_DONT_CARE(usOuterFilterP->tpid))
                {
                    OMCI_ADD_VLAN_ACTION(pPathFlowDs, e_VLAN_ACTION_SET_TPID,
                      usOuterFilterP->tpid, e_VLAN_TAG0, OMCI_DONT_CARE);
                }
                if (!OMCI_IS_DONT_CARE(usOuterFilterP->pbits) &&
                  (isDsModeSetPbits(vlanDsMode) == TRUE))
                {
                    OMCI_ADD_VLAN_ACTION(pPathFlowDs, e_VLAN_ACTION_SET_PBITS,
                      usOuterFilterP->pbits, e_VLAN_TAG0, OMCI_DONT_CARE);
                }
                if (!OMCI_IS_DONT_CARE(usOuterFilterP->dei))
                {
                    OMCI_ADD_VLAN_ACTION(pPathFlowDs, e_VLAN_ACTION_SET_DEI,
                      usOuterFilterP->dei, e_VLAN_TAG0, OMCI_DONT_CARE);
                }
                if (!OMCI_IS_DONT_CARE(usOuterFilterP->vid) &&
                  (isDsModeSetVid(vlanDsMode) == TRUE))
                {
                    OMCI_ADD_VLAN_ACTION(pPathFlowDs, e_VLAN_ACTION_SET_VID,
                      usOuterFilterP->vid, e_VLAN_TAG0, OMCI_DONT_CARE);
                }

                addModifyTagEthActionIfVlanActionExist(pPathFlowDs);

                if (tagRuleP->inner.treatment.prio != OMCI_TREATMENT_PRIO_DONT_ADD)
                {
                    clrNewVlanActions(pPathFlowDs);

                    // there are both outer and inner actions upstream
                    // ==> turn inner filters into actions for inner tag tag1
                    if (!OMCI_IS_DONT_CARE(usInnerFilterP->tpid))
                    {
                        OMCI_ADD_VLAN_ACTION(pPathFlowDs, e_VLAN_ACTION_SET_TPID,
                          usInnerFilterP->tpid, e_VLAN_TAG1, OMCI_DONT_CARE);
                    }
                    if (!OMCI_IS_DONT_CARE(usInnerFilterP->pbits) &&
                      (isDsModeSetPbits(vlanDsMode) == TRUE))
                    {
                        OMCI_ADD_VLAN_ACTION(pPathFlowDs, e_VLAN_ACTION_SET_PBITS,
                          usInnerFilterP->pbits, e_VLAN_TAG1, OMCI_DONT_CARE);
                    }
                    if (!OMCI_IS_DONT_CARE(usInnerFilterP->dei))
                    {
                        OMCI_ADD_VLAN_ACTION(pPathFlowDs, e_VLAN_ACTION_SET_DEI,
                          usInnerFilterP->dei, e_VLAN_TAG1, OMCI_DONT_CARE);
                    }
                    if (!OMCI_IS_DONT_CARE(usInnerFilterP->vid) &&
                      (isDsModeSetVid(vlanDsMode) == TRUE))
                    {
                        OMCI_ADD_VLAN_ACTION(pPathFlowDs, e_VLAN_ACTION_SET_VID,
                          usInnerFilterP->vid, e_VLAN_TAG1, OMCI_DONT_CARE);
                    }

                    addModifyTagEthActionIfVlanActionExist(pPathFlowDs);
                }
            }
            else
            {
                if (tagRuleP->inner.treatment.prio != OMCI_TREATMENT_PRIO_DONT_ADD)
                {
                    /*
                     * There is inner action upstream without outer action
                     * upstream.
                     * G.988 implementations: if upstream has inner without
                     * outer treatment then inner treatment is applied for
                     * outer tag.
                     * ==> downstream: turn OUTER filters into actions for
                     * outer tag tag0.
                     */
                    clrNewVlanActions(pPathFlowDs);

                    if (!OMCI_IS_DONT_CARE(usOuterFilterP->tpid))
                    {
                        OMCI_ADD_VLAN_ACTION(pPathFlowDs, e_VLAN_ACTION_SET_TPID,
                          usOuterFilterP->tpid, e_VLAN_TAG0, OMCI_DONT_CARE);
                    }
                    if (!OMCI_IS_DONT_CARE(usOuterFilterP->pbits) &&
                      (isDsModeSetPbits(vlanDsMode) == TRUE))
                    {
                        OMCI_ADD_VLAN_ACTION(pPathFlowDs, e_VLAN_ACTION_SET_PBITS,
                          usOuterFilterP->pbits, e_VLAN_TAG0, OMCI_DONT_CARE);
                    }
                    if (!OMCI_IS_DONT_CARE(usOuterFilterP->dei))
                    {
                        OMCI_ADD_VLAN_ACTION(pPathFlowDs, e_VLAN_ACTION_SET_DEI,
                          usOuterFilterP->dei, e_VLAN_TAG0, OMCI_DONT_CARE);
                    }
                    if (!OMCI_IS_DONT_CARE(usOuterFilterP->vid) &&
                      (isDsModeSetVid(vlanDsMode) == TRUE))
                    {
                        OMCI_ADD_VLAN_ACTION(pPathFlowDs, e_VLAN_ACTION_SET_VID,
                          usOuterFilterP->vid, e_VLAN_TAG0, OMCI_DONT_CARE);
                    }

                    addModifyTagEthActionIfVlanActionExist(pPathFlowDs);
                }
            }
        }
	else if (dsFilterP->nbrOfTags == OMCI_FILTER_TYPE_SINGLE_TAG &&
                 usFilterP->nbrOfTags == OMCI_FILTER_TYPE_SINGLE_TAG)
        {
            /* No tags pushed: Inner Tag Replacement */
            /* turn filters into actions */

            clrNewVlanActions(pPathFlowDs);

            if (!OMCI_IS_DONT_CARE(usInnerFilterP->tpid))
            {
                OMCI_ADD_VLAN_ACTION(pPathFlowDs, e_VLAN_ACTION_SET_TPID,
                  usInnerFilterP->tpid, e_VLAN_TAG0, OMCI_DONT_CARE);
            }
            if (!OMCI_IS_DONT_CARE(usInnerFilterP->pbits) &&
              (isDsModeSetPbits(vlanDsMode) == TRUE))
            {
                OMCI_ADD_VLAN_ACTION(pPathFlowDs, e_VLAN_ACTION_SET_PBITS,
                  usInnerFilterP->pbits, e_VLAN_TAG0, OMCI_DONT_CARE);
            }
            if (!OMCI_IS_DONT_CARE(usInnerFilterP->dei))
            {
                OMCI_ADD_VLAN_ACTION(pPathFlowDs, e_VLAN_ACTION_SET_DEI,
                  usInnerFilterP->dei, e_VLAN_TAG0, OMCI_DONT_CARE);
            }
            if (!OMCI_IS_DONT_CARE(usInnerFilterP->vid) &&
              (isDsModeSetVid(vlanDsMode) == TRUE))
            {
                OMCI_ADD_VLAN_ACTION(pPathFlowDs, e_VLAN_ACTION_SET_VID,
                  usInnerFilterP->vid, e_VLAN_TAG0, OMCI_DONT_CARE);
            }

            addModifyTagEthActionIfVlanActionExist(pPathFlowDs);
        }
    }

    return CMSRET_SUCCESS;
}

/*****************************************************************************
*  FUNCTION:  createDsFlow
*  PURPOSE:   Derive the OMCI downstream path flow from the given ME info.
*  PARAMETERS:
*      tagRuleP - pointer to an EXT VLAN tagging rule.
*      pPathFlowUs - pointer to the upstream path flow.
*      pPathFlowDs - pointer to the downstream path flow (result).
*      vlanDsMode - Downstream mode in EXT VLAN ME.
*      isDefaultRule - whether this is a default rule.
*  RETURNS:
*      CmsRet.
*  NOTES:
*      Reference: [ITU-T G.988] Table 9.3.13-2 - "Downstream mode use case
*      examples".
*****************************************************************************/
static CmsRet createDsFlow(OmciExtVlanTagOper_t *tagRuleP,
  OmciPathFlow_t *pPathFlowUs, OmciPathFlow_t *pPathFlowDs,
  UINT8 vlanDsMode, UINT8 isDefaultRule)
{
    UBOOL8 moreAction = TRUE;
    CmsRet ret = CMSRET_SUCCESS;

    ret = setDsFlowFilters(pPathFlowUs, vlanDsMode, isDefaultRule,
      pPathFlowDs, &moreAction);
    if ((ret == CMSRET_SUCCESS) && (moreAction == TRUE))
    {
        /* Set VLAN actions only if the flow is not denied. */
        ret = setDsFlowActions(tagRuleP, vlanDsMode, pPathFlowUs, pPathFlowDs);
    }

    return ret;
}

/*****************************************************************************
*  FUNCTION:  processVlanFilter
*  PURPOSE:   Parse OMCI path flow from the given ME info.
*  PARAMETERS:
*      fwdOper - forward operation defined in VLAN tagging filter ME.
*      vlanTciP - VLAN TCI filter.
*      pathFlowP - pointer to the path flow (result).
*  RETURNS:
*      CmsRet.
*  NOTES:
*      None.
*****************************************************************************/
static CmsRet processVlanFilter(UINT8 fwdOper, OmciVlanTciFilter_t *vlanTciP,
  OmciPathFlow_t *pathFlowP)
{
    OmciVlanForwardOption_t fwdOptions = {0};
    CmsRet ret = CMSRET_SUCCESS;

    /* Vlan Tagging Filter. */

    if (vlanTciP == NULL)
    {
        omciFlowTrace("===> Vlan Tagging Filter NOT specified\n");
        goto out;
    }

    omciFlowTrace("===> Processing Vlan Tagging Filter: fwdOper <0x%02X>, "
      "pbits<%d>, dei<%d>, vid<%d>...\n",
      fwdOper, vlanTciP->pbits, vlanTciP->cfi,
      vlanTciP->vlanId);

    if (OMCI_TCI_FILTER_IS_DONT_CARE(vlanTciP))
    {
        /*
         * The default TCI filter is used to create the default downstream
         * filter.
         */
        omciFlowTrace("Default Vlan Tagging Filter\n");

        pathFlowP->filter.vlan.nbrOfTags = OMCI_DONT_CARE;
        pathFlowP->flowDenied = TRUE;
    }
    else
    {
        switch (fwdOper)
        {
            case 0x03:
            case 0x04:
            case 0x0F:
            case 0x10:
            case 0x16:
            case 0x17:
            case 0x1C:
            case 0x1D:
                if (vidForwardUntagged(fwdOper) == TRUE)
                {
                    /* Tagged: Hit[EQ, VID], Miss[DROP]; Untagged: BRIDGE */
                    fwdOptions.untaggedFwd = TRUE;
                    fwdOptions.taggedFwd = TRUE;
                }
                else
                {
                    /* Tagged: Hit[EQ, VID], Miss[DROP]; Untagged: DROP */
                    fwdOptions.untaggedFwd = FALSE;
                    fwdOptions.taggedFwd = TRUE;
                }

                ret = rutMib_createVidFilter(fwdOptions, pathFlowP,
                  vlanTciP->vlanId);
                if (ret != CMSRET_SUCCESS)
                {
                    omciFlowTrace("MISMATCH: vlanTciFilter Oper <0x%02X>\n",
                      fwdOper);
                    goto out;
                }

                break;

            case 0x07:
            case 0x08:
            case 0x11:
            case 0x12:
            case 0x18:
            case 0x19:
            case 0x1E:
            case 0x1F:
                if (pbitForwardUntagged(fwdOper) == TRUE)
                {
                    /* Tagged: Hit[EQ, PBITS], Miss[DROP]; Untagged: BRIDGE */
                    fwdOptions.untaggedFwd = TRUE;
                    fwdOptions.taggedFwd = TRUE;
                }
                else
                {
                    /* Tagged: Hit[EQ, PBITS], Miss[DROP]; Untagged: DROP */
                    fwdOptions.untaggedFwd = FALSE;
                    fwdOptions.taggedFwd = TRUE;
                }

                ret = rutMib_createPbitsFilter(fwdOptions, pathFlowP,
                  vlanTciP->pbits);
                if (ret != CMSRET_SUCCESS)
                {
                    omciFlowTrace("MISMATCH: vlanTciFilter Oper <0x%02X>\n",
                      fwdOper);
                    goto out;
                }

                break;

            case 0x0B:
            case 0x0C:
            case 0x13:
            case 0x14:
            case 0x1A:
            case 0x1B:
            case 0x20:
            case 0x21:
                if (tciForwardUntagged(fwdOper) == TRUE)
                {
                    /* Tagged: Hit[EQ, TCI], Miss[DROP]; Untagged: BRIDGE */
                    fwdOptions.untaggedFwd = TRUE;
                    fwdOptions.taggedFwd = TRUE;
                }
                else
                {
                    /* Tagged: Hit[EQ, TCI], Miss[DROP]; Untagged: DROP */
                    fwdOptions.untaggedFwd = FALSE;
                    fwdOptions.taggedFwd = TRUE;
                }

                ret = rutMib_createPbitsFilter(fwdOptions, pathFlowP,
                  vlanTciP->pbits);
                if (ret != CMSRET_SUCCESS)
                {
                    omciFlowTrace("MISMATCH: vlanTciFilter Oper <0x%02X>\n",
                      fwdOper);
                    goto out;
                }

                ret = rutMib_createDeiFilter(pathFlowP, vlanTciP->cfi);
                if (ret != CMSRET_SUCCESS)
                {
                    omciFlowTrace("MISMATCH: vlanTciFilter Oper <0x%02X>\n",
                      fwdOper);
                    goto out;
                }

                ret = rutMib_createVidFilter(fwdOptions, pathFlowP,
                  vlanTciP->vlanId);
                if (ret != CMSRET_SUCCESS)
                {
                    omciFlowTrace("MISMATCH: vlanTciFilter Oper <0x%02X>\n",
                      fwdOper);
                    goto out;
                }

                break;

            case 0x00:
                /* Tagged: BRIDGE; Untagged: BRIDGE */
                if (OMCI_IS_DONT_CARE(pathFlowP->filter.vlan.nbrOfTags))
                    pathFlowP->filter.vlan.nbrOfTags = OMCI_FILTER_TYPE_UNTAG;
                break;

            case 0x01:
                /* Tagged: DROP; Untagged: BRIDGE */
                if (OMCI_IS_DONT_CARE(pathFlowP->filter.vlan.nbrOfTags))
                    pathFlowP->filter.vlan.nbrOfTags = OMCI_FILTER_TYPE_UNTAG;
                break;

            case 0x15:
            case 0x02:
                /* Tagged: BRIDGE; Untagged: DROP */
                if (OMCI_IS_DONT_CARE(pathFlowP->filter.vlan.nbrOfTags))
                    pathFlowP->filter.vlan.nbrOfTags = OMCI_FILTER_TYPE_SINGLE_TAG;
                break;

            default:
                if (fwdOper < 0x0F)
                {
                    omciLog_error("Vlan Tagging Filter operation NOT supported: <%d>",
                      fwdOper);
                    ret = CMSRET_METHOD_NOT_SUPPORTED;
                }
                else
                {
                    omciLog_error("Invalid Vlan Tagging Filter operation: <%d>",
                      fwdOper);
                    ret = CMSRET_INVALID_ARGUMENTS;
                }

                goto out;
        }
    }

out:
    return ret;
}

/*****************************************************************************
*  FUNCTION:  processTagOperations
*  PURPOSE:   Parse OMCI path flow from the given ME info.
*  PARAMETERS:
*      inputTpid - input TPID in EXT VLAN ME.
*      outputTpid - output TPID in EXT VLAN ME.
*      vlanDsMode - Downstream mode in EXT VLAN ME.
*      tagRuleP - pointer to OmciExtVlanTagOper_t.
*      pathFlowUsP - pointer to the upstream path flow (result).
*      pathFlowDsP - pointer to the downstream path flow (result).
*  RETURNS:
*      CmsRet.
*  NOTES:
*      None.
*****************************************************************************/
static CmsRet processTagOperations(UINT16 inputTpid, UINT16 outputTpid,
  UINT8 vlanDsMode, OmciExtVlanTagOper_t *tagRuleP,
  OmciPathFlow_t *pathFlowUsP, OmciPathFlow_t *pathFlowDsP)
{
    CmsRet ret = CMSRET_SUCCESS;
    UINT8 isDefaultRule;

    /* Extended VLAN Tagging Operation. */
    if (tagRuleP == NULL)
    {
        omciFlowTrace("===> Extended VLAN Tagging Operation NOT specified\n");
        goto out;
    }

    omciFlowTrace("===> Processing Extended VLAN Tagging Operation...\n");

    /* Extract flow information from Extended VLAN operations entry */
    ret = parseExtendedVlanOper(inputTpid, outputTpid,
      tagRuleP, pathFlowUsP, &isDefaultRule);
    if (ret != CMSRET_SUCCESS)
    {
        goto out;
    }

    ret = createDsFlow(tagRuleP, pathFlowUsP, pathFlowDsP,
      vlanDsMode, isDefaultRule);
    if (ret != CMSRET_SUCCESS)
    {
        goto out;
    }

out:
    return ret;
}

/*****************************************************************************
*  FUNCTION:  processPbitsMapper
*  PURPOSE:   Parse OMCI path flow from the given ME info.
*  PARAMETERS:
*      mapperPbits - pbit value in mapper ME.
*      pathFlowUsP - pointer to the upstream path flow (result).
*  RETURNS:
*      CmsRet.
*  NOTES:
*      None.
*****************************************************************************/
static CmsRet processPbitsMapper(UINT8 mapperPbits, OmciPathFlow_t *pathFlowUsP)
{
    OmciVlanForwardOption_t fwdOptions = {TRUE, TRUE};
    CmsRet ret = CMSRET_SUCCESS;

    /* Mapper PBITS. */

    if (OMCI_IS_DONT_CARE(mapperPbits))
    {
        omciFlowTrace("===> Mapper PBITS NOT specified\n");
        goto out;
    }

    omciFlowTrace("===> Processing Mapper PBITS <%d>...\n", mapperPbits);

    if (mapperPbits > OMCI_FILTER_PRIO_MAX)
    {
        omciLog_error("Invalid Mapper PBITS: <%d>", mapperPbits);
        ret = CMSRET_INTERNAL_ERROR;
        goto out;
    }

    /* Check for actions and filters that may change the Mapper pbits. */
    ret = rutMib_createPbitsFilter(fwdOptions, pathFlowUsP, mapperPbits);
    if (ret != CMSRET_SUCCESS)
    {
        goto out;
    }

out:
    return ret;
}

/*****************************************************************************
*  FUNCTION:  processPbitsMapperDsFlow
*  PURPOSE:   Parse OMCI path flow from the given ME info.
*  PARAMETERS:
*      mapperDsMode - Local downstream mode setting for 802.1p Mapper.
*      mapperPbits - pbit value in mapper ME.
*      pathFlowUsP - pointer to the upstream path flow (result).
*  RETURNS:
*      CmsRet.
*  NOTES:
*      None.
*****************************************************************************/
static CmsRet processPbitsMapperDsFlow(UBOOL8 mapperDsMode, UINT8 mapperPbits,
  OmciPathFlow_t *pathFlowP)
{
    CmsRet ret = CMSRET_SUCCESS;

    ret = (mapperDsMode == TRUE) ?
      processPbitsMapper(mapperPbits, pathFlowP) : CMSRET_SUCCESS;

    return ret;
}

/*****************************************************************************
*  FUNCTION:  rutMib_extractPathFlows
*  PURPOSE:   Extract service flows from the given ME info.
*  PARAMETERS:
*      inputTpid - input TPID in EXT VLAN ME.
*      outputTpid - output TPID in EXT VLAN ME.
*      vlanDsMode - Downstream mode in EXT VLAN ME.
*      mapperDsMode - Downstream mode for 802.1p Mapper.
*      tagRuleP - pointer to OmciExtVlanTagOper_t.
*      fwdOper - forward operation defined in VLAN tagging filter ME.
*      vlanTciP - VLAN TCI filter.
*      mapperPbits - pbit value in mapper ME.
*      pathFlowUsP - pointer to the upstream path flow (result).
*      pathFlowDsP - pointer to the downstream path flow (result).
*  RETURNS:
*      CMSRET_REQUEST_DENIED       : flow could not be created
*      CMSRET_METHOD_NOT_SUPPORTED : filter/action valid, but not supported
*      CMSRET_INVALID_ARGUMENTS    : Error: Invalid filter/action value
*      CMSRET_INTERNAL_ERROR       : internal error.
*  NOTES:
*      None.
*****************************************************************************/
CmsRet rutMib_extractPathFlows(UINT16 inputTpid, UINT16 outputTpid,
  UINT8 vlanDsMode, UBOOL8 mapperDsMode, OmciExtVlanTagOper_t *tagRuleP,
  UINT8 fwdOper, OmciVlanTciFilter_t *vlanTciP, UINT8 mapperPbits,
  OmciPathFlow_t *pathFlowUsP, OmciPathFlow_t *pathFlowDsP)
{
    CmsRet ret = CMSRET_SUCCESS;
    static int flowCounter __attribute__((unused)) = 0;

    omciFlowTrace(
      "\n\n%s:\n******************** Flow <%d> ********************\n",
      __FUNCTION__, flowCounter++);

    if (tagRuleP == NULL && OMCI_IS_DONT_CARE(mapperPbits) &&
      vlanTciP == NULL)
    {
        /* Nothing */
        omciFlowTrace("===> No Filters, do nothing!\n");
        goto out;
    }
    else if (tagRuleP == NULL && OMCI_IS_DONT_CARE(mapperPbits) &&
      vlanTciP != NULL)
    {
        /* VLAN Filter only */

        ret = processVlanFilter(fwdOper, vlanTciP, pathFlowUsP);
        if (ret != CMSRET_SUCCESS)
        {
            goto out;
        }

        ret = processVlanFilter(fwdOper, vlanTciP, pathFlowDsP);
        if (ret != CMSRET_SUCCESS)
        {
            goto out;
        }
    }
    else if (tagRuleP == NULL && !OMCI_IS_DONT_CARE(mapperPbits) &&
      vlanTciP == NULL)
    {
        /* 802.1p Mapper only */

        pathFlowUsP->filter.vlan.nbrOfTags = OMCI_FILTER_TYPE_SINGLE_TAG;

        ret = processPbitsMapper(mapperPbits, pathFlowUsP);
        if (ret != CMSRET_SUCCESS)
        {
            goto out;
        }

        ret = processPbitsMapperDsFlow(mapperDsMode, mapperPbits, pathFlowDsP);
        if (ret != CMSRET_SUCCESS)
        {
            goto out;
        }
    }
    else if (tagRuleP == NULL && !OMCI_IS_DONT_CARE(mapperPbits) &&
      vlanTciP != NULL)
    {
        /* 802.1p Mapper + VLAN Filter */

        ret = processPbitsMapper(mapperPbits, pathFlowUsP);
        if (ret != CMSRET_SUCCESS)
        {
            goto out;
        }

        ret = processPbitsMapperDsFlow(mapperDsMode, mapperPbits, pathFlowDsP);
        if (ret != CMSRET_SUCCESS)
        {
            goto out;
        }

        ret = processVlanFilter(fwdOper, vlanTciP, pathFlowUsP);
        if (ret != CMSRET_SUCCESS)
        {
            goto out;
        }

        ret = processVlanFilter(fwdOper, vlanTciP, pathFlowDsP);
        if (ret != CMSRET_SUCCESS)
        {
            goto out;
        }
    }
    else if (tagRuleP != NULL && OMCI_IS_DONT_CARE(mapperPbits) &&
      vlanTciP == NULL)
    {
        /* VLAN Tagging Operations only */

        ret = processTagOperations(inputTpid, outputTpid,
          vlanDsMode, tagRuleP, pathFlowUsP, pathFlowDsP);
        if (ret != CMSRET_SUCCESS)
        {
            goto out;
        }
    }
    else if (tagRuleP != NULL && OMCI_IS_DONT_CARE(mapperPbits) &&
      vlanTciP != NULL)
    {
        /* VLAN Tagging Operations + VLAN Filter */

        if (OMCI_TCI_FILTER_IS_DONT_CARE(vlanTciP))
        {
            omciFlowTrace("MISMATCH: Default VLAN Filter\n");
            pathFlowUsP->flowDenied = TRUE;
            pathFlowDsP->flowDenied = TRUE;
            ret = CMSRET_REQUEST_DENIED;
            goto out;
        }

        ret = processTagOperations(inputTpid, outputTpid,
          vlanDsMode, tagRuleP, pathFlowUsP, pathFlowDsP);
        if (ret != CMSRET_SUCCESS)
        {
            goto out;
        }

        ret = processVlanFilter(fwdOper, vlanTciP, pathFlowUsP);
        if (ret != CMSRET_SUCCESS)
        {
            goto out;
        }

        ret = processVlanFilter(fwdOper, vlanTciP, pathFlowDsP);
        if (ret != CMSRET_SUCCESS)
        {
            goto out;
        }
    }
    else if (tagRuleP != NULL && !OMCI_IS_DONT_CARE(mapperPbits) &&
      vlanTciP == NULL)
    {
        /* VLAN Tagging Operations + 802.1p Mapper */

        ret = processTagOperations(inputTpid, outputTpid,
          vlanDsMode, tagRuleP, pathFlowUsP, pathFlowDsP);
        if (ret != CMSRET_SUCCESS)
        {
            goto out;
        }

        ret = processPbitsMapper(mapperPbits, pathFlowUsP);
        if (ret != CMSRET_SUCCESS)
        {
            goto out;
        }

        ret = processPbitsMapperDsFlow(mapperDsMode, mapperPbits, pathFlowDsP);
        if (ret != CMSRET_SUCCESS)
        {
            goto out;
        }
    }
    else if (tagRuleP != NULL && !OMCI_IS_DONT_CARE(mapperPbits) &&
      vlanTciP != NULL)
    {
        /* VLAN Tagging Operations + 802.1p Mapper + VLAN Filter */

        if (OMCI_TCI_FILTER_IS_DONT_CARE(vlanTciP))
        {
            omciFlowTrace("MISMATCH: Default VLAN Filter\n");
            pathFlowUsP->flowDenied = TRUE;
            pathFlowDsP->flowDenied = TRUE;
            ret = CMSRET_REQUEST_DENIED;
            goto out;
        }

        ret = processTagOperations(inputTpid, outputTpid,
          vlanDsMode, tagRuleP, pathFlowUsP, pathFlowDsP);
        if (ret != CMSRET_SUCCESS)
        {
            goto out;
        }

        ret = processPbitsMapper(mapperPbits, pathFlowUsP);
        if (ret != CMSRET_SUCCESS)
        {
            goto out;
        }

        ret = processPbitsMapperDsFlow(mapperDsMode, mapperPbits, pathFlowDsP);
        if (ret != CMSRET_SUCCESS)
        {
            goto out;
        }

        ret = processVlanFilter(fwdOper, vlanTciP, pathFlowUsP);
        if (ret != CMSRET_SUCCESS)
        {
            goto out;
        }

        ret = processVlanFilter(fwdOper, vlanTciP, pathFlowDsP);
        if (ret != CMSRET_SUCCESS)
        {
            goto out;
        }
    }
    else
    {
        omciLog_error("Invalid Operation: tagRuleP=%p, "
          "mapperPbits=%d, vlanTciP=%p",
          tagRuleP, mapperPbits, vlanTciP);
        ret = CMSRET_INTERNAL_ERROR;
        goto out;
    }

out:
    if (ret == CMSRET_SUCCESS)
    {
        if (isOmciFlowTraceEnabled())
        {
            rutMib_printPathFlow("Upstream", pathFlowUsP);
            rutMib_printPathFlow("Downstream", pathFlowDsP);
        }
    }

    return ret;
}

/*****************************************************************************
*  FUNCTION:  omciDebug_dumpExtVlanPathFlow
*  PURPOSE:   Debug function to dump decoded Extended VLAN rule.
*  PARAMETERS:
*      extTagOperInfoP - pointer to Extended VLAN info.
*      tagRuleP - pointer to an Extended VLAN tag rule.
*  RETURNS:
*      None.
*  NOTES:
*      None.
*****************************************************************************/
void omciDebug_dumpExtVlanPathFlow(OmciExtVlanTagOperInfo_t *extTagOperInfoP,
  OmciExtVlanTagOper_t *tagRuleP)
{
    OmciPathFlow_t pathFlowUs = {0}, pathFlowDs = {0};
    CmsRet ret = CMSRET_SUCCESS;

    initPathFlowData(pathFlowUs);
    initPathFlowData(pathFlowDs);

    ret = processTagOperations(extTagOperInfoP->inputTpid,
      extTagOperInfoP->outputTpid, extTagOperInfoP->downstreamMode,
      tagRuleP, &pathFlowUs, &pathFlowDs);
    if (ret == CMSRET_SUCCESS)
    {
        omciPrintf("---------------------\n");
        omciPrintf("<Decoded result>\n");
        rutMib_printPathFlow("Upstream", &pathFlowUs);

        omciPrintf("\n");
        rutMib_printPathFlow("Downstream", &pathFlowDs);
    }
}

