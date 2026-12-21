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
*      OMCI resource data management functions.
*      It maintains the processed information from the raw OMCI data model,
*      and the cached data (information, status, etc.) related to the driver
*      and other applications. Those data is not kept in the OMCI MIB.
*      The purpose of keeping intermediate/cached data is to improve the
*      service provisioning and deletion efficiency by avoiding the repetitive
*      OMCI MIB look up.
*      The OMCI resource data may include:
*      - The flows defined in the OMCI data model.
*      - The UNIs with the indication on whether one of the MEs in the
*        ANI-UNI path has been updated.
*      - Linked MEs.
*      - WAN learning mode.
*      - Created VLAN interfaces, etc.
*      Notes:
*      - Functions in this file are expected to be data-centric and
*        self-contained. Avoid creating the dependency with other OMCI
*        modules, do not include the code related to the MIB access, ioctl,
*        messaging, and OMCI CRUD handlers, etc.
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

#define OMCI_RESID_FREE  0
#define OMCI_RESID_INUSE 1

#define OMCI_CONN_UNCONFIGURE  0

/*
 * The Linked MEs maintain the ME instance relationship in reverse order.
 * For example, an EXT VLAN ME has explicit pointer to a PPTP UNI ME, this
 * is "normal" order, and it is straightforward to find the PPTP UNI ME
 * instance from the EXT VLAN ME instance. In the OMCI data model parsing
 * process, it is often necessary to find whether/which EXT VLAN ME instance
 * a PPTP UNI ME instance is linked with, or which MAC bridge port a 802.1p
 * mapper is linked with, the linked ME list is used for this reverse lookup
 * purpose.
 * The linked MEs do not go beyond the MAC bridge (or 802.1p mapper in 1:M
 * model). In the PPTP ETH UNI case, the ETH UNI is the linker, EXT VLAN,
 * MAC bridge port (UNI), etc., are the linked MEs. It does not include
 * ANI-side 802.1p mapper or MAC bridge port as linked MEs.
 * Other examples are T-CONT (linker) and priority queue (linked),
 * priority queue (linker) and GEM port (linked).
 */
typedef struct
{
    UINT32 maxCount;
    UINT32 linkedMeCount;
    /* A variable-length table. */
    OmciObjKey linkedMe[0];
} OmciDmLinkedMe;

typedef struct
{
    BCM_COMMON_DECLARE_LL_ENTRY();
    /* Keyword must immediately follow the common LL fields. */
    OmciObjKey linker;
    OmciDmLinkedMe linkedMes;
} OmciDmLinkerMeEntry;

typedef struct
{
    /* OMCI data service provisioning status on veip. */
    UBOOL8 veipOperStatusUp;
    UBOOL8 veipOperStatusToPublish;
    /* Multicast control (IGMP/MLD) needs re-configuration. */
    UBOOL8 mcastCtrlUpdated;
} OmciDmProvInfo;


/* ---- Macro API definitions --------------------------------------------- */

#define getVeipOperStatus() \
  (omciDmProvInfo.veipOperStatusUp)
#define setVeipOperStatus(_v) \
  (omciDmProvInfo.veipOperStatusUp = (_v))
#define getVeipOperStatusToPublishFlag() \
  (omciDmProvInfo.veipOperStatusToPublish)
#define setVeipOperStatusToPublishFlag(_v) \
  (omciDmProvInfo.veipOperStatusToPublish = (_v))
#define getMcastCtrlUpdatedFlag() \
  (omciDmProvInfo.mcastCtrlUpdated)
#define setMcastCtrlUpdatedFlag(_v) \
  (omciDmProvInfo.mcastCtrlUpdated = (_v))


/* ---- Private Function Prototypes --------------------------------------- */

static void linkedMeLListPrintEntryCb(COMMON_ELL_ENTRY *entryP,
  void *dataP __attribute__((unused)));


/* ---- Private Variables ------------------------------------------------- */

/*
 * UNI may include the following non-ANI linked MEs:
 * - Simple/Extended VLAN
 * - MAC bridge port config data (UNI-side) and MAC bridge (x:P or x:MP)
 * - 802.1p mapper (1:M only)
 */
static BCM_COMMON_DECLARE_ELL(dmUniLinkedMeLL);
/* The mac bridge port list with linked MAC bridge. */
static BCM_COMMON_DECLARE_ELL(dmMacBrgPortLinkedMeLL);
/* The 802.1p mapper list with linked MAC bridge port and MAC bridge. */
static BCM_COMMON_DECLARE_ELL(dmMapperLinkedMeLL);
/* The GEM IWTP and Multicast GEM IWTP list with linked MAC bridge port. */
static BCM_COMMON_DECLARE_ELL(dmGemIwtpLinkedMeLL);
/* The GEM list with linked GEM IWTP. */
static BCM_COMMON_DECLARE_ELL(dmGemLinkedMeLL);
/* The tcont list with linked priority queues. */
static BCM_COMMON_DECLARE_ELL(dmTcontLinkedMeLL);
/* The upstream priority queue list with linked gem ports. */
static BCM_COMMON_DECLARE_ELL(dmUsPriQLinkedMeLL);

