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
*      OMCI resource data functions related to ANI.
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

typedef struct
{
    BCM_COMMON_DECLARE_LL_ENTRY();
    /* Keyword must immediately follow the common LL fields. */
    OmciObjKey brgKey;
    SINT32 brgIdx;
    char brgName[OMCI_IFNAME_LEN];
    UBOOL8 omciNewConfigB;
    UINT16 uniRefCnt;
} OmciDmBrgCfgEntry;

typedef struct
{
    BCM_COMMON_DECLARE_LL_ENTRY();
    /* Keyword must immediately follow the common LL fields. */
    UINT16 meId;
    UINT16 drvIdx;  /* GEM port index used by driver. */
    UINT16 usPQId;  /* Associated US PQ index [0..numQueues-1], not ME ID. */
    UINT16 dsPQId;  /* Associated DS PQ index (0..numQueues-1), not ME ID. */
    OmciPhyInfo_t gemPhyInfo;
    OmciL2DataGemPalInfo_t gemPalInfo;
    OmciAniInfo_t gemAniInfo;
    COMMON_ELL linkedGemDevIfs;
    COMMON_ELL linkedUniPairs;
} OmciDmGemEntry;

typedef struct
{
    UINT16 uniOid;
    UINT16 uniMeId;
} OmciDmUniKey;

/* UNI ports associated with a GEM. */
typedef struct
{
    BCM_COMMON_DECLARE_LL_ENTRY();
    /* Keyword must immediately follow the common LL fields. */
    OmciDmUniKey uniKey;
    OmciObjKey brgKey;
    OmciMapFilterModelType modelType;
    OmciDmVlanIfNames aniVlanIfNames;
    OmciDmVlanIfNames uniVlanIfNames;
    OmciAniUniPalInfo palAniInfo;
} OmciDmUniEntry;

typedef struct
{
    BCM_COMMON_DECLARE_LL_ENTRY();
    /* Keyword must immediately follow the common LL fields. */
    char devInterface[OMCI_IFNAME_LEN];
} OmciDmGemDevInterface;

typedef struct
{
    BCM_COMMON_DECLARE_LL_ENTRY();
    /* Keyword must immediately follow the common LL fields. */
    OmciAniUniIfPair pair;
} OmciDmVlanFlowIfPairEntry;


/* ---- Macro API definitions --------------------------------------------- */

#define OMCIDM_SET_UNI_ENTRY(_u, _av, _uv, _bo, _bm, _uo, _um, _t) \
{        			                \
    (_u)->brgKey.oid = (_bo);       \
    (_u)->brgKey.meId = (_bm);      \
    (_u)->uniKey.uniOid = (_uo);    \
    (_u)->uniKey.uniMeId = (_um);   \
    (_u)->modelType = (_t);         \
    memcpy(&((_u)->aniVlanIfNames), (_av), sizeof(OmciDmVlanIfNames)); \
    memcpy(&((_u)->uniVlanIfNames), (_uv), sizeof(OmciDmVlanIfNames)); \
}

#define OMCIDM_SET_UNI_INFO(_i, _g, _u) \
{                                       \
    (_i).gemMeId = (_g)->meId;                \
    (_i).gemDrvIdx = (_g)->drvIdx;            \
    (_i).brgOid = (_u)->brgKey.oid;           \
    (_i).brgMeId = (_u)->brgKey.meId;         \
    (_i).uniOid = (_u)->uniKey.uniOid;        \
    (_i).uniMeId = (_u)->uniKey.uniMeId;      \
    (_i).modelType = (_u)->modelType;         \
    memcpy(&((_i).aniVlanIfNames), &((_u)->aniVlanIfNames), \
      sizeof(OmciDmVlanIfNames)); \
    memcpy(&((_i).uniVlanIfNames), &((_u)->uniVlanIfNames), \
      sizeof(OmciDmVlanIfNames)); \
}

#define OMCIDM_SET_GEM_DEVIF_INFO(_i, _g, _d) \
{                                       \
    (_i).gemMeId = (_g)->meId;                \
    (_i).gemDrvIdx = (_g)->drvIdx;            \
    memcpy(&((_i).devInterface), &((_d)->devInterface), OMCI_IFNAME_LEN); \
}

#define DMPRINTF_GEMUNI_INFO(_i)                 \
  dmPrintf("%-8d %-4d (%5d:%5d,%5d:%5d) %-4.4s  %-8.8s %-8.8s  %-8.8s %-8.8s\n",\
    (_i)->gemMeId, (_i)->gemDrvIdx, (_i)->brgOid, (_i)->brgMeId, \
    (_i)->uniOid, (_i)->uniMeId, modelName[(_i)->modelType], \
    (_i)->aniVlanIfNames.devInterface, (_i)->aniVlanIfNames.vlanInterface, \
    (_i)->uniVlanIfNames.devInterface, (_i)->uniVlanIfNames.vlanInterface);

#define incUniGemRefCnt(_o, _m) omciDm_updateUniGemRefCnt((_o), (_m), TRUE)
#define decUniGemRefCnt(_o, _m) omciDm_updateUniGemRefCnt((_o), (_m), FALSE)


/* ---- Private Function Prototypes --------------------------------------- */

static void brgLListPrintEntryCb(COMMON_ELL_ENTRY *entryP,
  void *dataP __attribute__((unused)));
static void brgLListClearConfigStateEntryCb(COMMON_ELL_ENTRY *entryP,
  void *dataP __attribute__((unused)));
static void brgLListRemoveEntryCb(COMMON_ELL_ENTRY *entryP,
  void *usrDataP __attribute__((unused)));

static void gemLListPrintEntryCb(COMMON_ELL_ENTRY *entryP,
  void *dataP __attribute__((unused)));
static void gemLListRemoveEntryCb(COMMON_ELL_ENTRY *entryP,
  void *dataP __attribute__((unused)));
static void gemUniLListRemoveEntryCb(COMMON_ELL_ENTRY *gemUniEntryP,
  void *dataP __attribute__((unused)));
static void gemDevIfLListRemoveEntryCb(COMMON_ELL_ENTRY *gemUniEntryP,
  void *dataP __attribute__((unused)));
static void printGemUniInfo(OmciDmGemUniPairInfo *infoP);
static void dmVlanFlowIfPairLListRemoveEntryCb(COMMON_ELL_ENTRY *entryP,
  void *usrDataP);
static void vlanFlowIfPairLListPrintEntryCb(COMMON_ELL_ENTRY *entryP,
  void *dataP __attribute__((unused)));


/* ---- Private Variables ------------------------------------------------- */

/*
 * The bridge list with the indication on whether the MAC bridge ME or the
 * ANI-side MEs related to the MAC bridge has been updated.
 */
static BCM_COMMON_DECLARE_ELL(dmBrgLL);

/*
 * The internal bridge index list is a pool of internal ids as resource to
 * allocate/free. The valid range is [0, OMCI_BRGID_POOL_MAX). Each index
 * can be associated with an OMCI MAC Bridge or Mapper (and the corresponding
 * Linux bridge). The reason of having this list is that the OMCI MAC Bridge
 * (or Mapper) ME ID range is 0-65535, while the actual number of Linux
 * bridges on a CPE is much smaller. Some use cases require the use of the
 * index, instead of the oid/meId, to identify a Linux bridge.
 */
