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
*      OMCI rule helper functions.
*
*****************************************************************************/

/* ---- Include Files ----------------------------------------------------- */

#include "owsvc_api.h"
#include "omcipal_flowutil.h"


/* ---- Private Constants and Types --------------------------------------- */


/* ---- Macro API definitions --------------------------------------------- */

#define addVlanAction(_pf, _tpid, _vlanId, _dei, _pbits, _to, _from) \
{ \
  OMCI_ADD_VLAN_ACTION(_pf, e_VLAN_ACTION_SET_TPID, _tpid, _to, _from); \
  OMCI_ADD_VLAN_ACTION(_pf, e_VLAN_ACTION_SET_VID, _vlanId, _to, _from); \
  OMCI_ADD_VLAN_ACTION(_pf, e_VLAN_ACTION_SET_DEI, _dei, _to, _from); \
  OMCI_ADD_VLAN_ACTION(_pf, e_VLAN_ACTION_SET_PBITS, _pbits, _to, _from); \
}


/* ---- Private Function Prototypes --------------------------------------- */


/* ---- Private Variables ------------------------------------------------- */


/* ---- Functions --------------------------------------------------------- */

/*****************************************************************************
*  FUNCTION:  flowUtl_getExtVlanTagAction
*  PURPOSE:   Derive the tagging action from given OMCI EXT VLAN ME data.
*  PARAMETERS:
*      pExtVlanTag - pointer to OMCI EXT VLAN ME data.
*  RETURNS:
*      OmciTagAction.
*  NOTES:
*      None.
*****************************************************************************/
OmciTagAction flowUtl_getExtVlanTagAction(OmciExtVlanTagOper_t *pExtVlanTag)
{
    OmciTagAction tagAction = OMCI_TAG_DO_NOTHING;

    switch (pExtVlanTag->filterType)
    {
    case OMCI_FILTER_TYPE_DOUBLE_TAG:
        switch (pExtVlanTag->removeType)
        {
        case OMCI_TREATMENT_REMOVE_BOTH:
            if (pExtVlanTag->outer.treatment.prio != OMCI_TREATMENT_PRIO_DONT_ADD &&
                pExtVlanTag->inner.treatment.prio != OMCI_TREATMENT_PRIO_DONT_ADD)
            {
                // double-tagged rule: 2 -2 + 2 = 2 => replace 2 current tags
                tagAction = OMCI_DOUBLE_TAG_REPLACE;
            }
            else if (pExtVlanTag->inner.treatment.prio != OMCI_TREATMENT_PRIO_DONT_ADD)
            {
                // double-tagged rule: 2 -2 + 1 = 1 => remove outer tag
                tagAction = OMCI_SINGLE_TAG_REMOVE;
            }
            else
            {
                // double-tagged rule: 2 -2 + 0 = 0 => remove outer and inner tags
                tagAction = OMCI_DOUBLE_TAG_REMOVE;
            }
            break;
        case OMCI_TREATMENT_REMOVE_OUTER:
            if (pExtVlanTag->outer.treatment.prio != OMCI_TREATMENT_PRIO_DONT_ADD &&
                pExtVlanTag->inner.treatment.prio != OMCI_TREATMENT_PRIO_DONT_ADD)
            {
                // double-tagged rule: 2 -1 + 2 = 3 => invalid, but replace outer tag
                tagAction = OMCI_DOUBLE_TAG_REPLACE;
            }
            else if (pExtVlanTag->inner.treatment.prio != OMCI_TREATMENT_PRIO_DONT_ADD)
            {
                // double-tagged rule: 2 -1 + 1 = 2 => replace outer tag
                tagAction = OMCI_DOUBLE_TAG_REPLACE;
            }
            else
            {
                // double-tagged rule: 2 -1 + 0 = 1 => remove outer tag
                tagAction = OMCI_SINGLE_TAG_REMOVE;
            }
            break;
        default:
            if (pExtVlanTag->outer.treatment.prio != OMCI_TREATMENT_PRIO_DONT_ADD &&
                pExtVlanTag->inner.treatment.prio != OMCI_TREATMENT_PRIO_DONT_ADD)
            {
                // double-tagged rule: 2 + 0 + 2 = 4 => invalid, do nothing
                tagAction = OMCI_TAG_DO_NOTHING;
            }
            else if (pExtVlanTag->inner.treatment.prio != OMCI_TREATMENT_PRIO_DONT_ADD)
            {
                // double-tagged rule: 2 + 0 + 1 = 3 => add outer tag
                tagAction = OMCI_SINGLE_TAG_ADD;
            }
            else
            {
                // double-tagged rule: 2 + 0 + 0 = 2 => keep current tags, do nothing
                tagAction = OMCI_TAG_DO_NOTHING;
            }
            break;
        }
        break;
    case OMCI_FILTER_TYPE_SINGLE_TAG:
        switch (pExtVlanTag->removeType)
        {
        case OMCI_TREATMENT_REMOVE_BOTH:
            if (pExtVlanTag->outer.treatment.prio != OMCI_TREATMENT_PRIO_DONT_ADD &&
              pExtVlanTag->inner.treatment.prio != OMCI_TREATMENT_PRIO_DONT_ADD)
            {
                // single-tagged rule: 1 -2 + 2 = 1 => replace outer tag
                tagAction = OMCI_SINGLE_TAG_REPLACE;
            }
            else if (pExtVlanTag->inner.treatment.prio != OMCI_TREATMENT_PRIO_DONT_ADD)
            {
                // single-tagged rule: 1 -2 + 1 = 0 => remove outer tag
                tagAction = OMCI_SINGLE_TAG_REMOVE;
            }
            else
            {
                // single-tagged rule: 1 -2 + 0 = -1 => invalid (but remove outer tag)
                tagAction = OMCI_SINGLE_TAG_REMOVE;
            }
            break;
        case OMCI_TREATMENT_REMOVE_OUTER:
            if (pExtVlanTag->outer.treatment.prio != OMCI_TREATMENT_PRIO_DONT_ADD &&
                pExtVlanTag->inner.treatment.prio != OMCI_TREATMENT_PRIO_DONT_ADD)
            {
                // single-tagged rule: 1 -1 + 2 = 2 => add outer tag
                tagAction = OMCI_SINGLE_TAG_ADD;
            }
            else if (pExtVlanTag->inner.treatment.prio != OMCI_TREATMENT_PRIO_DONT_ADD)
            {
                // single-tagged rule: 1 -1 + 1 = 1 => replace current tag
                tagAction = OMCI_SINGLE_TAG_REPLACE;
            }
            else
            {
                // single-tagged rule: 1 -1 + 0 = 0 => remove outer tag
                tagAction = OMCI_SINGLE_TAG_REMOVE;
            }
            break;
        default:
            if (pExtVlanTag->outer.treatment.prio != OMCI_TREATMENT_PRIO_DONT_ADD &&
                pExtVlanTag->inner.treatment.prio != OMCI_TREATMENT_PRIO_DONT_ADD)
            {
                // single-tagged rule: 1 + 0 + 2 = 3 => invalid (but add outer tag)
                tagAction = OMCI_SINGLE_TAG_ADD;
            }
            else if (pExtVlanTag->inner.treatment.prio != OMCI_TREATMENT_PRIO_DONT_ADD)
            {
                // single-tagged rule: 1 + 0 + 1 = 2 => add outer tag
                tagAction = OMCI_SINGLE_TAG_ADD;
            }
            else
            {
                // single-tagged rule: 1 + 0 + 0 = 1 => keep current tag, do nothing
                tagAction = OMCI_TAG_DO_NOTHING;
            }
            break;
        }
        break;
    default:
        switch (pExtVlanTag->removeType)
        {
        case OMCI_TREATMENT_REMOVE_BOTH:
            if (pExtVlanTag->outer.treatment.prio != OMCI_TREATMENT_PRIO_DONT_ADD &&
                pExtVlanTag->inner.treatment.prio != OMCI_TREATMENT_PRIO_DONT_ADD)
            {
                // un-tagged rule: -2 + 2 = 0 => do nothing
                tagAction = OMCI_TAG_DO_NOTHING;
            }
            else if (pExtVlanTag->inner.treatment.prio != OMCI_TREATMENT_PRIO_DONT_ADD)
            {
                // un-tagged rule: -2 + 1 = -1 => invalid => do nothing
                tagAction = OMCI_TAG_DO_NOTHING;
            }
            else
            {
                // un-tagged rule: -2 + 0 = -2 => invalid => do nothing
                tagAction = OMCI_TAG_DO_NOTHING;
            }
            break;
        case OMCI_TREATMENT_REMOVE_OUTER:
            if (pExtVlanTag->outer.treatment.prio != OMCI_TREATMENT_PRIO_DONT_ADD &&
                pExtVlanTag->inner.treatment.prio != OMCI_TREATMENT_PRIO_DONT_ADD)
            {
                // un-tagged rule: -1 + 2 = 1 => add outer tag
                tagAction = OMCI_SINGLE_TAG_ADD;
            }
            else if (pExtVlanTag->inner.treatment.prio != OMCI_TREATMENT_PRIO_DONT_ADD)
            {
                // un-tagged rule: -1 + 1 = 0 => do nothing
                tagAction = OMCI_TAG_DO_NOTHING;
            }
            else
            {
                // un-tagged rule: -1 + 0 = -1 => invalid => do nothing
                omciLog_error("Invalid action: remove tag on 0-tagged frames, "
                  "outer.treatment.prio=%d, inner.treatment.prio=%d",
                  pExtVlanTag->outer.treatment.prio,
                  pExtVlanTag->inner.treatment.prio);
                tagAction = OMCI_TAG_DO_NOTHING;
            }
            break;
        default:
            if (pExtVlanTag->outer.treatment.prio != OMCI_TREATMENT_PRIO_DONT_ADD &&
              pExtVlanTag->inner.treatment.prio != OMCI_TREATMENT_PRIO_DONT_ADD)
            {
                // un-tagged rule: 0 + 2 = 2 => add outer and inner tags
                tagAction = OMCI_DOUBLE_TAG_ADD;
            }
            else if (pExtVlanTag->inner.treatment.prio != OMCI_TREATMENT_PRIO_DONT_ADD)
            {
                // un-tagged rule: 0 + 1 = 1 => add outer tag
                tagAction = OMCI_SINGLE_TAG_ADD;
            }
            else
            {
                // un-tagged rule: 0 + 0 = 0 => do nothing
                tagAction = OMCI_TAG_DO_NOTHING;
            }
            break;
        }
        break;
    }

    return tagAction;
}