static OmciDmIpHostPrivateData ipHostPrivateData[OMCI_IP_HOST_MAX] = {0};
static OmciDmIpv6HostPrivateData ipv6HostPrivateData[OMCI_IPV6_HOST_MAX] = {0};


/* ---- Functions --------------------------------------------------------- */

/* Functions related to the resource id array implementation. */

void resArrayInit(OmciDmFreeResIdArray *arrayP, UINT32 arraySize)
{
    UINT32 bufSize = arraySize * sizeof(UINT8);

    if (arrayP == NULL)
    {
        omciLog_error("NULL pointer");
        return;
    }

    arrayP->arrayBufP = omciMem_alloc(bufSize);
    if (arrayP->arrayBufP == NULL)
    {
        omciLog_error("omciMem_alloc() failed, arraySize=%u", arraySize);
        return;
    }

    memset(arrayP->arrayBufP, OMCI_RESID_FREE, bufSize);
    arrayP->arraySize = arraySize;
    arrayP->freeCnt = arraySize;
}

void resArraySet(OmciDmFreeResIdArray *arrayP, UINT32 idx, UINT8 val)
{
    if (arrayP == NULL)
    {
        omciLog_error("NULL pointer");
        return;
    }

    if (idx >= arrayP->arraySize)
    {
        omciLog_error("Invalid idx=%u, arraySize=%u",
          idx, arrayP->arraySize);
        return;
    }

    arrayP->arrayBufP[idx] = val;
}

UINT8 resArrayGet(OmciDmFreeResIdArray *arrayP, UINT32 idx)
{
    if (arrayP == NULL)
    {
        omciLog_error("NULL pointer");
        return OMCI_RESID_INUSE;
    }

    if (idx >= arrayP->arraySize)
    {
        omciLog_error("Invalid idx=%u, arraySize=%u",
          idx, arrayP->arraySize);
        return OMCI_RESID_INUSE;
    }

    return (arrayP->arrayBufP[idx]);
}

void resArrayTraversePrint(OmciDmFreeResIdArray *arrayP)
{
    UINT32 idx;

    if (arrayP == NULL)
    {
        omciLog_error("NULL pointer");
        return;
    }

    if (arrayP->freeCnt == 0)
    {
        omciLog_error("No free idx");
        return;
    }

    dmPrintf("-----------------------------------------------------\n");
    dmPrintf("Available resource ids:\n\n");

    for (idx = 0; idx < arrayP->arraySize; idx++)
    {
        if (arrayP->arrayBufP[idx] == OMCI_RESID_FREE)
        {
            dmPrintf("idx=%d ", idx);
        }
    }

    dmPrintf("\n");
}

void resArrayDestroy(OmciDmFreeResIdArray *arrayP)
{
    if (arrayP != NULL)
    {
        if (arrayP->arrayBufP != NULL)
        {
            omciMem_free(arrayP->arrayBufP);
        }

        arrayP->arraySize = 0;
        arrayP->freeCnt = 0;
    }
}

int allocResourceId(OmciDmFreeResIdArray *arrayP)
{
    UINT32 idx;

    if (arrayP->freeCnt == 0)
    {
        omciLog_error("No free idx");
        return (-1);
    }

    for (idx = 0; idx < arrayP->arraySize; idx++)
    {
        if (arrayP->arrayBufP[idx] == OMCI_RESID_FREE)
        {
            arrayP->arrayBufP[idx] = OMCI_RESID_INUSE;
            arrayP->freeCnt--;
            return (int)idx;
        }
    }

    omciLog_error("No free idx, but freeCnt=%u", arrayP->freeCnt);
    return (-1);
}

void freeResourceId(OmciDmFreeResIdArray *arrayP, UINT32 idx)
{
    if (idx >= arrayP->arraySize)
    {
        omciLog_error("Invalid idx=%u, arraySize=%u",
          idx, arrayP->arraySize);
        return;
    }

    if (arrayP->arrayBufP[idx] == OMCI_RESID_INUSE)
    {
        arrayP->arrayBufP[idx] = OMCI_RESID_FREE;
        arrayP->freeCnt++;
    }
    else
    {
        omciLog_error("idx %d not assigned", idx);
    }
}