static OmciDmFreeResIdArray dmFreeBrgIdxTbl;

/* The GEM port list. */
static BCM_COMMON_DECLARE_ELL(dmGemLL);
/* The VLAN flow interface pair (gponx and ethx) list. */
static BCM_COMMON_DECLARE_ELL(dmVlanFlowIfPairLL);

/* The hardware queues configured for the T-CONT. */
static UINT32 tcontHwQRefCnt[OMCI_TCONT_MAX];

static char *gemPortTypeName[] = {"ucast", "mcast", "bcast"};

static char *modelName[] = OmciMapFilterModelName;


/* ---- Functions --------------------------------------------------------- */

/* The following functions handle the MAC bridge list. */

static void brgLListPrintEntryCb(COMMON_ELL_ENTRY *entryP,
  void *dataP __attribute__((unused)))
{
    OmciDmBrgCfgEntry *brgEntryP = (OmciDmBrgCfgEntry*)entryP;

    dmPrintf("    %-15.15s<%4d>: MEID<%5d>    idx:%d, name:%s, "
      "newcfg:%d, uniRefCnt:%u\n",
      omciUtl_getObjName(brgEntryP->brgKey.oid),
      brgEntryP->brgKey.oid, brgEntryP->brgKey.meId,
      brgEntryP->brgIdx, brgEntryP->brgName,
      brgEntryP->omciNewConfigB, brgEntryP->uniRefCnt);
}

static void brgLListClearConfigStateEntryCb(COMMON_ELL_ENTRY *entryP,
  void *dataP __attribute__((unused)))
{
    OmciDmBrgCfgEntry *brgEntryP = (OmciDmBrgCfgEntry*)entryP;
    brgEntryP->omciNewConfigB = FALSE;
}

static void brgLListRemoveEntryCb(COMMON_ELL_ENTRY *entryP,
  void *usrDataP __attribute__((unused)))
{
    if (entryP != NULL)
    {
        omciMem_free(entryP);
    }
}

void omciDm_addBrgEntry(UINT16 brgOid, UINT16 brgMeId, SINT32 brgIdx,
  char *brgNameP)
{
    OmciDmBrgCfgEntry *brgEntryP = NULL;
    COMMON_ELL_ENTRY *entryP = NULL;

    brgEntryP = omciMem_alloc(sizeof(OmciDmBrgCfgEntry));
    if (brgEntryP == NULL)
    {
        omciLog_error("omciMem_alloc() failed");
        return;
    }

    omciLog_debug("%d, %s", brgIdx, brgNameP);

    brgEntryP->brgKey.oid = brgOid;
    brgEntryP->brgKey.meId = brgMeId;
    brgEntryP->brgIdx = brgIdx;
    snprintf(brgEntryP->brgName, sizeof(brgEntryP->brgName), "%s", brgNameP);
    entryP = ellAddEntry(&dmBrgLL, (COMMON_ELL_ENTRY*)brgEntryP);
    if (entryP == NULL)
    {
        omciLog_error("ellAddEntry() failed");
        OMCILOG_ERROR_ME_KEY(brgEntryP->brgKey);
        omciMem_free(brgEntryP);
    }
    else if (entryP != (COMMON_ELL_ENTRY*)brgEntryP)
    {
        omciLog_error("Duplicated entry");
        OMCILOG_ERROR_ME_KEY(brgEntryP->brgKey);
        omciMem_free(brgEntryP);
    }
}

void omciDm_removeBrgEntry(UINT16 brgOid, UINT16 brgMeId)
{
    OmciDmBrgCfgEntry *brgEntryP = NULL;
    OmciObjKey brgKey = {0};

    brgKey.oid = brgOid;
    brgKey.meId = brgMeId;
    brgEntryP = (OmciDmBrgCfgEntry*)ellRemoveEntry(&dmBrgLL, (void*)&brgKey);
    if (brgEntryP != NULL)
    {
        brgLListRemoveEntryCb((COMMON_ELL_ENTRY*)brgEntryP, NULL);
    }
    else
    {
        omciLog_error("ellRemoveEntry() failed");
        OMCILOG_ERROR_ME_KEY(brgKey);
    }
}

UBOOL8 omciDm_getBrgEntryIdxName(UINT16 brgOid, UINT16 brgMeId,
  SINT32 *brgIdxP, char **brgNamePP)
{
    OmciDmBrgCfgEntry *brgEntryP = NULL;
    OmciObjKey brgKey = {0};
    UBOOL8 found = FALSE;

    brgKey.oid = brgOid;
    brgKey.meId = brgMeId;
    brgEntryP = (OmciDmBrgCfgEntry*)ellFindEntry(&dmBrgLL, (void*)&brgKey);
    if (brgEntryP == NULL)
    {
        omciLog_notice("ellFindEntry() failed, ani(%d:%d)",
          brgKey.oid, brgKey.meId);
    }
    else
    {
        *brgIdxP = brgEntryP->brgIdx;
        *brgNamePP = brgEntryP->brgName;
        found = TRUE;
    }

    return found;
}

UBOOL8 omciDm_getBrgEntryNewOmciConfigState(UINT16 brgOid, UINT16 brgMeId)
{
    OmciDmBrgCfgEntry *brgEntryP = NULL;
    OmciObjKey brgKey = {0};
    UBOOL8 configState = FALSE;

    brgKey.oid = brgOid;
    brgKey.meId = brgMeId;
    brgEntryP = (OmciDmBrgCfgEntry*)ellFindEntry(&dmBrgLL, (void*)&brgKey);
    if (brgEntryP == NULL)
    {
        omciLog_notice("ellFindEntry() failed, ani(%d:%d)",
          brgKey.oid, brgKey.meId);
    }
    else
    {
        configState = brgEntryP->omciNewConfigB;
    }

    return configState;
}

void omciDm_setBrgEntryConfigState(UINT16 brgOid, UINT16 brgMeId,
  UBOOL8 configInd)
{
    OmciDmBrgCfgEntry *brgEntryP = NULL;
    OmciObjKey brgKey = {0};

    brgKey.oid = brgOid;
    brgKey.meId = brgMeId;
    brgEntryP = (OmciDmBrgCfgEntry*)ellFindEntry(&dmBrgLL, (void*)&brgKey);
    if (brgEntryP == NULL)
    {
        omciLog_notice("ellFindEntry() failed, ani(%d:%d)",
          brgKey.oid, brgKey.meId);
    }
    else
    {
        brgEntryP->omciNewConfigB = configInd;
    }
}

void omciDm_incBrgEntryUniRefCnt(UINT16 brgOid, UINT16 brgMeId)
{
    OmciDmBrgCfgEntry *brgEntryP = NULL;
    OmciObjKey brgKey = {0};

    brgKey.oid = brgOid;
    brgKey.meId = brgMeId;
    brgEntryP = (OmciDmBrgCfgEntry*)ellFindEntry(&dmBrgLL, (void*)&brgKey);
    if (brgEntryP == NULL)
    {
        omciLog_notice("ellFindEntry() failed, ani(%d:%d)",
          brgKey.oid, brgKey.meId);
    }
    else
    {
        brgEntryP->uniRefCnt++;
    }
}

