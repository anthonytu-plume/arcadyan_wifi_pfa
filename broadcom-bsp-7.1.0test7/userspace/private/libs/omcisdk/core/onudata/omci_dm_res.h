/***********************************************************************
 *
 *  Copyright (c) 2016 Broadcom
 *  All Rights Reserved
 *
<:label-BRCM:2016:proprietary:omcid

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
*      OMCI data model resource header file.
*
*****************************************************************************/

#ifndef _OMCI_DM_RES_H
#define _OMCI_DM_RES_H

/* ---- Include Files ----------------------------------------------------- */

#include "omcisdk_dts.h"
#include "omci_dm_defs.h"
#include "omcicmn_defs.h"
#include "omciinsight_defs.h"
#include "omcicust_defs.h"
#include "common_ellist.h"


/* ---- Constants and Types ----------------------------------------------- */

/* BCM IP host / IPv6 host private data (no longer in MIB). */
typedef struct
{
    UBOOL8 inUse;
    UINT16 meId;
    UINT32 connectionStatus;
    UINT32 dhcpcPid;
    char   ifName[OMCI_IFNAME_LEN];
} OmciDmIpHostPrivateData;

typedef struct
{
    UBOOL8 inUse;
    UINT16 meId;
    UINT32 connectionStatus;
    UINT32 dhcpcPid;
    char   ifName[OMCI_IFNAME_LEN];
    UINT32 MFlag;
    UINT32 OFlag;
} OmciDmIpv6HostPrivateData;

/*
 * 4 is sufficient for most cases. More (such as 16) is for T-CONT/PQ or
 * PQ/GEM (defined by OMCI_PHY_US_PQ_MAX), or for multicast GEM and
 * incidental broadcast GEM with MAC bridges in the multi-UNI case.
 * Avoid the linked ME data structure in case linked MEs > 16 (potential
 * performance impact).
 */
#define OMCI_LINKED_ME_NUM_4  4
#define OMCI_LINKED_ME_NUM_16 16

/*
 * GEM/UNI pair that have been configured on the device. They are saved as
 * reference for service deletion.
 */
typedef struct
{
    UINT16 gemMeId;
    UINT16 gemDrvIdx;
    UINT16 brgOid;          /* 802.1p mapper or MAC bridge service profile */
    UINT16 brgMeId;
    UINT16 uniOid;
    UINT16 uniMeId;
    UINT16 bpcdMeId;        /* MAC brige port associated with the UNI. */

    UBOOL8 isNewUni;
    OmciMapFilterModelType modelType;
    OmciDmVlanIfNames aniVlanIfNames;
    OmciDmVlanIfNames uniVlanIfNames;
} OmciDmGemUniPairInfo;

typedef struct
{
    UINT16 gemMeId;
    UINT16 gemDrvIdx;
    char devInterface[OMCI_IFNAME_LEN];
} OmciDmGemDevIfInfo;

typedef OmciDmGemUniPairInfo OmciDmServiceInfo;

typedef struct
{
    OmciObjKey objKey;
    OmciDmVlanIfNames aniVlanIfNames;
} OmciBrgInfo;

/* List of OMCI MAC bridges associated with a GEM port. */
typedef struct
{
    UINT32 gemMeId;
    UINT32 brgCnt;
    OmciBrgInfo info[OMCI_MAC_BRG_MAX];
} OmciBrgInfoList;

typedef struct
{
    UBOOL8 omciNewConfigB;
    UBOOL8 deviceConfigedB;
    UINT32 gemRefCnt;
} OmciDmUniConfigState;

typedef void (*GEMUNIPAIR_CB)(OmciDmGemUniPairInfo *infoP);
typedef void (*GEMDEVIF_CB)(OmciDmGemDevIfInfo *infoP);
typedef UBOOL8 (*GEMUNIPAIR_ACT)(OmciDmGemUniPairInfo *infoP, void *ctxP);
typedef UBOOL8 (*GEMUNIPAIR_CMP)(OmciDmGemUniPairInfo *infoP, void *ctxP);
typedef void (*VLANIFPAIR_CB)(const OmciAniUniIfPair *infoP);
typedef void (*UNI_CB)(OmciObjKey *objKeyP, OmciDmUniConfigState
  *uniConfigStateP);
typedef void (*MCASTACTGRP_CB)(OmciMcastSbrIpv4Entry *dataP, void *ctxP);


