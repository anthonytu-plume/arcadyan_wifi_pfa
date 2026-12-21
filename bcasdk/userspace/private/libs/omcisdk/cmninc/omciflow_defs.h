/***********************************************************************
 *
 *  Copyright (c) 2012 Broadcom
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
#ifndef __OMCIFLOW_DEFS_H__
#define __OMCIFLOW_DEFS_H__

/* ---- Include Files ----------------------------------------------------- */

#include "omcisdk_dts.h"


/* ---- Constants and Types ----------------------------------------------- */

typedef struct
{
    UINT16 tpid;
    UINT8  pbits;
    UINT8  dei;
    UINT16 vid;
} OmciFlowFilterVlanVal_t;

typedef struct
{
    UINT8 nbrOfTags;
    OmciFlowFilterVlanVal_t outer;
    OmciFlowFilterVlanVal_t inner;
} OmciFlowFilterVlan_t;

typedef enum OmciCmpOper
{
    e_CMP_EQ,                   /**< checks for equal. Only this enum is used. */
    e_CMP_NEQ,                  /**< checks for not equal       */
    e_CMP_IN_RANGE,             /**< checks for value in range  */
    e_CMP_MAX                   /**< Max # of operations        */
} OmciCmpOper_t;

/*
 * IPv4 filter types. Note the G.988 OMCI data model does not have the use
 * case that a packet needs to match more than one IPv4 filter. Also note
 * for legacy reasons the name includes "v4", however these types can be
 * also applicable to IPv6.
 */
typedef enum OmciIpv4FilterType
{
    e_IPV4_FILT_MCAST,
    e_IPV4_FILT_DSCP,
    e_IPV4_FILT_DSCP_1P,        /**< Filter on Pbits computed from DSCP2PBits table */
    e_IPV4_FILT_PROTO,
    e_IPV4_FILT_MAX
} OmciIpv4FilterType_t;

typedef enum OmciVlanActionType
{
    e_VLAN_ACTION_SET_TPID,               /**< Set TPID                  */
    e_VLAN_ACTION_SET_PBITS,              /**< Set PBITS                 */
    e_VLAN_ACTION_SET_DEI,                /**< Set DEI                   */
    e_VLAN_ACTION_SET_VID,                /**< Set VID                   */
    e_VLAN_ACTION_COPY_TPID_FROM_TAG,     /**< Copy TPID from a TAG      */
    e_VLAN_ACTION_COPY_PBITS_FROM_TAG,    /**< Copy PBits from a TAG     */
    e_VLAN_ACTION_COPY_VID_FROM_TAG,      /**< Copy VID from a TAG       */
    e_VLAN_ACTION_COPY_DEI_FROM_TAG,      /**< Copy DEI from a TAG       */
    e_VLAN_ACTION_XLATE_PBITS_FROM_DSCP,  /**< Translate PBits from DSCP */
    e_VLAN_ACTION_MAX                     /**< Max # of VLAN actions     */
} OmciVlanActionType_t;

/* Ethernet Modify Actions */
typedef enum OmciEthActionType
{
    e_ETH_ACTION_NONE,          /**< As is */
    e_ETH_ACTION_PUSH_TAG,      /**< Push/insert an outermost VLAN tag */
    e_ETH_ACTION_POP_TAG,       /**< Pop/remove an outermost VLAN tag  */
    e_ETH_ACTION_MODIFY_TAG,    /**< Modify existing VLAN tag  */
    e_ETH_ACTION_MAX
} OmciEthActionType_t;

/* VLAN tag number.
 *
 * Different levels of VLAN tags that will be supported.
 * Max of 4 VLAN tags could be present in a packet.
 * The VLANs are numbered in the order:
 * VLAN TAG0 : Outermost
 * VLAN TAG1 : 2nd Outermost
 * VLAN TAG2 : ...
 * VLAN TAG3 : Innermost
 */