void omciDm_removeAllLListEntries(BCM_COMMON_LLIST *listP)
{
    COMMON_ELL_ENTRY *entryP = NULL;
    COMMON_ELL_ENTRY *nextP = NULL;

    entryP = BCM_COMMON_LL_GET_HEAD(*listP);

    while (entryP != NULL)
    {
        nextP = BCM_COMMON_LL_GET_NEXT(entryP);
        omciMem_freeAndNullPtr(entryP);
        entryP = nextP;
    }

    BCM_COMMON_LL_INIT(listP);
}

static SINT32 addLinkedMe(OmciDmLinkedMe *linkedMesP, UINT16 linkedOid,
  UINT16 linkedMeId)
{
    UINT32 idx;

    for (idx = 0; idx < linkedMesP->linkedMeCount; idx++)
    {
        /* Already linked. */
        if ((linkedMesP->linkedMe[idx].oid == linkedOid) &&
          (linkedMesP->linkedMe[idx].meId == linkedMeId))
        {
            return 0;
        }
    }

    if (linkedMesP->linkedMeCount >= linkedMesP->maxCount)
    {
        omciLog_error("Linked ME overflow: linked(%d:%d), count %d, max %d",
          linkedOid, linkedMeId, linkedMesP->linkedMeCount,
          linkedMesP->maxCount);
        return -1;
    }

    linkedMesP->linkedMe[linkedMesP->linkedMeCount].oid = linkedOid;
    linkedMesP->linkedMe[linkedMesP->linkedMeCount].meId = linkedMeId;
    linkedMesP->linkedMeCount++;
    return 0;
}

static void removeLinkedMe(OmciDmLinkedMe *linkedMesP, UINT16 linkedOid,
  UINT16 linkedMeId)
{
    UINT32 idx;
    UBOOL8 found = FALSE;

    /*
     * Single pass: before the match is found, just compare each entry.
     * Once found, every subsequent entry is shifted back by one slot as
     * it's visited, closing the hole without a separate copy/shift step
     * (and without memcpy/memmove on a self-overlapping range).
     */
    for (idx = 0; idx < linkedMesP->linkedMeCount; idx++)
    {
        if (found == TRUE)
        {
            linkedMesP->linkedMe[idx - 1] = linkedMesP->linkedMe[idx];
        }
        else if ((linkedMesP->linkedMe[idx].oid == linkedOid) &&
              (linkedMesP->linkedMe[idx].meId == linkedMeId))
        {
            found = TRUE;
        }
    }

    if (found == TRUE)
    {
        linkedMesP->linkedMeCount--;
    }
}

/* The following functions handle the linked ME list. */

static COMMON_ELL *omciDm_getLinkerMeList(UINT16 oid)
{
    if ((oid == MDMOID_PPTP_ETHERNET_UNI) ||
      (oid == MDMOID_VIRTUAL_ETHERNET_INTERFACE_POINT) ||
      (oid == MDMOID_PPTP_POTS_UNI) ||
      (oid == MDMOID_IP_HOST_CONFIG_DATA) ||
      (oid == MDMOID_IPV6_HOST_CONFIG_DATA))
    {
        return &dmUniLinkedMeLL;
    }
    else if (oid == MDMOID_MAC_BRIDGE_PORT_CONFIG_DATA)
    {
        return &dmMacBrgPortLinkedMeLL;
    }
    else if (oid == MDMOID_MAPPER_SERVICE_PROFILE)
    {
        return &dmMapperLinkedMeLL;
    }
    else if (oid == MDMOID_GEM_PORT_NETWORK_CTP)
    {
        return &dmGemLinkedMeLL;
    }
    else if ((oid == MDMOID_GEM_INTERWORKING_TP) ||
      (oid == MDMOID_MULTICAST_GEM_INTERWORKING_TP))
    {
        return &dmGemIwtpLinkedMeLL;
    }
    else if (oid == MDMOID_T_CONT)
    {
        return &dmTcontLinkedMeLL;
    }
    else if (oid == MDMOID_PRIORITY_QUEUE)
    {
        return &dmUsPriQLinkedMeLL;
    }

    return NULL;
}

