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
*      OMCI resource data functions related to UNI.
*
*****************************************************************************/

/* ---- Include Files ----------------------------------------------------- */

#include "omcisdk_dts.h"
#include "owsvc_api.h"
#include "common_ellist.h"
#include "omci_objectid.h"
#include "omci_dm_res.h"
#include "omci_dm_local.h"
#include "omciutl_cmn.h"
#include "omcicust_defs.h"


/* ---- Private Constants and Types --------------------------------------- */

/* Multicast IPv4 active group entry. */
typedef struct
{
    BCM_COMMON_DECLARE_LL_ENTRY();
    OmciMcastSbrIpv4Entry grpEntry;
} OmciDmMcastSbrIpv4ActGrpEntry;

/* Multicast subscriber info associated with a UNI. */
typedef struct
{
    OmciMcastSbrInfo sbrInfo;
    BCM_COMMON_LLIST activeGroupList;
} OmciDmMcastSbrInfoUni;

typedef struct
{
    BCM_COMMON_DECLARE_LL_ENTRY();
    /* Keyword must immediately follow the common LL fields. */
    OmciObjKey uniKey;
    /* TRUE: the OMCI data model has new config to be applied. */
    UBOOL8 omciNewConfigB;
    /* TRUE: the device layer rules have been changed. */
    UBOOL8 deviceConfigedB;
    /* # of GEM ports associated with the UNI in the OMCI data model. */
    UINT32 gemRefCnt;
    OmciUniInfo_t uniInfo;
    OmciDmMcastSbrInfoUni mcastSbrInfo;
} OmciDmUniCfgEntry;


/* ---- Macro API definitions --------------------------------------------- */

#define OMCIDM_SET_UNI_CONFIG_STATE(_ucs, _oc, _dc, _gc)\
{ \
    (_ucs).omciNewConfigB = (_oc);  \
    (_ucs).deviceConfigedB = (_dc); \
    (_ucs).gemRefCnt = (_gc);       \
}


/* ---- Private Function Prototypes --------------------------------------- */

static void uniLListPrintEntryCb(COMMON_ELL_ENTRY *entryP,
  void *dataP __attribute__((unused)));
static void uniLListPrintMcastSbrInfoCb(COMMON_ELL_ENTRY *entryP,
  void *dataP __attribute__((unused)));
static void uniLListClearConfigStateEntryCb(COMMON_ELL_ENTRY *entryP,
  void *dataP __attribute__((unused)));
static void uniLListRemoveEntryCb(COMMON_ELL_ENTRY *entryP,
  void *dataP __attribute__((unused)));

static OmciDmMcastSbrIpv4ActGrpEntry *findMcastSbrIpv4Entry(
  BCM_COMMON_LLIST *headP, OmciMcastSbrIpv4Entry *grpEntryP);
static OmciDmMcastSbrInfoUni *getMcastSbrInfo(UINT16 uniOid, UINT16 uniMeId);
static UBOOL8 getSbrEntryNode(UINT16 uniOid, UINT16 uniMeId,
  OmciDmMcastSbrInfoUni **sbrInfoPP,
  OmciDmMcastSbrIpv4ActGrpEntry **nodePP,
  OmciMcastSbrIpv4Entry *grpEntryP);


/* ---- Private Variables ------------------------------------------------- */

/*
 * The UNI list with the indication on whether one of the UNI-side MEs
 * between the UNI and MAC bridge has been updated.
 */
static BCM_COMMON_DECLARE_ELL(dmUniLL);


/* ---- Functions --------------------------------------------------------- */

/* The following functions handle the UNI list. */

static void uniLListPrintEntryCb(COMMON_ELL_ENTRY *entryP,
  void *dataP __attribute__((unused)))
{
    OmciDmUniCfgEntry *uniEntryP = (OmciDmUniCfgEntry*)entryP;

    dmPrintf("%12.12s<%4d> %-5d %d %-4d %-5d %-8.8s %-8.8s\n",
      omciUtl_getObjName(uniEntryP->uniKey.oid), uniEntryP->uniKey.oid,
      uniEntryP->uniKey.meId, uniEntryP->omciNewConfigB, uniEntryP->gemRefCnt,
      uniEntryP->uniInfo.bridgeMeId, uniEntryP->uniInfo.devInterface,
      uniEntryP->uniInfo.vlanInterface);
}

