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

#ifndef _RUT_MIB_MCAST_H_
#define _RUT_MIB_MCAST_H_

/* ---- Include Files ----------------------------------------------------- */

#include "omcisdk_dts.h"
#include "omci_objectid.h"
#include "omci_object.h"
#include "omcimib_wrap.h"


/* ---- Constants and Types ----------------------------------------------- */

/* List of multicast VLANs defined in the DACL. */
typedef struct
{
    UBOOL8 findAllB;
    UINT32 vidListMax;
    UINT16 vidList[MCAST_VID_LIST_MAX];
} OmciDaclVidList;

typedef struct
{
    UINT16 index;
    UINT16 gemPortId;
    UINT16 vlanId;
    UINT32 srcIp;
    UINT32 dstIpStart;
    UINT32 dstIpEnd;
    UINT32 imputedBw;
} OmciMcastAclIpv4EntryInfo;

/* Use OmciIgmpMldData. */
typedef OmciIgmpMsgBody OmciIgmpMldData;

/* Multicast service package table. */
typedef struct
{
    UINT16 entryNum;
    UBOOL8 match;
    UINT16 vidUni;
    UINT32 maxGrp;
    UINT32 maxBw;
} OmciMcastSpEntryInfo;

/* OMCI MIB data associated with IGMP admission control. */
typedef struct
{
    /* UNI port. */
    UINT16 uniOid;
    UINT16 uniMeId;

    /* OMCI ME objects. */
    MulticastOperationsProfileObject *mopObjP;
    MulticastSubscriberConfigInfoObject *msciObjP;
    MulticastSubscriberMonitorObject *msmObjP;
    OmciMcastSbrInfo subsInfo;
    /* Sync flag between subsInfo and msmObjP. */
    UBOOL8 syncNeeded;

    /* Multicast service package table. */
    OmciMcastSpEntryInfo spInfo;

    /* Matched ACL entry info. */
    OmciMcastAclIpv4EntryInfo aclInfo;

    UBOOL8 sbrExist;
    /* Matched DACL entry. */
    UBOOL8 daclMatch;
    UINT32 joinedSec;
} OmciMcastAdmCtl;


/* ---- Macro API definitions --------------------------------------------- */

#define rutMib_clearMcastAdmCtlData(acP) \
{ \
    mibWrapper_checkAndFreeObj((acP)->mopObjP); \
    mibWrapper_checkAndFreeObj((acP)->msciObjP); \
    mibWrapper_checkAndFreeObj((acP)->msmObjP); \
}

/*
 * The VLAN ID field in the subscriber entry comes from the related
 * dynamic access control list table (_acP), not the IGMP frame.
 */
#define setMcastIpv4SbrEntry(_subs, _acP, _srcIpAddr, \
  _grpIpAddr, _clientIpAddr) \
{ \
  (_subs).tci = (_acP)->aclInfo.vlanId; \
  (_subs).srcIpAddr = (_srcIpAddr); \
  (_subs).grpIpAddr = (_grpIpAddr); \
  (_subs).clientIpAddr = (_clientIpAddr); \
  (_subs).joinedTime = (_acP)->joinedSec; \
  if ((_acP)->daclMatch) \
  { \
    (_subs).imputedBw = (_acP)->aclInfo.imputedBw; \
  } \
}


/* ---- Variable Externs -------------------------------------------------- */


/* ---- Function Prototypes ----------------------------------------------- */

UINT32 getAccessControlField(UINT8 *aclP, OmciMcastAccessControlField field);
UINT32 getMcastSvcPkgField(UINT8 *spP, OmciMcastServicePackageField field);

CmsRet rutMib_getMcastAdmCtlData(OmciIgmpMldData *idP, OmciMcastAdmCtl *acP);

CmsRet rutMib_getMopFromMsciMeId(UINT16 msciMeId, UINT16 uniVid,
  MulticastOperationsProfileObject **mopObjPP);

void rutMib_syncMcastAdmCtlState(OmciMcastAdmCtl *acP);

void rutMib_updateMsmActiveGroupList(UINT32 msmMeId, UINT16 uniOid, UINT32 uniMeId);
CmsRet rutMib_getIgmpRateLimitFromUniMeId(UINT16 uniOid, UINT32 uniMeId,
  UINT16 uniVid, UINT32 *rateP);
CmsRet rutMib_getUsMcastTciFromUniMeId(UINT16 uniOid, UINT32 uniMeId,
  UINT16 uniVid, UINT8 *typeP, UINT16 *tciP);
CmsRet rutMib_getDsMcastTciFromUniMeId(UINT16 uniOid, UINT32 uniMeId,
  UINT16 uniVid, UINT8 *typeP, UINT16 *tciP);
CmsRet rutMib_getDsMcastTciFromBridgeMeId(UINT32 bridgeMeId,
  UINT8 *typeP, UINT16 *tciP);
CmsRet rutMib_getMcastAclAniVidListFromUniMeId(UINT16 uniOid, UINT32 uniMeId,
  UINT16 uniVid, UBOOL8 findAllB, UINT32 *vidListNum, UINT16 *vidListP);

/* Debug functions. */
void omciDebug_dumpMcastInfo(UINT16 uniOid, UINT16 uniMeId, UINT32 bridgeMeId);
void omciDebug_dumpMcastInfoAll(void);

/* OMCI Insight. */
void rutMib_registerMcastInsightProbeCb(OMCI_INSIGHT_PROBE_CALLBACK cbFuncP);
void rutMib_scanMcastMscimultiMopInsight(void);
UBOOL8 rutMib_isMsciMultiMop(UINT16 msciMeId, UINT16 *firstMopP,
  UINT16 *secondMopP);


#endif /* _RUT_MIB_MCAST_H_ */