static void linkedMeLListPrintEntryCb(COMMON_ELL_ENTRY *entryP,
  void *dataP __attribute__((unused)))
{
    OmciDmLinkerMeEntry *meEntryP = (OmciDmLinkerMeEntry*)entryP;
    UINT32 idx = 0;
    OMCI_INSIGHT_PROBE_CALLBACK omciInsightProbeCbFunc =
      getOmciInsightProbeCbFunc();

    /* OMCI Insight. */
    if ((omciInsightProbeCbFunc != NULL) &&
      (meEntryP->linkedMes.linkedMeCount == 0) &&
      ((meEntryP->linker.oid == MDMOID_GEM_INTERWORKING_TP) ||
      (meEntryP->linker.oid == MDMOID_MULTICAST_GEM_INTERWORKING_TP)))
    {
        OmciObjKey rObjKey = {0};
        OmciIssueData issueData = {0};

        setOidMeIdKey(rObjKey, meEntryP->linker.oid, meEntryP->linker.meId);
        setOidMeIdKey(issueData.linkedMe, MDMOID_MAC_BRIDGE_SERVICE_PROFILE,
          (UINT16)OMCI_DONT_CARE);
        omciInsightProbeCbFunc(&rObjKey, OMCI_ISSUE_UNLINKEDME, &issueData);
    }

    dmPrintf("  [%-15.15s<%4d>: MEID<%5d>]  linked #:%d\n",
      omciUtl_getObjName(meEntryP->linker.oid),
      meEntryP->linker.oid, meEntryP->linker.meId,
      meEntryP->linkedMes.linkedMeCount);

    for (idx = 0; idx < meEntryP->linkedMes.linkedMeCount; idx++)
    {
        dmPrintf("      %-15.15s<%4d>: MEID<%5d>\n",
          omciUtl_getObjName(meEntryP->linkedMes.linkedMe[idx].oid),
          meEntryP->linkedMes.linkedMe[idx].oid,
          meEntryP->linkedMes.linkedMe[idx].meId);
    }
}

static void linkedMeLListRemoveEntryCb(COMMON_ELL_ENTRY *entryP,
  void *usrDataP __attribute__((unused)))
{
    if (entryP != NULL)
    {
        omciMem_free(entryP);
    }
}

void omciDm_addLinkerMeEntry(UINT16 linkerOid, UINT16 linkerMeId,
  UINT32 maxCount)
{
    OmciDmLinkerMeEntry *meEntryP = NULL;
    COMMON_ELL_ENTRY *entryP = NULL;
    UINT32 bufLen;

    bufLen = sizeof(OmciDmLinkerMeEntry) + maxCount * sizeof(OmciObjKey);

    meEntryP = omciMem_alloc(bufLen);
    if (meEntryP == NULL)
    {
        omciLog_error("omciMem_alloc() failed");
        return;
    }

    meEntryP->linker.oid = linkerOid;
    meEntryP->linker.meId = linkerMeId;
    meEntryP->linkedMes.maxCount = maxCount;
    entryP = ellAddEntry(omciDm_getLinkerMeList(linkerOid),
      (COMMON_ELL_ENTRY*)meEntryP);
    if (entryP == NULL)
    {
        omciLog_error("ellAddEntry() failed");
        OMCILOG_ERROR_ME_KEY(meEntryP->linker);
        omciMem_free(meEntryP);
    }
    else if (entryP != (COMMON_ELL_ENTRY*)meEntryP)
    {
        omciLog_notice("ellAddEntry() duplicated entry, linker(%d:%d)",
          linkerOid, linkerMeId);
        omciMem_free(meEntryP);
    }
}

void omciDm_removeLinkerMeEntry(UINT16 linkerOid, UINT16 linkerMeId)
{
    OmciDmLinkerMeEntry *meEntryP = NULL;
    OmciObjKey linker = {0};

    linker.oid = linkerOid;
    linker.meId = linkerMeId;
    meEntryP = (OmciDmLinkerMeEntry*)ellRemoveEntry(
      omciDm_getLinkerMeList(linkerOid), (void*)&linker);
    if (meEntryP != NULL)
    {
        linkedMeLListRemoveEntryCb((COMMON_ELL_ENTRY*)meEntryP, NULL);
    }
    else
    {
        omciLog_error("ellRemoveEntry() failed");
        OMCILOG_ERROR_ME_KEY(linker);
    }
}

UINT32 omciDm_getLinkedMeList(UINT16 linkerOid, UINT16 linkerMeId,
  OmciObjKey *linkedMeP, UINT32 maxOut)
{
    OmciDmLinkerMeEntry *meEntryP = NULL;
    OmciObjKey linker = {0};
    UINT32 count;

    linker.oid = linkerOid;
    linker.meId = linkerMeId;
    meEntryP = (OmciDmLinkerMeEntry*)ellFindEntry(
      omciDm_getLinkerMeList(linkerOid), (void*)&linker);
    if (meEntryP == NULL)
    {
        omciLog_notice("ellFindEntry() failed, linker(%d:%d)",
          linker.oid, linker.meId);
        count = 0;
    }
    else
    {
        count = meEntryP->linkedMes.linkedMeCount;
        if (count > maxOut)
        {
            /*
             * The caller's destination buffer is sized to the maxCount
             * registered at omciDm_addLinkerMeEntry() time -- if any code
             * bumps one ME type's registered maxCount without updating
             * every caller's buffer size, report an error and stop
             * the possible stack overflow.
             */
            omciLog_error("linkedMe count %u exceeds caller capacity %u, "
              "linker(%d:%d), truncating", count, maxOut,
              linker.oid, linker.meId);
            count = maxOut;
        }
        if (count != 0)
        {
            memcpy(linkedMeP, &meEntryP->linkedMes.linkedMe, count *
              sizeof(OmciObjKey));
        }
    }

    return count;
}