void omciDm_decBrgEntryUniRefCnt(UINT16 brgOid, UINT16 brgMeId)
{
    OmciDmBrgCfgEntry *brgEntryP = NULL;
    OmciObjKey brgKey = {0};

    brgKey.oid = brgOid;
    brgKey.meId = brgMeId;
    brgEntryP = (OmciDmBrgCfgEntry*)ellFindEntry(&dmBrgLL, (void*)&brgKey);
    if (brgEntryP == NULL)
    {
        omciLog_notice("ellFindEntry() failed, ani(%d:%d)",
          brgKey.oid, brgKey.meId);
    }
    else
    {
        if (brgEntryP->uniRefCnt > 0)
        {
            brgEntryP->uniRefCnt--;
        }
        else
        {
            omciLog_error("uniRefCnt underflow, brg(%d:%d)",
              brgOid, brgMeId);
        }
    }
}

UINT16 omciDm_getBrgEntryUniRefCnt(UINT16 brgOid, UINT16 brgMeId)
{
    OmciDmBrgCfgEntry *brgEntryP = NULL;
    OmciObjKey brgKey = {0};
    UINT16 refCnt = 0;

    brgKey.oid = brgOid;
    brgKey.meId = brgMeId;
    brgEntryP = (OmciDmBrgCfgEntry*)ellFindEntry(&dmBrgLL, (void*)&brgKey);
    if (brgEntryP == NULL)
    {
        omciLog_notice("ellFindEntry() failed, ani(%d:%d)",
          brgKey.oid, brgKey.meId);
    }
    else
    {
        refCnt = brgEntryP->uniRefCnt;
    }

    return refCnt;
}

void omciDm_clearBrgListConfigState(void)
{
    ellIterateList(&dmBrgLL, brgLListClearConfigStateEntryCb, NULL, 0);
}

void omciDm_removeAllBrgEntries(void)
{
    ellIterateList(&dmBrgLL, brgLListRemoveEntryCb, NULL, 1);
}

void omciDm_dumpBrgList(void)
{
    if (ELL_GET_COUNT(dmBrgLL) == 0)
    {
        return;
    }

    dmPrintf("-----------------------------------------------------\n");
    dmPrintf("MAC bridge:\n\n");
    ellIterateList(&dmBrgLL, brgLListPrintEntryCb, NULL, 0);
    dmPrintf("\n");
}

/* The following functions handle the bridge internal index table. */

void omciDm_dumpFreeBrgIdPool(void)
{
    resArrayTraversePrint(&dmFreeBrgIdxTbl);
}

void omciDm_initFreeBrgIdxPool(void)
{
    resArrayInit(&dmFreeBrgIdxTbl, OMCI_BRGID_POOL_MAX);
}

void omciDm_deleteFreeBrgIdxPool(void)
{
    resArrayDestroy(&dmFreeBrgIdxTbl);
}

int omciDm_allocBrgIdx(void)
{
    return allocResourceId(&dmFreeBrgIdxTbl);
}

void omciDm_freeBrgIdx(int brgIdx)
{
    freeResourceId(&dmFreeBrgIdxTbl, brgIdx);
}

/*
 * The following functions handle the GEM port list. One GEM may have one
 * or more associated UNI ports.
 */

static void gemLListPrintEntryCb(COMMON_ELL_ENTRY *entryP,
  void *dataP __attribute__((unused)))
{
    OmciDmGemEntry *gemEntryP = (OmciDmGemEntry*)entryP;
    UINT32 *countP = (UINT32*)dataP;

    if (((gemEntryP->gemPhyInfo.gemPortType == OMCI_SERVICE_UNICAST) &&
      (gemEntryP->usPQId == OMCI_QID_NOT_EXIST)) ||
      (gemEntryP->dsPQId == OMCI_QID_NOT_EXIST))
    {
        (*countP)++;
    }

    dmPrintf("%-8d %-4d %6d %6d %5s (%d,%d,%d) %d\n",
      gemEntryP->meId, gemEntryP->drvIdx,
      gemEntryP->usPQId, gemEntryP->dsPQId,
      gemPortTypeName[gemEntryP->gemPhyInfo.gemPortType],
      gemEntryP->gemAniInfo.omciAniCfg.hasDscpToPbit,
      gemEntryP->gemAniInfo.omciAniCfg.hasPbits,
      gemEntryP->gemAniInfo.omciAniCfg.hasTciFilter,
      gemEntryP->gemPalInfo.isDsGemRuleCreated);
}

static void gemLListRemoveEntryCb(COMMON_ELL_ENTRY *entryP,
  void *usrDataP __attribute__((unused)))
{
    OmciDmGemEntry *dmGemEntryP = NULL;

    dmGemEntryP = (OmciDmGemEntry*)entryP;
    if (!BCM_COMMON_LL_IS_EMPTY(&(dmGemEntryP->linkedUniPairs.list)))
    {
        ellIterateList(&(dmGemEntryP->linkedUniPairs),
          gemUniLListRemoveEntryCb, NULL, 1);
    }
    if (!BCM_COMMON_LL_IS_EMPTY(&(dmGemEntryP->linkedGemDevIfs.list)))
    {
        ellIterateList(&(dmGemEntryP->linkedGemDevIfs),
          gemDevIfLListRemoveEntryCb, NULL, 1);
    }
    omciMem_free(entryP);
}

static void gemUniLListRemoveEntryCb(COMMON_ELL_ENTRY *entryP,
  void *usrDataP __attribute__((unused)))
{
    OmciDmUniEntry *uniEntryP = NULL;

    if (entryP != NULL)
    {
        uniEntryP = (OmciDmUniEntry*)entryP;
        decUniGemRefCnt(uniEntryP->uniKey.uniOid, uniEntryP->uniKey.uniMeId);
        omciMem_free(entryP);
    }
}

static void gemDevIfLListRemoveEntryCb(COMMON_ELL_ENTRY *entryP,
  void *usrDataP __attribute__((unused)))
{
    if (entryP != NULL)
    {
        omciMem_free(entryP);
    }
}

static void printGemUniInfo(OmciDmGemUniPairInfo *infoP)
{
    DMPRINTF_GEMUNI_INFO(infoP);
}