static void uniLListPrintMcastSbrInfoCb(COMMON_ELL_ENTRY *entryP,
  void *dataP __attribute__((unused)))
{
    OmciDmUniCfgEntry *uniEntryP = (OmciDmUniCfgEntry*)entryP;
    OmciMcastSbrInfo *sbrInfoP = &(uniEntryP->mcastSbrInfo.sbrInfo);

    dmPrintf("%12.12s<%4d> %-5d %10u %10u %10u %10u\n",
      omciUtl_getObjName(uniEntryP->uniKey.oid),
      uniEntryP->uniKey.oid, uniEntryP->uniKey.meId,
      sbrInfoP->curMcastBw, sbrInfoP->joinMessagesCnt,
      sbrInfoP->bwExceededCnt, sbrInfoP->numOfSbrs);
}

static void uniLListClearConfigStateEntryCb(COMMON_ELL_ENTRY *entryP,
  void *dataP __attribute__((unused)))
{
    OmciDmUniCfgEntry *uniEntryP = (OmciDmUniCfgEntry*)entryP;
    uniEntryP->omciNewConfigB = FALSE;
    uniEntryP->deviceConfigedB = FALSE;
}

static void uniLListRemoveEntryCb(COMMON_ELL_ENTRY *entryP,
  void *usrDataP __attribute__((unused)))
{
    OmciDmUniCfgEntry *uniEntryP = (OmciDmUniCfgEntry*)entryP;
    if (uniEntryP != NULL)
    {
        omciDm_removeAllLListEntries(&(uniEntryP->mcastSbrInfo.activeGroupList));
        omciMem_free(uniEntryP);
    }
}

void omciDm_addUniEntry(UINT16 oid, UINT16 meId)
{
    OmciDmUniCfgEntry *uniEntryP = NULL;
    COMMON_ELL_ENTRY *entryP = NULL;

    uniEntryP = omciMem_alloc(sizeof(OmciDmUniCfgEntry));
    if (uniEntryP == NULL)
    {
        omciLog_error("omciMem_alloc() failed");
        return;
    }

    uniEntryP->uniKey.oid = oid;
    uniEntryP->uniKey.meId = meId;
    entryP = ellAddEntry(&dmUniLL, (COMMON_ELL_ENTRY*)uniEntryP);
    if (entryP == NULL)
    {
        omciLog_error("ellAddEntry() failed");
        OMCILOG_ERROR_ME_KEY(uniEntryP->uniKey);
        omciMem_free(uniEntryP);
    }
    else if (entryP != (COMMON_ELL_ENTRY*)uniEntryP)
    {
        omciLog_notice("ellAddEntry() duplicated entry, uni(%d:%d)",
          oid, meId);
        omciMem_free(uniEntryP);
    }
}

void omciDm_removeUniEntry(UINT16 oid, UINT16 meId)
{
    OmciDmUniCfgEntry *uniEntryP = NULL;
    OmciObjKey uniKey = {0};

    uniKey.oid = oid;
    uniKey.meId = meId;
    uniEntryP = (OmciDmUniCfgEntry*)ellRemoveEntry(&dmUniLL, (void*)&uniKey);
    if (uniEntryP != NULL)
    {
        uniLListRemoveEntryCb((COMMON_ELL_ENTRY*)uniEntryP, NULL);
    }
    else
    {
        omciLog_error("ellRemoveEntry() failed");
        OMCILOG_ERROR_ME_KEY(uniKey);
    }
}