void omciDm_addLinkedMe(UINT16 linkerOid, UINT16 linkerMeId,
  UINT16 linkedOid, UINT16 linkedMeId)
{
    OmciDmLinkerMeEntry *meEntryP = NULL;
    OmciObjKey linker = {0};

    linker.oid = linkerOid;
    linker.meId = linkerMeId;
    meEntryP = (OmciDmLinkerMeEntry*)ellFindEntry(
      omciDm_getLinkerMeList(linkerOid), (void*)&linker);
    if (meEntryP == NULL)
    {
        omciLog_error("ellFindEntry() failed, linker(%d:%d), linked(%d:%d)",
          linker.oid, linker.meId, linkedOid, linkedMeId);
    }
    else
    {
        if (addLinkedMe(&meEntryP->linkedMes, linkedOid, linkedMeId) < 0)
        {
            omciLog_error("Linked ME overflow: linker(%d:%d), linked(%d:%d)",
              linkerOid, linkerMeId, linkedOid, linkedMeId);
        }
    }
}

void omciDm_removeLinkedMe(UINT16 linkerOid, UINT16 linkerMeId,
  UINT16 linkedOid, UINT16 linkedMeId)
{
    OmciDmLinkerMeEntry *meEntryP = NULL;
    OmciObjKey linker = {0};

    linker.oid = linkerOid;
    linker.meId = linkerMeId;
    meEntryP = (OmciDmLinkerMeEntry*)ellFindEntry(
      omciDm_getLinkerMeList(linkerOid), (void*)&linker);
    if (meEntryP == NULL)
    {
        omciLog_notice("ellFindEntry() failed, linker(%d:%d), linked(%d:%d)",
          linker.oid, linker.meId, linkedOid, linkedMeId);
    }
    else
    {
        removeLinkedMe(&meEntryP->linkedMes, linkedOid, linkedMeId);
    }
}

void omciDm_removeAllUniLinkedMeEntries(void)
{
    ellIterateList(&dmUniLinkedMeLL, linkedMeLListRemoveEntryCb, NULL, 1);
}

void omciDm_dumpUniLinkedMeList(void)
{
    if (ELL_GET_COUNT(dmUniLinkedMeLL) == 0)
    {
        return;
    }

    dmPrintf("-----------------------------------------------------\n");
    dmPrintf("UNI linked ME list:\n\n");
    ellIterateList(&dmUniLinkedMeLL, linkedMeLListPrintEntryCb, NULL, 0);
    dmPrintf("\n");
}

void omciDm_removeAllTcontLinkedMeEntries(void)
{
    ellIterateList(&dmTcontLinkedMeLL, linkedMeLListRemoveEntryCb, NULL, 1);
}

void omciDm_dumpTcontLinkedMeList(void)
{
    if (ELL_GET_COUNT(dmTcontLinkedMeLL) == 0)
    {
        return;
    }

    dmPrintf("-----------------------------------------------------\n");
    dmPrintf("TCONT linked ME list:\n\n");
    ellIterateList(&dmTcontLinkedMeLL, linkedMeLListPrintEntryCb, NULL, 0);
    dmPrintf("\n");
}

void omciDm_removeAllUsPriQLinkedMeEntries(void)
{
    ellIterateList(&dmUsPriQLinkedMeLL, linkedMeLListRemoveEntryCb, NULL, 1);
}

void omciDm_dumpUsPriQLinkedMeList(void)
{
    if (ELL_GET_COUNT(dmUsPriQLinkedMeLL) == 0)
    {
        return;
    }

    dmPrintf("-----------------------------------------------------\n");
    dmPrintf("Us PriQ linked ME list:\n\n");
    ellIterateList(&dmUsPriQLinkedMeLL, linkedMeLListPrintEntryCb, NULL, 0);
    dmPrintf("\n");
}

void omciDm_removeAllMacBrgPortLinkedMeEntries(void)
{
    ellIterateList(&dmMacBrgPortLinkedMeLL, linkedMeLListRemoveEntryCb, NULL, 1);
}