void omciDm_addGemEntryWithGemType(UINT16 meId, UINT16 drvIdx, UINT16 usPQId,
  UINT16 dsPQId, GemPortType_t gemPortType)
{
    OmciDmGemEntry *gemEntryP = NULL;
    COMMON_ELL_ENTRY *entryP = NULL;

    gemEntryP = omciMem_alloc(sizeof(OmciDmGemEntry));
    if (gemEntryP == NULL)
    {
        omciLog_error("omciMem_alloc() failed, meId=%d", meId);
        return;
    }

    gemEntryP->meId = meId;
    gemEntryP->drvIdx = drvIdx;
    gemEntryP->usPQId = usPQId;
    gemEntryP->dsPQId = dsPQId;

    gemEntryP->gemPhyInfo.phyId = drvIdx;
    gemEntryP->gemPhyInfo.phyType = OMCI_PHY_GPON;
    gemEntryP->gemPhyInfo.gemPortType = gemPortType;

    entryP = ellAddEntry(&dmGemLL, (COMMON_ELL_ENTRY*)gemEntryP);
    if (entryP != NULL)
    {
        if (entryP == (COMMON_ELL_ENTRY*)gemEntryP)
        {
            ellInit(&(gemEntryP->linkedUniPairs), sizeof(OmciDmUniKey));
            ellInit(&(gemEntryP->linkedGemDevIfs), OMCI_IFNAME_LEN);
        }
        else
        {
            omciLog_notice("ellAddEntry() duplicated entry, meId=%d", meId);
            omciMem_free(gemEntryP);
        }
    }
    else
    {
        omciLog_error("ellAddEntry() failed, meId=%d", meId);
        omciMem_free(gemEntryP);
    }
}

void omciDm_removeGemEntry(UINT16 meId)
{
    OmciDmGemEntry *gemEntryP = NULL;

    gemEntryP = (OmciDmGemEntry*)ellRemoveEntry(&dmGemLL, &meId);
    if (gemEntryP != NULL)
    {
        /* Remove all linked pairs. */
        gemLListRemoveEntryCb((COMMON_ELL_ENTRY*)gemEntryP, NULL);
    }
    else
    {
        omciLog_error("ellRemoveEntry() failed, meId=%d", meId);
    }
}

CmsRet omciDm_findGemEntry(UINT16 gemMeId, UINT16 *drvIdxP,
  UINT16 *usQIdP, UINT16 *dsQIdP)
{
    OmciDmGemEntry *gemEntryP = NULL;

    gemEntryP = (OmciDmGemEntry*)ellFindEntry(&dmGemLL, &gemMeId);
    if (gemEntryP == NULL)
    {
        omciLog_error("ellFindEntry() failed, gemMeId=%d", gemMeId);
        return CMSRET_OBJECT_NOT_FOUND;
    }

    *drvIdxP = gemEntryP->drvIdx;
    *usQIdP = gemEntryP->usPQId;
    *dsQIdP = gemEntryP->dsPQId;
    return CMSRET_SUCCESS;
}

void omciDm_setGemType(UINT16 gemMeId, GemPortType_t gemPortType)
{
    OmciDmGemEntry *gemEntryP = NULL;

    gemEntryP = (OmciDmGemEntry*)ellFindEntry(&dmGemLL, &gemMeId);
    if (gemEntryP == NULL)
    {
        omciLog_error("ellFindEntry() failed, gemMeId=%d", gemMeId);
        return;
    }

    gemEntryP->gemPhyInfo.gemPortType = gemPortType;
}

void omciDm_setGemDsRuleConfigedState(UINT16 gemMeId, UBOOL8 configInd)
{
    OmciDmGemEntry *gemEntryP = NULL;

    gemEntryP = (OmciDmGemEntry*)ellFindEntry(&dmGemLL, &gemMeId);
    if (gemEntryP == NULL)
    {
        omciLog_error("ellFindEntry() failed, gemMeId=%d", gemMeId);
        return;
    }

    gemEntryP->gemPalInfo.isDsGemRuleCreated = configInd;
}

UBOOL8 omciDm_getGemDsRuleConfigedState(UINT16 gemMeId)
{
    OmciDmGemEntry *gemEntryP = NULL;

    gemEntryP = (OmciDmGemEntry*)ellFindEntry(&dmGemLL, &gemMeId);
    if (gemEntryP == NULL)
    {
        omciLog_error("ellFindEntry() failed, gemMeId=%d", gemMeId);
        return FALSE;
    }

    return (gemEntryP->gemPalInfo.isDsGemRuleCreated);
}

void omciDm_setGemPhyInfo(UINT16 gemMeId, OmciPhyInfo_t *gemPhyInfoP)
{
    OmciDmGemEntry *gemEntryP = NULL;

    gemEntryP = (OmciDmGemEntry*)ellFindEntry(&dmGemLL, &gemMeId);
    if (gemEntryP == NULL)
    {
        omciLog_error("ellFindEntry() failed, gemMeId=%d", gemMeId);
        return;
    }

    memcpy(&gemEntryP->gemPhyInfo, gemPhyInfoP, sizeof(OmciPhyInfo_t));
}

CmsRet omciDm_getGemPhyInfo(UINT16 gemMeId, OmciPhyInfo_t *gemPhyInfoP)
{
    OmciDmGemEntry *gemEntryP = NULL;

    gemEntryP = (OmciDmGemEntry*)ellFindEntry(&dmGemLL, &gemMeId);
    if (gemEntryP == NULL)
    {
        omciLog_error("ellFindEntry() failed, gemMeId=%d", gemMeId);
        return CMSRET_OBJECT_NOT_FOUND;
    }

    memcpy(gemPhyInfoP, &gemEntryP->gemPhyInfo, sizeof(OmciPhyInfo_t));
    return CMSRET_SUCCESS;
}

void omciDm_setGemAniInfo(UINT16 gemMeId, OmciAniInfo_t *gemAniInfoP)
{
    OmciDmGemEntry *gemEntryP = NULL;

    gemEntryP = (OmciDmGemEntry*)ellFindEntry(&dmGemLL, &gemMeId);
    if (gemEntryP == NULL)
    {
        omciLog_error("ellFindEntry() failed, gemMeId=%d", gemMeId);
        return;
    }

    memcpy(&gemEntryP->gemAniInfo, gemAniInfoP, sizeof(OmciAniInfo_t));
}

CmsRet omciDm_getGemAniInfo(UINT16 gemMeId, OmciAniInfo_t *gemAniInfoP)
{
    OmciDmGemEntry *gemEntryP = NULL;

    gemEntryP = (OmciDmGemEntry*)ellFindEntry(&dmGemLL, &gemMeId);
    if (gemEntryP == NULL)
    {
        omciLog_error("ellFindEntry() failed, gemMeId=%d", gemMeId);
        return CMSRET_OBJECT_NOT_FOUND;
    }

    memcpy(gemAniInfoP, &gemEntryP->gemAniInfo, sizeof(OmciAniInfo_t));
    return CMSRET_SUCCESS;
}

UBOOL8 omciDm_getGemPortIdxUsQid(UINT16 gemDrvIdx, UINT16 *usQIdP)
{
    OmciDmGemEntry *gemEntryP = NULL;
    UBOOL8 found = FALSE;

    gemEntryP = BCM_COMMON_LL_GET_HEAD(dmGemLL.list);
    while (gemEntryP)
    {
        if (gemEntryP->drvIdx == gemDrvIdx)
        {
            *usQIdP = gemEntryP->usPQId;
            found = TRUE;
            break;
        }
        gemEntryP = BCM_COMMON_LL_GET_NEXT(gemEntryP);
    };

    return found;
}