typedef enum OmciVlanTagNum
{
    e_VLAN_TAG0,                /**< Outermost tag     */
    e_VLAN_TAG1,                /**< 2nd Outermost tag */
/*  e_VLAN_TAG2,                     2nd Innermost tag */
/*  e_VLAN_TAG3,                     Innermost tag     */
    e_VLAN_TAG_MAX
} OmciVlanTagNum_t;

typedef struct
{
    OmciCmpOper_t cmpOp;
    UINT16 val;
} OmciFlowFilterEthType_t;

typedef struct
{
    OmciCmpOper_t         cmpOp;
    OmciIpv4FilterType_t  type;
    UINT16 val;
} OmciFlowFilterIPv4Type_t;

typedef struct
{
    OmciFlowFilterEthType_t ethType;
    OmciFlowFilterVlan_t vlan;
    OmciFlowFilterIPv4Type_t ipv4;
} OmciFlowFilter_t;

typedef struct
{
    UINT8 fromTag;
    UINT8 toTag;
    UINT16 val;
    OmciVlanActionType_t type;
} OmciVlanAction_t;

typedef struct
{
    /* Ethernet actions */
    UINT8 ethActionIx;
    OmciEthActionType_t ethAction[e_ETH_ACTION_MAX];
    /* vlan actions */
    UINT8 vlanActionIx;
    /* Transitional flag to help ethAction setting. */
    UINT8 newVlanActions;
    OmciVlanAction_t vlanAction[e_VLAN_ACTION_MAX];
} OmciFlowAction_t;

/*
 * A path flow is a derived L2 forwarding RULE for one GEM port and one
 * direction (upstream or downstream) -- the result of parsing that GEM
 * port's chain of OMCI configuration MEs (802.1p Mapper, VLAN Tagging
 * Filter, simple/Extended VLAN Tagging Operation). It is built purely from
 * provisioned OMCI configuration and never contains a real frame's data.
 * See rutMib_extractPathFlows(), which produces the upstream/downstream
 * pair for a GEM port.
 *
 * - Filter: match criteria -- which frames this rule applies to (tag
 *   count, per-tag VID/pbits, etherType, IPv4/DSCP). For an upstream path
 *   flow, filter.vlan describes the UNI-side tag pattern (what the
 *   subscriber's frame looks like before any OMCI transform); for a
 *   downstream path flow, filter.vlan describes the ANI-side tag pattern
 *   (what the frame looks like arriving from the OLT/PON, before the
 *   reverse transform that produces what the UNI subscriber receives).
 *   In both cases this happens to be the side the caller does NOT already
 *   know, which is what lets setEthFlowData() (rut_mib_ethflow.c) build
 *   the opposite-side ethFlow directly from these filter values.
 * - Action: the transform to apply to a matching frame -- an ordered list
 *   of VLAN actions (set/copy TPID/PBITS/DEI/VID between tag positions)
 *   plus Ethernet actions (push/pop/modify a tag).
 *
 * Contrast with OmciEthFlow (omci_dm_defs.h), which describes a frame's
 * classification signature at one specific point (UNI or ANI),
 * not a rule. rutMib_isPathFlowMatched() checks an ethFlow against a path
 * flow's filter; rutMib_updateAniEthFlow()/rutMib_updateUniEthFlow()
 * use a matched path flow's filter to derive the corresponding ethFlow on
 * the other side.
 */
typedef struct
{
    OmciFlowFilter_t filter;
    OmciFlowAction_t action;
    UBOOL8 flowDenied;
    UBOOL8 vlanExist;
} OmciPathFlow_t;


/* ---- Macro API definitions --------------------------------------------- */

#define OMCI_QUOTE_ME(_x) #_x

#define OMCI_ETH_ACTION_NAME \
  { OMCI_QUOTE_ME(NONE), \
    OMCI_QUOTE_ME(PUSH_TAG), \
    OMCI_QUOTE_ME(POP_TAG), \
    OMCI_QUOTE_ME(MODIFY_TAG), \
    OMCI_QUOTE_ME(MAX) }