void omciDm_dumpMacBrgPortLinkedMeList(void)
{
    if (ELL_GET_COUNT(dmMacBrgPortLinkedMeLL) == 0)
    {
        return;
    }

    dmPrintf("-----------------------------------------------------\n");
    dmPrintf("MAC bridge port linked ME list:\n\n");
    ellIterateList(&dmMacBrgPortLinkedMeLL, linkedMeLListPrintEntryCb, NULL, 0);
    dmPrintf("\n");
}

void omciDm_removeAllMapperLinkedMeEntries(void)
{
    ellIterateList(&dmMapperLinkedMeLL, linkedMeLListRemoveEntryCb, NULL, 1);
}

void omciDm_dumpMapperLinkedMeList(void)
{
    if (ELL_GET_COUNT(dmMapperLinkedMeLL) == 0)
    {
        return;
    }

    dmPrintf("-----------------------------------------------------\n");
    dmPrintf("802.1p mapper linked ME list:\n\n");
    ellIterateList(&dmMapperLinkedMeLL, linkedMeLListPrintEntryCb, NULL, 0);
    dmPrintf("\n");
}

void omciDm_removeAllGemIwtpLinkedMeEntries(void)
{
    ellIterateList(&dmGemIwtpLinkedMeLL, linkedMeLListRemoveEntryCb, NULL, 1);
}

void omciDm_dumpGemIwtpLinkedMeList(void)
{
    if (ELL_GET_COUNT(dmGemIwtpLinkedMeLL) == 0)
    {
        return;
    }

    dmPrintf("-----------------------------------------------------\n");
    dmPrintf("GEM IWTP linked ME list:\n\n");
    ellIterateList(&dmGemIwtpLinkedMeLL, linkedMeLListPrintEntryCb, NULL, 0);
    dmPrintf("\n");
}

void omciDm_removeAllGemLinkedMeEntries(void)
{
    ellIterateList(&dmGemLinkedMeLL, linkedMeLListRemoveEntryCb, NULL, 1);
}

void omciDm_dumpGemLinkedMeList(void)
{
    if (ELL_GET_COUNT(dmGemLinkedMeLL) == 0)
    {
        return;
    }

    dmPrintf("-----------------------------------------------------\n");
    dmPrintf("GEM linked ME list:\n\n");
    ellIterateList(&dmGemLinkedMeLL, linkedMeLListPrintEntryCb, NULL, 0);
    dmPrintf("\n");
}

/* The following functions handle IP host private data. */

CmsRet omciDm_createIpHostPrivateData(UINT16 meId)
{
    UINT16 freeIdx = OMCI_IP_HOST_MAX;
    UINT16 i;

    for (i = 0; i < OMCI_IP_HOST_MAX; i++)
    {
        if (ipHostPrivateData[i].inUse)
        {
            if (ipHostPrivateData[i].meId == meId)
            {
                return CMSRET_SUCCESS;
            }
        }
        else if (freeIdx == OMCI_IP_HOST_MAX)
        {
            freeIdx = i;
        }
    }

    if (freeIdx >= OMCI_IP_HOST_MAX)
    {
        return CMSRET_RESOURCE_EXCEEDED;
    }

    memset(&ipHostPrivateData[freeIdx], 0, sizeof(OmciDmIpHostPrivateData));
    ipHostPrivateData[freeIdx].inUse = TRUE;
    ipHostPrivateData[freeIdx].meId = meId;
    ipHostPrivateData[freeIdx].connectionStatus = OMCI_CONN_UNCONFIGURE;

    return CMSRET_SUCCESS;
}

OmciDmIpHostPrivateData *omciDm_getIpHostPrivateData(UINT16 meId)
{
    UINT16 i;

    for (i = 0; i < OMCI_IP_HOST_MAX; i++)
    {
        if ((ipHostPrivateData[i].inUse) &&
          (ipHostPrivateData[i].meId == meId))
        {
            return &ipHostPrivateData[i];
        }
    }

    return NULL;
}

OmciDmIpHostPrivateData *omciDm_findIpHostByDhcpPid(UINT32 pid)
{
    UINT16 i;

    for (i = 0; i < OMCI_IP_HOST_MAX; i++)
    {
        if ((ipHostPrivateData[i].inUse) &&
          (ipHostPrivateData[i].dhcpcPid == pid))
        {
            return &ipHostPrivateData[i];
        }
    }

    return NULL;
}