UBOOL8 omciDm_getGemPortIdxDsQid(UINT16 gemDrvIdx, UINT16 *dsQIdP)
{
    OmciDmGemEntry *gemEntryP = NULL;
    UBOOL8 found = FALSE;

    gemEntryP = BCM_COMMON_LL_GET_HEAD(dmGemLL.list);
    while (gemEntryP)
    {
        if (gemEntryP->drvIdx == gemDrvIdx)
        {
            *dsQIdP = gemEntryP->dsPQId;
            found = TRUE;
            break;
        }
        gemEntryP = BCM_COMMON_LL_GET_NEXT(gemEntryP);
    };

    return found;
}

void omciDm_dumpGemList(void)
{
    UINT32 count = 0;
    OMCI_INSIGHT_PROBE_CALLBACK omciInsightProbeCbFunc =
      getOmciInsightProbeCbFunc();

    if (ELL_GET_COUNT(dmGemLL) == 0)
    {
        return;
    }

    dmPrintf("-----------------------------------------------------\n");
    dmPrintf("GEM port config (D2P:DSCP2PBIT, M:hasPbits, P:hasTciFilter):\n\n");
    dmPrintf("GEM MEID IDX  UsPQId DsPQId TYPE  D2P,M,P DSCFG\n");
    dmPrintf("-------- ---- ------ ------ ----- ------- -----\n");
    ellIterateList(&dmGemLL, gemLListPrintEntryCb, &count, 0);

    /* OMCI Insight. */
    if ((omciInsightProbeCbFunc != NULL) && (count != 0))
    {
        OmciObjKey rObjKey = {0};
        OmciIssueData issueData = {0};

        setOidMeIdKey(rObjKey, MDMOID_GEM_PORT_NETWORK_CTP,
          (UINT16)OMCI_DONT_CARE);
        issueData.data32 = count;
        omciInsightProbeCbFunc(&rObjKey, OMCI_ISSUE_GEMINVALIDPQ, &issueData);
    }

    dmPrintf("\n");
}

UINT32 omciDm_getGemRefCnt(void)
{
    return ELL_GET_COUNT(dmGemLL);
}

void omciDm_addGemUniPair(UINT16 gemMeId, UINT16 uniOid, UINT16 uniMeId,
  OmciDmVlanIfNames *aniVlanIfNames, OmciDmVlanIfNames *uniVlanIfNames,
  UINT16 brgOid, UINT16 brgMeId, OmciMapFilterModelType type)
{
    OmciDmGemEntry *gemEntryP = NULL;
    OmciDmUniEntry *uniEntryP = NULL;
    COMMON_ELL_ENTRY *entryP = NULL;

    gemEntryP = (OmciDmGemEntry*)ellFindEntry(&dmGemLL, &gemMeId);
    if (gemEntryP == NULL)
    {
        omciLog_error("ellFindEntry() failed, gemMeId=%d", gemMeId);
        return;
    }

    uniEntryP = (OmciDmUniEntry*)omciMem_alloc(sizeof(OmciDmUniEntry));
    if (uniEntryP == NULL)
    {
        omciLog_error("omciMem_alloc() failed");
        return;
    }

    OMCIDM_SET_UNI_ENTRY(uniEntryP, aniVlanIfNames, uniVlanIfNames,
      brgOid, brgMeId, uniOid, uniMeId, type);

    entryP = ellAddEntry(&gemEntryP->linkedUniPairs,
      (COMMON_ELL_ENTRY*)uniEntryP);
    if (entryP == NULL)
    {
        omciLog_error("ellAddEntry() failed");
        OMCILOG_ERROR_UNI_KEY(uniEntryP->uniKey);
        omciMem_free(uniEntryP);
    }
    else if (entryP != (COMMON_ELL_ENTRY*)uniEntryP)
    {
        omciLog_notice("ellAddEntry() duplicated entry");
        omciMem_free(uniEntryP);
    }
    else
    {
        incUniGemRefCnt(uniOid, uniMeId);
    }
}

void omciDm_removeGemUniPair(UINT16 gemMeId, UINT16 uniOid, UINT16 uniMeId)
{
    OmciDmGemEntry *gemEntryP = NULL;
    OmciDmUniEntry *uniEntryP = NULL;
    OmciDmUniKey uniKey = {0};

    gemEntryP = (OmciDmGemEntry*)ellFindEntry(&dmGemLL, &gemMeId);
    if (gemEntryP == NULL)
    {
        omciLog_error("ellFindEntry() failed, gemMeId=%d", gemMeId);
        return;
    }

    uniKey.uniOid = uniOid;
    uniKey.uniMeId = uniMeId;
    uniEntryP = (OmciDmUniEntry*)ellRemoveEntry(&gemEntryP->linkedUniPairs,
      (void*)&uniKey);
    if (uniEntryP != NULL)
    {
        omciMem_free(uniEntryP);
        decUniGemRefCnt(uniOid, uniMeId);
    }
    else
    {
        omciLog_notice("ellRemoveEntry() failed");
        OMCILOG_ERROR_UNI_KEY(uniKey);
    }
}

void omciDm_updateGemUniPairPalInfo(UINT16 gemMeId, UINT16 uniOid,
  UINT16 uniMeId, OmciAniUniPalInfo *palAniInfoP)
{
    OmciDmGemEntry *gemEntryP = NULL;
    OmciDmUniEntry *uniEntryP = NULL;
    OmciDmUniKey uniKey = {0};

    gemEntryP = (OmciDmGemEntry*)ellFindEntry(&dmGemLL, &gemMeId);
    if (gemEntryP == NULL)
    {
        omciLog_error("ellFindEntry() failed, gemMeId=%d", gemMeId);
        return;
    }

    uniKey.uniOid = uniOid;
    uniKey.uniMeId = uniMeId;
    uniEntryP = (OmciDmUniEntry*)ellFindEntry(&gemEntryP->linkedUniPairs,
      (void*)&uniKey);
    if (uniEntryP != NULL)
    {
        uniEntryP->palAniInfo.numOfDsRules = palAniInfoP->numOfDsRules;
        uniEntryP->palAniInfo.numOfDefDsRules = palAniInfoP->numOfDefDsRules;
    }
    else
    {
        omciLog_error("ellFindEntry() failed, gemMeId=%d", gemMeId);
    }
}

CmsRet omciDm_getGemUniPairPalInfo(UINT16 gemMeId, UINT16 uniOid,
  UINT16 uniMeId, OmciAniUniPalInfo *palAniInfoP)
{
    OmciDmGemEntry *gemEntryP = NULL;
    OmciDmUniEntry *uniEntryP = NULL;
    OmciDmUniKey uniKey = {0};
    CmsRet ret = CMSRET_OBJECT_NOT_FOUND;

    gemEntryP = (OmciDmGemEntry*)ellFindEntry(&dmGemLL, &gemMeId);
    if (gemEntryP == NULL)
    {
        omciLog_error("ellFindEntry() failed, gemMeId=%d", gemMeId);
        return ret;
    }

    uniKey.uniOid = uniOid;
    uniKey.uniMeId = uniMeId;
    uniEntryP = (OmciDmUniEntry*)ellFindEntry(&gemEntryP->linkedUniPairs,
      (void*)&uniKey);
    if (uniEntryP != NULL)
    {
        palAniInfoP->numOfDsRules = uniEntryP->palAniInfo.numOfDsRules;
        palAniInfoP->numOfDefDsRules = uniEntryP->palAniInfo.numOfDefDsRules;
        ret = CMSRET_SUCCESS;
    }
    else
    {
        /*
         * Not a real issue, as the pair does not exist before
         * the first time configuration is completed.
         */
        omciLog_debug("ellFindEntry() failed, gemMeId=%d", gemMeId);
    }

    return ret;
}