/* ---- Macro API definitions --------------------------------------------- */

#define getDmSvcUniDevInterface(_svcP) \
  ((strlen((_svcP)->uniVlanIfNames.devInterface) == 0) ? \
  NULL : ((_svcP)->uniVlanIfNames.devInterface))
#define getDmSvcUniVlanInterface(_svcP) \
  ((strlen((_svcP)->uniVlanIfNames.vlanInterface) == 0) ? \
  NULL : ((_svcP)->uniVlanIfNames.vlanInterface))
#define getDmSvcAniDevInterface(_svcP) \
  ((strlen((_svcP)->aniVlanIfNames.devInterface) == 0) ? \
  NULL : ((_svcP)->aniVlanIfNames.devInterface))
#define getDmSvcAniVlanInterface(_svcP) \
  ((strlen((_svcP)->aniVlanIfNames.vlanInterface) == 0) ? \
  NULL : ((_svcP)->aniVlanIfNames.vlanInterface))


/* ---- Variable Externs -------------------------------------------------- */


/* ---- Function Prototypes ----------------------------------------------- */

/* Functions that are either common or miscellaneous. */

void omciDm_addLinkerMeEntry(UINT16 linkerOid, UINT16 linkerMeId,
  UINT32 maxCount);
void omciDm_removeLinkerMeEntry(UINT16 linkerOid, UINT16 linkerMeId);
UINT32 omciDm_getLinkedMeList(UINT16 linkerOid, UINT16 linkerMeId,
  OmciObjKey *linkedMeP, UINT32 maxOut);
void omciDm_addLinkedMe(UINT16 linkerOid, UINT16 linkerMeId,
  UINT16 linkedOid, UINT16 linkedMeId);
void omciDm_removeLinkedMe(UINT16 linkerOid, UINT16 linkerMeId,
  UINT16 linkedOid, UINT16 linkedMeId);

void omciDm_removeAllUniLinkedMeEntries(void);
void omciDm_removeAllMapperLinkedMeEntries(void);
void omciDm_removeAllTcontLinkedMeEntries(void);
void omciDm_removeAllUsPriQLinkedMeEntries(void);
void omciDm_removeAllMacBrgPortLinkedMeEntries(void);

void omciDm_dumpUniLinkedMeList(void);
void omciDm_dumpMapperLinkedMeList(void);
void omciDm_dumpTcontLinkedMeList(void);
void omciDm_dumpUsPriQLinkedMeList(void);
void omciDm_dumpMacBrgPortLinkedMeList(void);

void omciDm_init(void);
void omciDm_removeAllLListEntries(BCM_COMMON_LLIST *listP);
void omciDm_dumpAll(void);

/* Functions related to UNI. */

void omciDm_initUni(void);

void omciDm_addUniEntry(UINT16 uniOid, UINT16 uniMeId);
void omciDm_removeUniEntry(UINT16 uniOid, UINT16 uniMeId);
UBOOL8 omciDm_getUniEntryNewOmciConfigState(UINT16 uniOid, UINT16 uniMeId);
void omciDm_setUniEntryNewOmciConfigState(UINT16 uniOid, UINT16 uniMeId,
  UBOOL8 configInd);
UBOOL8 omciDm_getUniEntryDeviceConfigedState(UINT16 uniOid, UINT16 uniMeId);
void omciDm_setUniEntryDeviceConfigedState(UINT16 uniOid, UINT16 uniMeId,
  UBOOL8 configInd);
void omciDm_clearUniListConfigState(void);
void omciDm_setUniModelInfo(UINT16 uniOid, UINT16 uniMeId,
  OmciUniInfo_t *uniInfoP);
CmsRet omciDm_getUniModelInfo(UINT16 uniOid, UINT16 uniMeId,
  OmciUniInfo_t *uniInfoP);
void omciDm_updateUniGemRefCnt(UINT16 uniOid, UINT16 uniMeId, UBOOL8 inc);
UINT32 omciDm_getUniGemRefCnt(UINT16 uniOid, UINT16 uniMeId);
void omciDm_removeAllUniEntries(void);
void omciDm_traverseUniLList(UNI_CB actionP);
void omciDm_dumpUniList(void);
void omciDm_dumpUniMcastList(void);

void omciDm_addMcastSbrIpv4Entry(UINT16 uniOid, UINT16 uniMeId,
  OmciMcastSbrIpv4Entry *grpEntryP);