/*****************************************************************************
*  FUNCTION:  flowUtl_getDsVlanTagNumFromUsFilterType
*  PURPOSE:   Get number of DS VLAN tags based on the US filters.
*  PARAMETERS:
*      pExtVlanTag - pointer to OMCI EXT VLAN ME data.
*  RETURNS:
*      Number of DS VLAN tags.
*  NOTES:
*      None.
*****************************************************************************/
UINT32 flowUtl_getDsVlanTagNumFromUsFilterType(OmciExtVlanTagOper_t *pExtVlanTag)
{
    OmciFilterType txFilterType = OMCI_FILTER_TYPE_UNTAG;

    if (pExtVlanTag->filterType == OMCI_FILTER_TYPE_DOUBLE_TAG)
    {
        if (pExtVlanTag->removeType == OMCI_TREATMENT_REMOVE_BOTH)
        {
            if (pExtVlanTag->outer.treatment.prio != OMCI_TREATMENT_PRIO_DONT_ADD &&
                pExtVlanTag->inner.treatment.prio != OMCI_TREATMENT_PRIO_DONT_ADD)
            {
                /* 2-tagged US rule: 2 - 2 + 2 = 2 => replace 2 current tags. */
                txFilterType = OMCI_FILTER_TYPE_DOUBLE_TAG;
            }
            else if (pExtVlanTag->inner.treatment.prio != OMCI_TREATMENT_PRIO_DONT_ADD)
            {
                /* 2-tagged US rule: 2 - 2 + 1 = 1 => remove outer tag. */
                txFilterType = OMCI_FILTER_TYPE_SINGLE_TAG;
            }
            else
            {
                /* 2-tagged US rule: 2 - 2 + 0 = 0 => remove outer and inner tags. */
                txFilterType = OMCI_FILTER_TYPE_UNTAG;
            }
        }
        else if (pExtVlanTag->removeType == OMCI_TREATMENT_REMOVE_OUTER)
        {
            if (pExtVlanTag->outer.treatment.prio != OMCI_TREATMENT_PRIO_DONT_ADD &&
                pExtVlanTag->inner.treatment.prio != OMCI_TREATMENT_PRIO_DONT_ADD)
            {
                /* 2-tagged US rule: 2 - 1 + 2 = 3 => replace outer tag. */
                txFilterType = OMCI_FILTER_TYPE_TRIPLE_TAG;
            }
            else if (pExtVlanTag->inner.treatment.prio != OMCI_TREATMENT_PRIO_DONT_ADD)
            {
                /* 2-tagged US rule: 2 - 1 + 1 = 2 => replace outer tag. */
                txFilterType = OMCI_FILTER_TYPE_DOUBLE_TAG;
            }
            else
            {
                /* 2-tagged US rule: 2 - 1 + 0 = 1 => remove outer tag. */
                txFilterType = OMCI_FILTER_TYPE_SINGLE_TAG;
            }
        }
        else
        {
            if (pExtVlanTag->outer.treatment.prio != OMCI_TREATMENT_PRIO_DONT_ADD &&
                pExtVlanTag->inner.treatment.prio != OMCI_TREATMENT_PRIO_DONT_ADD)
            {
                /* 2-tagged US rule: 2 + 0 + 2 = 4 => invalid. */
                txFilterType = OMCI_FILTER_TYPE_TRIPLE_TAG;
                omciLog_error("Invalid action: filter on 4-tagged frames, "
                  "outer.treatment.prio=%d, inner.treatment.prio=%d",
                  pExtVlanTag->outer.treatment.prio,
                  pExtVlanTag->inner.treatment.prio);
            }
            else if (pExtVlanTag->inner.treatment.prio != OMCI_TREATMENT_PRIO_DONT_ADD)
            {
                /* 2-tagged US rule: 2 + 0 + 1 = 3 => add outer tag. */
                txFilterType = OMCI_FILTER_TYPE_TRIPLE_TAG;
            }
            else
            {
                /* 2-tagged US rule: 2 + 0 + 0 = 2 => do nothing. */
                txFilterType = OMCI_FILTER_TYPE_DOUBLE_TAG;
            }
        }
    }
    else if (pExtVlanTag->filterType == OMCI_FILTER_TYPE_SINGLE_TAG)
    {
        if (pExtVlanTag->removeType == OMCI_TREATMENT_REMOVE_BOTH)
        {
            if (pExtVlanTag->outer.treatment.prio != OMCI_TREATMENT_PRIO_DONT_ADD &&
                pExtVlanTag->inner.treatment.prio != OMCI_TREATMENT_PRIO_DONT_ADD)
            {
                /* 1-tagged US rule: 1 - 2 + 2 = 1 => replace current tag. */
                txFilterType = OMCI_FILTER_TYPE_SINGLE_TAG;
            }
            else if (pExtVlanTag->inner.treatment.prio != OMCI_TREATMENT_PRIO_DONT_ADD)
            {
                /* 1-tagged US rule: 1 - 2 + 1 = 0 => remove outer tag. */
                txFilterType = OMCI_FILTER_TYPE_UNTAG;
            }
            else
            {
                /* 1-tagged US rule: 1 - 2 + 0 = -1 => invalid, but remove outer tag. */
                txFilterType = OMCI_FILTER_TYPE_UNTAG;
            }
        }
        else if (pExtVlanTag->removeType == OMCI_TREATMENT_REMOVE_OUTER)
        {
            if (pExtVlanTag->outer.treatment.prio != OMCI_TREATMENT_PRIO_DONT_ADD &&
                pExtVlanTag->inner.treatment.prio != OMCI_TREATMENT_PRIO_DONT_ADD)
            {
                /* 1-tagged US rule: 1 - 1 + 2 = 2 => add outer tag. */
                txFilterType = OMCI_FILTER_TYPE_DOUBLE_TAG;
            }
            else if (pExtVlanTag->inner.treatment.prio != OMCI_TREATMENT_PRIO_DONT_ADD)
            {
                /* 1-tagged US rule: 1 - 1 + 1 = 1 => replace outer tag. */
                txFilterType = OMCI_FILTER_TYPE_SINGLE_TAG;
            }
            else
            {
                /* 1-tagged US rule: 1 - 1 + 0 = 0 => remove outer tag. */
                txFilterType = OMCI_FILTER_TYPE_UNTAG;
            }
        }
        else
        {
            if (pExtVlanTag->outer.treatment.prio != OMCI_TREATMENT_PRIO_DONT_ADD &&
                pExtVlanTag->inner.treatment.prio != OMCI_TREATMENT_PRIO_DONT_ADD)
            {
                /* 1-tagged US rule: 1 - 0 + 2 = 3 => invalid, but add outer tag. */
                txFilterType = OMCI_FILTER_TYPE_DOUBLE_TAG;
            }
            else if (pExtVlanTag->inner.treatment.prio != OMCI_TREATMENT_PRIO_DONT_ADD)
            {
                /* 1-tagged US rule: 1 - 0 + 1 = 2 => add outer tag. */
                txFilterType = OMCI_FILTER_TYPE_DOUBLE_TAG;
            }
            else
            {
                /* 1-tagged US rule: 1 - 0 + 0 = 1 => replace outer tag. */
                txFilterType = OMCI_FILTER_TYPE_SINGLE_TAG;
            }
        }
    }
    else
    {
        if (pExtVlanTag->removeType == OMCI_TREATMENT_REMOVE_BOTH)
        {
            /* 0-tagged US rule: 0 - 2 + 2 = 0 => do nothing. */
            txFilterType = OMCI_FILTER_TYPE_UNTAG;
        }
        else if (pExtVlanTag->removeType == OMCI_TREATMENT_REMOVE_OUTER)
        {
            if (pExtVlanTag->outer.treatment.prio != OMCI_TREATMENT_PRIO_DONT_ADD &&
                pExtVlanTag->inner.treatment.prio != OMCI_TREATMENT_PRIO_DONT_ADD)
            {
                /* 0-tagged US rule: 0 - 1 + 2 = 1 => add outer tag. */
                txFilterType = OMCI_FILTER_TYPE_SINGLE_TAG;
            }
            else if (pExtVlanTag->inner.treatment.prio != OMCI_TREATMENT_PRIO_DONT_ADD)
            {
                /* 0-tagged US rule: 0 - 1 + 1 = 0 => do nothing. */
                txFilterType = OMCI_FILTER_TYPE_UNTAG;
            }
            else
            {
                /* 0-tagged US rule: 0 - 1 + 0 = -1 => invalid, do nothing. */
                omciLog_error("Invalid action: remove tag on 0-tagged frames, "
                  "outer.treatment.prio=%d, inner.treatment.prio=%d",
                  pExtVlanTag->outer.treatment.prio,
                  pExtVlanTag->inner.treatment.prio);
                txFilterType = OMCI_FILTER_TYPE_UNTAG;
            }
        }
        else
        {
            if (pExtVlanTag->outer.treatment.prio != OMCI_TREATMENT_PRIO_DONT_ADD &&
                pExtVlanTag->inner.treatment.prio != OMCI_TREATMENT_PRIO_DONT_ADD)
            {
                /* 0-tagged US rule: 0 - 0 + 2 = 2 => add outer and inner tags. */
                txFilterType = OMCI_FILTER_TYPE_DOUBLE_TAG;
            }
            else if (pExtVlanTag->inner.treatment.prio != OMCI_TREATMENT_PRIO_DONT_ADD)
            {
                /* 0-tagged US rule: 0 - 0 + 1 = 1 => add outer tag. */
                txFilterType = OMCI_FILTER_TYPE_SINGLE_TAG;
            }
            else
            {
                /* 0-tagged US rule: 0 - 0 + 0 = 0 => do nothing. */
                txFilterType = OMCI_FILTER_TYPE_UNTAG;
            }
        }
    }

    return txFilterType;
}