void omciDm_traverseGemUniLList(GEMUNIPAIR_CB actionP)
{
    OmciDmGemEntry *gemEntryP = NULL;
    OmciDmUniEntry *uniEntryP = NULL;
    OmciDmGemUniPairInfo info = {0};

    gemEntryP = BCM_COMMON_LL_GET_HEAD(dmGemLL.list);
    while (gemEntryP)
    {
        if (!BCM_COMMON_LL_IS_EMPTY(&(gemEntryP->linkedUniPairs.list)))
        {
            uniEntryP = BCM_COMMON_LL_GET_HEAD(gemEntryP->linkedUniPairs.list);
            while (uniEntryP)
            {
                if (actionP != NULL)
                {
                    OMCIDM_SET_UNI_INFO(info, gemEntryP, uniEntryP);
                    actionP(&info);
                }
                uniEntryP = BCM_COMMON_LL_GET_NEXT(uniEntryP);
            };
        }
        gemEntryP = BCM_COMMON_LL_GET_NEXT(gemEntryP);
    };
}

UINT32 omciDm_travCompActGemUniLList(GEMUNIPAIR_ACT actFuncP,
  GEMUNIPAIR_CMP cmpFuncP, void *ctxP)
{
    OmciDmGemEntry *gemEntryP = NULL;
    OmciDmUniEntry *uniEntryP = NULL;
    OmciDmGemUniPairInfo info = {0};
    UINT32 matchedCount = 0;
    UBOOL8 found = FALSE;
    UBOOL8 keepgoing = TRUE;

    gemEntryP = BCM_COMMON_LL_GET_HEAD(dmGemLL.list);
    while (gemEntryP && keepgoing)
    {
        if (!BCM_COMMON_LL_IS_EMPTY(&(gemEntryP->linkedUniPairs.list)))
        {
            uniEntryP = BCM_COMMON_LL_GET_HEAD(gemEntryP->linkedUniPairs.list);
            while (uniEntryP && keepgoing)
            {
                OMCIDM_SET_UNI_INFO(info, gemEntryP, uniEntryP);
                found = (cmpFuncP != NULL) ? cmpFuncP(&info, ctxP) : TRUE;
                if (found == TRUE)
                {
                    matchedCount++;
                    if (actFuncP != NULL)
                    {
                        keepgoing = actFuncP(&info, ctxP);
                    }
                }
                uniEntryP = BCM_COMMON_LL_GET_NEXT(uniEntryP);
            };
        }
        gemEntryP = BCM_COMMON_LL_GET_NEXT(gemEntryP);
    };

    return matchedCount;
}

UINT32 omciDm_travCompActGemUniLListByGem(UINT16 gemMeId,
  GEMUNIPAIR_ACT actFuncP, GEMUNIPAIR_CMP cmpFuncP, void *ctxP)
{
    OmciDmGemEntry *gemEntryP = NULL;
    OmciDmUniEntry *uniEntryP = NULL;
    OmciDmGemUniPairInfo info = {0};
    UINT32 matchedCount = 0;
    UBOOL8 found = FALSE;
    UBOOL8 keepgoing = TRUE;

    gemEntryP = (OmciDmGemEntry*)ellFindEntry(&dmGemLL, &gemMeId);
    if (gemEntryP == NULL)
    {
        omciLog_error("ellFindEntry() failed, gemMeId=%d", gemMeId);
        return matchedCount;
    }

    if (!BCM_COMMON_LL_IS_EMPTY(&(gemEntryP->linkedUniPairs.list)))
    {
        uniEntryP = BCM_COMMON_LL_GET_HEAD(gemEntryP->linkedUniPairs.list);
        while (uniEntryP && keepgoing)
        {
            OMCIDM_SET_UNI_INFO(info, gemEntryP, uniEntryP);
            found = (cmpFuncP != NULL) ? cmpFuncP(&info, ctxP) : TRUE;
            if (found == TRUE)
            {
                matchedCount++;
                if (actFuncP != NULL)
                {
                    keepgoing = actFuncP(&info, ctxP);
                }
            }
            uniEntryP = BCM_COMMON_LL_GET_NEXT(uniEntryP);
        };
    }

    return matchedCount;
}

void omciDm_dumpGemUniList(void)
{
    if (ELL_GET_COUNT(dmGemLL) == 0)
    {
        return;
    }

    dmPrintf("-----------------------------------------------------\n");
    dmPrintf("GEM port, index and UNI association:\n\n");
    dmPrintf("GEM MEID IDX  Brg(O,ME)     Uni(O,ME)   "
      "Type  ANI (DEV    VLAN)  UNI (DEV     VLAN)\n");
    dmPrintf("-------- ---- ------------------------- "
      "----- -------- --------  -------- --------\n");

    omciDm_traverseGemUniLList(printGemUniInfo);
    dmPrintf("\n");
}

/* Functions related to ANI interfaces created on GPON_DEF_IFNAME. */

static void printGemDevInfo(OmciDmGemDevIfInfo *infoP)
{
    dmPrintf("%-8d %-4d %-10.10s\n",
      infoP->gemMeId, infoP->gemDrvIdx, infoP->devInterface);
}

void omciDm_traverseGemDevLList(GEMDEVIF_CB actionP)
{
    OmciDmGemEntry *gemEntryP = NULL;
    OmciDmGemDevInterface *ifEntryP = NULL;
    OmciDmGemDevIfInfo info = {0};

    gemEntryP = BCM_COMMON_LL_GET_HEAD(dmGemLL.list);
    while (gemEntryP)
    {
        if (!BCM_COMMON_LL_IS_EMPTY(&(gemEntryP->linkedGemDevIfs.list)))
        {
            ifEntryP = BCM_COMMON_LL_GET_HEAD(gemEntryP->linkedGemDevIfs.list);
            while (ifEntryP)
            {
                if (actionP != NULL)
                {
                    OMCIDM_SET_GEM_DEVIF_INFO(info, gemEntryP, ifEntryP);
                    actionP(&info);
                }

                ifEntryP = BCM_COMMON_LL_GET_NEXT(ifEntryP);
            };
        }
        gemEntryP = BCM_COMMON_LL_GET_NEXT(gemEntryP);
    };
}