UBOOL8 omciDm_getUniEntryNewOmciConfigState(UINT16 oid, UINT16 meId)
{
    OmciDmUniCfgEntry *uniEntryP = NULL;
    OmciObjKey uniKey = {0};
    UBOOL8 configState = FALSE;

    uniKey.oid = oid;
    uniKey.meId = meId;
    uniEntryP = (OmciDmUniCfgEntry*)ellFindEntry(&dmUniLL, (void*)&uniKey);
    if (uniEntryP == NULL)
    {
        omciLog_notice("ellFindEntry() failed, uni(%d:%d)",
          uniKey.oid, uniKey.meId);
    }
    else
    {
        configState = uniEntryP->omciNewConfigB;
    }

    return configState;
}

void omciDm_setUniEntryNewOmciConfigState(UINT16 oid, UINT16 meId,
  UBOOL8 configInd)
{
    OmciDmUniCfgEntry *uniEntryP = NULL;
    OmciObjKey uniKey = {0};

    uniKey.oid = oid;
    uniKey.meId = meId;
    uniEntryP = (OmciDmUniCfgEntry*)ellFindEntry(&dmUniLL, (void*)&uniKey);
    if (uniEntryP == NULL)
    {
        omciLog_notice("ellFindEntry() failed, uni(%d:%d)",
          uniKey.oid, uniKey.meId);
    }
    else
    {
        uniEntryP->omciNewConfigB = configInd;
    }
}

void omciDm_clearUniListConfigState(void)
{
    ellIterateList(&dmUniLL, uniLListClearConfigStateEntryCb, NULL, 0);
}

UBOOL8 omciDm_getUniEntryDeviceConfigedState(UINT16 oid, UINT16 meId)
{
    OmciDmUniCfgEntry *uniEntryP = NULL;
    OmciObjKey uniKey = {0};
    UBOOL8 configState = FALSE;

    uniKey.oid = oid;
    uniKey.meId = meId;
    uniEntryP = (OmciDmUniCfgEntry*)ellFindEntry(&dmUniLL, (void*)&uniKey);
    if (uniEntryP == NULL)
    {
        omciLog_notice("ellFindEntry() failed, uni(%d:%d)",
          uniKey.oid, uniKey.meId);
    }
    else
    {
        configState = uniEntryP->deviceConfigedB;
    }

    return configState;
}

void omciDm_setUniEntryDeviceConfigedState(UINT16 oid, UINT16 meId,
  UBOOL8 configInd)
{
    OmciDmUniCfgEntry *uniEntryP = NULL;
    OmciObjKey uniKey = {0};

    uniKey.oid = oid;
    uniKey.meId = meId;
    uniEntryP = (OmciDmUniCfgEntry*)ellFindEntry(&dmUniLL, (void*)&uniKey);
    if (uniEntryP == NULL)
    {
        omciLog_notice("ellFindEntry() failed, uni(%d:%d)",
          uniKey.oid, uniKey.meId);
    }
    else
    {
        uniEntryP->deviceConfigedB = configInd;
    }
}

void omciDm_setUniModelInfo(UINT16 uniOid, UINT16 uniMeId,
  OmciUniInfo_t *uniInfoP)
{
    OmciDmUniCfgEntry *uniEntryP = NULL;
    OmciObjKey uniKey = {0};

    uniKey.oid = uniOid;
    uniKey.meId = uniMeId;
    uniEntryP = (OmciDmUniCfgEntry*)ellFindEntry(&dmUniLL, (void*)&uniKey);
    if (uniEntryP == NULL)
    {
        omciLog_notice("ellFindEntry() failed, uni(%d:%d)",
          uniKey.oid, uniKey.meId);
    }
    else
    {
        memcpy(&uniEntryP->uniInfo, uniInfoP, sizeof(OmciUniInfo_t));
    }
}

CmsRet omciDm_getUniModelInfo(UINT16 uniOid, UINT16 uniMeId,
  OmciUniInfo_t *uniInfoP)
{
    OmciDmUniCfgEntry *uniEntryP = NULL;
    OmciObjKey uniKey = {0};

    uniKey.oid = uniOid;
    uniKey.meId = uniMeId;
    uniEntryP = (OmciDmUniCfgEntry*)ellFindEntry(&dmUniLL, (void*)&uniKey);
    if (uniEntryP == NULL)
    {
        omciLog_error("ellFindEntry() failed, uni(%d:%d)",
          uniKey.oid, uniKey.meId);
        return CMSRET_OBJECT_NOT_FOUND;
    }
    else
    {
        memcpy(uniInfoP, &uniEntryP->uniInfo, sizeof(OmciUniInfo_t));
    }
    return CMSRET_SUCCESS;
}