CmsRet omciDm_setIpHostPrivateData(UINT16 meId, UINT32 connectionStatus,
  UINT32 dhcpcPid, const char *interfaceName)
{
    OmciDmIpHostPrivateData *p = omciDm_getIpHostPrivateData(meId);

    if (p == NULL)
    {
        return CMSRET_OBJECT_NOT_FOUND;
    }

    p->connectionStatus = connectionStatus;
    p->dhcpcPid = dhcpcPid;
    omciUtl_strncpy(p->ifName, interfaceName ? interfaceName : "",
      OMCI_IFNAME_LEN);

    return CMSRET_SUCCESS;
}

void omciDm_deleteIpHostPrivateData(UINT16 meId)
{
    UINT16 i;

    for (i = 0; i < OMCI_IP_HOST_MAX; i++)
    {
        if ((ipHostPrivateData[i].inUse) &&
          (ipHostPrivateData[i].meId == meId))
        {
            memset(&ipHostPrivateData[i], 0, sizeof(OmciDmIpHostPrivateData));
            return;
        }
    }
}

void omciDm_deleteAllIpHostPrivateData(void)
{
    UINT16 i;

    for (i = 0; i < OMCI_IP_HOST_MAX; i++)
    {
        if (ipHostPrivateData[i].inUse)
        {
            memset(&ipHostPrivateData[i], 0, sizeof(OmciDmIpHostPrivateData));
        }
    }
}

#ifdef SUPPORT_IPV6

CmsRet omciDm_createIpv6HostPrivateData(UINT16 meId)
{
    UINT16 freeIdx = OMCI_IPV6_HOST_MAX;
    UINT16 i;

    for (i = 0; i < OMCI_IPV6_HOST_MAX; i++)
    {
        if (ipv6HostPrivateData[i].inUse)
        {
            if (ipv6HostPrivateData[i].meId == meId)
            {
                return CMSRET_SUCCESS;
            }
        }
        else if (freeIdx == OMCI_IPV6_HOST_MAX)
        {
            freeIdx = i;
        }
    }

    if (freeIdx >= OMCI_IPV6_HOST_MAX)
    {
        return CMSRET_RESOURCE_EXCEEDED;
    }

    memset(&ipv6HostPrivateData[freeIdx], 0,
      sizeof(OmciDmIpv6HostPrivateData));
    ipv6HostPrivateData[freeIdx].inUse = TRUE;
    ipv6HostPrivateData[freeIdx].meId = meId;
    ipv6HostPrivateData[freeIdx].connectionStatus = OMCI_CONN_UNCONFIGURE;

    return CMSRET_SUCCESS;
}

OmciDmIpv6HostPrivateData *omciDm_getIpv6HostPrivateData(UINT16 meId)
{
    UINT16 i;

    for (i = 0; i < OMCI_IPV6_HOST_MAX; i++)
    {
        if ((ipv6HostPrivateData[i].inUse) &&
          (ipv6HostPrivateData[i].meId == meId))
        {
            return &ipv6HostPrivateData[i];
        }
    }

    return NULL;
}

OmciDmIpv6HostPrivateData *omciDm_findIpv6HostByDhcpPid(UINT32 pid)
{
    UINT16 i;

    for (i = 0; i < OMCI_IPV6_HOST_MAX; i++)
    {
        if ((ipv6HostPrivateData[i].inUse) &&
          (ipv6HostPrivateData[i].dhcpcPid == pid))
        {
            return &ipv6HostPrivateData[i];
        }
    }

    return NULL;
}

CmsRet omciDm_setIpv6HostPrivateData(UINT16 meId, UINT32 connectionStatus,
  UINT32 dhcpcPid, const char *interfaceName, UINT32 MFlag, UINT32 OFlag)
{
    OmciDmIpv6HostPrivateData *p = omciDm_getIpv6HostPrivateData(meId);

    if (p == NULL)
    {
        return CMSRET_OBJECT_NOT_FOUND;
    }

    p->connectionStatus = connectionStatus;
    p->dhcpcPid = dhcpcPid;
    p->MFlag = MFlag;
    p->OFlag = OFlag;
    omciUtl_strncpy(p->ifName, interfaceName ? interfaceName : "",
      OMCI_IFNAME_LEN);

    return CMSRET_SUCCESS;
}

void omciDm_deleteIpv6HostPrivateData(UINT16 meId)
{
    UINT16 i;

    for (i = 0; i < OMCI_IPV6_HOST_MAX; i++)
    {
        if ((ipv6HostPrivateData[i].inUse) &&
          (ipv6HostPrivateData[i].meId == meId))
        {
            memset(&ipv6HostPrivateData[i], 0,
              sizeof(OmciDmIpv6HostPrivateData));
            return;
        }
    }
}

void omciDm_deleteAllIpv6HostPrivateData(void)
{
    UINT16 i;

    for (i = 0; i < OMCI_IPV6_HOST_MAX; i++)
    {
        if (ipv6HostPrivateData[i].inUse)
        {
            memset(&ipv6HostPrivateData[i], 0,
              sizeof(OmciDmIpv6HostPrivateData));
        }
    }
}