void omciDm_addGemDevInterface(UINT16 gemMeId, char *devInterface)
{
    OmciDmGemEntry *gemEntryP = NULL;
    OmciDmGemDevInterface *ifEntryP = NULL;
    COMMON_ELL_ENTRY *entryP = NULL;

    if (devInterface == NULL)
    {
        omciLog_error("Invalid devInterface");
        return;
    }

    gemEntryP = (OmciDmGemEntry*)ellFindEntry(&dmGemLL, &gemMeId);
    if (gemEntryP == NULL)
    {
        omciLog_error("ellFindEntry() failed, gemMeId=%d", gemMeId);
        return;
    }

    ifEntryP = (OmciDmGemDevInterface*)omciMem_alloc(sizeof(OmciDmGemDevInterface));
    if (ifEntryP == NULL)
    {
        omciLog_error("omciMem_alloc() failed");
        return;
    }

    snprintf(ifEntryP->devInterface, sizeof(ifEntryP->devInterface),
      "%s", devInterface);

    entryP = ellAddEntry(&gemEntryP->linkedGemDevIfs,
      (COMMON_ELL_ENTRY*)ifEntryP);
    if (entryP == NULL)
    {
        omciLog_error("ellAddEntry() failed %s", devInterface);
        omciMem_free(ifEntryP);
    }
    else if (entryP != (COMMON_ELL_ENTRY*)ifEntryP)
    {
        omciLog_notice("ellAddEntry() duplicated entry");
        omciMem_free(ifEntryP);
    }
}

void omciDm_removeGemDevInterface(UINT16 gemMeId, char *devInterface)
{
    OmciDmGemEntry *gemEntryP = NULL;
    OmciDmGemDevInterface *ifEntryP = NULL;
    char ifKey[OMCI_IFNAME_LEN] = {0};

    if (devInterface == NULL)
    {
        omciLog_error("Invalid devInterface");
        return;
    }

    gemEntryP = (OmciDmGemEntry*)ellFindEntry(&dmGemLL, &gemMeId);
    if (gemEntryP == NULL)
    {
        omciLog_error("ellFindEntry() failed, gemMeId=%d", gemMeId);
        return;
    }

    snprintf(ifKey, sizeof(ifKey), "%s", devInterface);
    ifEntryP = (OmciDmGemDevInterface*)ellRemoveEntry(&gemEntryP->linkedGemDevIfs,
      (void*)&ifKey);
    if (ifEntryP != NULL)
    {
        omciMem_free(ifEntryP);
    }
    else
    {
        omciLog_error("ellRemoveEntry() failed, %s", devInterface);
    }
}

CmsRet omciDm_getGemDevInterface(UINT16 gemMeId, char *devInterface)
{
    OmciDmGemEntry *gemEntryP = NULL;
    OmciDmGemDevInterface *ifEntryP = NULL;
    char ifKey[OMCI_IFNAME_LEN] = {0};

    if (devInterface == NULL)
    {
        omciLog_error("Invalid devInterface");
        return CMSRET_INVALID_ARGUMENTS;
    }

    gemEntryP = (OmciDmGemEntry*)ellFindEntry(&dmGemLL, &gemMeId);
    if (gemEntryP == NULL)
    {
        omciLog_error("ellFindEntry() failed, gemMeId=%d", gemMeId);
        return CMSRET_OBJECT_NOT_FOUND;
    }

    snprintf(ifKey, sizeof(ifKey), "%s", devInterface);
    ifEntryP = (OmciDmGemDevInterface*)ellFindEntry(&gemEntryP->linkedGemDevIfs,
      (void*)&ifKey);
    if (ifEntryP == NULL)
    {
        omciLog_notice("ellFindEntry() failed, gemMeId=%d, devInterface=%s",
          gemMeId, devInterface);
        return CMSRET_OBJECT_NOT_FOUND;
    }

    return CMSRET_SUCCESS;
}

void omciDm_dumpGemDevInterfaceList(void)
{
    if (ELL_GET_COUNT(dmGemLL) == 0)
    {
        return;
    }

    dmPrintf("-----------------------------------------------------\n");
    dmPrintf("Interfaces on %s:\n\n", GPON_DEF_IFNAME);
    dmPrintf("GEM MEID IDX  DEV\n");
    dmPrintf("-------- ---- ----------\n");

    omciDm_traverseGemDevLList(printGemDevInfo);

    dmPrintf("\n");
}

/* The following functions handle the VLAN flow interface pair list. */

static void dmVlanFlowIfPairLListRemoveEntryCb(COMMON_ELL_ENTRY *entryP,
  void *usrDataP)
{
    OmciDmVlanFlowIfPairEntry *ifPairEntryP = NULL;
    VLANIFPAIR_CB actionP = NULL;

    ifPairEntryP = (OmciDmVlanFlowIfPairEntry*)entryP;
    actionP = (VLANIFPAIR_CB)usrDataP;
    if (actionP != NULL)
    {
        omciLog_notice("ifPair(%s, %s)",
          ifPairEntryP->pair.rxIf, ifPairEntryP->pair.txIf);
        actionP(&ifPairEntryP->pair);
    }

    omciMem_free(entryP);
}

static void vlanFlowIfPairLListPrintEntryCb(COMMON_ELL_ENTRY *entryP,
  void *dataP __attribute__((unused)))
{
    OmciDmVlanFlowIfPairEntry *ifPairEntryP = NULL;

    ifPairEntryP = (OmciDmVlanFlowIfPairEntry*)entryP;
    dmPrintf("rxIf=%s, txIf=%s\n",
      ifPairEntryP->pair.rxIf, ifPairEntryP->pair.txIf);
}

void omciDm_addVlanFlowIfPair(char *rxIfP, char *txIfP)
{
    OmciDmVlanFlowIfPairEntry *ifPairEntryP = NULL;
    COMMON_ELL_ENTRY *entryP = NULL;

    if ((rxIfP == NULL) || (txIfP == NULL))
    {
        omciLog_error("Invalid parameters, rxIf=%p, txIf=%p",
          rxIfP, txIfP);
        return;
    }

    ifPairEntryP = (OmciDmVlanFlowIfPairEntry*)omciMem_alloc(
      sizeof(OmciDmVlanFlowIfPairEntry));
    if (ifPairEntryP == NULL)
    {
        omciLog_error("omciMem_alloc() failed, rxIf=%s, txIf=%s", rxIfP, txIfP);
        return;
    }

    omciUtl_strncpy(ifPairEntryP->pair.rxIf, rxIfP, OMCI_IFNAME_LEN);
    omciUtl_strncpy(ifPairEntryP->pair.txIf, txIfP, OMCI_IFNAME_LEN);

    entryP = ellAddEntry(&dmVlanFlowIfPairLL, (COMMON_ELL_ENTRY*)ifPairEntryP);
    if (entryP == NULL)
    {
        omciLog_error("ellAddEntry() failed, rxIf=%s, txIf=%s", rxIfP, txIfP);
        omciMem_free(ifPairEntryP);
    }
    else if (entryP != (COMMON_ELL_ENTRY*)ifPairEntryP)
    {
        omciLog_notice("ellAddEntry() duplicated entry, rxIf=%s, txIf=%s",
          rxIfP, txIfP);
        omciMem_free(ifPairEntryP);
    }
}