static OmciDmMcastSbrIpv4ActGrpEntry *findMcastSbrIpv4Entry(
  BCM_COMMON_LLIST *headP, OmciMcastSbrIpv4Entry *grpEntryP)
{
    OmciDmMcastSbrIpv4ActGrpEntry *nodeP = NULL;
    UBOOL8 found = FALSE;

    /* Get 1st entry (if any). */
    nodeP = BCM_COMMON_LL_GET_HEAD(*headP);

    /* Loop until all entries have been searched or end-of-list. */
    while (nodeP != NULL)
    {
        found = (nodeP->grpEntry.grpIpAddr == grpEntryP->grpIpAddr) &&
          (nodeP->grpEntry.clientIpAddr == grpEntryP->clientIpAddr) &&
          (nodeP->grpEntry.srcIpAddr == grpEntryP->srcIpAddr);

        if (found == TRUE)
        {
            break;
        }

        /* Get list's next entry. */
        nodeP = BCM_COMMON_LL_GET_NEXT(nodeP);
    }

    /* Return valid entry if Alarm object found, NULL if not. */
    return nodeP;
}

static OmciDmMcastSbrInfoUni *getMcastSbrInfo(UINT16 uniOid, UINT16 uniMeId)
{
    OmciDmUniCfgEntry *uniEntryP = NULL;
    OmciObjKey uniKey = {0};

    uniKey.oid = uniOid;
    uniKey.meId = uniMeId;
    uniEntryP = (OmciDmUniCfgEntry*)ellFindEntry(&dmUniLL, (void*)&uniKey);
    if (uniEntryP == NULL)
    {
        omciLog_error("ellFindEntry() failed, uni(%u:%u)",
          uniKey.oid, uniKey.meId);
        return NULL;
    }
    else
    {
        return (&(uniEntryP->mcastSbrInfo));
    }
}

static UBOOL8 getSbrEntryNode(UINT16 uniOid, UINT16 uniMeId,
  OmciDmMcastSbrInfoUni **sbrInfoPP,
  OmciDmMcastSbrIpv4ActGrpEntry **nodePP,
  OmciMcastSbrIpv4Entry *grpEntryP)
{
    OmciDmMcastSbrInfoUni *sbrInfoP = NULL;
    OmciDmMcastSbrIpv4ActGrpEntry *nodeP = NULL;

    sbrInfoP = getMcastSbrInfo(uniOid, uniMeId);
    if (sbrInfoP == NULL)
    {
        omciLog_error("getMcastSbrInfo() failed, uni(%u:%u)",
          uniOid, uniMeId);
        return FALSE;
    }

    /* Check if there is a matched entry. */
    nodeP = findMcastSbrIpv4Entry(&(sbrInfoP->activeGroupList),
      grpEntryP);
    if (nodeP == NULL)
    {
        /* Not an error if the entry is not found. */
        omciLog_debug("Entry not found on uni(%u:%u), "
          "grpIp=0x%x, clientIp=0x%x, srcIp=0x%x",
          uniOid, uniMeId,
          grpEntryP->grpIpAddr, grpEntryP->clientIpAddr,
          grpEntryP->srcIpAddr);
        return FALSE;
    }

    *sbrInfoPP = sbrInfoP;
    *nodePP = nodeP;

    return TRUE;
}