/*****************************************************************************
*  FUNCTION:  flowUtl_extractUsIgmpPathFlow
*  PURPOSE:   Extract service flow from Multicast operations profile ME.
*  PARAMETERS:
*      tagNum - Number of VLAN tags.
*      tagType - "upstream IGMP tag control" opcode.
*      mcastTci - "upstream IGMP TCI" VLAN tag value.
*      pathFlowP - pointer to the upstream path flow (result).
*  RETURNS:
*      BcmRet.
*  NOTES:
*      The "Upstream IGMP tag control" attribute only defines
*      VID/pbit/dei value (2 bytes), but omits TPID. A TPID is required for
*      TAG_ADD operation, this function explicitly uses C_TAG_TPID.
*****************************************************************************/
BcmRet flowUtl_extractUsIgmpPathFlow(UINT8 tagNum, UINT8 tagType,
  UINT16 mcastTci, OmciPathFlow_t *pathFlowP)
{
    UINT8 pbits = ((mcastTci & 0xE000) >> 13);
    UINT8 dei = ((mcastTci & 0x1000) >> 12);
    UINT16 vlanId = (mcastTci & 0x0FFF);
    BcmRet ret = BCMRET_SUCCESS;

    pathFlowP->filter.vlan.nbrOfTags = tagNum;
    pathFlowP->filter.ipv4.cmpOp = e_CMP_EQ;
    pathFlowP->filter.ipv4.type = e_IPV4_FILT_PROTO;
    pathFlowP->filter.ipv4.val = IPPROTO_IGMP;
    pathFlowP->flowDenied = FALSE;

    switch (tagType)
    {
        case OMCI_MCAST_US_TAG_ADD:
            OMCI_ADD_ETH_ACTION(pathFlowP, e_ETH_ACTION_PUSH_TAG);
            addVlanAction(pathFlowP, C_TAG_TPID, vlanId, dei, pbits, 0, 0);
            break;
        case OMCI_MCAST_US_TAG_REPLACE_TCI:
            if (tagNum == 0)
            {
                /* Add a tag for untagged IGMP traffic. */
                OMCI_ADD_ETH_ACTION(pathFlowP, e_ETH_ACTION_PUSH_TAG);
                addVlanAction(pathFlowP, C_TAG_TPID, vlanId, dei, pbits,
                  0, 0);
            }
            else
            {
                /* Modify TCI for tagged IGMP traffic. */
                OMCI_ADD_ETH_ACTION(pathFlowP, e_ETH_ACTION_MODIFY_TAG);
                OMCI_ADD_VLAN_ACTION(pathFlowP, e_VLAN_ACTION_SET_VID,
                  vlanId, 0, 0);
                OMCI_ADD_VLAN_ACTION(pathFlowP, e_VLAN_ACTION_SET_DEI,
                  dei, 0, 0);
                OMCI_ADD_VLAN_ACTION(pathFlowP, e_VLAN_ACTION_SET_PBITS,
                  pbits, 0, 0);
            }
            break;
        case OMCI_MCAST_US_TAG_REPLACE_VLAN:
            if (tagNum == 0)
            {
                /* Add a tag for untagged IGMP traffic. */
                OMCI_ADD_ETH_ACTION(pathFlowP, e_ETH_ACTION_PUSH_TAG);
                addVlanAction(pathFlowP, C_TAG_TPID, vlanId, dei, pbits,
                  0, 0);
            }
            else
            {
                /* Modify VID for tagged IGMP traffic. */
                OMCI_ADD_ETH_ACTION(pathFlowP, e_ETH_ACTION_MODIFY_TAG);
                OMCI_ADD_VLAN_ACTION(pathFlowP, e_VLAN_ACTION_SET_VID,
                  vlanId, 0, 0);
            }
            break;
        default:
            omciLog_error("Invalid tagType %u", tagType);
            ret = BCMRET_INVALID_ARGUMENTS;
            break;
    }

    return ret;
}