#else /* SUPPORT_IPV6 */

CmsRet omciDm_createIpv6HostPrivateData(UINT16 meId __attribute__((unused)))
{
    return CMSRET_INVALID_ARGUMENTS;
}

OmciDmIpv6HostPrivateData *omciDm_getIpv6HostPrivateData(
  UINT16 meId __attribute__((unused)))
{
    return NULL;
}

OmciDmIpv6HostPrivateData *omciDm_findIpv6HostByDhcpPid(
  UINT32 pid __attribute__((unused)))
{
    return NULL;
}

CmsRet omciDm_setIpv6HostPrivateData(
  UINT16 meId __attribute__((unused)),
  UINT32 connectionStatus __attribute__((unused)),
  UINT32 dhcpcPid __attribute__((unused)),
  const char *interfaceName __attribute__((unused)),
  UINT32 MFlag __attribute__((unused)),
  UINT32 OFlag __attribute__((unused)))
{
    return CMSRET_INVALID_ARGUMENTS;
}

void omciDm_deleteIpv6HostPrivateData(UINT16 meId __attribute__((unused)))
{
}

void omciDm_deleteAllIpv6HostPrivateData(void)
{
}

#endif /* SUPPORT_IPV6 */

void omciDm_init(void)
{
    ellInit(&dmUniLinkedMeLL, sizeof(OmciObjKey));
    ellInit(&dmMacBrgPortLinkedMeLL, sizeof(OmciObjKey));
    ellInit(&dmMapperLinkedMeLL, sizeof(OmciObjKey));
    ellInit(&dmGemIwtpLinkedMeLL, sizeof(OmciObjKey));
    ellInit(&dmGemLinkedMeLL, sizeof(OmciObjKey));
    ellInit(&dmTcontLinkedMeLL, sizeof(OmciObjKey));
    ellInit(&dmUsPriQLinkedMeLL, sizeof(OmciObjKey));

    omciDm_initUni();
    omciDm_initAni();
}

static void omciDm_dumpIpHostPrivateData(void)
{
    UINT16 i;
    UBOOL8 found = FALSE;

    for (i = 0; i < OMCI_IP_HOST_MAX; i++)
    {
        if (ipHostPrivateData[i].inUse)
        {
            if (!found)
            {
                dmPrintf("-----------------------------------------------------\n");
                dmPrintf("IP host private data:\n\n");
                found = TRUE;
            }
            dmPrintf("  [%u] meId=%u connStatus=%u dhcpcPid=%u ifName=%s\n",
              i, ipHostPrivateData[i].meId,
              ipHostPrivateData[i].connectionStatus,
              ipHostPrivateData[i].dhcpcPid,
              ipHostPrivateData[i].ifName);
        }
    }

#ifdef SUPPORT_IPV6
    found = FALSE;
    for (i = 0; i < OMCI_IPV6_HOST_MAX; i++)
    {
        if (ipv6HostPrivateData[i].inUse)
        {
            if (!found)
            {
                dmPrintf("-----------------------------------------------------\n");
                dmPrintf("IPv6 host private data:\n\n");
                found = TRUE;
            }
            dmPrintf("  [%u] meId=%u connStatus=%u dhcpcPid=%u ifName=%s "
              "MFlag=%u OFlag=%u\n",
              i, ipv6HostPrivateData[i].meId,
              ipv6HostPrivateData[i].connectionStatus,
              ipv6HostPrivateData[i].dhcpcPid,
              ipv6HostPrivateData[i].ifName,
              ipv6HostPrivateData[i].MFlag,
              ipv6HostPrivateData[i].OFlag);
        }
    }
#endif /* SUPPORT_IPV6 */
}

void omciDm_dumpAll(void)
{
    omciDm_dumpVlanFlowIfPair();
    omciDm_dumpGemList();
    omciDm_dumpGemDevInterfaceList();
    omciDm_dumpGemUniList();
    omciDm_dumpUniList();
    omciDm_dumpBrgList();
    omciDm_dumpUniLinkedMeList();
    omciDm_dumpTcontLinkedMeList();
    omciDm_dumpUsPriQLinkedMeList();
    omciDm_dumpMapperLinkedMeList();
    omciDm_dumpGemIwtpLinkedMeList();
    omciDm_dumpGemLinkedMeList();
    omciDm_dumpMacBrgPortLinkedMeList();
    omciDm_dumpTcontHwQRefCnt();
    omciDm_dumpOmciProvInfo();
    omciDm_dumpIpHostPrivateData();
}