void omciDm_removeMcastSbrIpv4Entry(UINT16 uniOid, UINT16 uniMeId,
  OmciMcastSbrIpv4Entry *grpEntryP);
UBOOL8 omciDm_updateMcastSbrIpv4Entry(UINT16 uniOid, UINT16 uniMeId,
  OmciMcastSbrIpv4Entry *grpEntryP);
UBOOL8 omciDm_isMcastSbrIpv4EntryExisted(UINT16 uniOid, UINT16 uniMeId,
  OmciMcastSbrIpv4Entry *grpEntryP);
void omciDm_traverseMcastSbrIpv4List(UINT16 uniOid, UINT16 uniMeId,
  MCASTACTGRP_CB actionP, void *ctxP);
void omciDm_clearMcastSbrIpv4Entries(UINT16 uniOid, UINT16 uniMeId);
UBOOL8 omciDm_getMcastSbrInfo(UINT16 uniOid, UINT16 uniMeId,
  OmciMcastSbrInfo *sbrInfoP);
UBOOL8 omciDm_setMcastSbrInfo(UINT16 uniOid, UINT16 uniMeId,
  OmciMcastSbrInfo *sbrInfoP);

/* Functions related to ANI. */

void omciDm_initAni(void);

void omciDm_addGemEntryWithGemType(UINT16 meId, UINT16 drvIdx, UINT16 usPQId,
  UINT16 dsPQId, GemPortType_t gemPortType);
void omciDm_removeGemEntry(UINT16 meId);
CmsRet omciDm_findGemEntry(UINT16 gemMeId, UINT16 *drvIdxP,
  UINT16 *usQIdP, UINT16 *dsQIdP);
void omciDm_setGemType(UINT16 gemMeId, GemPortType_t gemPortType);
void omciDm_setGemDsRuleConfigedState(UINT16 gemMeId, UBOOL8 configInd);
UBOOL8 omciDm_getGemDsRuleConfigedState(UINT16 gemMeId);
CmsRet omciDm_getGemPhyInfo(UINT16 gemMeId, OmciPhyInfo_t *phyInfoP);
CmsRet omciDm_getGemAniInfo(UINT16 gemMeId, OmciAniInfo_t *aniInfoP);
void omciDm_setGemAniInfo(UINT16 gemMeId, OmciAniInfo_t *aniInfoP);
UBOOL8 omciDm_getGemPortIdxUsQid(UINT16 gemDrvIdx, UINT16 *usQIdP);
UBOOL8 omciDm_getGemPortIdxDsQid(UINT16 gemDrvIdx, UINT16 *dsQIdP);
UINT32 omciDm_getGemRefCnt(void);
void omciDm_dumpGemList(void);

void omciDm_addBrgEntry(UINT16 brgOid, UINT16 brgMeId, SINT32 brgIdx,
  char *brgNameP);
void omciDm_removeBrgEntry(UINT16 brgOid, UINT16 brgMeId);
UBOOL8 omciDm_getBrgEntryIdxName(UINT16 brgOid, UINT16 brgMeId,
  SINT32 *brgIdxP, char **brgNamePP);
UBOOL8 omciDm_getBrgEntryNewOmciConfigState(UINT16 brgOid, UINT16 brgMeId);
void omciDm_setBrgEntryConfigState(UINT16 brgOid, UINT16 brgMeId,
  UBOOL8 configInd);
void omciDm_incBrgEntryUniRefCnt(UINT16 brgOid, UINT16 brgMeId);
void omciDm_decBrgEntryUniRefCnt(UINT16 brgOid, UINT16 brgMeId);
UINT16 omciDm_getBrgEntryUniRefCnt(UINT16 brgOid, UINT16 brgMeId);
void omciDm_clearBrgListConfigState(void);
void omciDm_removeAllBrgEntries(void);
void omciDm_dumpBrgList(void);

void omciDm_initFreeBrgIdxPool(void);
void omciDm_deleteFreeBrgIdxPool(void);
int omciDm_allocBrgIdx(void);
void omciDm_freeBrgIdx(int brgIdx);
void omciDm_dumpFreeBrgIdPool(void);

void omciDm_addGemUniPair(UINT16 gemMeId, UINT16 uniOid, UINT16 uniMeId,
  OmciDmVlanIfNames *aniVlanIfnames, OmciDmVlanIfNames *uniVlanIfnames,
  UINT16 brgOid, UINT16 brgMeId, OmciMapFilterModelType type);