#define OMCI_VLAN_ACTION_NAME \
  { OMCI_QUOTE_ME(SET_TPID), \
    OMCI_QUOTE_ME(SET_PBITS), \
    OMCI_QUOTE_ME(SET_DEI), \
    OMCI_QUOTE_ME(SET_VID), \
    OMCI_QUOTE_ME(COPY_TPID), \
    OMCI_QUOTE_ME(COPY_PBITS), \
    OMCI_QUOTE_ME(COPY_VID), \
    OMCI_QUOTE_ME(COPY_DEI), \
    OMCI_QUOTE_ME(DSCP2PBITS), \
    OMCI_QUOTE_ME(MAX) }

#define OMCI_IS_DONT_CARE(_x) ( ((_x) == (typeof(_x))(OMCI_DONT_CARE)) )

#define OMCI_TCI_FILTER_IS_DONT_CARE(_pTciFilter)          \
  ( OMCI_IS_DONT_CARE((_pTciFilter)->pbits) &&             \
    OMCI_IS_DONT_CARE((_pTciFilter)->cfi) &&               \
    OMCI_IS_DONT_CARE((_pTciFilter)->vlanId) )

#ifdef DEFAULT_VLANFILTER_ENABLED
#define isTciFilterInvalid(_tfP) \
  (((_tfP) != NULL) && ((_tfP)->numberOfEntries <= 1) && \
   ((vidForwardTagged((_tfP)->forwardOperation) == TRUE) || \
    (pbitForwardTagged((_tfP)->forwardOperation) == TRUE) || \
    (tciForwardTagged((_tfP)->forwardOperation) == TRUE)))
#else
#define isTciFilterInvalid(_tfP) \
  (((_tfP) != NULL) && ((_tfP)->numberOfEntries == 0) && \
   ((vidForwardTagged((_tfP)->forwardOperation) == TRUE) || \
    (pbitForwardTagged((_tfP)->forwardOperation) == TRUE) || \
    (tciForwardTagged((_tfP)->forwardOperation) == TRUE)))
#endif /* DEFAULT_VLANFILTER_ENABLED */

#define initPathFlowData(pathFlow) \
{ \
    memset(&pathFlow, 0, sizeof(OmciPathFlow_t)); \
    pathFlow.filter.ethType.val = (UINT16)OMCI_DONT_CARE; \
    pathFlow.filter.ipv4.val = (UINT16)OMCI_DONT_CARE; \
    pathFlow.filter.vlan.nbrOfTags = (UINT8)OMCI_DONT_CARE; \
    pathFlow.filter.vlan.outer.tpid = (UINT16)OMCI_DONT_CARE; \
    pathFlow.filter.vlan.outer.vid = (UINT16)OMCI_DONT_CARE; \
    pathFlow.filter.vlan.outer.pbits = (UINT8)OMCI_DONT_CARE; \
    pathFlow.filter.vlan.outer.dei = (UINT8)OMCI_DONT_CARE; \
    pathFlow.filter.vlan.inner.tpid = (UINT16)OMCI_DONT_CARE; \
    pathFlow.filter.vlan.inner.vid = (UINT16)OMCI_DONT_CARE; \
    pathFlow.filter.vlan.inner.pbits = (UINT8)OMCI_DONT_CARE; \
    pathFlow.filter.vlan.inner.dei = (UINT8)OMCI_DONT_CARE; \
    pathFlow.flowDenied = FALSE; \
    pathFlow.vlanExist = FALSE; \
    pathFlow.action.newVlanActions = 0; \
}

#define isPathFlowFilterOnTagged(_p) \
  (!OMCI_IS_DONT_CARE((_p)->filter.vlan.nbrOfTags) && \
  ((_p)->filter.vlan.nbrOfTags >= 1))