void omciDm_addMcastSbrIpv4Entry(UINT16 uniOid, UINT16 uniMeId,
  OmciMcastSbrIpv4Entry *grpEntryP)
{
    OmciDmMcastSbrInfoUni *sbrInfoP = NULL;
    OmciDmMcastSbrIpv4ActGrpEntry *nodeP = NULL;

    sbrInfoP = getMcastSbrInfo(uniOid, uniMeId);
    if (sbrInfoP == NULL)
    {
        omciLog_error("getMcastSbrInfo() failed, uni(%u:%u)",
          uniOid, uniMeId);
        return;
    }

    /* Check if there is a duplicated entry. */
    nodeP = findMcastSbrIpv4Entry(&(sbrInfoP->activeGroupList),
      grpEntryP);
    if (nodeP != NULL)
    {
        omciLog_error("duplicate entry on uni(%u:%u), "
          "grpIp=0x%x, clientIp=0x%x, srcIp=0x%x",
          uniOid, uniMeId,
          grpEntryP->grpIpAddr, grpEntryP->clientIpAddr,
          grpEntryP->srcIpAddr);
        return;
    }

    nodeP = (OmciDmMcastSbrIpv4ActGrpEntry*)omciMem_alloc(
      sizeof(OmciDmMcastSbrIpv4ActGrpEntry));
    if (nodeP == NULL)
    {
        omciLog_error("omciMem_alloc() failed");
        return;
    }

    /* Set nodeP. */
    memcpy(&(nodeP->grpEntry), grpEntryP, sizeof(OmciMcastSbrIpv4Entry));

    /* Add nodeP to the list. */
    BCM_COMMON_LL_APPEND(&(sbrInfoP->activeGroupList),
      nodeP);
}

void omciDm_removeMcastSbrIpv4Entry(UINT16 uniOid, UINT16 uniMeId,
  OmciMcastSbrIpv4Entry *grpEntryP)
{
    OmciDmMcastSbrInfoUni *sbrInfoP = NULL;
    OmciDmMcastSbrIpv4ActGrpEntry *nodeP = NULL;

    if (getSbrEntryNode(uniOid, uniMeId, &sbrInfoP, &nodeP, grpEntryP) != TRUE)
    {
        omciLog_error("getSbrEntryNode() failed, uni(%u:%u)",
          uniOid, uniMeId);
        return;
    }

    /* Remove nodeP from the list. */
    BCM_COMMON_LL_REMOVE(&(sbrInfoP->activeGroupList),
      nodeP);

    omciMem_freeAndNullPtr(nodeP);
}

UBOOL8 omciDm_updateMcastSbrIpv4Entry(UINT16 uniOid, UINT16 uniMeId,
  OmciMcastSbrIpv4Entry *grpEntryP)
{
    OmciDmMcastSbrInfoUni *sbrInfoP = NULL;
    OmciDmMcastSbrIpv4ActGrpEntry *nodeP = NULL;

    if (getSbrEntryNode(uniOid, uniMeId, &sbrInfoP, &nodeP, grpEntryP) != TRUE)
    {
        omciLog_error("getSbrEntryNode() failed, uni(%u:%u)",
          uniOid, uniMeId);
        return FALSE;
    }

    /* Only joinedTime needs to be refreshed. */
    nodeP->grpEntry.joinedTime = grpEntryP->joinedTime;

    return TRUE;
}

UBOOL8 omciDm_isMcastSbrIpv4EntryExisted(UINT16 uniOid, UINT16 uniMeId,
  OmciMcastSbrIpv4Entry *grpEntryP)
{
    OmciDmMcastSbrInfoUni *sbrInfoP = NULL;
    OmciDmMcastSbrIpv4ActGrpEntry *nodeP = NULL;

    if (getSbrEntryNode(uniOid, uniMeId, &sbrInfoP, &nodeP, grpEntryP) != TRUE)
    {
        /* Not an error if the entry is not found. */
        omciLog_debug("getSbrEntryNode() failed, uni(%u:%u)",
          uniOid, uniMeId);
        return FALSE;
    }

    return TRUE;
}