void omciDm_removeGemUniPair(UINT16 gemMeId, UINT16 uniOid, UINT16 uniMeId);
void omciDm_updateGemUniPairPalInfo(UINT16 gemMeId, UINT16 uniOid,
  UINT16 uniMeId, OmciAniUniPalInfo *palAniInfoP);
CmsRet omciDm_getGemUniPairPalInfo(UINT16 gemMeId, UINT16 uniOid,
  UINT16 uniMeId, OmciAniUniPalInfo *palAniInfoP);
void omciDm_traverseGemUniLList(GEMUNIPAIR_CB actionP);
UINT32 omciDm_travCompActGemUniLList(GEMUNIPAIR_ACT actionP,
  GEMUNIPAIR_CMP cmpFuncP, void *ctxP);
UINT32 omciDm_travCompActGemUniLListByGem(UINT16 gemMeId,
  GEMUNIPAIR_ACT actFuncP, GEMUNIPAIR_CMP cmpFuncP, void *ctxP);
void omciDm_dumpGemUniList(void);

void omciDm_addGemDevInterface(UINT16 gemMeId, char *devInterface);
void omciDm_removeGemDevInterface(UINT16 gemMeId, char *devInterface);
CmsRet omciDm_getGemDevInterface(UINT16 gemMeId, char *devInterface);
void omciDm_dumpGemDevInterfaceList(void);

void omciDm_addVlanFlowIfPair(char *rxIfP, char *txIfP);
void omciDm_removeVlanFlowIfPair(char *rxIfP, char *txIfP);
void omciDm_dumpVlanFlowIfPair(void);
void omciDm_traverseSavedVlanFlowIfPair(VLANIFPAIR_CB actionP);
UINT32 omciDm_getVlanFlowIfPairCount(void);

void omciDm_initTcontHwQRefCnt(void);
void omciDm_resetTcontHwQRefCnt(UINT32 tcontIdx);
void omciDm_incTcontHwQRefCnt(UINT32 tcontIdx);
UINT32 omciDm_decTcontHwQRefCnt(UINT32 tcontIdx);
UINT32 omciDm_getTcontHwQRefCnt(UINT32 tcontIdx);
void omciDm_dumpTcontHwQRefCnt(void);

/* Functions related to service. */

void omciDm_setVeipOperStatus(UBOOL8 mode);
UBOOL8 omciDm_getVeipOperStatusToPublishFlag(UBOOL8 *statusP);
void omciDm_setVeipOperStatusToPublishFlag(UBOOL8 flag);
void omciDm_setMcastCtrlUpdateFlag(UBOOL8 flag);
UBOOL8 omciDm_getMcastCtrlUpdateFlag(void);
void omciDm_dumpOmciProvInfo(void);

/* OMCI Insight. */
void omciDm_registerInsightProbeCb(OMCI_INSIGHT_PROBE_CALLBACK cbFuncP);

/* BCM IP host / IPv6 host private data (no MIB). */
CmsRet omciDm_createIpHostPrivateData(UINT16 meId);
OmciDmIpHostPrivateData *omciDm_getIpHostPrivateData(UINT16 meId);
OmciDmIpHostPrivateData *omciDm_findIpHostByDhcpPid(UINT32 pid);
CmsRet omciDm_setIpHostPrivateData(UINT16 meId, UINT32 connectionStatus,
  UINT32 dhcpcPid, const char *interfaceName);
void omciDm_deleteIpHostPrivateData(UINT16 meId);
void omciDm_deleteAllIpHostPrivateData(void);

CmsRet omciDm_createIpv6HostPrivateData(UINT16 meId);
OmciDmIpv6HostPrivateData *omciDm_getIpv6HostPrivateData(UINT16 meId);
OmciDmIpv6HostPrivateData *omciDm_findIpv6HostByDhcpPid(UINT32 pid);
CmsRet omciDm_setIpv6HostPrivateData(UINT16 meId, UINT32 connectionStatus,
  UINT32 dhcpcPid, const char *interfaceName, UINT32 MFlag, UINT32 OFlag);
void omciDm_deleteIpv6HostPrivateData(UINT16 meId);
void omciDm_deleteAllIpv6HostPrivateData(void);


#endif /* _OMCI_DM_RES_H */