#define isPathFlowMatchAll(_p) \
   (((_p)->filter.ethType.val == (UINT16)OMCI_DONT_CARE) && \
    ((_p)->filter.ipv4.val == (UINT16)OMCI_DONT_CARE) && \
    ((_p)->filter.vlan.nbrOfTags == (UINT8)OMCI_DONT_CARE) && \
    ((_p)->filter.vlan.outer.tpid == (UINT16)OMCI_DONT_CARE) && \
    ((_p)->filter.vlan.outer.vid == (UINT16)OMCI_DONT_CARE) && \
    ((_p)->filter.vlan.outer.pbits == (UINT8)OMCI_DONT_CARE) && \
    ((_p)->filter.vlan.outer.dei == (UINT8)OMCI_DONT_CARE) && \
    ((_p)->filter.vlan.inner.tpid == (UINT16)OMCI_DONT_CARE) && \
    ((_p)->filter.vlan.inner.vid == (UINT16)OMCI_DONT_CARE) && \
    ((_p)->filter.vlan.inner.pbits == (UINT8)OMCI_DONT_CARE) && \
    ((_p)->filter.vlan.inner.dei == (UINT8)OMCI_DONT_CARE))

#define OMCI_ADD_ETH_ACTION(_flow, _type)                          \
do {                                                               \
   if ((_flow)->action.ethActionIx >= e_ETH_ACTION_MAX)            \
   {                                                               \
       omciLog_error("ETH action overflow");                       \
   }                                                               \
   else                                                            \
   {                                                               \
       (_flow)->action.ethAction[(_flow)->action.ethActionIx] = (_type); \
       (_flow)->action.ethActionIx++;                              \
   }                                                               \
} while(0)

#define OMCI_ADD_VLAN_ACTION(_flow, _type, _val, _toTag, _fromTag) \
do {                                                               \
  if ((_flow)->action.vlanActionIx >= e_VLAN_ACTION_MAX)           \
  {                                                                \
      omciLog_error("VLAN action %u overflow", (_flow)->action.vlanActionIx);  \
  }                                                                \
  else                                                             \
  {                                                                \
      (_flow)->action.vlanAction[(_flow)->action.vlanActionIx].type = (_type); \
      (_flow)->action.vlanAction[(_flow)->action.vlanActionIx].val = (UINT16)(_val); \
      (_flow)->action.vlanAction[(_flow)->action.vlanActionIx].toTag = (_toTag); \
      (_flow)->action.vlanAction[(_flow)->action.vlanActionIx].fromTag = (_fromTag); \
      (_flow)->action.vlanActionIx++;                              \
      (_flow)->action.newVlanActions++;                            \
  }                                                                \
} while(0)

/*
 * OmciPathFlow_t may include more than one ethActions, such as push/push,
 * push/modify, etc. In some cases, it is useful to split a pathflow with
 * multiple ethActions into multiple pathflows, each has one ethAction.
 * Note in the following definition, only the action part in a pathflow
 * is copied, not the filter part.
 */
#define splitPathFlowActions(_curFlowP, _newFlowP, _toFlag) \
{ \
    UINT16 j; \
    OmciVlanAction_t *vlanActionP = NULL; \
 \
    initPathFlowData((*(_newFlowP))); \
    OMCI_ADD_ETH_ACTION((_newFlowP), (_curFlowP)->action.ethAction[(_toFlag)]); \
 \
    for (j = 0; j < (_curFlowP)->action.vlanActionIx; j++) \
    { \
        vlanActionP = &((_curFlowP)->action.vlanAction[j]); \
        if (vlanActionP->toTag == (_toFlag)) \
        { \
            OMCI_ADD_VLAN_ACTION((_newFlowP), \
              vlanActionP->type, vlanActionP->val,  \
              vlanActionP->toTag, vlanActionP->fromTag); \
        } \
    } \
}

/* Get/Set flow ethtype. */
#define getFlowEthTypeVal(_flow)        ((_flow).filter.ethType.val)
#define setFlowEthTypeVal(_flow, _val)  ((_flow).filter.ethType.val = (_val))


/* ---- Function Prototypes ----------------------------------------------- */


#endif /* __OMCIFLOW_DEFS_H__ */