void omciDm_traverseMcastSbrIpv4List(UINT16 uniOid, UINT16 uniMeId,
  MCASTACTGRP_CB actionP, void *ctxP)
{
    OmciDmMcastSbrInfoUni *sbrInfoP = NULL;
    OmciDmMcastSbrIpv4ActGrpEntry *nodeP = NULL;

    sbrInfoP = getMcastSbrInfo(uniOid, uniMeId);
    if (sbrInfoP == NULL)
    {
        omciLog_error("getMcastSbrInfo() failed, uni(%u:%u)",
          uniOid, uniMeId);
        return;
    }

    nodeP = BCM_COMMON_LL_GET_HEAD(sbrInfoP->activeGroupList);

    while (nodeP != NULL)
    {
        if (actionP != NULL)
        {
            actionP(&(nodeP->grpEntry), ctxP);
        }

        nodeP = BCM_COMMON_LL_GET_NEXT(nodeP);
    }
}

void omciDm_clearAllMcastSbrIpv4Entries(UINT16 uniOid, UINT16 uniMeId)
{
    OmciDmMcastSbrInfoUni *sbrInfoP = NULL;

    sbrInfoP = getMcastSbrInfo(uniOid, uniMeId);
    if (sbrInfoP == NULL)
    {
        omciLog_error("getMcastSbrInfo() failed, uni(%u:%u)",
          uniOid, uniMeId);
        return;
    }

    omciDm_removeAllLListEntries(&(sbrInfoP->activeGroupList));
}

UBOOL8 omciDm_getMcastSbrInfo(UINT16 uniOid, UINT16 uniMeId,
  OmciMcastSbrInfo *sbrInfoP)
{
    OmciDmUniCfgEntry *uniEntryP = NULL;
    OmciObjKey uniKey = {0};

    uniKey.oid = uniOid;
    uniKey.meId = uniMeId;
    uniEntryP = (OmciDmUniCfgEntry*)ellFindEntry(&dmUniLL, (void*)&uniKey);
    if (uniEntryP == NULL)
    {
        omciLog_notice("ellFindEntry() failed, uni(%u:%u)",
          uniKey.oid, uniKey.meId);
        return FALSE;
    }

    memcpy(sbrInfoP, &(uniEntryP->mcastSbrInfo.sbrInfo),
      sizeof(OmciMcastSbrInfo));
    return TRUE;
}

UBOOL8 omciDm_setMcastSbrInfo(UINT16 uniOid, UINT16 uniMeId,
  OmciMcastSbrInfo *sbrInfoP)
{
    OmciDmUniCfgEntry *uniEntryP = NULL;
    OmciObjKey uniKey = {0};

    uniKey.oid = uniOid;
    uniKey.meId = uniMeId;
    uniEntryP = (OmciDmUniCfgEntry*)ellFindEntry(&dmUniLL, (void*)&uniKey);
    if (uniEntryP == NULL)
    {
        omciLog_notice("ellFindEntry() failed, uni(%u:%u)",
          uniKey.oid, uniKey.meId);
        return FALSE;
    }

    memcpy(&(uniEntryP->mcastSbrInfo.sbrInfo), sbrInfoP,
      sizeof(OmciMcastSbrInfo));
    return TRUE;
}

void omciDm_traverseUniLList(UNI_CB actionP)
{
    OmciDmUniCfgEntry *uniEntryP = NULL;
    OmciDmUniConfigState uniConfigState;

    uniEntryP = BCM_COMMON_LL_GET_HEAD(dmUniLL.list);
    while (uniEntryP)
    {
        if (actionP != NULL)
        {
            OMCIDM_SET_UNI_CONFIG_STATE(uniConfigState, uniEntryP->omciNewConfigB,
              uniEntryP->deviceConfigedB, uniEntryP->gemRefCnt);
            actionP(&uniEntryP->uniKey, &uniConfigState);
        }
        uniEntryP = BCM_COMMON_LL_GET_NEXT(uniEntryP);
    };
}

void omciDm_updateUniGemRefCnt(UINT16 uniOid, UINT16 uniMeId, UBOOL8 inc)
{
    OmciDmUniCfgEntry *uniEntryP = NULL;
    OmciObjKey uniKey = {0};

    uniKey.oid = uniOid;
    uniKey.meId = uniMeId;
    uniEntryP = (OmciDmUniCfgEntry*)ellFindEntry(&dmUniLL, (void*)&uniKey);
    if (uniEntryP == NULL)
    {
        omciLog_notice("ellFindEntry() failed, uni(%d:%d)",
          uniKey.oid, uniKey.meId);
    }
    else
    {
        if (inc == TRUE)
        {
            uniEntryP->gemRefCnt++;
        }
        else
        {
            if (uniEntryP->gemRefCnt > 0)
            {
                uniEntryP->gemRefCnt--;
            }
        }
    }
}