void omciDm_removeVlanFlowIfPair(char *rxIfP, char *txIfP)
{
    OmciDmVlanFlowIfPairEntry *ifPairEntryP = NULL;
    OmciAniUniIfPair pairKey = {0};

    if ((rxIfP == NULL) || (txIfP == NULL))
    {
        omciLog_error("Invalid parameters, rxIf=%p, txIf=%p",
          rxIfP, txIfP);
        return;
    }

    memset(&pairKey, 0x0, sizeof(OmciAniUniIfPair));
    omciUtl_strncpy(pairKey.rxIf, rxIfP, OMCI_IFNAME_LEN);
    omciUtl_strncpy(pairKey.txIf, txIfP, OMCI_IFNAME_LEN);
    ifPairEntryP = (OmciDmVlanFlowIfPairEntry*)ellRemoveEntry(
      &dmVlanFlowIfPairLL, (void*)&pairKey);
    if (ifPairEntryP != NULL)
    {
        omciMem_free(ifPairEntryP);
    }
    else
    {
        omciLog_error("ellRemoveEntry() failed, rxIf=%s, txIf=%s",
          rxIfP, txIfP);
    }
}

void omciDm_traverseSavedVlanFlowIfPair(VLANIFPAIR_CB actionP)
{
    ellIterateList(&dmVlanFlowIfPairLL, dmVlanFlowIfPairLListRemoveEntryCb,
      actionP, 1);
}

void omciDm_dumpVlanFlowIfPair(void)
{
    if (ELL_GET_COUNT(dmVlanFlowIfPairLL) == 0)
    {
        return;
    }

    dmPrintf("\nVLAN flow interface pair list: keyLen=%d, count=%d\n",
      dmVlanFlowIfPairLL.keyLen, dmVlanFlowIfPairLL.count);
    ellIterateList(&dmVlanFlowIfPairLL, vlanFlowIfPairLListPrintEntryCb,
      NULL, 0);
    dmPrintf("\n");
}

UINT32 omciDm_getVlanFlowIfPairCount(void)
{
    return dmVlanFlowIfPairLL.count;
}

/* The following functions handle hardware queues configured for T-CONT. */

void omciDm_resetTcontHwQRefCnt(UINT32 tcontIdx)
{
    if (tcontIdx >= OMCI_TCONT_MAX)
    {
        omciLog_error("Invalid tcontIdx %d", tcontIdx);
    }
    else
    {
        tcontHwQRefCnt[tcontIdx] = 0;
    }
}

void omciDm_initTcontHwQRefCnt(void)
{
    UINT32 idx;

    for (idx = 0; idx < OMCI_TCONT_MAX; idx++)
    {
        omciDm_resetTcontHwQRefCnt(idx);
    }
}

void omciDm_incTcontHwQRefCnt(UINT32 tcontIdx)
{
    if (tcontIdx >= OMCI_TCONT_MAX)
    {
        omciLog_error("Invalid tcontIdx %d", tcontIdx);
    }
    else
    {
        tcontHwQRefCnt[tcontIdx]++;
    }
}

UINT32 omciDm_decTcontHwQRefCnt(UINT32 tcontIdx)
{
    if (tcontIdx >= OMCI_TCONT_MAX)
    {
        omciLog_error("Invalid tcontIdx %d", tcontIdx);
        return 0;
    }
    else
    {
        if (tcontHwQRefCnt[tcontIdx] > 0)
        {
            tcontHwQRefCnt[tcontIdx]--;
        }
        else
        {
            omciLog_error("tcontIdx %d refcnt already 0", tcontIdx);
        }
        return tcontHwQRefCnt[tcontIdx];
    }
}

UINT32 omciDm_getTcontHwQRefCnt(UINT32 tcontIdx)
{
    if (tcontIdx >= OMCI_TCONT_MAX)
    {
        omciLog_error("Invalid tcontIdx %d", tcontIdx);
        return 0;
    }
    else
    {
        return tcontHwQRefCnt[tcontIdx];
    }
}

void omciDm_dumpTcontHwQRefCnt(void)
{
    UINT32 idx;

    dmPrintf("-----------------------------------------------------\n");
    dmPrintf("T-CONT hardware queue count table:\n\n");
    dmPrintf("index refcnt\n");
    dmPrintf("----- ------\n");
    for (idx = 0; idx < OMCI_TCONT_MAX; idx++)
    {
        if (tcontHwQRefCnt[idx] != 0)
        {
            dmPrintf("%-5d %6d\n", idx, tcontHwQRefCnt[idx]);
        }
    }

    dmPrintf("\n");
}

void omciDm_initAni(void)
{
    ellInit(&dmBrgLL, sizeof(OmciObjKey));
    ellInit(&dmGemLL, sizeof(UINT16));
    ellInit(&dmVlanFlowIfPairLL, sizeof(OmciAniUniIfPair));

    omciDm_initFreeBrgIdxPool();
}

#ifdef OMCI_UNITTEST_SUPPORT

void omciDm_debugBrgIdxPool(void)
{
    int i;
    int brgIdx;

    omciDm_dumpFreeBrgIdPool();

    omciDm_initFreeBrgIdxPool();

    omciDm_dumpFreeBrgIdPool();

    for (i = 0; i < OMCI_MAC_BRG_MAX; i++)
    {
        brgIdx = omciDm_allocBrgIdx();
        dmPrintf("brgIdx= %d ", brgIdx);
    }

    for (i = OMCI_MAC_BRG_MAX; i >= 0; i--)
    {
        omciDm_freeBrgIdx(i);
    }

    omciDm_dumpFreeBrgIdPool();

    omciDm_deleteFreeBrgIdxPool();
}

void omciDm_debugAni(void)
{
    UINT16 brgOid;
    UINT16 brgMeId;
    UINT16 uniOid;
    UINT16 uniMeId;
    OmciMapFilterModelType modelType = OMCI_MF_MODEL_NONE;

    ellInit(&dmGemLL, sizeof(UINT16));

    omciDm_addGemEntryWithGemType(1, 1, 0, 0, OMCI_SERVICE_UNICAST);
    omciDm_addGemEntryWithGemType(2, 2, 0, 0, OMCI_SERVICE_BROADCAST);
    omciDm_addGemEntryWithGemType(3, 3, 0, 0, OMCI_SERVICE_MULTICAST);

    brgOid = MDMOID_MAC_BRIDGE_SERVICE_PROFILE;
    brgMeId = 0x101;
    uniOid = MDMOID_PPTP_ETHERNET_UNI;
    uniMeId = 0x101;
    modelType = 2;

    omciDm_addGemUniPair(1, uniOid, uniMeId, NULL, NULL,
      brgOid, brgMeId, modelType);
    omciDm_addGemUniPair(2, uniOid, uniMeId, NULL, NULL,
      brgOid, brgMeId, modelType);
    omciDm_addGemUniPair(3, uniOid, uniMeId, NULL, NULL,
      brgOid, brgMeId, modelType);
    omciDm_addGemUniPair(4, uniOid, uniMeId, NULL, NULL,
      brgOid, brgMeId, modelType);

    omciDm_removeGemUniPair(1, uniOid, uniMeId);
    omciDm_removeGemUniPair(2, uniOid, uniMeId);
    omciDm_dumpGemUniList();

    omciDm_removeGemEntry(1);
    omciDm_removeGemEntry(2);
    omciDm_removeGemEntry(3);
}

#endif /* OMCI_UNITTEST_SUPPORT */