/*****************************************************************************
*  FUNCTION:  flowUtl_extractDsIgmpMcastPathFlow
*  PURPOSE:   Extract service flow from Multicast operations profile ME.
*  PARAMETERS:
*      tagNum - Number of VLAN tags.
*      tagType - "downstream IGMP and multicast TCI" opcode.
*      mcastTci - "downstream IGMP and multicast TCI" VLAN tag value.
*      pathFlowP - pointer to the upstream path flow (result).
*  RETURNS:
*      BcmRet.
*  NOTES:
*      The "Downstream IGMP and multicast TCI" attribute only defines
*      VID/pbit/dei value (2 bytes), but omits TPID. A TPID is required for
*      TAG_ADD operation, this function explicitly uses C_TAG_TPID.
*****************************************************************************/
BcmRet flowUtl_extractDsIgmpMcastPathFlow(UINT8 tagNum, UINT8 tagType,
  UBOOL8 isIgmp, UINT16 mcastAniVid, UINT16 mcastTci,
  OmciPathFlow_t *pathFlowP)
{
    UINT8 pbits = ((mcastTci & 0xE000) >> 13);
    UINT8 dei = ((mcastTci & 0x1000) >> 12);
    UINT16 vlanId = (mcastTci & 0x0FFF);
    BcmRet ret = BCMRET_SUCCESS;

    pathFlowP->filter.vlan.nbrOfTags = tagNum;
    pathFlowP->flowDenied = FALSE;

    if (isIgmp == TRUE)
    {
        pathFlowP->filter.ipv4.cmpOp = e_CMP_EQ;
        pathFlowP->filter.ipv4.type = e_IPV4_FILT_PROTO;
        pathFlowP->filter.ipv4.val = IPPROTO_IGMP;
    }
    else
    {
        pathFlowP->filter.ipv4.cmpOp = e_CMP_EQ;
        pathFlowP->filter.ipv4.type = e_IPV4_FILT_MCAST;
        pathFlowP->filter.ipv4.val = TRUE;
    }

    if (!OMCI_IS_DONT_CARE(mcastAniVid))
    {
        pathFlowP->filter.vlan.inner.vid = mcastAniVid;
    }

    switch (tagType)
    {
        case OMCI_MCAST_DS_TAG_STRIP:
            OMCI_ADD_ETH_ACTION(pathFlowP, e_ETH_ACTION_POP_TAG);
            break;
        case OMCI_MCAST_DS_TAG_ADD:
            OMCI_ADD_ETH_ACTION(pathFlowP, e_ETH_ACTION_PUSH_TAG);
            addVlanAction(pathFlowP, C_TAG_TPID, vlanId, dei, pbits, 0, 0);
            break;
        case OMCI_MCAST_DS_TAG_REPLACE_TCI:
            /* Modify TCI for tagged traffic. */
            OMCI_ADD_ETH_ACTION(pathFlowP, e_ETH_ACTION_MODIFY_TAG);
            OMCI_ADD_VLAN_ACTION(pathFlowP, e_VLAN_ACTION_SET_VID,
              vlanId, 0, 0);
            OMCI_ADD_VLAN_ACTION(pathFlowP, e_VLAN_ACTION_SET_DEI,
              dei, 0, 0);
            OMCI_ADD_VLAN_ACTION(pathFlowP, e_VLAN_ACTION_SET_PBITS,
              pbits, 0, 0);
            break;
        case OMCI_MCAST_DS_TAG_REPLACE_VLAN:
            /* Modify VID for tagged traffic. */
            OMCI_ADD_ETH_ACTION(pathFlowP, e_ETH_ACTION_MODIFY_TAG);
            OMCI_ADD_VLAN_ACTION(pathFlowP, e_VLAN_ACTION_SET_VID,
              vlanId, 0, 0);
            break;
        case OMCI_MCAST_DS_TAG_NONE:
            break;
        default:
            pathFlowP->flowDenied = TRUE;
            omciLog_error("DS IGMP multicast TCI mode %d not supported",
              tagType);
            ret = BCMRET_INVALID_ARGUMENTS;
            break;
    }

    return ret;
}