UINT32 omciDm_getUniGemRefCnt(UINT16 uniOid, UINT16 uniMeId)
{
    OmciDmUniCfgEntry *uniEntryP = NULL;
    OmciObjKey uniKey = {0};

    uniKey.oid = uniOid;
    uniKey.meId = uniMeId;
    uniEntryP = (OmciDmUniCfgEntry*)ellFindEntry(&dmUniLL, (void*)&uniKey);
    if (uniEntryP == NULL)
    {
        omciLog_error("ellFindEntry() failed, uni(%d:%d)",
          uniKey.oid, uniKey.meId);
        return 0;
    }

    return uniEntryP->gemRefCnt;
}

void omciDm_removeAllUniEntries(void)
{
    ellIterateList(&dmUniLL, uniLListRemoveEntryCb, NULL, 1);
}

void omciDm_initUni(void)
{
    ellInit(&dmUniLL, sizeof(OmciObjKey));
}

void omciDm_dumpUniList(void)
{
    if (ELL_GET_COUNT(dmUniLL) == 0)
    {
        return;
    }

    dmPrintf("-----------------------------------------------------\n");
    dmPrintf("UNI info:\n\n");
    dmPrintf("UNI TYPE           MEID  N GEM# BRG#  DEV      VLAN\n");
    dmPrintf("------------------ ----- - ---- ----- -------- --------\n");
    ellIterateList(&dmUniLL, uniLListPrintEntryCb, NULL, 0);
    dmPrintf("\n");
}

void omciDm_dumpUniMcastList(void)
{
    if (ELL_GET_COUNT(dmUniLL) == 0)
    {
        return;
    }

    dmPrintf("-----------------------------------------------------\n");
    dmPrintf("UNI multicast info:\n\n");
    dmPrintf("UNI TYPE           MEID  CurMcastBw    JoinMsg   BwExceed  NumOfSbrs\n");
    dmPrintf("------------------ ----- ---------- ---------- ---------- ----------\n");
    ellIterateList(&dmUniLL, uniLListPrintMcastSbrInfoCb, NULL, 0);
    dmPrintf("\n");
}

#ifdef OMCI_UNITTEST_SUPPORT

/* Debug function. */
void omciDm_debugUni(void)
{
    UINT16 uniOid;
    UINT16 uniMeId;
    UINT16 baseMeId = 0x101;
    UINT16 unPortNum = 128;
    UBOOL8 configState = FALSE;

    ellInit(&dmUniLL, sizeof(OmciObjKey));

    uniOid = MDMOID_PPTP_ETHERNET_UNI;
    for (uniMeId = baseMeId; uniMeId < (baseMeId + unPortNum); uniMeId++)
    {
        omciDm_addUniEntry(uniOid, uniMeId);
    }

    for (uniMeId = baseMeId; uniMeId < (baseMeId + unPortNum); uniMeId++)
    {
        configState = uniMeId % 2;
        omciDm_setUniEntryNewOmciConfigState(uniOid, uniMeId, configState);
        dmPrintf("\nSet UNI OID %d, MEID %d state %d\n",
          uniOid, uniMeId, configState);
    }

    omciDm_clearUniListConfigState();

    for (uniMeId = baseMeId; uniMeId < (baseMeId + unPortNum); uniMeId++)
    {
        configState = omciDm_getUniEntryNewOmciConfigState(uniOid, uniMeId);
        dmPrintf("\nUNI OID %d, MEID %d state %d\n",
          uniOid, uniMeId, configState);
    }

    ellIterateList(&dmUniLL, uniLListRemoveEntryCb, NULL, 0);
}

#endif /* OMCI_UNITTEST_SUPPORT */
