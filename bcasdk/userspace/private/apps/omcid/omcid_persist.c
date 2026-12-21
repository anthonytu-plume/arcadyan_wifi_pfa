/***********************************************************************
 *
 *  Copyright (c) 2025 Broadcom
 *  All Rights Reserved
 *
<:label-BRCM:2025:proprietary:omcid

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
*  Description:
*
*    OMCI MIB Persistence implementation.
*
*    Portions of this code may have been modified by generative ai.
*
*    This module implements the core functionality for saving and restoring
*    OMCI MIB delta (OLT-provisioned changes) to/from non-volatile storage.
*
*    Key Design Features:
*    - Uses red-black tree for O(log n) tracking performance.
*    - Two-phase operation: lightweight tracking, deferred save.
*    - Attribute-level granularity for minimal storage.
*    - Binary format with CRC32 integrity checking.
*    - Atomic file operations for crash safety.
*
* ---------------------------------------------------------------------------
*  Implementation notes - Key implementation details
* ---------------------------------------------------------------------------
*
* Serialization order:
*   1. Attributes serialized in MSB-first order (attr 1, 2, 3...).
*   2. Only attributes with bit set in attrMask are serialized.
*   3. Table attributes follow regular attributes.
*
* Byte order conversion:
*   - Serialization:   Use htons(), htonl() for network order.
*   - Deserialization: Use ntohs(), ntohl() from network order.
*   - UINT64: Manual conversion (high 32 bits, then low 32 bits).
*
* Memory management:
*   - All allocations use omciMem_alloc() / omciMem_free().
*   - Buffers are freed on error paths.
*
* Error handling:
*   - File I/O errors: Return BCMRET_INTERNAL_ERROR.
*   - Validation errors: Return BCMRET_INVALID_ARGUMENTS.
*   - CRC mismatch: Return BCMRET_CRC_ERROR.
*   - All errors logged with omciLog_error().
*
* ---------------------------------------------------------------------------
*  Implementation notes - ME restoration order and pointer dependencies
* ---------------------------------------------------------------------------
*
* Save order:
*   MEs are saved in deterministic sorted order by (OID, ME ID) ascending.
*   This order is determined by red-black tree in-order traversal and is
*   independent of OLT provisioning sequence.
*
* Restore order:
*   MEs are restored sequentially from the file in the same sorted order
*   they were saved: (OID, ME ID) ascending.
*
* Pointer dependency requirement:
*   Per G.988 and OLT provisioning best practices, ME pointer attributes
*   must not reference target MEs that don't exist yet. For example:
*   - GemInterworkingTp.GemPortNetCtpConnPtr -> GemPortNetworkCtp instance
*   - The GemPortNetworkCtp instance must be created BEFORE the
*     GemInterworkingTp instance that points to it.
*
* OID ordering convention:
*   To ensure correct restoration order, the ME schema MUST assign
*   OIDs (MdmObjectId) such that pointed-to MEs always have LOWER OIDs
*   than pointing MEs.
*
* NOTE: OID (MdmObjectId) vs ME Class:
*   - OID: Internal Broadcom schema identifier (e.g., 2120, 2121)
*            Used for persistence sorting and restoration order
*   - ME Class: ITU-T G.988 standard identifier (e.g., 266, 268)
*            Fixed by standard, cannot be changed
*
* Table attribute restoration:
*   Table attributes are restored AFTER the ME is committed to the MIB.
*   This is critical because it requires the ME to exist in the MIB.
*   The restoration flow is:
*     1. readPersistEntry(): Read ME entry header and regular attribute data.
*        - File pointer is left at start of table attribute data (not
*          read yet).
*     2. restoreMeInstance(): Create/get ME object.
*     3. restoreMeInstance(): Apply regular attributes to ME object.
*     4. restoreMeInstance(): Commit ME to MIB (mibWrapper_addObjCb).
*     5. restoreMeInstance(): Read and restore table attributes from file.
*        - File pointer is at correct position (start of table data).
*        - ME now exists in MIB, so osapi_setMeTableAttrLocked() succeeds.
*
*****************************************************************************/

/* ---- Include Files ----------------------------------------------------- */

#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <unistd.h>
#include <arpa/inet.h>  /* For htonl, htons, ntohl, ntohs. */
#include "genutil_rbtree.h"
#include "omciversion.h"
#include "omcimib_dts.h"
#include "owsvc_api.h"
#include "omcimib_wrap.h"
#include "omciutl_cmn.h"
#include "omcipkt_defs.h"
#include "omcisdk_api.h"
#include "omcid_persist.h"
#include "omcid_priv.h"
#include "omcid_helper.h"


/* ---- Private Constants and Types --------------------------------------- */

/*
 * Maximum number of ME entries allowed in a persist file. This limit
 * prevents excessive memory usage from corrupted or malicious persist
 * files.
 */
#define MAX_PERSIST_FILE_ENTRIES    2048

/*
 * Maximum size of serialized ME data (per-ME instance, non-table attributes
 * only, not including header).
 * An OMCI ME has max 16 attributes. Assuming worst case:
 * - 16 HEXBINARY attributes, each max 25 byte.
 * - HEXBINARY stored as hex strings in MIB (2 chars per byte).
 * - Each attribute: 2-byte length + (25 * 2) bytes hex string = 52 bytes.
 * - Total: 16 * 52 = 832 bytes.
 * - Add margin for future expansion: 1024 bytes.
 */
#define MAX_ME_SERIALIZE_SIZE 1024

/*
 * Maximum table data size in bytes (binary format). This limit prevents
 * excessive memory allocation from corrupted files.
 * Examples (typical deployments):
 *   - 128 entries × 25 bytes/entry  =  3,200 bytes
 *   - 1024 entries × 30 bytes/entry = 30,720 bytes
 */
#define MAX_TABLE_DATA_SIZE_BYTES  65536

/*
 * MibPersistContext_t - Tracking context structure.
 *
 * This structure groups all tracking state variables together for
 * better organization and to facilitate future enhancements (e.g.,
 * statistics).
 */
typedef struct MibPersistContext
{
    rbtree_t meTrackTree;            /* Red-black tree for tracking MEs. */
    UBOOL8 isInitialized;            /* Module initialization flag. */
    UBOOL8 isDirty;                  /* MIB modified since last save. */
    UINT32 lastModifiedTime;         /* Timestamp of last modification. */
    UINT32 trackedMeCount;           /* Number of tracked MEs. */
} MibPersistContext_t;

/*
 * Callback function type for ME restoration completion.
 * Called after an ME instance and all its table attributes are restored.
 * Parameters:
 *   entryP - ME entry from persist file
 *   tableAttrOids - Array of table attribute OIDs that were restored
 *   numTableAttrs - Number of table attributes in the array
 */
typedef void (*MeRestoredCallback_t)(const OmciMePersistEntry_t *entryP,
  const UINT16 *tableAttrOids, UINT16 numTableAttrs);


/* ---- Macro API definitions --------------------------------------------- */

/* Initialize a tracking node with all fields. */
#define initTrackNode(nodeP, oidVal, meIdVal, setByCreateVal, modifiedVal, \
  tableAttrVal, creatorVal) \
    do { \
        memset((nodeP), 0, sizeof(MeTrackNode_t)); \
        (nodeP)->node.key = &(nodeP)->key; \
        (nodeP)->key.oid = (oidVal); \
        (nodeP)->key.meId = (meIdVal); \
        (nodeP)->oltSetByCreateMask = (setByCreateVal); \
        (nodeP)->oltModifiedMask = (modifiedVal); \
        (nodeP)->tableAttrMask = (tableAttrVal); \
        (nodeP)->creator = (creatorVal); \
    } while (0)


/* ---- Private Function Prototypes --------------------------------------- */

/* Core helper functions. */
static void freeTrackNode(MeTrackNode_t *nodeP);
static void freeTrackNodeWrapper(rbnode_t *nodeP, void *arg);
static BcmRet copyFile(const char *srcPathP, const char *destPathP);
static UINT32 parseVersionString(const char *versionStr);
static MeTrackNode_t *findTrackNode(UINT16 oid, UINT16 meId);
static BcmRet getTableAttrMask(UINT16 oid, UINT16 *tableAttrMaskP);
static SINT32 compareMeTrackKeys(const void *key1, const void *key2);
static UBOOL8 persistFileExists(const char *filePathP);

/* CRC and validation functions. */
static UINT32 calculateFileCrc32(FILE *fpP);
static BcmRet validatePersistFile(const char *filePathP,
  OmciMibPersistHeader_t *headerP);

/* Serialization functions. */
static BcmRet serializeMeAttributes(UINT16 oid, UINT16 meId, UINT16 attrMask,
  UINT8 *bufP, UINT32 bufSize, UINT32 *bytesWrittenP);
static UINT16 countTableAttributes(UINT16 tableAttrMask);
static BcmRet writeSingleTableAttribute(FILE *fpP, OmciOidMeId *oidMeIdP,
  UINT16 meOid, UINT16 attrBit);
static BcmRet writeTableAttributes(FILE *fpP, const MeTrackNode_t *nodeP,
  UINT16 numTableAttrs);
static BcmRet writeMeEntryHeader(FILE *fpP, const MeTrackNode_t *nodeP,
  UINT16 createMask, UINT16 setMask, UINT32 bytesWritten,
  UINT16 numTableAttrs);
static BcmRet writeSingleMeEntry(FILE *fpP, const MeTrackNode_t *nodeP);
static BcmRet writeTrackedMesToFile(FILE *fpP, UINT32 *numEntriesWrittenP);
static BcmRet finalizeHeaderWithCrc(const char *tempFilePath,
  OmciMibPersistHeader_t *headerP, UINT32 numEntries);

/* Deserialization functions. */
static UINT32 deserializeBoolean(const UINT8 *bufP, UINT32 bufSize,
  UINT8 *valueP);
static UINT32 deserializeUint8(const UINT8 *bufP, UINT32 bufSize,
  UINT8 *valueP);
static UINT32 deserializeUint16(const UINT8 *bufP, UINT32 bufSize,
  UINT16 *valueP);
static UINT32 deserializeUint32(const UINT8 *bufP, UINT32 bufSize,
  UINT32 *valueP);
static UINT32 deserializeUint64(const UINT8 *bufP, UINT32 bufSize,
  UINT64 *valueP);
static UINT32 deserializeBasicAttribute(OmciAttrType attrType,
  UINT16 attrSize, const UINT8 *bufP, UINT32 bufSize, void *valueP);
static UINT32 deserializeStringAttribute(OmciAttrType attrType,
  const UINT8 *bufP, UINT32 bufSize, char **stringPP, UINT16 *lengthP);
static UINT32 deserializeAttribute(OmciAttrType attrType, UINT16 attrSize,
  const UINT8 *bufP, UINT32 bufSize, void *valueP);
static BcmRet readPersistHeader(FILE *fpP, OmciMibPersistHeader_t *headerP);
static BcmRet readPersistEntry(FILE *fpP, OmciMePersistEntry_t *entryP,
  UINT8 **serializedDataPP);
static BcmRet deserializeAndApplyAttributes(void *objP, UINT16 oid,
  UINT16 meId, UINT16 attrMask, const UINT8 *dataP, UINT32 dataLen);

/* Table attribute restoration functions. */
static BcmRet injectTableAttrOpcode(UINT16 taOid, char *hexStrP,
  UINT32 hexStrLen);
static BcmRet readTableAttrEntryHeader(FILE *fpP,
  OmciTableAttrPersistEntry_t *tableEntryP);
static BcmRet findTableAttrIndexAndBit(UINT16 meOid, UINT16 taOid,
  UINT16 *attrIndexP, UINT16 *attrBitP);
static BcmRet convertBinaryToHexString(const UINT8 *binaryP,
  UINT32 binaryLen, char **hexStrPP);
static BcmRet restoreSingleTableEntry(void *meObjP, OmciOidMeId *oidMeIdP,
  UINT16 attrIndex, UINT16 taOid, const UINT8 *entryBinaryP,
  UINT16 schemaSize, UINT16 entryIdx);
static BcmRet restoreTableEntries(void *meObjP, OmciOidMeId *oidMeIdP,
  UINT16 attrIndex, UINT16 taOid, const UINT8 *tableDataP,
  UINT32 tableDataLen, UINT16 schemaSize);
static BcmRet restoreSingleTableAttribute(FILE *fpP,
  const OmciMePersistEntry_t *entryP, UINT16 tableIdx, UINT16 *tableAttrOidP);
static BcmRet restoreTableAttributesFromFile(FILE *fpP,
  const OmciMePersistEntry_t *entryP, UINT16 **tableAttrOidsPP,
  UINT16 *numRestoredP);

/* Track tree repopulation functions. */
static void onMeRestored(const OmciMePersistEntry_t *entryP,
  const UINT16 *tableAttrOids, UINT16 numTableAttrs);

/* Save/restoration functions. */
static BcmRet saveMibDeltaLocked(const char *filePathP);
static BcmRet restoreMeInstance(FILE *fpP, const OmciMePersistEntry_t *entryP,
  const UINT8 *serializedDataP, MeRestoredCallback_t callbackFn);
static BcmRet restoreMibDeltaLocked(const char *filePathP);

/* Dump/debug helper functions. */
static void dumpBooleanAttribute(const OmciParamInfo_t *attrInfoP,
  const char *accessFlags, const UINT8 **dataPP, char *attrType[]);
static BcmRet dumpIntegerAttribute(const OmciParamInfo_t *attrInfoP,
  const char *accessFlags, const UINT8 **dataPP, char *attrType[]);
static void dumpHexBinaryAsTable(UINT16 oid, UINT16 attrBit,
  const OmciParamInfo_t *attrInfoP, const char *accessFlags,
  const char *strBufP, UINT16 strLen, char *attrType[]);
static BcmRet dumpStringAttribute(UINT16 oid, UINT16 attrBit,
  const OmciParamInfo_t *attrInfoP, const char *accessFlags,
  const UINT8 **dataPP, char *attrType[]);
static void dumpFallbackAttributes(UINT16 attrMask);
static BcmRet dumpPersistEntryAttributes(UINT16 oid,
  UINT16 meId, UINT16 attrMask,
  const UINT8 *serializedDataP, UINT16 dataLen);
static void dumpPersistFileHeader(const OmciMibPersistHeader_t *headerP);
static void dumpMeEntryBasicInfo(const OmciMePersistEntry_t *entryP,
  UINT32 entryIdx);
static void dumpMeEntryAttributes(const OmciMePersistEntry_t *entryP,
  const UINT8 *serializedDataP);
static void dumpTableAttributeData(const OmciMePersistEntry_t *entryP,
  const UINT8 *tableDataP, UINT32 tableDataLen, UINT16 tableAttrOid);
static BcmRet dumpSingleTableAttribute(FILE *fpP,
  const OmciMePersistEntry_t *entryP, UINT32 entryIdx, UINT16 tableIdx);
static BcmRet dumpMeEntryTableAttributes(FILE *fpP,
  const OmciMePersistEntry_t *entryP, UINT32 entryIdx);
static BcmRet dumpSingleMeEntry(FILE *fpP, UINT32 entryIdx);


/* ---- Private Variables ------------------------------------------------- */

/* Global persistence context. */
static MibPersistContext_t gPersistCtx;

/* Table attribute opcode injection information. */
static const OmciTableAttrOpcodeInfo gTableAttrOpcodeInfo[] =
{
    OMCI_TABLE_ATTR_OPCODE_INFO
    OMCI_TABLE_ATTR_OPCODE_INFO_VENDOR
};

static const UINT32 gTableAttrOpcodeInfoCount =
  sizeof(gTableAttrOpcodeInfo) / sizeof(OmciTableAttrOpcodeInfo);


/* ---- Functions --------------------------------------------------------- */

/*****************************************************************************
*  FUNCTION:  mibPersist_init
*  PURPOSE:   Initialize the MIB persistence module.
*  PARAMETERS:
*      None.
*  RETURNS:
*      BCMRET_SUCCESS on success, error code otherwise.
*  NOTES:
*      This function initializes the internal tracking data structures
*      (e.g., red-black tree). It must be called once during omcid
*      startup.
*****************************************************************************/
BcmRet mibPersist_init(void)
{
    if (gPersistCtx.isInitialized)
    {
        omciLog_notice("Already initialized");
        return BCMRET_SUCCESS;
    }

    /* Initialize the context structure. */
    memset(&gPersistCtx, 0, sizeof(MibPersistContext_t));

    /* Initialize the red-black tree with our compare function. */
    rbtree_init(&gPersistCtx.meTrackTree, compareMeTrackKeys);

    gPersistCtx.isDirty = FALSE;
    gPersistCtx.lastModifiedTime = 0;
    gPersistCtx.trackedMeCount = 0;
    gPersistCtx.isInitialized = TRUE;

    omciLog_notice("MIB persistence module initialized (using rbtree)");

    return BCMRET_SUCCESS;
}

/*****************************************************************************
*  FUNCTION:  freeTrackNodeWrapper
*  PURPOSE:   Wrapper function for rbtree_free callback.
*  PARAMETERS:
*      nodeP - Pointer to the node to free.
*      arg   - User argument (unused).
*  RETURNS:
*      None.
*  NOTES:
*      This wrapper adapts freeTrackNode() to the rbtree_free callback
*      signature.
*****************************************************************************/
static void freeTrackNodeWrapper(rbnode_t *nodeP,
  void *arg __attribute__((unused)))
{
    freeTrackNode((MeTrackNode_t*)nodeP);
}

/*****************************************************************************
*  FUNCTION:  mibPersist_cleanup
*  PURPOSE:   Clean up the MIB persistence module.
*  PARAMETERS:
*      None.
*  RETURNS:
*      None.
*  NOTES:
*      This function frees all allocated resources by the persistence
*      module. It is called during omcid shutdown.
*      Uses rbtree_free() to safely free all nodes without triggering
*      tree rebalancing that could invalidate node pointers.
*****************************************************************************/
void mibPersist_cleanup(void)
{
    if (!gPersistCtx.isInitialized)
    {
        omciLog_notice("Not initialized");
        return;
    }

    /*
     * Free all nodes in the tree using rbtree_free(). This uses post-order
     * traversal which safely visits all nodes without triggering
     * rebalancing operations.
     */
    rbtree_free(&gPersistCtx.meTrackTree, freeTrackNodeWrapper, NULL);

    /* Reset the entire context structure. */
    memset(&gPersistCtx, 0, sizeof(MibPersistContext_t));

    omciLog_notice("MIB persistence module cleaned up");
}

/*****************************************************************************
*  FUNCTION:  compareMeTrackKeys
*  PURPOSE:   Compare two MeTrackKey_t structures.
*  PARAMETERS:
*      key1 - Pointer to first key.
*      key2 - Pointer to second key.
*  RETURNS:
*      0 if equal, <0 if key1 < key2, >0 if key1 > key2.
*  NOTES:
*      This function is used by the red-black tree for key comparison.
*      It compares first by OID, then by ME ID for composite key ordering.
*****************************************************************************/
static SINT32 compareMeTrackKeys(const void *key1, const void *key2)
{
    const MeTrackKey_t *k1 = (const MeTrackKey_t*)key1;
    const MeTrackKey_t *k2 = (const MeTrackKey_t*)key2;

    /* Compare OID first. */
    if (k1->oid < k2->oid)
    {
        return -1;
    }
    else if (k1->oid > k2->oid)
    {
        return 1;
    }

    /* OIDs are equal, compare ME ID. */
    if (k1->meId < k2->meId)
    {
        return -1;
    }
    else if (k1->meId > k2->meId)
    {
        return 1;
    }

    /* Both OID and ME ID are equal. */
    return 0;
}

/*****************************************************************************
 * FUNCTION:  parseVersionString
 * PURPOSE:   Convert OMCISDK_VERSION string to UINT32.
 * PARAMETERS:
 *     versionStr - Version string in "X.Y.Z" format (e.g., "6.4.0").
 * RETURNS:
 *     UINT32 version encoded as: (major << 16) | (minor << 8) | patch
 *     Returns 0 on parse error.
 * NOTES:
 *     Examples:
 *       "6.4.0"  -> 0x00060400 = 394240
 *       "10.2.5" -> 0x000A0205 = 656901
 *****************************************************************************/
static UINT32 parseVersionString(const char *versionStr)
{
    unsigned int major = 0, minor = 0, patch = 0;

    if (versionStr == NULL)
    {
        return 0;
    }

    /* Parse version string "X.Y.Z". */
    if (sscanf(versionStr, "%u.%u.%u", &major, &minor, &patch) != 3)
    {
        /* If parse fails, try "X.Y" format. */
        if (sscanf(versionStr, "%u.%u", &major, &minor) != 2)
        {
            return 0;
        }
        patch = 0;
    }

    /* Validate ranges (each component must fit in 8 bits). */
    if ((major > 255) || (minor > 255) || (patch > 255))
    {
        return 0;
    }

    /* Encode as: (major << 16) | (minor << 8) | patch. */
    return ((major << 16) | (minor << 8) | patch);
}

/*****************************************************************************
*  FUNCTION:  freeTrackNode
*  PURPOSE:   Free a tracking node and its associated resources.
*  PARAMETERS:
*      nodeP - Pointer to the tracking node to free.
*  RETURNS:
*      None.
*  NOTES:
*      Frees the node. The key is embedded in the node structure, so no
*      separate deallocation is needed. Table attributes are stored as a
*      bitmask, so no separate deallocation needed.
*****************************************************************************/
static void freeTrackNode(MeTrackNode_t *nodeP)
{
    if (nodeP == NULL)
    {
        return;
    }

    /*
     * The key is embedded in the node structure (nodeP->key), and
     * nodeP->node.key points to it. No separate deallocation needed.
     */

    /* Free the node itself. */
    omciMem_free(nodeP);
}

/*****************************************************************************
*  FUNCTION:  mibPersist_markDirty
*  PURPOSE:   Mark the MIB persistence as dirty.
*  PARAMETERS:
*      None.
*  RETURNS:
*      None.
*  NOTES:
*      This function sets a flag indicating that the MIB has been modified
*      and needs to be saved. It is called after any tracking API.
*****************************************************************************/
void mibPersist_markDirty(void)
{
    gPersistCtx.isDirty = TRUE;
    /* Update timestamp (could use time() here if needed). */
    gPersistCtx.lastModifiedTime++;
}

/*****************************************************************************
*  FUNCTION:  mibPersist_clearDirty
*  PURPOSE:   Clear the MIB persistence dirty flag.
*  PARAMETERS:
*      None.
*  RETURNS:
*      None.
*  NOTES:
*      This function clears the dirty flag, typically after a successful
*      save operation.
*****************************************************************************/
void mibPersist_clearDirty(void)
{
    gPersistCtx.isDirty = FALSE;
}

/*****************************************************************************
*  FUNCTION:  mibPersist_isDirty
*  PURPOSE:   Check if the MIB persistence is dirty.
*  PARAMETERS:
*      None.
*  RETURNS:
*      TRUE if dirty, FALSE otherwise.
*  NOTES:
*      None.
*****************************************************************************/
UBOOL8 mibPersist_isDirty(void)
{
    return gPersistCtx.isDirty;
}

/*****************************************************************************
*  FUNCTION:  findTrackNode
*  PURPOSE:   Find a tracking node by OID and ME ID.
*  PARAMETERS:
*      oid - ME oid.
*      meId - ME instance ID.
*  RETURNS:
*      Pointer to tracking node if found, NULL otherwise.
*  NOTES:
*      This function performs O(log n) search using red-black tree.
*****************************************************************************/
static MeTrackNode_t *findTrackNode(UINT16 oid, UINT16 meId)
{
    MeTrackKey_t searchKey = {0};
    rbnode_t *rbnode = NULL;

    searchKey.oid = oid;
    searchKey.meId = meId;

    rbnode = rbtree_search(&gPersistCtx.meTrackTree, &searchKey);

    return (MeTrackNode_t*)rbnode;
}

/*****************************************************************************
*  FUNCTION:  mibPersist_trackMeCreated
*  PURPOSE:   Track ME creation by OLT.
*  PARAMETERS:
*      oid - ME oid.
*      meId - ME instance ID.
*      setByCreateMask - Bitmask of attrs in CREATE command.
*  RETURNS:
*      BCMRET_SUCCESS on success, error code otherwise.
*  NOTES:
*      This function creates a new tracking node for an OLT-created ME.
*      It tracks attributes set in CREATE command (oltSetByCreateMask).
*
*      If the ME is already tracked (duplicate), this function updates
*      the existing node rather than creating a new one.
*
*      This function is called after a successful OMCI CREATE command to
*      track which attributes were set by the OLT.
*****************************************************************************/
BcmRet mibPersist_trackMeCreated(UINT16 oid, UINT16 meId,
  UINT16 setByCreateMask)
{
    MeTrackNode_t *nodeP = NULL;
    UINT16 meTableAttrMask = 0;
    UINT16 regularAttrMask = 0;

    if (!gPersistCtx.isInitialized)
    {
        omciLog_error("Module not initialized");
        return BCMRET_INTERNAL_ERROR;
    }

    /*
     * Filter out table attributes from setByCreateMask.
     * Table attributes are tracked separately via tableAttrMask and
     * mibPersist_trackTableAttrModified().
     */
    getTableAttrMask(oid, &meTableAttrMask);
    regularAttrMask = setByCreateMask & ~meTableAttrMask;

    /* Check if ME is already tracked (duplicate). */
    nodeP = findTrackNode(oid, meId);
    if (nodeP != NULL)
    {
        omciLog_notice("ME already tracked oidMeId(%u,%u), updating masks",
          oid, meId);

        /* Update the masks for the existing node (regular attrs only). */
        nodeP->oltSetByCreateMask = regularAttrMask;

        mibPersist_markDirty();
        return BCMRET_SUCCESS;
    }

    /* Allocate new tracking node. */
    nodeP = (MeTrackNode_t*)omciMem_alloc(sizeof(MeTrackNode_t));
    if (nodeP == NULL)
    {
        omciLog_error("Failed to allocate node");
        return BCMRET_RESOURCE_EXCEEDED;
    }

    /* Initialize the node with regular attrs only. */
    initTrackNode(nodeP, oid, meId, regularAttrMask, 0, 0, CREATOR_OLT);

    /* Insert into red-black tree. */
    if (rbtree_insert(&gPersistCtx.meTrackTree, &nodeP->node) == NULL)
    {
        omciLog_error("Failed to insert into tree");
        omciMem_free(nodeP);
        return BCMRET_INTERNAL_ERROR;
    }

    gPersistCtx.trackedMeCount++;

    mibPersist_markDirty();

    omciLog_notice("Tracked ME Create oidMeId(%u,%u), "
      "setByCreate=0x%04X (table attrs excluded)",
      oid, meId, regularAttrMask);

    return BCMRET_SUCCESS;
}

/*****************************************************************************
*  FUNCTION:  mibPersist_trackMeSet
*  PURPOSE:   Track ME modification by OLT.
*  PARAMETERS:
*      oid - ME oid.
*      meId - ME instance ID.
*      setAttrMask - Bitmask of attributes modified in SET command.
*  RETURNS:
*      BCMRET_SUCCESS on success, error code otherwise.
*  NOTES:
*      This function handles two scenarios:
*      1. OLT-created ME: Accumulate modified attributes into
*         oltModifiedMask.
*      2. ONU-created ME: Create new tracking entry with CREATOR_ONU_MODIFIED.
*
*      This function is be called after a successful OMCI SET command to
*      track which attributes were modified by the OLT.
*****************************************************************************/
BcmRet mibPersist_trackMeSet(UINT16 oid, UINT16 meId, UINT16 setAttrMask)
{
    MeTrackNode_t *nodeP = NULL;
    UINT16 meTableAttrMask = 0;
    UINT16 regularAttrMask = 0;

    if (!gPersistCtx.isInitialized)
    {
        omciLog_error("Module not initialized");
        return BCMRET_INTERNAL_ERROR;
    }

    if (setAttrMask == 0)
    {
        /* No attributes modified, nothing to track. */
        omciLog_debug("No attributes modified oidMeId(%u,%u)", oid, meId);
        return BCMRET_SUCCESS;
    }

    /*
     * Filter out table attributes from setAttrMask.
     * Table attributes are tracked separately via tableAttrMask and
     * mibPersist_trackTableAttrModified().
     */
    getTableAttrMask(oid, &meTableAttrMask);
    regularAttrMask = setAttrMask & ~meTableAttrMask;

    if (regularAttrMask == 0)
    {
        /* Only table attributes were set, nothing to track here. */
        omciLog_debug("Only table attrs set for oidMeId(%u,%u), mask=0x%04X",
          oid, meId, setAttrMask);
        return BCMRET_SUCCESS;
    }

    /* Search for existing tracking node. */
    nodeP = findTrackNode(oid, meId);

    if (nodeP != NULL)
    {
        /*
         * ME is already tracked (OLT-created, or previously
         * modified ONU ME).
         */

        if (nodeP->creator == CREATOR_OLT)
        {
            /* OLT-created ME: Accumulate modified regular attributes only. */
            nodeP->oltModifiedMask |= regularAttrMask;

            omciLog_notice("Updated OLT-created ME oidMeId(%u,%u), "
              "oltMod=0x%04X (table attrs excluded)",
              oid, meId, nodeP->oltModifiedMask);
        }
        else
        {
            /*
             * ONU-created ME (CREATOR_ONU_MODIFIED): Accumulate
             * modified regular attributes only.
             */
            nodeP->oltModifiedMask |= regularAttrMask;

            omciLog_notice("Updated ONU-created ME "
              "oidMeId(%u,%u), oltMod=0x%04X (table attrs excluded)",
              oid, meId, nodeP->oltModifiedMask);
        }

        mibPersist_markDirty();
        return BCMRET_SUCCESS;
    }

    /* ME not tracked yet - this is an ONU-created ME being modified by OLT. */

    /* Allocate new tracking node. */
    nodeP = (MeTrackNode_t*)omciMem_alloc(sizeof(MeTrackNode_t));
    if (nodeP == NULL)
    {
        omciLog_error("Failed to allocate node");
        return BCMRET_RESOURCE_EXCEEDED;
    }

    /* Initialize the node for ONU-created ME with regular attrs only. */
    initTrackNode(nodeP, oid, meId,
      0,                /* oltSetByCreateMask - not created by OLT. */
      regularAttrMask,  /* oltModifiedMask - track modified regular attrs. */
      0,                /* tableAttrMask. */
      CREATOR_ONU_MODIFIED);

    /* Insert into red-black tree. */
    if (rbtree_insert(&gPersistCtx.meTrackTree, &nodeP->node) == NULL)
    {
        omciLog_error("Failed to insert into tree");
        omciMem_free(nodeP);
        return BCMRET_INTERNAL_ERROR;
    }

    gPersistCtx.trackedMeCount++;

    mibPersist_markDirty();

    omciLog_notice("Tracked ONU-created ME modification "
      "oidMeId(%u,%u), oltMod=0x%04X",
      oid, meId, setAttrMask);

    return BCMRET_SUCCESS;
}

/*****************************************************************************
*  FUNCTION:  mibPersist_untrackMe
*  PURPOSE:   Untrack upon ME deletion.
*  PARAMETERS:
*      oid - ME oid.
*      meId - ME instance ID.
*  RETURNS:
*      BCMRET_SUCCESS on success, error code otherwise.
*  NOTES:
*      This function is called after a successful OMCI DELETE command to
*      remove the ME from the tracking system. It frees all associated
*      resources including the node itself.
*****************************************************************************/
BcmRet mibPersist_untrackMe(UINT16 oid, UINT16 meId)
{
    MeTrackKey_t searchKey = {0};
    rbnode_t *rbnode = NULL;
    MeTrackNode_t *nodeP = NULL;

    if (!gPersistCtx.isInitialized)
    {
        omciLog_error("Module not initialized");
        return BCMRET_INTERNAL_ERROR;
    }

    /* Search for the node to delete. */
    searchKey.oid = oid;
    searchKey.meId = meId;

    rbnode = rbtree_delete(&gPersistCtx.meTrackTree, &searchKey);
    if (rbnode == NULL)
    {
        /*
         * ME not found in tracking tree - this is not an error.
         * The ME may not have been tracked (e.g., ONU-created ME never
         * modified).
         */
        omciLog_debug("ME not tracked oidMeId(%u,%u)", oid, meId);
        return BCMRET_SUCCESS;
    }

    /* Free the node and its resources. */
    nodeP = (MeTrackNode_t*)rbnode;
    freeTrackNode(nodeP);
    gPersistCtx.trackedMeCount--;

    mibPersist_markDirty();

    omciLog_notice("Untracked ME oidMeId(%u,%u)", oid, meId);

    return BCMRET_SUCCESS;
}

/*****************************************************************************
*  FUNCTION:  getTableAttrMask
*  PURPOSE:   Get the bitmask of table attributes for a given ME class.
*  PARAMETERS:
*      oid - ME class OID.
*      tableAttrMaskP - Output: Bitmask of table attributes.
*  RETURNS:
*      BCMRET_SUCCESS on success, error code otherwise.
*  NOTES:
*      This function queries the OMCI schema to determine which attributes
*      are table attributes for the given ME class. Returns a bitmask where
*      each set bit represents a table attribute.
*****************************************************************************/
static BcmRet getTableAttrMask(UINT16 oid, UINT16 *tableAttrMaskP)
{
    UINT16 bit;
    UINT16 tableAttrMask = 0;
    BcmRet ret = BCMRET_SUCCESS;

    if (tableAttrMaskP == NULL)
    {
        return BCMRET_INVALID_ARGUMENTS;
    }

    /* Check each bit (0-15) to see if it's a table attribute. */
    for (bit = 0; bit < OMCI_ME_ATTR_COUNT_MAX; bit++)
    {
        UINT16 attrBit = (1 << bit);
        OmciTableAttrInfo_t tableInfo = {0};

        /* Try to get table attribute info for this bit. */
        ret = omciUtl_getTableAttrInfo(oid, attrBit, &tableInfo);
        if (ret == BCMRET_SUCCESS)
        {
            /* This is a table attribute. */
            tableAttrMask |= attrBit;
        }
    }

    *tableAttrMaskP = tableAttrMask;
    return BCMRET_SUCCESS;
}

/*****************************************************************************
*  FUNCTION:  mibPersist_trackTableAttrModified
*  PURPOSE:   Track table attribute modification.
*  PARAMETERS:
*      oid - ME oid.
*      meId - ME instance ID.
*      attrBit - Table attribute bitmask (single bit set).
*  RETURNS:
*      BCMRET_SUCCESS on success, error code otherwise.
*  NOTES:
*      This function sets the bit for the table attribute in the tracking
*      node's tableAttrMask. If the ME is not yet tracked, it creates a
*      new tracking node with CREATOR_ONU_MODIFIED.
*
*      The attrBit parameter should have exactly one bit set (e.g., 0x0001,
*      0x0002, 0x0004, etc.). The bitmask is stored directly in tableAttrMask.
*      When saving to file, omciUtl_getTableAttrInfo() can be used to get
*      the table attribute OID from the bitmask.
*
*      This function is called when a table attribute is modified via
*      OMCI SET or SET-TABLE command. It tracks which table attributes
*      have been configured by the OLT.
*****************************************************************************/
BcmRet mibPersist_trackTableAttrModified(UINT16 oid, UINT16 meId,
  UINT16 attrBit)
{
    MeTrackNode_t *nodeP = NULL;
    omciMeInfo_t *meInfoP = NULL;
    OmciMdmOidClassId_t info = {0};
    MeCreator_e creator = CREATOR_ONU_MODIFIED;

    if (!gPersistCtx.isInitialized)
    {
        omciLog_error("Module not initialized");
        return BCMRET_INTERNAL_ERROR;
    }

    /* Validate that exactly one bit is set. */
    if ((attrBit == 0) || ((attrBit & (attrBit - 1)) != 0))
    {
        omciLog_error("Invalid attrBit "
          "0x%04X (must have exactly one bit set)", attrBit);
        return BCMRET_INVALID_ARGUMENTS;
    }

    /* Find or create tracking node. */
    nodeP = findTrackNode(oid, meId);

    if (nodeP == NULL)
    {
        /*
         * ME not tracked yet - need to determine if it's OLT or ONU created.
         * Check the ME info flags to determine creator.
         */

        info.mdmOid = oid;
        omciUtl_oidToClassId(&info);
        meInfoP = omciUtl_getOmciMeInfo(info.classId);

        if (meInfoP != NULL)
        {
            /* Check if this is an ONU-created ME. */
            if (meInfoP->flags & OMCI_ME_FLAG_ONU)
            {
                creator = CREATOR_ONU_MODIFIED;
                omciLog_debug("ME class %u is ONU-created", info.classId);
            }
            else
            {
                /*
                 * OLT-created ME - this shouldn't normally happen because
                 * it should be tracked via mibPersist_trackMeCreated()
                 * before table attributes are modified. Log an error.
                 */
                creator = CREATOR_OLT;
                omciLog_error("ME class %u is OLT-created but not tracked",
                  info.classId);
            }
        }
        else
        {
            omciLog_error("Failed to get ME info for oid=%u, class=%u, "
              "defaulting to ONU_MODIFIED", oid, info.classId);
            creator = CREATOR_ONU_MODIFIED;
        }

        /* Create new tracking node. */
        nodeP = (MeTrackNode_t*)omciMem_alloc(sizeof(MeTrackNode_t));
        if (nodeP == NULL)
        {
            omciLog_error("Failed to allocate node");
            return BCMRET_RESOURCE_EXCEEDED;
        }

        /* Initialize the node. */
        initTrackNode(nodeP, oid, meId, 0, 0, 0, creator);

        /* Insert into tree. */
        if (rbtree_insert(&gPersistCtx.meTrackTree, &nodeP->node) == NULL)
        {
            omciLog_error("Failed to insert into tree");
            omciMem_free(nodeP);
            return BCMRET_INTERNAL_ERROR;
        }
        gPersistCtx.trackedMeCount++;
    }

    /* Set bit for this table attribute. */
    nodeP->tableAttrMask |= attrBit;

    mibPersist_markDirty();

    omciLog_notice("Tracked table attr, oidMeId(%u,%u), attrBit=0x%04X, "
      "finalMask=0x%04X, creator=%u",
      oid, meId, attrBit, nodeP->tableAttrMask, nodeP->creator);

    return BCMRET_SUCCESS;
}

/*****************************************************************************
*  FUNCTION:  countTableAttributes
*  PURPOSE:   Count the number of table attributes in a bitmask.
*  PARAMETERS:
*      tableAttrMask - Table attribute bitmask.
*  RETURNS:
*      Number of table attributes (number of bits set).
*  NOTES:
*      Simple bit counting utility.
*****************************************************************************/
static UINT16 countTableAttributes(UINT16 tableAttrMask)
{
    UINT16 count = 0;
    UINT16 bit;

    for (bit = 0; bit < OMCI_ME_ATTR_COUNT_MAX; bit++)
    {
        if (tableAttrMask & (1 << bit))
        {
            count++;
        }
    }

    return count;
}

/*****************************************************************************
*  FUNCTION:  writeSingleTableAttribute
*  PURPOSE:   Write a single table attribute to file.
*  PARAMETERS:
*      fpP - File pointer.
*      oidMeIdP - OID/MEID structure.
*      meOid - ME oid.
*      attrBit - Table attribute bit.
*  RETURNS:
*      BCMRET_SUCCESS on success, error code otherwise.
*  NOTES:
*      Gets table data from MIB and writes header + data to file.
*****************************************************************************/
static BcmRet writeSingleTableAttribute(FILE *fpP, OmciOidMeId *oidMeIdP,
  UINT16 meOid, UINT16 attrBit)
{
    OmciTableAttrPersistEntry_t tableEntry = {0};
    OmciTableAttrInfo_t tableAttrInfo = {0};
    void *tableDataP = NULL;
    UINT32 tableSize = 0;
    BcmRet ret = BCMRET_SUCCESS;

    if ((fpP == NULL) || (oidMeIdP == NULL))
    {
        omciLog_error("NULL parameter");
        return BCMRET_INVALID_ARGUMENTS;
    }

    /* Get table attribute info from bitmask. */
    ret = omciUtl_getTableAttrInfo(meOid, attrBit, &tableAttrInfo);
    if (ret != BCMRET_SUCCESS)
    {
        omciLog_error("omciUtl_getTableAttrInfo() failed for meOid=%u, "
          "attrBit=0x%04X, ret=%d", meOid, attrBit, ret);
        return ret;
    }

    omciLog_debug("Save table attr: meOid=%u, taOid=%u",
      meOid, tableAttrInfo.attrOid);

    /* Get table attribute data from MIB. */
    ret = (BcmRet)osapi_getMeTableAttrWholeLocked(oidMeIdP,
      tableAttrInfo.attrOid, &tableAttrInfo, &tableDataP, &tableSize);
    if (ret != BCMRET_SUCCESS)
    {
        omciLog_error("osapi_getMeTableAttrWholeLocked() failed for "
          "taOid=%u, ret=%d", tableAttrInfo.attrOid, ret);
        /* Write entry with zero size to maintain file format. */
        tableSize = 0;
        tableDataP = NULL;
    }
    else
    {
        omciLog_debug("Save table attr: got table data "
          "taOid=%u, size=%u", tableAttrInfo.attrOid, tableSize);
    }

    /* Prepare table attribute entry header. */
    memset(&tableEntry, 0, sizeof(tableEntry));
    tableEntry.tableAttrOid = htons(tableAttrInfo.attrOid);
    tableEntry.tableSize = htonl(tableSize);

    /* Write table attribute entry header. */
    if (fwrite(&tableEntry, sizeof(tableEntry), 1, fpP) != 1)
    {
        omciLog_error("Failed to write table attr entry for taOid=%u",
          tableAttrInfo.attrOid);
        if (tableDataP != NULL)
        {
            omciMem_free(tableDataP);
        }
        return BCMRET_INTERNAL_ERROR;
    }

    /* Write table data if available. */
    if (tableSize > 0 && tableDataP != NULL)
    {
        if (fwrite(tableDataP, 1, tableSize, fpP) != tableSize)
        {
            omciLog_error("Failed to write table data for taOid=%u",
              tableAttrInfo.attrOid);
            omciMem_free(tableDataP);
            return BCMRET_INTERNAL_ERROR;
        }

        omciLog_debug("Wrote table data taOid=%u, size=%u",
          tableAttrInfo.attrOid, tableSize);
    }

    /* Free table data. */
    if (tableDataP != NULL)
    {
        omciMem_free(tableDataP);
    }

    return BCMRET_SUCCESS;
}

/*****************************************************************************
*  FUNCTION:  writeTableAttributes
*  PURPOSE:   Write all table attributes for an ME to file.
*  PARAMETERS:
*      fpP - File pointer.
*      nodeP - ME tracking node.
*      numTableAttrs - Number of table attributes.
*  RETURNS:
*      BCMRET_SUCCESS on success, error code otherwise.
*  NOTES:
*      Iterates through table attribute mask and writes each one.
*****************************************************************************/
static BcmRet writeTableAttributes(FILE *fpP, const MeTrackNode_t *nodeP,
  UINT16 numTableAttrs)
{
    OmciOidMeId oidMeId = {0};
    UINT16 bit;
    BcmRet ret = BCMRET_SUCCESS;

    if ((fpP == NULL) || (nodeP == NULL) || (numTableAttrs == 0))
    {
        return BCMRET_SUCCESS;  /* Nothing to write. */
    }

    omciLog_debug("Save table attrs: oidMeId(%u,%u), "
      "numTableAttrs=%u, tableAttrMask=0x%04X",
      nodeP->key.oid, nodeP->key.meId, numTableAttrs, nodeP->tableAttrMask);

    setOidMeId(oidMeId, nodeP->key.oid, nodeP->key.meId);

    /* Iterate through table attribute mask. */
    for (bit = 0; bit < OMCI_ME_ATTR_COUNT_MAX; bit++)
    {
        UINT16 attrBit;

        if (!(nodeP->tableAttrMask & (1 << bit)))
        {
            continue;
        }

        attrBit = (1 << bit);

        omciLog_debug("Save table attr: oidMeId(%u,%u), "
          "bit=%u, attrBit=0x%04X",
          nodeP->key.oid, nodeP->key.meId, bit, attrBit);

        ret = writeSingleTableAttribute(fpP, &oidMeId, nodeP->key.oid, attrBit);
        if (ret != BCMRET_SUCCESS)
        {
            omciLog_error("Failed to write table attribute bit=%u, ret=%d",
              bit, ret);
            /* Continue with next table attribute. */
        }
    }

    omciLog_debug("Wrote %u table attrs for ME oidMeId(%u,%u), mask=0x%04X",
      numTableAttrs, nodeP->key.oid, nodeP->key.meId, nodeP->tableAttrMask);

    return BCMRET_SUCCESS;
}

/*****************************************************************************
*  FUNCTION:  writeMeEntryHeader
*  PURPOSE:   Write ME entry header to file.
*  PARAMETERS:
*      fpP - File pointer.
*      nodeP - ME tracking node.
*      createMask - CREATE attribute mask (already excludes table attrs).
*      setMask - SET attribute mask (already excludes table attrs).
*      bytesWritten - Number of bytes of serialized data.
*      numTableAttrs - Number of table attributes.
*  RETURNS:
*      BCMRET_SUCCESS on success, error code otherwise.
*  NOTES:
*      Prepares and writes the OmciMePersistEntry_t header with separate
*      CREATE and SET masks for accurate restoration. These masks already
*      have table attributes filtered out by the tracking functions.
*****************************************************************************/
static BcmRet writeMeEntryHeader(FILE *fpP, const MeTrackNode_t *nodeP,
  UINT16 createMask, UINT16 setMask, UINT32 bytesWritten,
  UINT16 numTableAttrs)
{
    OmciMePersistEntry_t meEntry = {0};

    if ((fpP == NULL) || (nodeP == NULL))
    {
        omciLog_error("NULL parameter");
        return BCMRET_INVALID_ARGUMENTS;
    }

    /* Prepare ME entry header. */
    memset(&meEntry, 0, sizeof(meEntry));
    meEntry.oid = htons(nodeP->key.oid);
    meEntry.meId = htons(nodeP->key.meId);
    meEntry.creator = (UINT8)nodeP->creator;
    meEntry.createAttrMask = htons(createMask);
    meEntry.setAttrMask = htons(setMask);
    meEntry.dataLen = htons((UINT16)bytesWritten);
    meEntry.numTableAttrs = htons(numTableAttrs);
    meEntry.reserved = 0;

    omciLog_debug("Writing ME entry: oidMeId(%u,%u), "
      "createMask=0x%04X, setMask=0x%04X, dataLen=%u, numTableAttrs=%u",
      nodeP->key.oid, nodeP->key.meId, createMask, setMask,
      bytesWritten, numTableAttrs);

    /* Write ME entry header. */
    if (fwrite(&meEntry, sizeof(meEntry), 1, fpP) != 1)
    {
        omciLog_error("Failed to write ME entry header for oidMeId(%u,%u)",
          nodeP->key.oid, nodeP->key.meId);
        return BCMRET_INTERNAL_ERROR;
    }

    return BCMRET_SUCCESS;
}

/*****************************************************************************
*  FUNCTION:  writeSingleMeEntry
*  PURPOSE:   Write a single ME entry (header + attributes + table attrs)
*             to file.
*  PARAMETERS:
*      fpP - File pointer.
*      nodeP - ME tracking node.
*  RETURNS:
*      BCMRET_SUCCESS on success, error code otherwise.
*  NOTES:
*      Handles serialization, header writing, and table attribute writing
*      for one ME.
*****************************************************************************/
static BcmRet writeSingleMeEntry(FILE *fpP, const MeTrackNode_t *nodeP)
{
    UINT16 combinedMask;
    UINT8 serializeBuffer[MAX_ME_SERIALIZE_SIZE] = {0};
    UINT32 bytesWritten = 0;
    UINT16 numTableAttrs = 0;
    BcmRet ret = BCMRET_SUCCESS;

    if ((fpP == NULL) || (nodeP == NULL))
    {
        omciLog_error("NULL parameter");
        return BCMRET_INVALID_ARGUMENTS;
    }

    /* Calculate combined attribute mask for serialization. */
    combinedMask = nodeP->oltSetByCreateMask | nodeP->oltModifiedMask;

    /*
     * Skip MEs with no attributes to save, UNLESS the ME was created by
     * the OLT. OLT-created MEs must be persisted even with no attributes
     * (e.g., MEs without set-by-create attributes like LargeString) so
     * that the ME instance is re-created on restore.
     */
    if ((combinedMask == 0) && (nodeP->tableAttrMask == 0) &&
      (nodeP->creator != CREATOR_OLT))
    {
        return BCMRET_SUCCESS;  /* Nothing to save. */
    }

    /*
     * Validate OID against current schema before persisting. An OID with
     * no schema entry (e.g., container/parent MEs) cannot be restored, so
     * skip it to avoid writing unrestorable entries.
     */
    if (omciUtl_getObjSize(nodeP->key.oid) == 0)
    {
        omciLog_notice("Skipping persist of OID %u meId %u (not in schema)",
          nodeP->key.oid, nodeP->key.meId);
        return BCMRET_SUCCESS;
    }

    /*
     * Serialize regular attributes to buffer.
     * Note: oltSetByCreateMask and oltModifiedMask already exclude table
     * attrs (filtered in mibPersist_trackMeCreated/Set).
     * Table attributes are written separately in their own section.
     */
    ret = serializeMeAttributes(nodeP->key.oid, nodeP->key.meId,
      combinedMask, serializeBuffer,
      sizeof(serializeBuffer), &bytesWritten);
    if (ret != BCMRET_SUCCESS)
    {
        omciLog_error("Failed to serialize ME oidMeId(%u,%u)",
          nodeP->key.oid, nodeP->key.meId);
        return ret;
    }

    /* Count table attributes. */
    numTableAttrs = countTableAttributes(nodeP->tableAttrMask);

    /* Write ME entry header with separate masks. */
    ret = writeMeEntryHeader(fpP, nodeP,
      nodeP->oltSetByCreateMask, nodeP->oltModifiedMask,
      bytesWritten, numTableAttrs);
    if (ret != BCMRET_SUCCESS)
    {
        return ret;
    }

    /* Write serialized attribute data. */
    if (bytesWritten > 0)
    {
        if (fwrite(serializeBuffer, 1, bytesWritten, fpP) != bytesWritten)
        {
            omciLog_error("Failed to write attribute data for oidMeId(%u,%u)",
              nodeP->key.oid, nodeP->key.meId);
            return BCMRET_INTERNAL_ERROR;
        }
        omciLog_debug("Wrote %u bytes of attribute data", bytesWritten);
    }

    /* Write table attributes (if any). */
    if (numTableAttrs > 0)
    {
        ret = writeTableAttributes(fpP, nodeP, numTableAttrs);
        if (ret != BCMRET_SUCCESS)
        {
            omciLog_error("Failed to write table attributes "
              "for oidMeId(%u,%u), ret=%d",
              nodeP->key.oid, nodeP->key.meId, ret);
            /* Continue anyway - regular attributes were written. */
        }
    }

    return BCMRET_SUCCESS;
}

/*****************************************************************************
*  FUNCTION:  writeTrackedMesToFile
*  PURPOSE:   Write all tracked MEs to the persist file.
*  PARAMETERS:
*      fpP - File pointer (opened for writing).
*      numEntriesWrittenP - Output: Number of ME entries written.
*  RETURNS:
*      BCMRET_SUCCESS on success, error code otherwise.
*  NOTES:
*      This function traverses the tracking tree and writes each ME entry
*      to the file. For each ME:
*      1. Serialize regular attributes.
*      2. Write ME entry header.
*      3. Write serialized attribute data.
*      4. Write table attributes (if any).
*
*      MEs with no attributes to save are skipped.
*
*      Serialization errors for individual MEs are logged but don't stop
*      processing of other MEs.
*
*      Also refer to "Implementation notes - ME restoration order and
*      pointer dependencies".
*****************************************************************************/
static BcmRet writeTrackedMesToFile(FILE *fpP, UINT32 *numEntriesWrittenP)
{
    MeTrackNode_t *nodeP = NULL;
    UINT32 numEntriesWritten = 0;
    UINT16 combinedMask;
    BcmRet ret = BCMRET_SUCCESS;

    if ((fpP == NULL) || (numEntriesWrittenP == NULL))
    {
        omciLog_error("NULL parameter");
        return BCMRET_INVALID_ARGUMENTS;
    }

    *numEntriesWrittenP = 0;

    /* Traverse all tracked MEs and serialize them in sorted order. */
    nodeP = (MeTrackNode_t*)rbtree_first(&gPersistCtx.meTrackTree);
    while ((rbnode_t*)nodeP != gPersistCtx.meTrackTree.null_node)
    {
        /* Write this ME entry to file. */
        ret = writeSingleMeEntry(fpP, nodeP);
        if (ret == BCMRET_SUCCESS)
        {
            /* Only count successfully written entries. */
            combinedMask = nodeP->oltSetByCreateMask | nodeP->oltModifiedMask;
            if ((combinedMask != 0) || (nodeP->tableAttrMask != 0) ||
              (nodeP->creator == CREATOR_OLT))
            {
                numEntriesWritten++;
            }
        }
        else
        {
            omciLog_error("Failed to write ME entry oidMeId(%u,%u), ret=%d",
              nodeP->key.oid, nodeP->key.meId, ret);
            /* Continue with next ME instead of failing entire save. */
        }

        /* Move to next node in tree. */
        nodeP = (MeTrackNode_t*)rbtree_next((rbnode_t*)nodeP,
          gPersistCtx.meTrackTree.null_node);
    }

    *numEntriesWrittenP = numEntriesWritten;
    return BCMRET_SUCCESS;
}

/*****************************************************************************
*  FUNCTION:  finalizeHeaderWithCrc
*  PURPOSE:   Calculate CRC32 and finalize file header.
*  PARAMETERS:
*      tempFilePath - Path to temporary file.
*      headerP - Header structure to update.
*      numEntries - Number of ME entries written.
*  RETURNS:
*      BCMRET_SUCCESS on success, error code otherwise.
*  NOTES:
*      This function:
*      1. Updates header with numEntries
*      2. Writes updated header to file
*      3. Calculates CRC32 of entire file
*      4. Updates header with CRC32
*      5. Writes final header
*****************************************************************************/
static BcmRet finalizeHeaderWithCrc(const char *tempFilePath,
  OmciMibPersistHeader_t *headerP, UINT32 numEntries)
{
    FILE *fpP = NULL;
    UINT32 crc32;

    if ((tempFilePath == NULL) || (headerP == NULL))
    {
        omciLog_error("NULL parameter");
        return BCMRET_INVALID_ARGUMENTS;
    }

    /* Update header with actual number of entries. */
    headerP->numEntries = htonl(numEntries);

    /* Open file for reading/writing to update header. */
    fpP = fopen(tempFilePath, "r+b");
    if (fpP == NULL)
    {
        omciLog_error("Cannot reopen temp file for header update");
        return BCMRET_INTERNAL_ERROR;
    }

    /* Write updated header (with numEntries). */
    if (fwrite(headerP, sizeof(*headerP), 1, fpP) != 1)
    {
        omciLog_error("Failed to update header");
        fclose(fpP);
        return BCMRET_INTERNAL_ERROR;
    }

    /* Close and reopen for CRC calculation. */
    fclose(fpP);

    fpP = fopen(tempFilePath, "rb");
    if (fpP == NULL)
    {
        omciLog_error("Cannot reopen temp file for CRC");
        return BCMRET_INTERNAL_ERROR;
    }

    /* Calculate CRC32. */
    crc32 = calculateFileCrc32(fpP);
    fclose(fpP);

    if (crc32 == 0)
    {
        omciLog_error("Failed to calculate CRC32");
        return BCMRET_INTERNAL_ERROR;
    }

    /* Reopen file to write final header with CRC32. */
    fpP = fopen(tempFilePath, "r+b");
    if (fpP == NULL)
    {
        omciLog_error("Cannot reopen temp file for CRC update");
        return BCMRET_INTERNAL_ERROR;
    }

    /* Update header with CRC32. */
    headerP->crc32 = htonl(crc32);
    if (fwrite(headerP, sizeof(*headerP), 1, fpP) != 1)
    {
        omciLog_error("Failed to write final header");
        fclose(fpP);
        return BCMRET_INTERNAL_ERROR;
    }

    fclose(fpP);

    omciLog_debug("Finalized header (entries=%u, crc32=0x%08X)",
      numEntries, crc32);

    return BCMRET_SUCCESS;
}

/*****************************************************************************
*  FUNCTION:  saveMibDeltaLocked
*  PURPOSE:   Save MIB delta to persistent storage.
*  PARAMETERS:
*      filePathP - Path to persist file (typically MIB_PERSIST_FILE).
*  RETURNS:
*      BCMRET_SUCCESS on success, error code otherwise.
*  NOTES:
*      This function saves all tracked ME modifications to the specified
*      file. It performs an atomic write (write to temp file, then rename)
*      to ensure data integrity.
*
*      The save operation is called when triggered by omcid timer.
*
*      SAVE PROCESS:
*      1. Traverse all tracked MEs in the tracking tree
*      2. For each tracked ME:
*         a. Call mibWrapper_getObjByOidMeId() to get current ME from MIB
*         b. Serialize only the tracked attributes (based on attr masks)
*         c. If table attributes tracked, call
*            osapi_getMeTableAttrWholeLocked()
*         d. Write serialized data to file
*      3. Calculate CRC32 and update header
*      4. Atomic rename to final filename
*
*      The file format is documented in omci_mib_persist.h.
*****************************************************************************/
static BcmRet saveMibDeltaLocked(const char *filePathP)
{
    FILE *fpP = NULL;
    char tempFilePath[BUFLEN_256] = {0};
    char backupFilePath[BUFLEN_256] = {0};
    OmciMibPersistHeader_t header = {0};
    UINT32 numEntriesWritten = 0;
    UINT32 sdkVersion = 0;
    UINT32 mibDataSyncValue = 0;
    BcmRet ret = BCMRET_SUCCESS;

    /* Validate parameters. */
    if (filePathP == NULL)
    {
        omciLog_error("NULL file path");
        return BCMRET_INVALID_ARGUMENTS;
    }

    /* Create temporary file path. */
    snprintf(tempFilePath, sizeof(tempFilePath), "%s.tmp", filePathP);
    snprintf(backupFilePath, sizeof(backupFilePath), "%s.bak", filePathP);

    /* Open temporary file for writing. */
    fpP = fopen(tempFilePath, "wb");
    if (fpP == NULL)
    {
        omciLog_error("Cannot create temp file: %s",
          tempFilePath);
        return BCMRET_INTERNAL_ERROR;
    }

    /*
     * Initialize header. CRC32 and numEntries will be updated after
     * writing all MEs.
     */
    memset(&header, 0, sizeof(header));
    header.magic = htonl(MIB_PERSIST_MAGIC);

    /* Set version from OMCISDK_VERSION. */
    sdkVersion = parseVersionString(OMCISDK_VERSION);
    if (sdkVersion == 0)
    {
        omciLog_error("Failed to parse OMCISDK_VERSION: %s", OMCISDK_VERSION);
        fclose(fpP);
        unlink(tempFilePath);
        return BCMRET_INTERNAL_ERROR;
    }

    header.version = htonl(sdkVersion);
    header.crc32 = 0;  /* Will be calculated after writing all data. */

    omciLog_debug("Saving with OMCISDK version %s (0x%08X)",
      OMCISDK_VERSION, sdkVersion);

    /* Get mibDataSync value from ONU_DATA ME (attribute 2). */
    ret = (BcmRet)mibWrapper_getAttrValueInt(MDMOID_ONU_DATA, 0,
      "mibDataSync", &mibDataSyncValue);
    if (ret == BCMRET_SUCCESS)
    {
        /* Validate range per G.988 spec (1 byte, 0-255). */
        if (mibDataSyncValue > 255)
        {
            omciLog_error("mibDataSync value %u exceeds valid range (0-255), "
              "truncating to %u", mibDataSyncValue, mibDataSyncValue & 0xFF);
            mibDataSyncValue &= 0xFF;
        }
        header.mibDataSync = (UINT8)mibDataSyncValue;
        omciLog_debug("mibDataSync=%u", mibDataSyncValue);
    }
    else
    {
        omciLog_notice("Failed to get mibDataSync, ret=%d, using 0", ret);
        header.mibDataSync = 0;
    }

    /* Zero out padding bytes for clean binary format. */
    memset(header.padding, 0, sizeof(header.padding));

    header.numEntries = 0;  /* Will be updated after writing all MEs. */

    /* Write initial header (will be updated later with CRC32 and numEntries). */
    if (fwrite(&header, sizeof(header), 1, fpP) != 1)
    {
        omciLog_error("Failed to write header");
        fclose(fpP);
        unlink(tempFilePath);
        return BCMRET_INTERNAL_ERROR;
    }

    /* Write all tracked MEs to file. */
    ret = writeTrackedMesToFile(fpP, &numEntriesWritten);
    if (ret != BCMRET_SUCCESS)
    {
        omciLog_error("Failed to write MEs to file, ret=%d", ret);
        fclose(fpP);
        unlink(tempFilePath);
        return ret;
    }

    /* Flush and close file to ensure all data is written. */
    fflush(fpP);
    fclose(fpP);
    fpP = NULL;

    /* Finalize header with CRC32. */
    ret = finalizeHeaderWithCrc(tempFilePath, &header, numEntriesWritten);
    if (ret != BCMRET_SUCCESS)
    {
        omciLog_error("Failed to finalize header, ret=%d", ret);
        unlink(tempFilePath);
        return ret;
    }

    /* Create backup of existing file (if it exists) before replacing it. */
    if (persistFileExists(filePathP))
    {
        ret = copyFile(filePathP, backupFilePath);
        if (ret != BCMRET_SUCCESS)
        {
            omciLog_error("Failed to create backup %s "
              "(continuing anyway)", backupFilePath);
            /* Don't fail the save operation if backup creation fails.
             * The new file is more important than the backup. */
        }
        else
        {
            omciLog_debug("Created backup: %s", backupFilePath);
        }
    }

    /*
     * Atomically rename temp file to target file.
     * This is atomic on most filesystems, ensuring that the file is
     * never in a partially-written state. */
    if (rename(tempFilePath, filePathP) != 0)
    {
        omciLog_error("Failed to rename %s to %s",
          tempFilePath, filePathP);
        unlink(tempFilePath);
        return BCMRET_INTERNAL_ERROR;
    }

    omciLog_notice("Saved %u ME entries to %s (crc32=0x%08X)",
      numEntriesWritten, filePathP, ntohl(header.crc32));

    return BCMRET_SUCCESS;
}

/*****************************************************************************
*  FUNCTION:  mibPersist_saveMibDelta
*  PURPOSE:   Save MIB delta to persistent storage.
*  PARAMETERS:
*      None.
*  RETURNS:
*      BCMRET_SUCCESS on success, error code otherwise.
*  NOTES:
*      None.
*****************************************************************************/
BcmRet mibPersist_saveMibDelta(void)
{
    BcmRet ret = BCMRET_SUCCESS;

    OMCIMIB_LOCK();

    /* Save MIB delta if dirty. */
    if (mibPersist_isDirty())
    {
        ret = saveMibDeltaLocked(MIB_PERSIST_FILE);
        if (ret == BCMRET_SUCCESS)
        {
            omciLog_debug("MIB delta saved");
            mibPersist_clearDirty();
        }
        else
        {
            omciLog_error("mibPersist_saveMibDelta() failed, ret=%d", ret);
        }
    }

    OMCIMIB_UNLOCK();

    return ret;
}

/*****************************************************************************
*  FUNCTION:  onMeRestored
*  PURPOSE:   Callback invoked after ME instance is fully restored.
*             Repopulates track tree ensuring it mirrors the persist file.
*  PARAMETERS:
*      entryP - ME entry from persist file (contains tracking metadata).
*      tableAttrOids - Array of table attribute OIDs that were restored.
*      numTableAttrs - Number of table attributes in the array.
*  RETURNS:
*      None.
*  NOTES:
*      This callback is invoked by restoreMeInstance() after the ME and all
*      its table attributes have been successfully restored to the MIB.
*
*      The callback repopulates the track tree with complete information,
*      including table attribute masks. This mirrors the OLT provisioning
*      flow where MEs are created/modified first, then tracked.
*
*      The scenario to support:
*
*      1. OLT configures ONU with ME Set A.
*         - Track tree: ME Set A.
*         - Persist file: ME Set A.
*
*      2. ONU reboots. After reboot, restoration occurs.
*         - MIB restored: ME Set A.
*         - Persist file: ME Set A.
*         - Track tree: ME Set A (track tree repopulation).
*
*      3. OLT configures ONU with ME Set B (different from A).
*         - Track tree: ME Set A + B.
*         - Next save writes and persist file: ME Set A + B.
*
*      The function handles:
*      1. Duplicate detection (ME already tracked - shouldn't happen).
*      2. Memory allocation for tracking node.
*      3. Insertion into red-black tree.
*      4. Proper mask initialization (including table attributes).
*****************************************************************************/
static void onMeRestored(const OmciMePersistEntry_t *entryP,
  const UINT16 *tableAttrOids, UINT16 numTableAttrs)
{
    MeTrackNode_t *trackNodeP = NULL;
    rbnode_t *retNodeP = NULL;
    UINT16 i;
    UINT16 tableAttrMask = 0;

    if (entryP == NULL)
    {
        omciLog_error("NULL entry");
        return;
    }

    omciLog_debug("onMeRestored: ME oidMeId(%u,%u), creator=%u, "
      "createMask=0x%04X, setMask=0x%04X, numTableAttrs=%u",
      entryP->oid, entryP->meId, entryP->creator, entryP->createAttrMask,
      entryP->setAttrMask, numTableAttrs);

    /* Check if track node already exists (shouldn't happen). */
    trackNodeP = findTrackNode(entryP->oid, entryP->meId);
    if (trackNodeP != NULL)
    {
        omciLog_error("Track node already exists for ME oidMeId(%u,%u)",
          entryP->oid, entryP->meId);
        return;
    }

    /* Build tableAttrMask from table attribute OIDs. */
    for (i = 0; i < numTableAttrs; i++)
    {
        UINT16 attrIndex = 0;
        UINT16 attrBit = 0;
        BcmRet ret;

        ret = findTableAttrIndexAndBit(entryP->oid, tableAttrOids[i],
          &attrIndex, &attrBit);
        if (ret == BCMRET_SUCCESS)
        {
            tableAttrMask |= attrBit;
        }
        else
        {
            omciLog_error("Failed to get attr bit for oidMeId(%u,%u), "
              "taOid=%u", entryP->oid, entryP->meId, tableAttrOids[i]);
        }
    }

    /* Allocate and initialize track node. */
    trackNodeP = (MeTrackNode_t*)omciMem_alloc(sizeof(MeTrackNode_t));
    if (trackNodeP == NULL)
    {
        omciLog_error("Failed to allocate track node for ME oidMeId(%u,%u)",
          entryP->oid, entryP->meId);
        return;
    }

    /* Initialize track node based on creator type. */
    if (entryP->creator == CREATOR_OLT)
    {
        /* OLT-created ME: Use actual masks from persist file. */
        initTrackNode(trackNodeP, entryP->oid, entryP->meId,
          entryP->createAttrMask, entryP->setAttrMask, tableAttrMask,
          CREATOR_OLT);
    }
    else /* CREATOR_ONU_MODIFIED */
    {
        /* ONU-created ME: Only setAttrMask is used (createMask is 0). */
        initTrackNode(trackNodeP, entryP->oid, entryP->meId,
          0, entryP->setAttrMask, tableAttrMask, CREATOR_ONU_MODIFIED);
    }

    /* Insert into track tree. */
    retNodeP = rbtree_insert(&gPersistCtx.meTrackTree, &trackNodeP->node);
    if (retNodeP == NULL)
    {
        omciLog_error("Failed to insert track node for ME oidMeId(%u,%u)",
          entryP->oid, entryP->meId);
        omciMem_free(trackNodeP);
        return;
    }

    gPersistCtx.trackedMeCount++;

    omciLog_debug("onMeRestored: Repopulated tracking for ME oidMeId(%u,%u), "
      "creator=%s, createMask=0x%04X, setMask=0x%04X, tableAttrMask=0x%04X",
      entryP->oid, entryP->meId,
      (entryP->creator == CREATOR_OLT) ? "OLT" : "ONU_MODIFIED",
      entryP->createAttrMask, entryP->setAttrMask, tableAttrMask);
}

/*****************************************************************************
*  FUNCTION:  restoreMibDeltaLocked
*  PURPOSE:   Restore MIB delta from persistent storage.
*  PARAMETERS:
*      filePathP - Path to persist file (typically MIB_PERSIST_FILE).
*  RETURNS:
*      BCMRET_SUCCESS - All ME entries were successfully restored.
*      BCMRET_SUCCESS_OBJECT_UNCHANGED - No MEs were restored (file has no
*        entries).
*      BCMRET_INTERNAL_ERROR - File validation failed or no entries were
*        present to restore.
*      Other error codes - File I/O, entry read, or entry restoration
*        failure (e.g. a tampered/mismatched attribute mask).
*  NOTES:
*      This function implements the complete MIB restoration flow:
*      1. Validate persist file (magic, version, CRC32).
*      2. Read file header.
*      3. Iterate through all ME entries:
*         a. Restore ME instance to MIB.
*         b. Restore table attributes.
*         c. Repopulate track tree via callback.
*      4. Restore mibDataSync value.
*
*      Any entry read or restoration failure immediately aborts the whole
*      restore (all-or-nothing) rather than skipping the bad entry, since
*      the persist file is only integrity-checked by CRC32 + version match,
*      which an attacker with local write access to the file can
*      reconstruct. The caller (mibPersist_restoreMibDelta()) rejects the
*      persist file and performs an OMCI MIB reset on any failure returned
*      here.
*
*      This function is called during omcid initialization, after
*      the default MIB has been created.
*
*      Also refer to "Implementation notes - ME restoration order and
*      pointer dependencies".
*****************************************************************************/
static BcmRet restoreMibDeltaLocked(const char *filePathP)
{
    FILE *fpP = NULL;
    OmciMibPersistHeader_t header = {0};
    UINT32 entryIdx;
    UINT32 successCount = 0;
    UINT32 failCount = 0;
    BcmRet ret = BCMRET_SUCCESS;

    /* Validate parameters. */
    if (filePathP == NULL)
    {
        omciLog_error("NULL file path");
        return BCMRET_INVALID_ARGUMENTS;
    }

    omciLog_notice("Starting MIB restoration from %s", filePathP);

    /* Validate persist file. */
    ret = validatePersistFile(filePathP, &header);
    if (ret != BCMRET_SUCCESS)
    {
        omciLog_error("File validation failed, ret=%d", ret);
        return ret;
    }

    omciLog_debug("File validated (version=%u, entries=%u, mibDataSync=%u)",
      header.version, header.numEntries, header.mibDataSync);

    /* Open file for reading. */
    fpP = fopen(filePathP, "rb");
    if (fpP == NULL)
    {
        omciLog_error("Cannot open file: %s", filePathP);
        return BCMRET_INTERNAL_ERROR;
    }

    /* Read header (already validated, but need to advance file position). */
    ret = readPersistHeader(fpP, &header);
    if (ret != BCMRET_SUCCESS)
    {
        omciLog_error("Failed to read header, ret=%d", ret);
        fclose(fpP);
        return ret;
    }

    /* Sanity check on numEntries to prevent excessive loop iterations. */
    if (header.numEntries > MAX_PERSIST_FILE_ENTRIES)
    {
        omciLog_error("Invalid numEntries value: %u (exceeds maximum)",
          header.numEntries);
        fclose(fpP);
        return BCMRET_INTERNAL_ERROR;
    }

    /* Iterate through all ME entries. */
    for (entryIdx = 0; entryIdx < header.numEntries; entryIdx++)
    {
        OmciMePersistEntry_t entry;
        UINT8 *serializedDataP = NULL;

        /* Read ME entry. */
        ret = readPersistEntry(fpP, &entry, &serializedDataP);
        if (ret != BCMRET_SUCCESS)
        {
            omciLog_error("Failed to read entry %u, ret=%d"
              " - aborting restore",
              entryIdx, ret);
            fclose(fpP);
            return ret;
        }

        /* Restore ME instance (with callback for track tree repopulation). */
        ret = restoreMeInstance(fpP, &entry, serializedDataP, onMeRestored);
        if (ret != BCMRET_SUCCESS)
        {
            omciLog_error("Failed to restore ME oidMeId(%u,%u), ret=%d"
              " - aborting restore",
              entry.oid, entry.meId, ret);
            if (serializedDataP != NULL)
            {
                omciMem_free(serializedDataP);
            }
            fclose(fpP);
            return ret;
        }
        else
        {
            successCount++;
        }

        /* Free serialized data. */
        if (serializedDataP != NULL)
        {
            omciMem_free(serializedDataP);
        }
    }

    fclose(fpP);

    /* Restore mibDataSync to ONU_DATA ME (attribute 2). */
    if (header.mibDataSync > 0)
    {
        ret = (BcmRet)mibWrapper_setAttrValueInt(MDMOID_ONU_DATA, 0,
          "mibDataSync", header.mibDataSync);
        if (ret == BCMRET_SUCCESS)
        {
            omciLog_debug("Restored mibDataSync=%u", header.mibDataSync);

            /*
             * Update the OMCID-maintained MIB data sync counter. This is
             * necessary in order to trigger OMCI MIB model path handling.
             */
            setOmcidMibDataSync(header.mibDataSync);
        }
        else
        {
            omciLog_notice("Failed to restore mibDataSync=%u, ret=%d",
              header.mibDataSync, ret);
        }
    }

    /* Log restoration summary. */
    omciLog_notice("Restoration complete (success=%u, failed=%u, total=%u, "
      "tracked=%u)", successCount, failCount, header.numEntries,
      gPersistCtx.trackedMeCount);

    /*
     * Return appropriate status based on restoration results:
     * - BCMRET_INTERNAL_ERROR: All entries failed to restore.
     * - BCMRET_SUCCESS_OBJECT_UNCHANGED: No entries to restore or all skipped.
     * - BCMRET_SUCCESS: At least one entry restored successfully.
     */
    if (successCount == 0)
    {
        if (header.numEntries > 0)
        {
            /* Had entries but all failed - this is an error. */
            omciLog_error("Failed to restore any MEs");
            return BCMRET_INTERNAL_ERROR;
        }
        else
        {
            /* No entries in file - nothing to restore, not an error. */
            omciLog_notice("No ME entries to restore");
            return BCMRET_SUCCESS_OBJECT_UNCHANGED;
        }
    }

    return BCMRET_SUCCESS;
}

/*****************************************************************************
*  FUNCTION:  mibPersist_restoreMibDelta
*  PURPOSE:   Restore MIB delta from persistent storage.
*  PARAMETERS:
*      None.
*  RETURNS:
*      BcmRet.
*  NOTES:
*      This function triggers omcid_scheduleHandleModelPath() only when
*      BCMRET_SUCCESS is returned (i.e., at least one ME was restored).
*      If BCMRET_SUCCESS_OBJECT_UNCHANGED is returned, model path handling
*      is skipped since no MIB changes occurred.
*****************************************************************************/
BcmRet mibPersist_restoreMibDelta(void)
{
    BcmRet ret = BCMRET_SUCCESS;

    /* Restore persisted MIB delta if available. */
    if (persistFileExists(MIB_PERSIST_FILE))
    {
        omciLog_notice("Restoring MIB from %s", MIB_PERSIST_FILE);

        OMCIMIB_LOCK();
        ret = restoreMibDeltaLocked(MIB_PERSIST_FILE);
        OMCIMIB_UNLOCK();

        if (ret == BCMRET_SUCCESS)
        {
            omciLog_notice("MIB restoration complete");

            /* Trigger OMCI MIB model path handling. */
            omcid_scheduleHandleModelPath(OMCISM_INPUT_CSD);
        }
        else if (ret == BCMRET_SUCCESS_OBJECT_UNCHANGED)
        {
            omciLog_notice("MIB restoration complete (no entries restored)");
        }
        else
        {
            char corruptFilePath[BUFLEN_256] = {0};
            char backupFilePath[BUFLEN_256] = {0};

            omciLog_error("MIB persist file restoration failed (ret=%d); "
              "rejecting persist file", ret);

            /*
             * Move problematic persist file to a different file for
             * future investigation.
             */
            snprintf(corruptFilePath, sizeof(corruptFilePath),
              "%s.corrupted", MIB_PERSIST_FILE);
            (void)unlink(corruptFilePath);
            if (rename(MIB_PERSIST_FILE, corruptFilePath) == 0)
            {
                omciLog_notice("Moved problematic persist file %s to %s "
                  "for investigation", MIB_PERSIST_FILE, corruptFilePath);
            }
            else
            {
                omciLog_error("Failed to move %s to %s",
                  MIB_PERSIST_FILE, corruptFilePath);
                (void)unlink(MIB_PERSIST_FILE);
            }

            /* Delete backup file if present. */
            snprintf(backupFilePath, sizeof(backupFilePath),
              "%s.bak", MIB_PERSIST_FILE);
            if (persistFileExists(backupFilePath))
            {
                (void)unlink(backupFilePath);
            }

            /* Clear in-memory persist tracking tree and dirty flag. */
            mibPersist_clearTrackTree();
            mibPersist_clearDirty();

            /*
             * Perform OMCI MIB reset to wipe any partially restored MEs
             * and restore defaults.
             */
            omciLog_notice("Performing OMCI MIB reset due to persist "
              "file rejection");
            (void)omcidHelper_mibResetExt();
        }
    }
    else
    {
        omciLog_notice("No persist file found, using default MIB");
    }

    return ret;
}

/*****************************************************************************
*  FUNCTION:  mibPersist_clearSavedMib
*  PURPOSE:   Clear saved MIB persist file and backup.
*  PARAMETERS:
*      filePathP - Path to persist file (typically MIB_PERSIST_FILE).
*      None.
*  RETURNS:
*      None.
*  NOTES:
*      This function is called during MIB reset to remove stale persist files.
*      It deletes both the main persist file and its backup copy.
*      Errors are logged but do not cause failure (files may not exist).
*****************************************************************************/
void mibPersist_clearSavedMib(void)
{
    char *filePathP = MIB_PERSIST_FILE;
    char backupFilePath[BUFLEN_256] = {0};

    omciLog_notice("Clearing persist file %s", filePathP);

    /* Delete main persist file. */
    if (persistFileExists(filePathP))
    {
        if (unlink(filePathP) != 0)
        {
            omciLog_error("Failed to delete %s", filePathP);
        }
        else
        {
            omciLog_notice("Deleted %s", filePathP);
        }
    }
    else
    {
        omciLog_debug("File %s does not exist", filePathP);
    }

    /* Delete backup file. */
    snprintf(backupFilePath, sizeof(backupFilePath), "%s.bak", filePathP);
    if (persistFileExists(backupFilePath))
    {
        if (unlink(backupFilePath) != 0)
        {
            omciLog_error("Failed to delete backup %s", backupFilePath);
        }
        else
        {
            omciLog_notice("Deleted backup %s", backupFilePath);
        }
    }

    /* Clear dirty flag since there's no saved state. */
    mibPersist_clearDirty();

    omciLog_notice("Persist files cleared");
}

/*****************************************************************************
*  FUNCTION:  mibPersist_clearTrackTree
*  PURPOSE:   Clear the in-memory track tree.
*  PARAMETERS:
*      None.
*  RETURNS:
*      None.
*  NOTES:
*      This function is called during MIB reset to clear the in-memory
*      tracking state. It frees all track nodes and resets the tree.
*      This ensures that after MIB reset, no stale tracking data remains
*      in memory that could cause incorrect persistence behavior.
*****************************************************************************/
void mibPersist_clearTrackTree(void)
{
    if (!gPersistCtx.isInitialized)
    {
        omciLog_notice("Not initialized");
        return;
    }

    omciLog_notice("Clearing track tree (tracked MEs: %u)",
      gPersistCtx.trackedMeCount);

    /*
     * Free all nodes in the tree using rbtree_free(). This uses post-order
     * traversal which safely visits all nodes without triggering
     * rebalancing operations.
     */
    rbtree_free(&gPersistCtx.meTrackTree, freeTrackNodeWrapper, NULL);

    /* Re-initialize the tree. */
    rbtree_init(&gPersistCtx.meTrackTree, compareMeTrackKeys);

    /* Reset tracking counters. */
    gPersistCtx.trackedMeCount = 0;
    gPersistCtx.isDirty = FALSE;
    gPersistCtx.lastModifiedTime = 0;

    omciLog_notice("Track tree cleared");
}

/*****************************************************************************
*  FUNCTION:  mibPersist_dumpTrackingTable
*  PURPOSE:   Dump the contents of the in-memory tracking table to log.
*  PARAMETERS:
*      None.
*  RETURNS:
*      None.
*  NOTES:
*      This function displays all tracked MEs in a human-readable format.
*      It's useful for debugging and verifying the tracking state.
*****************************************************************************/
void mibPersist_dumpTrackingTable(void)
{
    MeTrackNode_t *nodeP = NULL;
    UINT32 count = 0;
    const char *creatorStr = NULL;

    if (!gPersistCtx.isInitialized)
    {
        omciPrintf("mibPersist_dumpTrackingTable: Module not initialized\n");
        return;
    }

    omciPrintf("\n\n========================================\n");
    omciPrintf("MIB Persistence Tracking Table Dump\n");
    omciPrintf("========================================\n");
    omciPrintf("Dirty Flag: %s\n", gPersistCtx.isDirty ? "TRUE" : "FALSE");
    omciPrintf("Last Modified Time: %u\n", gPersistCtx.lastModifiedTime);
    omciPrintf("Tracked ME Count: %u\n", gPersistCtx.trackedMeCount);
    omciPrintf("----------------------------------------\n");

    /* Traverse the red-black tree in sorted order (by oid, then meId). */
    nodeP = (MeTrackNode_t*)rbtree_first(&gPersistCtx.meTrackTree);
    while ((rbnode_t*)nodeP != gPersistCtx.meTrackTree.null_node)
    {
        OmciMdmOidClassId_t info = {0};
        omciMeInfo_t *meInfoP = NULL;
        const char *meNameP = "Unknown";
        UINT16 meClass = 0;
        UINT16 tableCount = 0;
        UINT16 bit;

        count++;

        /* Get ME class and name from OID. */
        info.mdmOid = nodeP->key.oid;
        omciUtl_oidToClassId(&info);
        meClass = info.classId;
        meInfoP = omciUtl_getOmciMeInfo(meClass);
        if (meInfoP != NULL)
        {
            meNameP = meInfoP->name;
        }

        creatorStr = (nodeP->creator == CREATOR_OLT) ? "OLT" : "ONU_MODIFIED";

        omciPrintf("Entry %u:\n", count);
        omciPrintf("  MeClass/OID/Name:  %u/%u/%s\n",
          meClass, nodeP->key.oid, meNameP);
        omciPrintf("  ME ID:               %u (0x%04X)\n",
          nodeP->key.meId, nodeP->key.meId);
        omciPrintf("  Creator:             %s\n", creatorStr);
        omciPrintf("  OLT SetByCreate:     0x%04X\n",
          nodeP->oltSetByCreateMask);
        omciPrintf("  OLT Modified:        0x%04X\n",
          nodeP->oltModifiedMask);

        /* Display table attributes if any. */
        if (nodeP->tableAttrMask != 0)
        {
            /* Count bits set. */
            for (bit = 0; bit < OMCI_ME_ATTR_COUNT_MAX; bit++)
            {
                if (nodeP->tableAttrMask & (1 << bit))
                {
                    tableCount++;
                }
            }

            omciPrintf("  Table Attributes:    0x%04X (%u attrs)\n",
              nodeP->tableAttrMask, tableCount);

            /* Display individual attributes. */
            for (bit = 0; bit < OMCI_ME_ATTR_COUNT_MAX; bit++)
            {
                if (nodeP->tableAttrMask & (1 << bit))
                {
                    omciPrintf("    Attribute %u (bit %u)\n",
                      bit + 1, bit);
                }
            }
        }
        else
        {
            omciPrintf("  Table Attributes:    None\n");
        }

        omciPrintf("----------------------------------------\n");

        /* Move to next node. */
        nodeP = (MeTrackNode_t*)rbtree_next((rbnode_t*)nodeP,
          gPersistCtx.meTrackTree.null_node);
    }

    omciPrintf("Total Tracked MEs: %u\n", count);
    omciPrintf("========================================\n");
}

/*****************************************************************************
*  FUNCTION:  dumpBooleanAttribute
*  PURPOSE:   Display a boolean attribute.
*  PARAMETERS:
*      attrInfoP - Attribute info.
*      accessFlags - Access flags string ("R" or "RW").
*      dataPP - Pointer to data pointer (updated after reading).
*      attrType - Array of attribute type strings.
*  RETURNS:
*      None.
*****************************************************************************/
static void dumpBooleanAttribute(const OmciParamInfo_t *attrInfoP,
  const char *accessFlags, const UINT8 **dataPP, char *attrType[])
{
    UINT8 value = **dataPP;
    omciPrintf("    %-8s %2d  (%-4s)    %s(%s)\n",
      attrType[attrInfoP->type], attrInfoP->attrSize,
      accessFlags, attrInfoP->paramName,
      value ? "true" : "false");
    *dataPP += 1;
}

/*****************************************************************************
*  FUNCTION:  dumpIntegerAttribute
*  PURPOSE:   Display an integer attribute (UINT/SINT).
*  PARAMETERS:
*      attrInfoP - Attribute info.
*      accessFlags - Access flags string ("R" or "RW").
*      dataPP - Pointer to data pointer (updated after reading).
*      attrType - Array of attribute type strings.
*  RETURNS:
*      BCMRET_SUCCESS on success, error code otherwise.
*****************************************************************************/
static BcmRet dumpIntegerAttribute(const OmciParamInfo_t *attrInfoP,
  const char *accessFlags, const UINT8 **dataPP, char *attrType[])
{
    UINT32 value = 0;

    if (attrInfoP->attrSize == 1)
    {
        value = **dataPP;
        *dataPP += 1;
    }
    else if (attrInfoP->attrSize == 2)
    {
        value = ntohs(*(UINT16*)*dataPP);
        *dataPP += 2;
    }
    else if ((attrInfoP->attrSize == 3) || (attrInfoP->attrSize == 4))
    {
        value = ntohl(*(UINT32*)*dataPP);
        *dataPP += 4;
    }
    else if (attrInfoP->attrSize == 8)
    {
        /* For UINT64, display as hex. */
        UINT64 value64 = 0;
        UINT32 high = ntohl(*(UINT32*)*dataPP);
        UINT32 low = ntohl(*(UINT32*)(*dataPP + 4));
        value64 = ((UINT64)high << 32) | low;
        omciPrintf("    %-8s %2d  (%-4s)    %s(0x%016llX)\n",
          attrType[attrInfoP->type], attrInfoP->attrSize,
          accessFlags, attrInfoP->paramName,
          (unsigned long long)value64);
        *dataPP += 8;
        return BCMRET_SUCCESS;
    }
    else
    {
        omciLog_error("Unsupported size %u for %s",
          attrInfoP->attrSize, attrInfoP->paramName);
        return BCMRET_INTERNAL_ERROR;
    }

    omciPrintf("    %-8s %2d  (%-4s)    %s(%u)\n",
      attrType[attrInfoP->type], attrInfoP->attrSize,
      accessFlags, attrInfoP->paramName, value);

    return BCMRET_SUCCESS;
}

/*****************************************************************************
*  FUNCTION:  dumpHexBinaryAsTable
*  PURPOSE:   Display HEXBINARY data as table entries.
*  PARAMETERS:
*      oid - ME oid.
*      attrBit - Attribute bit.
*      attrInfoP - Attribute info.
*      accessFlags - Access flags string.
*      strBufP - String buffer with hex data.
*      strLen - Length of string.
*      attrType - Array of attribute type strings.
*  RETURNS:
*      None.
*****************************************************************************/
static void dumpHexBinaryAsTable(UINT16 oid, UINT16 attrBit,
  const OmciParamInfo_t *attrInfoP, const char *accessFlags,
  const char *strBufP, UINT16 strLen, char *attrType[])
{
    OmciTableAttrInfo_t tableInfo = {0};
    UINT16 entryStart;
    BcmRet tableRet = omciUtl_getTableAttrInfo(oid, attrBit, &tableInfo);

    if ((tableRet == BCMRET_SUCCESS) && (tableInfo.attrSize > 0))
    {
        /* Table attribute - display as multiple rows. */
        UINT16 entrySize = tableInfo.attrSize * 2; /* Hex string size */
        UINT16 numEntries = strLen / entrySize;
        UINT16 entry;
        UINT16 i;

        omciPrintf("    %-8s %2d  (%-4s)    %s\n",
          attrType[attrInfoP->type], attrInfoP->attrSize,
          accessFlags, attrInfoP->paramName);

        for (entry = 0; entry < numEntries && entry < OMCI_ME_ATTR_COUNT_MAX; entry++)
        {
            entryStart = entry * entrySize;
            omciPrintf("      [%2u] ", entry);
            for (i = 0; i < entrySize && (entryStart + i) < strLen; i++)
            {
                omciPrintf("%c", strBufP[entryStart + i]);
            }
            omciPrintf("\n");
        }

        if (numEntries > OMCI_ME_ATTR_COUNT_MAX)
        {
            omciPrintf("      ... (%u more entries)\n", numEntries - 16);
        }
    }
    else
    {
        /* Regular HEXBINARY - display as hex. */
        UINT16 maxDisplayLen = attrInfoP->attrSize * 2;
        UINT16 displayLen = (strLen < maxDisplayLen) ? strLen : maxDisplayLen;
        UINT16 i;

        omciPrintf("    %-8s %2d  (%-4s)    %s(0x",
          attrType[attrInfoP->type], attrInfoP->attrSize,
          accessFlags, attrInfoP->paramName);

        /* Print hex string characters (already in hex format) */
        for (i = 0; i < displayLen && i < strLen; i++)
        {
            char c = strBufP[i];
            if ((c >= '0' && c <= '9') ||
                (c >= 'A' && c <= 'F') ||
                (c >= 'a' && c <= 'f'))
            {
                omciPrintf("%c", c);
            }
            else
            {
                omciPrintf("?%02X", (UINT8)c);
            }
        }

        if (strLen > displayLen)
        {
            omciPrintf("... +%u extra)", strLen - displayLen);
        }
        else
        {
            omciPrintf(")");
        }
        omciPrintf("\n");
    }
}

/*****************************************************************************
*  FUNCTION:  dumpStringAttribute
*  PURPOSE:   Display a string or HEXBINARY attribute.
*  PARAMETERS:
*      oid - ME oid.
*      attrBit - Attribute bit.
*      attrInfoP - Attribute info.
*      accessFlags - Access flags string.
*      dataPP - Pointer to data pointer (updated after reading).
*      attrType - Array of attribute type strings.
*  RETURNS:
*      BCMRET_SUCCESS on success, error code otherwise.
*****************************************************************************/
static BcmRet dumpStringAttribute(UINT16 oid, UINT16 attrBit,
  const OmciParamInfo_t *attrInfoP, const char *accessFlags,
  const UINT8 **dataPP, char *attrType[])
{
    UINT16 strLen = ntohs(*(UINT16*)*dataPP);
    char *strBufP = NULL;

    *dataPP += 2;

    /* Sanity check for HEXBINARY. */
    if (attrInfoP->type == OMCI_ATTR_TYPE_HEXBINARY)
    {
        UINT16 maxExpectedLen = attrInfoP->attrSize * 2;
        if (strLen > maxExpectedLen * 2)
        {
            omciLog_notice("Suspicious strLen %u for %s (schema size %u), "
              "limiting to %u",
              strLen, attrInfoP->paramName, attrInfoP->attrSize,
              maxExpectedLen);
            strLen = maxExpectedLen;
        }
    }

    if (strLen > 0)
    {
        strBufP = (char*)omciMem_alloc(strLen + 1);
        if (strBufP == NULL)
        {
            omciLog_error("Memory allocation failed");
            return BCMRET_RESOURCE_EXCEEDED;
        }

        (void)memcpy_s(strBufP, strLen + 1, *dataPP, strLen);
        strBufP[strLen] = '\0';

        if (attrInfoP->type == OMCI_ATTR_TYPE_STRING)
        {
            omciPrintf("    %-8s %2d  (%-4s)    %s(\"%s\")\n",
              attrType[attrInfoP->type], attrInfoP->attrSize,
              accessFlags, attrInfoP->paramName, strBufP);
        }
        else
        {
            /* HEXBINARY */
            dumpHexBinaryAsTable(oid, attrBit, attrInfoP, accessFlags,
              strBufP, strLen, attrType);
        }

        omciMem_free(strBufP);
    }
    else
    {
        omciPrintf("    %-8s %2d  (%-4s)    %s(\"\")\n",
          attrType[attrInfoP->type], attrInfoP->attrSize,
          accessFlags, attrInfoP->paramName);
    }

    *dataPP += strLen;
    return BCMRET_SUCCESS;
}

/*****************************************************************************
*  FUNCTION:  dumpFallbackAttributes
*  PURPOSE:   Display attributes in fallback mode (basic display).
*  PARAMETERS:
*      attrMask - Attribute bitmask.
*  RETURNS:
*      None.
*****************************************************************************/
static void dumpFallbackAttributes(UINT16 attrMask)
{
    UINT16 attrCount = 0;
    UINT16 attrIdx;
    UINT16 attrBit;

    omciPrintf("  Attributes: (schema not available)\n");

    for (attrIdx = 0; attrIdx < OMCI_ME_ATTR_COUNT_MAX; attrIdx++)
    {
        attrBit = OMCI_ATTR_BIT(attrIdx);
        if (attrMask & attrBit)
        {
            omciPrintf("    Attribute %u (bit %u)\n", attrIdx + 1, attrIdx);
            attrCount++;
        }
    }

    omciPrintf("  Total: %u attributes\n", attrCount);
}

/*****************************************************************************
*  FUNCTION:  dumpPersistEntryAttributes
*  PURPOSE:   Deserialize and display attributes with names and values.
*  PARAMETERS:
*      oid - ME oid.
*      meId - ME instance ID (unused, reserved for future use).
*      attrMask - Bitmask of saved attributes.
*      serializedDataP - Pointer to serialized attribute data.
*      dataLen - Length of serialized data (unused, reserved).
*  RETURNS:
*      BcmRet - BCMRET_SUCCESS on success, error code otherwise.
*  NOTES:
*      This function deserializes attribute values and displays them
*      in a human-readable format similar to debugDumpMeSchema().
*      Falls back to basic display if schema information is unavailable.
*****************************************************************************/
static BcmRet dumpPersistEntryAttributes(UINT16 oid,
  UINT16 meId __attribute__((unused)), UINT16 attrMask,
  const UINT8 *serializedDataP, UINT16 dataLen __attribute__((unused)))
{
    omciMeInfo_t *meInfoP = NULL;
    OmciParamInfo_t *attrInfoListP = NULL;
    OmciParamInfo_t *attrInfoP = NULL;
    OmciMdmOidClassId_t info = {0};
    SINT32 paramNum = 0;
    const UINT8 *dataP = serializedDataP;
    UINT16 attrCount = 0;
    UINT16 attrIdx;
    UINT16 attrBit;
    char *attrType[] = OMCI_ATTR_TYPE_STR;
    char accessFlags[BUFLEN_16] = {0};
    BcmRet ret = BCMRET_SUCCESS;

    /* Get ME info. */
    info.mdmOid = oid;
    omciUtl_oidToClassId(&info);
    meInfoP = omciUtl_getOmciMeInfo(info.classId);
    if (meInfoP == NULL)
    {
        omciLog_error("Unknown OID %u, using basic display", oid);
        goto fallback;
    }

    /* Get schema information. */
    ret = omciUtl_getOmciSchemaParamsInfo(oid, &attrInfoListP, &paramNum);
    if ((ret != BCMRET_SUCCESS) || (attrInfoListP == NULL))
    {
        omciLog_error("Failed to get schema for OID %u, use basic display",
          oid);
        goto fallback;
    }

    omciPrintf("  Attributes:\n");

    /* Iterate through attributes in MSB-first order. */
    for (attrIdx = 0; attrIdx < OMCI_ME_ATTR_COUNT_MAX; attrIdx++)
    {
        attrBit = OMCI_ATTR_BIT(attrIdx);

        /* Skip if attribute not in mask. */
        if ((attrMask & attrBit) == 0)
        {
            continue;
        }

        /* Get attribute info (attrIdx+1 because ME ID is at index 0). */
        if ((attrIdx + 1) >= paramNum)
        {
            omciLog_error("Attribute %u out of range", attrIdx + 1);
            break;
        }

        attrInfoP = &attrInfoListP[attrIdx + 1];

        /* Determine access flags. */
        if (attrBit & meInfoP->roAttrMask)
        {
            snprintf(accessFlags, sizeof(accessFlags), "R");
        }
        else
        {
            snprintf(accessFlags, sizeof(accessFlags), "RW");
        }

        /* Deserialize and display attribute value using helper functions. */
        switch (attrInfoP->type)
        {
            case OMCI_ATTR_TYPE_BOOLEAN:
                dumpBooleanAttribute(attrInfoP, accessFlags,
                  &dataP, attrType);
                break;

            case OMCI_ATTR_TYPE_UINT:
            case OMCI_ATTR_TYPE_SINT:
                ret = dumpIntegerAttribute(attrInfoP, accessFlags,
                  &dataP, attrType);
                if (ret != BCMRET_SUCCESS)
                {
                    goto fallback;
                }
                break;

            case OMCI_ATTR_TYPE_STRING:
            case OMCI_ATTR_TYPE_HEXBINARY:
                ret = dumpStringAttribute(oid, attrBit, attrInfoP,
                  accessFlags, &dataP, attrType);
                if (ret != BCMRET_SUCCESS)
                {
                    goto fallback;
                }
                break;

            default:
                omciLog_error("Unsupported type %u for attr %s",
                  attrInfoP->type, attrInfoP->paramName);
                goto fallback;
        }

        attrCount++;
    }

    omciPrintf("  Total: %u attributes\n", attrCount);
    return BCMRET_SUCCESS;

fallback:
    /* Fallback to basic display if schema not available. */
    dumpFallbackAttributes(attrMask);
    return BCMRET_SUCCESS;
}

/*****************************************************************************
*  FUNCTION:  dumpPersistFileHeader
*  PURPOSE:   Display persist file header information.
*  PARAMETERS:
*      headerP - Pointer to file header structure.
*  RETURNS:
*      None.
*****************************************************************************/
static void dumpPersistFileHeader(const OmciMibPersistHeader_t *headerP)
{
    if (headerP == NULL)
    {
        return;
    }

    omciPrintf("File Header:\n");
    omciPrintf("  Magic:        0x%08X\n", headerP->magic);
    omciPrintf("  Version:      %u\n", headerP->version);
    omciPrintf("  CRC32:        0x%08X\n", headerP->crc32);
    omciPrintf("  MIB DataSync: %u\n", headerP->mibDataSync);
    omciPrintf("  Num Entries:  %u\n", headerP->numEntries);
    omciPrintf("----------------------------------------\n");
}

/*****************************************************************************
*  FUNCTION:  dumpMeEntryBasicInfo
*  PURPOSE:   Display basic ME entry information (header).
*  PARAMETERS:
*      entryP - ME entry structure.
*      entryIdx - Entry index (for display).
*  RETURNS:
*      None.
*****************************************************************************/
static void dumpMeEntryBasicInfo(const OmciMePersistEntry_t *entryP,
  UINT32 entryIdx)
{
    OmciMdmOidClassId_t info = {0};
    omciMeInfo_t *meInfoP = NULL;
    const char *meNameP = "Unknown";
    UINT16 meClass = 0;
    const char *creatorStr = NULL;

    if (entryP == NULL)
    {
        return;
    }

    /* Get ME class and name from OID. */
    info.mdmOid = entryP->oid;
    omciUtl_oidToClassId(&info);
    meClass = info.classId;
    meInfoP = omciUtl_getOmciMeInfo(meClass);
    if (meInfoP != NULL)
    {
        meNameP = meInfoP->name;
    }

    creatorStr = (entryP->creator == CREATOR_OLT) ? "OLT" : "ONU_MODIFIED";

    omciPrintf("Entry %u:\n", entryIdx + 1);
    omciPrintf("  MeClass/OID/Name:  %u/%u/%s\n",
      meClass, entryP->oid, meNameP);
    omciPrintf("  ME ID:             %u (0x%04X)\n",
      entryP->meId, entryP->meId);
    omciPrintf("  Creator:           %s\n", creatorStr);
    omciPrintf("  CREATE Attr Mask:  0x%04X\n", entryP->createAttrMask);
    omciPrintf("  SET Attr Mask:     0x%04X\n", entryP->setAttrMask);
    omciPrintf("  Data Length:       %u bytes\n", entryP->dataLen);
    omciPrintf("  Table Attrs:       %u\n", entryP->numTableAttrs);
}

/*****************************************************************************
*  FUNCTION:  dumpMeEntryAttributes
*  PURPOSE:   Display ME entry attributes (regular attributes).
*  PARAMETERS:
*      entryP - ME entry structure.
*      serializedDataP - Serialized attribute data.
*  RETURNS:
*      None.
*****************************************************************************/
static void dumpMeEntryAttributes(const OmciMePersistEntry_t *entryP,
  const UINT8 *serializedDataP)
{
    UINT16 combinedMask;

    if (entryP == NULL)
    {
        return;
    }

    /* Calculate combined mask for display. */
    combinedMask = entryP->createAttrMask | entryP->setAttrMask;

    if ((combinedMask != 0) && (serializedDataP != NULL))
    {
        /* Use enhanced display with attribute names and values. */
        dumpPersistEntryAttributes(entryP->oid, entryP->meId,
          combinedMask, serializedDataP, entryP->dataLen);
    }
    else if (combinedMask != 0)
    {
        /* Fallback: Basic display if no serialized data. */
        dumpFallbackAttributes(combinedMask);
    }
}

/*****************************************************************************
*  FUNCTION:  dumpTableAttributeData
*  PURPOSE:   Display table attribute data.
*  PARAMETERS:
*      entryP - ME entry structure.
*      tableDataP - Table data buffer (binary format from persist file).
*      tableDataLen - Length of table data in bytes.
*      tableAttrOid - Table attribute OID.
*  RETURNS:
*      None.
*  NOTES:
*      This function auto-detects if the data is a hex string (for debugging)
*      or binary data (normal persist file format).
*****************************************************************************/
static void dumpTableAttributeData(const OmciMePersistEntry_t *entryP,
  const UINT8 *tableDataP, UINT32 tableDataLen, UINT16 tableAttrOid)
{
    UINT32 i;
    UBOOL8 isHexString = TRUE;

    if ((tableDataP == NULL) || (tableDataLen == 0))
    {
        return;
    }

    /* Check if data is a hex string (all chars are 0-9, A-F, a-f). */
    for (i = 0; i < tableDataLen; i++)
    {
        char c = tableDataP[i];
        if (!((c >= '0' && c <= '9') ||
              (c >= 'A' && c <= 'F') ||
              (c >= 'a' && c <= 'f')))
        {
            isHexString = FALSE;
            break;
        }
    }

    if (isHexString)
    {
        /* Try to parse as table entries if it's a hex string. */
        OmciTableAttrInfo_t tableInfo = {0};
        UINT16 bit;
        BcmRet ret = BCMRET_INTERNAL_ERROR;

        /* Find which bit corresponds to this table attr OID. */
        for (bit = 0; bit < OMCI_ME_ATTR_COUNT_MAX; bit++)
        {
            UINT16 attrBit;
            OmciTableAttrInfo_t testInfo = {0};

            attrBit = (1 << bit);
            if (omciUtl_getTableAttrInfo(entryP->oid, attrBit,
                &testInfo) == BCMRET_SUCCESS)
            {
                if (testInfo.attrOid == tableAttrOid)
                {
                    tableInfo = testInfo;
                    ret = BCMRET_SUCCESS;
                    break;
                }
            }
        }

        if ((ret == BCMRET_SUCCESS) && (tableInfo.attrSize > 0))
        {
            /* Calculate entry size in hex string chars (2 chars per byte). */
            UINT16 entrySize = tableInfo.attrSize * 2;
            UINT16 numEntries = tableDataLen / entrySize;
            UINT16 entryIdx;
            UINT32 offset;
            UINT32 remaining;

            omciPrintf("    Data (%u entries, %u bytes each):\n",
              numEntries, tableInfo.attrSize);

            /* Display each entry with index. */
            for (entryIdx = 0; entryIdx < numEntries; entryIdx++)
            {
                offset = entryIdx * entrySize;
                omciPrintf("      <%u> ", entryIdx);

                for (i = 0; i < entrySize && (offset + i) < tableDataLen; i++)
                {
                    omciPrintf("%c", tableDataP[offset + i]);
                }
                omciPrintf("\n");
            }

            /* Display any remaining bytes. */
            if (tableDataLen % entrySize != 0)
            {
                offset = numEntries * entrySize;
                remaining = tableDataLen - offset;
                omciPrintf("      <partial> ");
                for (i = 0; i < remaining; i++)
                {
                    omciPrintf("%c", tableDataP[offset + i]);
                }
                omciPrintf("\n");
            }
        }
        else
        {
            /* Can't determine entry size, display as continuous hex string. */
            omciPrintf("    Data (hex string, %u chars):\n", tableDataLen);
            omciPrintf("      ");
            for (i = 0; i < tableDataLen; i++)
            {
                omciPrintf("%c", tableDataP[i]);
                /* Add line break every 64 hex chars (32 bytes). */
                if ((i + 1) % 64 == 0 && (i + 1) < tableDataLen)
                {
                    omciPrintf("\n      ");
                }
            }
            omciPrintf("\n");
        }
    }
    else
    {
        /* Display as raw hex bytes (not a hex string). */
        omciPrintf("    Data (raw bytes):\n");
        for (i = 0; i < tableDataLen; i++)
        {
            if (i % 16 == 0)
            {
                omciPrintf("      ");
            }
            omciPrintf("%02X ", tableDataP[i]);
            if ((i + 1) % 16 == 0)
            {
                omciPrintf("\n");
            }
        }
        if (tableDataLen % 16 != 0)
        {
            omciPrintf("\n");
        }
    }
}

/*****************************************************************************
*  FUNCTION:  dumpSingleTableAttribute
*  PURPOSE:   Read and display a single table attribute from file.
*  PARAMETERS:
*      fpP - File pointer.
*      entryP - ME entry structure.
*      entryIdx - Entry index (for logging).
*      tableIdx - Table attribute index (for logging).
*  RETURNS:
*      BCMRET_SUCCESS on success, error code otherwise.
*****************************************************************************/
static BcmRet dumpSingleTableAttribute(FILE *fpP,
  const OmciMePersistEntry_t *entryP, UINT32 entryIdx, UINT16 tableIdx)
{
    OmciTableAttrPersistEntry_t tableEntry = {0};
    UINT32 tableDataLen;
    UINT8 *tableDataP = NULL;
    size_t bytesRead;

    if ((fpP == NULL) || (entryP == NULL))
    {
        return BCMRET_INVALID_ARGUMENTS;
    }

    /* Read table attribute header. */
    bytesRead = fread(&tableEntry, 1,
      sizeof(OmciTableAttrPersistEntry_t), fpP);
    if (bytesRead != sizeof(OmciTableAttrPersistEntry_t))
    {
        omciLog_error("Failed to read table attr header for entry %u, "
          "table %u (read %zu bytes)", entryIdx + 1, tableIdx + 1, bytesRead);
        return BCMRET_INTERNAL_ERROR;
    }

    /* Convert table size from network byte order. */
    tableDataLen = ntohl(tableEntry.tableSize);
    tableEntry.tableAttrOid = ntohs(tableEntry.tableAttrOid);

    /* Sanity check to prevent excessive memory allocation from corrupted files. */
    if (tableDataLen > MAX_TABLE_DATA_SIZE_BYTES)
    {
        omciLog_error("Table size %u exceeds reasonable maximum (%u bytes)",
          tableDataLen, MAX_TABLE_DATA_SIZE_BYTES);
        return BCMRET_INTERNAL_ERROR;
    }

    omciLog_debug("Entry %u, table %u: taOid=%u, size=%u",
      entryIdx + 1, tableIdx + 1, tableEntry.tableAttrOid, tableDataLen);

    omciPrintf("  Table Attribute %u:\n", tableIdx + 1);
    omciPrintf("    Table Attr OID:  %u\n", tableEntry.tableAttrOid);
    omciPrintf("    Data Size:       %u bytes\n", tableDataLen);

    /* Read and display table data. */
    if (tableDataLen > 0)
    {
        /* Allocate buffer for table data. */
        tableDataP = (UINT8*)omciMem_alloc(tableDataLen);
        if (tableDataP == NULL)
        {
            omciLog_error("Failed to allocate %u bytes for table data",
              tableDataLen);
            /* Skip the data and continue. */
            if (fseek(fpP, tableDataLen, SEEK_CUR) != 0)
            {
                omciLog_error("Failed to skip table data");
                return BCMRET_INTERNAL_ERROR;
            }
            return BCMRET_SUCCESS;
        }

        /* Read table data from file. */
        bytesRead = fread(tableDataP, 1, tableDataLen, fpP);
        if (bytesRead != tableDataLen)
        {
            omciLog_error("Failed to read table data for entry %u, table %u "
              "(expected %u, read %zu)",
              entryIdx + 1, tableIdx + 1, tableDataLen, bytesRead);
            omciMem_free(tableDataP);
            return BCMRET_INTERNAL_ERROR;
        }

        /* Display table data. */
        dumpTableAttributeData(entryP, tableDataP, tableDataLen,
          tableEntry.tableAttrOid);

        omciMem_free(tableDataP);
    }

    return BCMRET_SUCCESS;
}

/*****************************************************************************
*  FUNCTION:  dumpMeEntryTableAttributes
*  PURPOSE:   Display all table attributes for an ME entry.
*  PARAMETERS:
*      fpP - File pointer.
*      entryP - ME entry structure.
*      entryIdx - Entry index (for logging).
*  RETURNS:
*      BCMRET_SUCCESS on success, error code otherwise.
*****************************************************************************/
static BcmRet dumpMeEntryTableAttributes(FILE *fpP,
  const OmciMePersistEntry_t *entryP, UINT32 entryIdx)
{
    UINT16 tableIdx;
    BcmRet ret = BCMRET_SUCCESS;

    if ((fpP == NULL) || (entryP == NULL))
    {
        return BCMRET_INVALID_ARGUMENTS;
    }

    if (entryP->numTableAttrs == 0)
    {
        return BCMRET_SUCCESS;
    }

    omciLog_debug("Dump table attrs, entry %u has %u table attrs",
      entryIdx + 1, entryP->numTableAttrs);

    for (tableIdx = 0; tableIdx < entryP->numTableAttrs; tableIdx++)
    {
        ret = dumpSingleTableAttribute(fpP, entryP, entryIdx, tableIdx);
        if (ret != BCMRET_SUCCESS)
        {
            omciLog_error("Failed to dump table attribute %u, ret=%d",
              tableIdx, ret);
            break;
        }
    }

    return ret;
}

/*****************************************************************************
*  FUNCTION:  dumpSingleMeEntry
*  PURPOSE:   Read and display a single ME entry from file.
*  PARAMETERS:
*      fpP - File pointer.
*      entryIdx - Entry index.
*  RETURNS:
*      BCMRET_SUCCESS on success, error code otherwise.
*****************************************************************************/
static BcmRet dumpSingleMeEntry(FILE *fpP, UINT32 entryIdx)
{
    OmciMePersistEntry_t entry = {0};
    UINT8 *serializedDataP = NULL;
    BcmRet ret = BCMRET_SUCCESS;

    if (fpP == NULL)
    {
        return BCMRET_INVALID_ARGUMENTS;
    }

    /* Read ME entry. */
    ret = readPersistEntry(fpP, &entry, &serializedDataP);
    if (ret != BCMRET_SUCCESS)
    {
        omciLog_error("Failed to read entry %u, ret=%d", entryIdx, ret);
        return ret;
    }

    /* Display basic entry information. */
    dumpMeEntryBasicInfo(&entry, entryIdx);

    /* Display attributes. */
    dumpMeEntryAttributes(&entry, serializedDataP);

    /* Free serialized data. */
    if (serializedDataP != NULL)
    {
        omciMem_free(serializedDataP);
    }

    /* Validate numTableAttrs to prevent excessive loop iterations. */
    if (entry.numTableAttrs > OMCI_ME_ATTR_COUNT_MAX)
    {
        omciLog_error("Invalid numTableAttrs value: %u (exceeds maximum %u)",
          entry.numTableAttrs, OMCI_ME_ATTR_COUNT_MAX);
        return BCMRET_INTERNAL_ERROR;
    }

    /* Display table attributes. */
    ret = dumpMeEntryTableAttributes(fpP, &entry, entryIdx);
    if (ret != BCMRET_SUCCESS)
    {
        return ret;
    }

    /* Print separator AFTER table attributes */
    omciPrintf("----------------------------------------\n");

    return BCMRET_SUCCESS;
}

/*****************************************************************************
*  FUNCTION:  mibPersist_dumpPersistFile
*  PURPOSE:   Dump the contents of a MIB persist file to log.
*  PARAMETERS:
*      None.
*  RETURNS:
*      None.
*  NOTES:
*      This is a debugging utility that parses and displays the persist
*      file contents in a human-readable format. Useful for troubleshooting
*      persistence issues.
*****************************************************************************/
void mibPersist_dumpPersistFile(void)
{
    char *filePathP = MIB_PERSIST_FILE;
    FILE *fpP = NULL;
    OmciMibPersistHeader_t header = {0};
    UINT32 entryIdx;
    BcmRet ret = BCMRET_SUCCESS;

    if (filePathP == NULL)
    {
        omciLog_error("NULL file path");
        return;
    }

    if (!persistFileExists(filePathP))
    {
        omciPrintf("File not found: %s\n", filePathP);
        return;
    }

    omciPrintf("\n\n========================================\n");
    omciPrintf("MIB Persist File Dump: %s\n", filePathP);
    omciPrintf("========================================\n");

    /* Validate and read file header. */
    ret = validatePersistFile(filePathP, &header);
    if (ret != BCMRET_SUCCESS)
    {
        omciLog_error("File validation failed, ret=%d", ret);
        return;
    }

    /* Display header information. */
    dumpPersistFileHeader(&header);

    /* Open file for reading entries. */
    fpP = fopen(filePathP, "rb");
    if (fpP == NULL)
    {
        omciLog_error("Cannot open file: %s", filePathP);
        return;
    }

    /* Skip header. */
    ret = readPersistHeader(fpP, &header);
    if (ret != BCMRET_SUCCESS)
    {
        omciLog_error("Failed to read header, ret=%d", ret);
        fclose(fpP);
        return;
    }

    /* Sanity check on numEntries to prevent excessive loop iterations. */
    if (header.numEntries > MAX_PERSIST_FILE_ENTRIES)
    {
        omciLog_error("Invalid numEntries value: %u (exceeds maximum)",
          header.numEntries);
        fclose(fpP);
        return;
    }

    /* Read and display each ME entry using helper function. */
    for (entryIdx = 0; entryIdx < header.numEntries; entryIdx++)
    {
        ret = dumpSingleMeEntry(fpP, entryIdx);
        if (ret != BCMRET_SUCCESS)
        {
            omciLog_error("Failed to dump entry %u, ret=%d", entryIdx, ret);
            break;
        }
    }

    fclose(fpP);

    omciPrintf("Total Entries: %u\n", header.numEntries);
    omciPrintf("========================================\n");
}

/*****************************************************************************
*  FUNCTION:  persistFileExists
*  PURPOSE:   Check if the MIB persist file exists.
*  PARAMETERS:
*      filePathP - Path to the persist file.
*  RETURNS:
*      TRUE if file exists, FALSE otherwise.
*  NOTES:
*      Simple wrapper around access() system call.
*****************************************************************************/
static UBOOL8 persistFileExists(const char *filePathP)
{
    if (filePathP == NULL)
    {
        return FALSE;
    }

    return (access(filePathP, F_OK) == 0) ? TRUE : FALSE;
}

/*****************************************************************************
*  FUNCTION:  calculateFileCrc32
*  PURPOSE:   Calculate CRC32 checksum for entire file.
*  PARAMETERS:
*      fpP - File pointer (must be opened for reading).
*  RETURNS:
*      CRC32 checksum, or 0 on error.
*  NOTES:
*      Reads file in chunks to handle large files efficiently.
*      File position is preserved (rewinds to original position).
*      Uses staged CRC32 calculation for incremental processing.
*****************************************************************************/
static UINT32 calculateFileCrc32(FILE *fpP)
{
    UINT8 buffer[BUFLEN_1024] = {0};
    size_t bytesRead;
    UINT32 crcAccum = 0xFFFFFFFF;  /* CRC_INITIAL_VALUE. */
    long originalPos;

    if (fpP == NULL)
    {
        omciLog_error("NULL file pointer");
        return 0;
    }

    /* Save current file position. */
    originalPos = ftell(fpP);
    if (originalPos < 0)
    {
        omciLog_error("ftell failed");
        return 0;
    }

    /* Rewind to start of file. */
    if (fseek(fpP, 0, SEEK_SET) != 0)
    {
        omciLog_error("fseek to start failed");
        return 0;
    }

    /* Stage 0: Initialize CRC. */
    omciUtl_getCrc32Staged(0, &crcAccum, NULL, 0);

    /* Stage 1: Read file in chunks and calculate CRC incrementally. */
    while ((bytesRead = fread(buffer, 1, sizeof(buffer), fpP)) > 0)
    {
        omciUtl_getCrc32Staged(1, &crcAccum, (char*)buffer, bytesRead);
    }

    /* Check for read error. */
    if (ferror(fpP))
    {
        omciLog_error("File read error");
        /* Restore file position before returning. */
        if (fseek(fpP, originalPos, SEEK_SET) != 0)
        {
            omciLog_error("fseek to restore position failed");
        }
        return 0;
    }

    /* Stage 2: Finalize CRC. */
    omciUtl_getCrc32Staged(2, &crcAccum, NULL, 0);

    /* Restore original file position. */
    if (fseek(fpP, originalPos, SEEK_SET) != 0)
    {
        omciLog_error("fseek to restore position failed");
        /* CRC is still valid, so return it. */
    }

    return crcAccum;
}

/*****************************************************************************
*  FUNCTION:  copyFile
*  PURPOSE:   Copy a file from source to destination.
*  PARAMETERS:
*      srcPathP - Source file path.
*      destPathP - Destination file path.
*  RETURNS:
*      BCMRET_SUCCESS on success, error code otherwise.
*  NOTES:
*      This is a helper function for creating backup copies.
*      Copies file in chunks to handle large files efficiently.
*****************************************************************************/
static BcmRet copyFile(const char *srcPathP, const char *destPathP)
{
    FILE *srcFpP = NULL;
    FILE *destFpP = NULL;
    UINT8 buffer[BUFLEN_1024] = {0};
    size_t bytesRead;
    BcmRet ret = BCMRET_SUCCESS;

    /* Validate parameters. */
    if ((srcPathP == NULL) || (destPathP == NULL))
    {
        omciLog_error("NULL parameter");
        return BCMRET_INVALID_ARGUMENTS;
    }

    /* Open source file for reading. */
    srcFpP = fopen(srcPathP, "rb");
    if (srcFpP == NULL)
    {
        omciLog_error("Cannot open source file: %s", srcPathP);
        return BCMRET_INTERNAL_ERROR;
    }

    /* Open destination file for writing. */
    destFpP = fopen(destPathP, "wb");
    if (destFpP == NULL)
    {
        omciLog_error("Cannot create destination file: %s", destPathP);
        fclose(srcFpP);
        return BCMRET_INTERNAL_ERROR;
    }

    /* Copy file in chunks. */
    while ((bytesRead = fread(buffer, 1, sizeof(buffer), srcFpP)) > 0)
    {
        if (fwrite(buffer, 1, bytesRead, destFpP) != bytesRead)
        {
            omciLog_error("Write error to %s", destPathP);
            ret = BCMRET_INTERNAL_ERROR;
            break;
        }
    }

    /* Check for read error. */
    if (ferror(srcFpP))
    {
        omciLog_error("Read error from %s", srcPathP);
        ret = BCMRET_INTERNAL_ERROR;
    }

    /* Close files. */
    fclose(srcFpP);
    fclose(destFpP);

    /* If copy failed, remove incomplete destination file. */
    if (ret != BCMRET_SUCCESS)
    {
        unlink(destPathP);
    }

    return ret;
}

/*****************************************************************************
*  FUNCTION:  validatePersistFile
*  PURPOSE:   Validate persist file integrity and compatibility.
*  PARAMETERS:
*      filePathP - Path to persist file.
*      headerP - Output: File header (if validation succeeds).
*  RETURNS:
*      BCMRET_SUCCESS on success, error code otherwise.
*  NOTES:
*      This function performs three validation checks:
*      1. Magic number check (file format identification).
*      2. Version compatibility check.
*      3. CRC32 integrity check.
*
*      The header is read in network byte order and converted to host order.
*****************************************************************************/
static BcmRet validatePersistFile(const char *filePathP,
  OmciMibPersistHeader_t *headerP)
{
    FILE *fpP = NULL;
    UINT32 calculatedCrc;
    UINT32 storedCrc;
    size_t bytesRead;

    /* Validate parameters. */
    if ((filePathP == NULL) || (headerP == NULL))
    {
        omciLog_error("NULL parameter");
        return BCMRET_INVALID_ARGUMENTS;
    }

    /* Check if file exists. */
    if (!persistFileExists(filePathP))
    {
        omciPrintf("File not found: %s\n", filePathP);
        return BCMRET_INTERNAL_ERROR;
    }

    /* Open file for reading. */
    fpP = fopen(filePathP, "rb");
    if (fpP == NULL)
    {
        omciLog_error("Cannot open file: %s", filePathP);
        return BCMRET_INTERNAL_ERROR;
    }

    /* Read file header. */
    bytesRead = fread(headerP, 1, sizeof(OmciMibPersistHeader_t), fpP);
    if (bytesRead != sizeof(OmciMibPersistHeader_t))
    {
        omciLog_error("Failed to read header (read %zu bytes)",
          bytesRead);
        fclose(fpP);
        return BCMRET_INTERNAL_ERROR;
    }

    /* Convert header fields from network byte order to host order. */
    headerP->magic = ntohl(headerP->magic);
    headerP->version = ntohl(headerP->version);
    storedCrc = ntohl(headerP->crc32);  /* Save before converting. */
    headerP->crc32 = storedCrc;
    /* mibDataSync is now UINT8, no byte order conversion needed. */
    headerP->numEntries = ntohl(headerP->numEntries);
    headerP->reserved[0] = ntohl(headerP->reserved[0]);
    headerP->reserved[1] = ntohl(headerP->reserved[1]);
    headerP->reserved[2] = ntohl(headerP->reserved[2]);

    /* Validate magic number. */
    if (headerP->magic != MIB_PERSIST_MAGIC)
    {
        omciLog_error("Invalid magic number: 0x%08X "
          "(expected 0x%08X)", headerP->magic, MIB_PERSIST_MAGIC);
        fclose(fpP);
        return BCMRET_INTERNAL_ERROR;
    }

    /* Validate version against running OMCISDK_VERSION. */
    {
        UINT32 currentVersion = parseVersionString(OMCISDK_VERSION);

        if (currentVersion == 0)
        {
            omciLog_error("Failed to parse current OMCISDK_VERSION: %s",
              OMCISDK_VERSION);
            fclose(fpP);
            return BCMRET_INTERNAL_ERROR;
        }

        if (headerP->version != currentVersion)
        {
            omciLog_error("Version mismatch: file=0x%08X (%u.%u.%u), "
              "current=0x%08X (%s)",
              headerP->version,
              (headerP->version >> 16) & 0xFF,
              (headerP->version >> 8) & 0xFF,
              headerP->version & 0xFF,
              currentVersion,
              OMCISDK_VERSION);
            fclose(fpP);
            return BCMRET_INTERNAL_ERROR;
        }

        omciLog_debug("Version verified: file and current both %s (0x%08X)",
          OMCISDK_VERSION, currentVersion);
    }

    /*
     * Calculate CRC32 of entire file (excluding CRC field itself).
     * The CRC field is at offset 8 (after magic and version).
     * We need to:
     * 1. Calculate CRC of header before CRC field (8 bytes)
     * 2. Skip CRC field (4 bytes)
     * 3. Calculate CRC of rest of header (16 bytes)
     * 4. Calculate CRC of rest of file
     */
    {
        UINT8 buffer[BUFLEN_1024] = {0};
        UINT32 crcAccum = 0xFFFFFFFF;
        size_t totalBytesRead = 0;
        long fileSize;

        /* Get file size. */
        if (fseek(fpP, 0, SEEK_END) != 0)
        {
            omciLog_error("fseek to end failed");
            fclose(fpP);
            return BCMRET_INTERNAL_ERROR;
        }

        fileSize = ftell(fpP);
        if (fileSize < 0)
        {
            omciLog_error("Failed to get file size");
            fclose(fpP);
            return BCMRET_INTERNAL_ERROR;
        }
        if (fseek(fpP, 0, SEEK_SET) != 0)
        {
            omciLog_error("fseek to start failed");
            fclose(fpP);
            return BCMRET_INTERNAL_ERROR;
        }

        /* Stage 0: Initialize CRC. */
        omciUtl_getCrc32Staged(0, &crcAccum, NULL, 0);

        /* Read and calculate CRC for entire file, skipping CRC field. */
        while (totalBytesRead < (size_t)fileSize)
        {
            size_t bytesToRead;
            size_t offset = totalBytesRead;

            /* Determine how many bytes to read. */
            bytesToRead = sizeof(buffer);
            if (totalBytesRead + bytesToRead > (size_t)fileSize)
            {
                bytesToRead = fileSize - totalBytesRead;
            }

            /* Read chunk. */
            bytesRead = fread(buffer, 1, bytesToRead, fpP);
            if (bytesRead != bytesToRead)
            {
                omciLog_error("File read error at offset %zu",
                  totalBytesRead);
                fclose(fpP);
                return BCMRET_INTERNAL_ERROR;
            }

            /* If this chunk contains the CRC field (offset 8-11), zero it out. */
            if (offset < 12 && offset + bytesRead > 8)
            {
                size_t crcStart = (offset < 8) ? (8 - offset) : 0;
                size_t crcEnd;

                /* Calculate end position within buffer. */
                if (offset + bytesRead > 12)
                {
                    /* CRC field ends before buffer ends. */
                    crcEnd = 12 - offset;
                }
                else
                {
                    /* Buffer ends before or at CRC field end. */
                    crcEnd = bytesRead;
                }

                /* Zero out the CRC field bytes in this chunk. */
                memset(&buffer[crcStart], 0, crcEnd - crcStart);
            }

            /* Stage 1: Accumulate CRC. */
            omciUtl_getCrc32Staged(1, &crcAccum, (char*)buffer, bytesRead);
            totalBytesRead += bytesRead;
        }

        /* Stage 2: Finalize CRC. */
        omciUtl_getCrc32Staged(2, &crcAccum, NULL, 0);
        calculatedCrc = crcAccum;
    }

    fclose(fpP);

    /* Verify CRC. */
    if (calculatedCrc != storedCrc)
    {
        omciLog_error("CRC mismatch: calculated=0x%08X, "
          "stored=0x%08X", calculatedCrc, storedCrc);
        return BCMRET_INTERNAL_ERROR;
    }

    omciLog_debug("File validated successfully: %s "
      "(version=%u, entries=%u, mibDataSync=%u)",
      filePathP, headerP->version, headerP->numEntries, headerP->mibDataSync);

    return BCMRET_SUCCESS;
}

/*****************************************************************************
*  FUNCTION:  serializeBoolean
*  PURPOSE:   Serialize a boolean value to buffer.
*  PARAMETERS:
*      value - Boolean value to serialize (0 or 1).
*      bufP - Output buffer.
*      bufSize - Size of output buffer.
*  RETURNS:
*      Number of bytes written, or 0 on error.
*  NOTES:
*      Boolean is serialized as 1 byte (0x00 or 0x01).
*****************************************************************************/
UINT32 serializeBoolean(UINT8 value, UINT8 *bufP, UINT32 bufSize)
{
    if ((bufP == NULL) || (bufSize < 1))
    {
        omciLog_error("Invalid buffer");
        return 0;
    }

    bufP[0] = (value != 0) ? 0x01 : 0x00;
    return 1;
}

/*****************************************************************************
*  FUNCTION:  serializeUint8
*  PURPOSE:   Serialize a UINT8 value to buffer.
*  PARAMETERS:
*      value - UINT8 value to serialize.
*      bufP - Output buffer.
*      bufSize - Size of output buffer.
*  RETURNS:
*      Number of bytes written, or 0 on error.
*  NOTES:
*      UINT8 is serialized as 1 byte.
*****************************************************************************/
UINT32 serializeUint8(UINT8 value, UINT8 *bufP, UINT32 bufSize)
{
    if ((bufP == NULL) || (bufSize < 1))
    {
        omciLog_error("Invalid buffer");
        return 0;
    }

    bufP[0] = value;
    return 1;
}

/*****************************************************************************
*  FUNCTION:  serializeUint16
*  PURPOSE:   Serialize UINT16 value to buffer in network byte order.
*  PARAMETERS:
*      value - UINT16 value to serialize.
*      bufP - Output buffer.
*      bufSize - Size of output buffer.
*  RETURNS:
*      Number of bytes written (2), or 0 on error.
*  NOTES:
*      FORMAT: [high byte][low byte] (network byte order, big-endian)
*      Example: 1000 (0x03E8) -> 0x03 0xE8
*****************************************************************************/
UINT32 serializeUint16(UINT16 value, UINT8 *bufP, UINT32 bufSize)
{
    UINT16 netValue;

    if ((bufP == NULL) || (bufSize < 2))
    {
        omciLog_error("Invalid buffer");
        return 0;
    }

    netValue = htons(value);
    (void)memcpy_s(bufP, bufSize, &netValue, 2);
    return 2;
}

/*****************************************************************************
*  FUNCTION:  serializeUint32
*  PURPOSE:   Serialize a UINT32 value to buffer in network byte order.
*  PARAMETERS:
*      value - UINT32 value to serialize.
*      bufP - Output buffer.
*      bufSize - Size of output buffer.
*  RETURNS:
*      Number of bytes written, or 0 on error.
*  NOTES:
*      UINT32 is serialized as 4 bytes in network byte order (big-endian).
*****************************************************************************/
UINT32 serializeUint32(UINT32 value, UINT8 *bufP, UINT32 bufSize)
{
    UINT32 netValue;

    if ((bufP == NULL) || (bufSize < 4))
    {
        omciLog_error("Invalid buffer");
        return 0;
    }

    netValue = htonl(value);
    (void)memcpy_s(bufP, bufSize, &netValue, 4);
    return 4;
}

/*****************************************************************************
*  FUNCTION:  serializeUint64
*  PURPOSE:   Serialize a UINT64 value to buffer in network byte order.
*  PARAMETERS:
*      value - UINT64 value to serialize.
*      bufP - Output buffer.
*      bufSize - Size of output buffer.
*  RETURNS:
*      Number of bytes written, or 0 on error.
*  NOTES:
*      UINT64 is serialized as 8 bytes in network byte order (big-endian).
*      Since there's no htonll, we convert manually.
*****************************************************************************/
UINT32 serializeUint64(UINT64 value, UINT8 *bufP, UINT32 bufSize)
{
    UINT32 high, low;

    if ((bufP == NULL) || (bufSize < 8))
    {
        omciLog_error("Invalid buffer");
        return 0;
    }

    /* Split into high and low 32-bit words and convert each. */
    high = htonl((UINT32)(value >> 32));
    low = htonl((UINT32)(value & 0xFFFFFFFF));

    (void)memcpy_s(bufP, bufSize, &high, 4);
    (void)memcpy_s(bufP + 4, bufSize - 4, &low, 4);
    return 8;
}

/*****************************************************************************
*  FUNCTION:  serializeBasicAttribute
*  PURPOSE:   Serialize a basic attribute value (BOOLEAN, INT, UINT).
*  PARAMETERS:
*      attrType - Attribute type (from OmciAttrType).
*      attrSize - Size of attribute in bytes.
*      valueP - Pointer to attribute value.
*      bufP - Output buffer.
*      bufSize - Size of output buffer.
*  RETURNS:
*      Number of bytes written, or 0 on error.
*  NOTES:
*      Handles OMCI_ATTR_TYPE_BOOLEAN, OMCI_ATTR_TYPE_UINT,
*      OMCI_ATTR_TYPE_SINT.
*      All values are serialized in network byte order (big-endian).
*****************************************************************************/
UINT32 serializeBasicAttribute(OmciAttrType attrType, UINT16 attrSize,
  const void *valueP, UINT8 *bufP, UINT32 bufSize)
{
    UINT32 bytesWritten = 0;

    if ((valueP == NULL) || (bufP == NULL))
    {
        omciLog_error("Invalid parameters");
        return 0;
    }

    switch (attrType)
    {
        case OMCI_ATTR_TYPE_BOOLEAN:
            bytesWritten = serializeBoolean(*(const UINT8 *)valueP,
              bufP, bufSize);
            break;

        case OMCI_ATTR_TYPE_UINT:
        case OMCI_ATTR_TYPE_SINT:
            /*
             * Both signed and unsigned integers use same serialization.
             * Size determines the actual type (1, 2, 3, or 4 bytes).
             * OMCI schema can generate 3-byte integers for values between
             * 0x10000 and 0xFFFFFF (or 0x8000 and 0x7FFFFF for signed).
             */
            if (attrSize == 1)
            {
                bytesWritten = serializeUint8(*(const UINT8*)valueP,
                  bufP, bufSize);
            }
            else if (attrSize == 2)
            {
                bytesWritten = serializeUint16(
                  *(const UINT16*)valueP, bufP, bufSize);
            }
            else if ((attrSize == 3) || (attrSize == 4))
            {
                bytesWritten = serializeUint32(
                  *(const UINT32*)valueP, bufP, bufSize);
            }
            else
            {
                omciLog_error("Invalid integer size %u", attrSize);
                return 0;
            }
            break;

        case OMCI_ATTR_TYPE_UINT64:
            bytesWritten = serializeUint64(*(const UINT64*)valueP,
              bufP, bufSize);
            break;

        default:
            omciLog_error("Unsupported type %d", attrType);
            return 0;
    }

    return bytesWritten;
}

/*****************************************************************************
*  FUNCTION:  serializeStringAttribute
*  PURPOSE:   Serialize string or hex binary attribute.
*  PARAMETERS:
*      attrType - Attribute type (STRING or HEXBINARY).
*      attrSize - Maximum size of attribute.
*      valueP - Pointer to string/hex data (can be NULL for empty).
*      bufP - Output buffer.
*      bufSize - Size of output buffer.
*  RETURNS:
*      Number of bytes written, or 0 on error.
*  NOTES:
*      FORMAT: [2-byte length (network order)][data bytes...]
*
*      Examples:
*        - "Hello" → 0x00 0x05 'H' 'e' 'l' 'l' 'o' (7 bytes total)
*        - Empty string → 0x00 0x00 (2 bytes)
*****************************************************************************/
UINT32 serializeStringAttribute(OmciAttrType attrType, UINT16 attrSize,
  const void *valueP, UINT8 *bufP, UINT32 bufSize)
{
    const char *strP = (const char *)valueP;
    UINT16 dataLen = 0;
    UINT32 totalBytes = 0;

    if (bufP == NULL)
    {
        omciLog_error("Invalid buffer");
        return 0;
    }

    /* Handle NULL or empty string. */
    if ((strP == NULL) || (strP[0] == '\0'))
    {
        dataLen = 0;
    }
    else
    {
        dataLen = strlen(strP);
        /*
         * For HEXBINARY, the string is hex-encoded (2 chars per byte),
         * so the string length is 2x the schema size. Only warn if it
         * exceeds the expected hex string length. */
        UINT16 expectedMaxLen = (attrType == OMCI_ATTR_TYPE_HEXBINARY) ?
          (attrSize * 2) : attrSize;

        if (dataLen > expectedMaxLen)
        {
            /*
             * Log warning but allow serialization for persistence.
             * Some OMCI attributes store data internally in a different format
             * than the protocol specification (e.g., RxFrameVlanTagOperTable
             * stores 32-byte entries internally but OMCI spec says 16 bytes).
             * For persistence, we save what's actually there.
             */
            omciLog_error("String length %u exceeds expected max %u "
              "(schema size %u, type %s), saving anyway for persistence",
              dataLen, expectedMaxLen, attrSize,
              (attrType == OMCI_ATTR_TYPE_HEXBINARY) ? "HEXBINARY" : "STRING");
        }
    }

    /* Check buffer size: 2 bytes for length + data bytes. */
    if (bufSize < (2U + dataLen))
    {
        omciLog_error("Buffer too small");
        return 0;
    }

    /* Write length in network byte order. */
    totalBytes = serializeUint16(dataLen, bufP, bufSize);
    if (totalBytes == 0)
    {
        return 0;
    }

    /* Write data bytes if any. */
    if (dataLen > 0)
    {
        (void)memcpy_s(bufP + 2, bufSize - 2, strP, dataLen);
        totalBytes += dataLen;
    }

    omciLog_debug("type=%d, len=%u, totalBytes=%u",
      attrType, dataLen, totalBytes);

    return totalBytes;
}

/*****************************************************************************
*  FUNCTION:  serializeAttribute
*  PURPOSE:   Serialize a single attribute value based on its type.
*  PARAMETERS:
*      attrType - Attribute type (from OmciAttrType).
*      attrSize - Size of attribute in bytes.
*      valueP - Pointer to attribute value.
*      bufP - Output buffer.
*      bufSize - Size of output buffer.
*  RETURNS:
*      Number of bytes written, or 0 on error.
*  NOTES:
*      Dispatcher function that calls appropriate serialization function
*      based on attribute type.
*****************************************************************************/
UINT32 serializeAttribute(OmciAttrType attrType, UINT16 attrSize,
  const void *valueP, UINT8 *bufP, UINT32 bufSize)
{
    UINT32 bytesWritten = 0;

    if ((valueP == NULL) || (bufP == NULL))
    {
        omciLog_error("Invalid parameters");
        return 0;
    }

    switch (attrType)
    {
        case OMCI_ATTR_TYPE_BOOLEAN:
        case OMCI_ATTR_TYPE_UINT:
        case OMCI_ATTR_TYPE_SINT:
        case OMCI_ATTR_TYPE_UINT64:
            bytesWritten = serializeBasicAttribute(attrType, attrSize,
              valueP, bufP, bufSize);
            break;

        case OMCI_ATTR_TYPE_STRING:
        case OMCI_ATTR_TYPE_HEXBINARY:
            bytesWritten = serializeStringAttribute(attrType, attrSize,
              valueP, bufP, bufSize);
            break;

        default:
            omciLog_error("Unsupported type %d", attrType);
            return 0;
    }

    return bytesWritten;
}

/*****************************************************************************
*  FUNCTION:  serializeMeAttributes
*  PURPOSE:   Serialize ME attributes to a buffer.
*  PARAMETERS:
*      oid - ME oid.
*      meId - ME instance ID.
*      attrMask - Bitmask of attributes to serialize.
*      bufP - Output buffer.
*      bufSize - Size of output buffer.
*      bytesWrittenP - Pointer to store bytes written.
*  RETURNS:
*      BCMRET_SUCCESS on success, error code otherwise.
*  NOTES:
*      This function:
*      1. Gets ME object from MIB using mibWrapper_getObjByOidMeId()
*      2. Iterates through attributes based on attrMask (MSB first)
*      3. Gets each attribute value using omciObj_getNthParam()
*      4. Serializes each attribute value based on its type
*      5. Frees ME object
*
*      Attributes are serialized in MSB-first order (attr 1, 2, 3...).
*****************************************************************************/
BcmRet serializeMeAttributes(UINT16 oid, UINT16 meId, UINT16 attrMask,
  UINT8 *bufP, UINT32 bufSize, UINT32 *bytesWrittenP)
{
    UINT32 totalBytes = 0;
    UINT32 bytesThisAttr = 0;
    UINT16 attrIndex;
    void *objP = NULL;
    UBOOL8 found = FALSE;
    BcmRet ret = BCMRET_SUCCESS;

    if ((bufP == NULL) || (bytesWrittenP == NULL))
    {
        omciLog_error("Invalid parameters");
        return BCMRET_INVALID_ARGUMENTS;
    }

    *bytesWrittenP = 0;

    if (attrMask == 0)
    {
        omciLog_debug("No attributes to serialize oidMeId(%u,%u)", oid, meId);
        return BCMRET_SUCCESS;
    }

    /* Get ME object from MIB. */
    found = mibWrapper_getObjByOidMeId(oid, meId, &objP, NULL);
    if ((!found) || (objP == NULL))
    {
        omciLog_error("ME not found oidMeId(%u,%u)", oid, meId);
        return BCMRET_OBJECT_NOT_FOUND;
    }

    omciLog_debug("oidMeId(%u,%u), attrMask=0x%04X", oid, meId, attrMask);

    /*
     * Iterate through attribute bits (MSB first: bit 15 = attr 1).
     * IMPORTANT: Skip attrIndex 0 (ManagedEntityId) as it's already saved
     * in the OmciMePersistEntry_t header (meId field). Per G.988,
     * ManagedEntityId has no corresponding bit in the attribute mask.
     *
     * Mapping: bit 15 -> attrIndex 1 (first real attribute)
     *          bit 14 -> attrIndex 2 (second real attribute)
     *          etc.
     */
    for (attrIndex = 1; attrIndex <= 16; attrIndex++)
    {
        UINT16 attrBit = OMCI_ATTR_BIT(attrIndex - 1);
        OmciParamInfo_t paramInfo;
        void *attrValueP = NULL;

        if ((attrMask & attrBit) == 0)
        {
            continue;  /* Attribute not set, skip */
        }

        /* Get attribute schema info. */
        ret = omciUtl_getOmciSchemaAttrInfo(oid, attrIndex, &paramInfo);
        if (ret != BCMRET_SUCCESS)
        {
            omciLog_error("Failed to get schema info "
              "(oid=%u, attr=%u), ret=%d", oid, attrIndex + 1, ret);
            mibWrapper_checkAndFreeObj(objP);
            return ret;
        }

        /* Get attribute value from ME object. */
        ret = omciObj_getNthParam(objP, attrIndex, &paramInfo, &attrValueP);
        if (ret != BCMRET_SUCCESS)
        {
            omciLog_error("Failed to get attr value "
              "(oid=%u, attr=%u), ret=%d", oid, attrIndex + 1, ret);
            mibWrapper_checkAndFreeObj(objP);
            return ret;
        }

        if (attrValueP == NULL)
        {
            omciLog_error("NULL attr value "
              "(oid=%u, attr=%u)", oid, attrIndex + 1);
            mibWrapper_checkAndFreeObj(objP);
            return BCMRET_INTERNAL_ERROR;
        }

        /* Serialize attribute value based on type. */
        bytesThisAttr = serializeAttribute(paramInfo.type, paramInfo.attrSize,
          attrValueP, bufP + totalBytes, bufSize - totalBytes);
        if (bytesThisAttr == 0)
        {
            omciLog_error("Failed to serialize attr "
              "(oid=%u, attr=%u, type=%u)",
              oid, attrIndex + 1, paramInfo.type);
            mibWrapper_checkAndFreeObj(objP);
            return BCMRET_INTERNAL_ERROR;
        }

        omciLog_debug("Serialized attr %u (%s), "
          "%u bytes", attrIndex + 1, paramInfo.paramName, bytesThisAttr);

        totalBytes += bytesThisAttr;

        /* Check buffer overflow. */
        if (totalBytes > bufSize)
        {
            omciLog_error("Buffer overflow");
            mibWrapper_checkAndFreeObj(objP);
            return BCMRET_RESOURCE_EXCEEDED;
        }
    }

    /* Free ME object. */
    mibWrapper_checkAndFreeObj(objP);

    *bytesWrittenP = totalBytes;

    omciLog_debug("Serialized %u bytes for ME oidMeId(%u,%u)",
      totalBytes, oid, meId);

    return BCMRET_SUCCESS;
}

/*****************************************************************************
*  FUNCTION:  mibPersist_traverseTrackedMes
*  PURPOSE:   Traverse all tracked MEs and call a callback function for each one.
*  PARAMETERS:
*      collectFunc - Callback function to call for each ME.
*      ctxP - Context pointer passed to callback.
*  RETURNS:
*      None.
*  NOTES:
*      This is a public API used for:
*      1. Save operation (internal use)
*      2. Unit testing (external use)
*      3. Debugging/diagnostics (external use)
*
*      Traverses the linked list of tracked MEs and invokes the callback
*      for each one. The callback can return FALSE to stop traversal.
*****************************************************************************/
void mibPersist_traverseTrackedMes(MeCollectFunc collectFunc, void *ctxP)
{
    MeTrackNode_t *nodeP = NULL;
    UINT16 attrMask;
    UBOOL8 continueTraversal = TRUE;

    if (collectFunc == NULL)
    {
        omciLog_error("NULL callback");
        return;
    }

    if (!gPersistCtx.isInitialized)
    {
        omciLog_debug("Module not initialized");
        return;
    }

    /* Traverse the red-black tree in sorted order (by oid, meId). */
    nodeP = (MeTrackNode_t*)rbtree_first(&gPersistCtx.meTrackTree);
    while ((rbnode_t*)nodeP != gPersistCtx.meTrackTree.null_node &&
      continueTraversal)
    {
        /*
         * Calculate combined attribute mask:
         * For OLT-created MEs: oltSetByCreateMask | oltModifiedMask
         * For ONU-created MEs: oltModifiedMask only
         */
        if (nodeP->creator == CREATOR_OLT)
        {
            attrMask = nodeP->oltSetByCreateMask | nodeP->oltModifiedMask;
        }
        else
        {
            attrMask = nodeP->oltModifiedMask;
        }

        /* Invoke callback. */
        continueTraversal = collectFunc(nodeP->key.oid, nodeP->key.meId,
          attrMask, nodeP->creator, ctxP);

        /* Move to next node. */
        nodeP = (MeTrackNode_t*)rbtree_next((rbnode_t*)nodeP,
          gPersistCtx.meTrackTree.null_node);
    }

    omciLog_debug("Traversed %u MEs", gPersistCtx.trackedMeCount);
}

/*****************************************************************************
*  FUNCTION:  deserializeBoolean
*  PURPOSE:   Deserialize a boolean value from buffer.
*  PARAMETERS:
*      bufP - Input buffer.
*      bufSize - Size of input buffer.
*      valueP - Output: Deserialized boolean value.
*  RETURNS:
*      Number of bytes consumed, or 0 on error.
*  NOTES:
*      Boolean is stored as 1 byte (0x00 or 0x01).
*****************************************************************************/
static UINT32 deserializeBoolean(const UINT8 *bufP, UINT32 bufSize,
  UINT8 *valueP)
{
    if ((bufP == NULL) || (valueP == NULL) || (bufSize < 1))
    {
        omciLog_error("Invalid parameters");
        return 0;
    }

    *valueP = (bufP[0] != 0) ? 1 : 0;
    return 1;
}

/*****************************************************************************
*  FUNCTION:  deserializeUint8
*  PURPOSE:   Deserialize a UINT8 value from buffer.
*  PARAMETERS:
*      bufP - Input buffer.
*      bufSize - Size of input buffer.
*      valueP - Output: Deserialized UINT8 value.
*  RETURNS:
*      Number of bytes consumed, or 0 on error.
*  NOTES:
*      UINT8 is stored as 1 byte.
*****************************************************************************/
static UINT32 deserializeUint8(const UINT8 *bufP, UINT32 bufSize,
  UINT8 *valueP)
{
    if ((bufP == NULL) || (valueP == NULL) || (bufSize < 1))
    {
        omciLog_error("Invalid parameters");
        return 0;
    }

    *valueP = bufP[0];
    return 1;
}

/*****************************************************************************
*  FUNCTION:  deserializeUint16
*  PURPOSE:   Deserialize UINT16 value from buffer (network byte order).
*  PARAMETERS:
*      bufP - Input buffer.
*      bufSize - Size of input buffer.
*      valueP - Output: Deserialized UINT16 value (host byte order).
*  RETURNS:
*      Number of bytes consumed (2), or 0 on error.
*  NOTES:
*      FORMAT: [high byte][low byte] (network byte order, big-endian)
*      Converts to host byte order using ntohs().
*****************************************************************************/
static UINT32 deserializeUint16(const UINT8 *bufP, UINT32 bufSize,
  UINT16 *valueP)
{
    UINT16 netValue;

    if ((bufP == NULL) || (valueP == NULL) || (bufSize < 2))
    {
        omciLog_error("Invalid parameters");
        return 0;
    }

    (void)memcpy_s(&netValue, sizeof(netValue), bufP, 2);
    *valueP = ntohs(netValue);
    return 2;
}

/*****************************************************************************
*  FUNCTION:  deserializeUint32
*  PURPOSE:   Deserialize UINT32 value from buffer (network byte order).
*  PARAMETERS:
*      bufP - Input buffer.
*      bufSize - Size of input buffer.
*      valueP - Output: Deserialized UINT32 value (host byte order).
*  RETURNS:
*      Number of bytes consumed (4), or 0 on error.
*  NOTES:
*      FORMAT: [byte3][byte2][byte1][byte0] (network byte order, big-endian)
*      Converts to host byte order using ntohl().
*****************************************************************************/
static UINT32 deserializeUint32(const UINT8 *bufP, UINT32 bufSize,
  UINT32 *valueP)
{
    UINT32 netValue;

    if ((bufP == NULL) || (valueP == NULL) || (bufSize < 4))
    {
        omciLog_error("Invalid parameters");
        return 0;
    }

    (void)memcpy_s(&netValue, sizeof(netValue), bufP, 4);
    *valueP = ntohl(netValue);
    return 4;
}

/*****************************************************************************
*  FUNCTION:  deserializeUint64
*  PURPOSE:   Deserialize UINT64 value from buffer (network byte order).
*  PARAMETERS:
*      bufP - Input buffer.
*      bufSize - Size of input buffer.
*      valueP - Output: Deserialized UINT64 value (host byte order).
*  RETURNS:
*      Number of bytes consumed (8), or 0 on error.
*  NOTES:
*      FORMAT: 8 bytes in network byte order (big-endian)
*      Manual conversion since ntohll() may not be available.
*****************************************************************************/
static UINT32 deserializeUint64(const UINT8 *bufP, UINT32 bufSize,
  UINT64 *valueP)
{
    UINT64 value;

    if ((bufP == NULL) || (valueP == NULL) || (bufSize < 8))
    {
        omciLog_error("Invalid parameters");
        return 0;
    }

    /* Convert from network byte order (big-endian) to host byte order.
     * Read 8 bytes manually to avoid endianness issues. */
    value = ((UINT64)bufP[0] << 56) |
      ((UINT64)bufP[1] << 48) |
      ((UINT64)bufP[2] << 40) |
      ((UINT64)bufP[3] << 32) |
      ((UINT64)bufP[4] << 24) |
      ((UINT64)bufP[5] << 16) |
      ((UINT64)bufP[6] << 8)  |
      ((UINT64)bufP[7]);

    *valueP = value;
    return 8;
}

/*****************************************************************************
*  FUNCTION:  deserializeBasicAttribute
*  PURPOSE:   Deserialize a basic type attribute from buffer.
*  PARAMETERS:
*      attrType - Attribute type (OMCI_ATTR_TYPE_*).
*      attrSize - Size of attribute in bytes.
*      bufP - Input buffer.
*      bufSize - Size of input buffer.
*      valueP - Output: Pointer to store deserialized value.
*  RETURNS:
*      Number of bytes consumed, or 0 on error.
*  NOTES:
*      Handles BOOLEAN, UINT8-64, SINT types.
*      Converts from network byte order to host byte order.
*****************************************************************************/
static UINT32 deserializeBasicAttribute(OmciAttrType attrType,
  UINT16 attrSize, const UINT8 *bufP, UINT32 bufSize, void *valueP)
{
    UINT32 bytesConsumed = 0;

    if ((bufP == NULL) || (valueP == NULL))
    {
        omciLog_error("NULL parameter");
        return 0;
    }

    switch (attrType)
    {
        case OMCI_ATTR_TYPE_BOOLEAN:
            bytesConsumed = deserializeBoolean(bufP, bufSize,
              (UINT8*)valueP);
            break;

        case OMCI_ATTR_TYPE_UINT:
        case OMCI_ATTR_TYPE_SINT:
            /*
             * UINT/SINT: Always store as UINT32 for omciObj_setNthParamVal().
             * Read the value according to its size, then store in UINT32.
             */
            if (attrSize == 1)
            {
                UINT8 val8 = 0;
                bytesConsumed = deserializeUint8(bufP, bufSize, &val8);
                *(UINT32*)valueP = (UINT32)val8;
            }
            else if (attrSize == 2)
            {
                UINT16 val16 = 0;
                bytesConsumed = deserializeUint16(bufP, bufSize, &val16);
                *(UINT32*)valueP = (UINT32)val16;
            }
            else if ((attrSize == 3) || (attrSize == 4))
            {
                bytesConsumed = deserializeUint32(bufP, bufSize,
                  (UINT32*)valueP);
            }
            else
            {
                omciLog_error("Invalid UINT/SINT size: %u", attrSize);
                return 0;
            }
            break;

        case OMCI_ATTR_TYPE_UINT64:
            bytesConsumed = deserializeUint64(bufP, bufSize,
              (UINT64*)valueP);
            break;

        default:
            omciLog_error("Unsupported type: %d", attrType);
            return 0;
    }

    return bytesConsumed;
}

/*****************************************************************************
*  FUNCTION:  deserializeStringAttribute
*  PURPOSE:   Deserialize a string type attribute from buffer.
*  PARAMETERS:
*      attrType - Attribute type (OMCI_ATTR_TYPE_STRING or HEXBINARY).
*      bufP - Input buffer.
*      bufSize - Size of input buffer.
*      stringPP - Output: Pointer to allocated string (caller must free).
*      lengthP - Output: Length of string (optional, can be NULL).
*  RETURNS:
*      Number of bytes consumed, or 0 on error.
*  NOTES:
*      FORMAT: [2-byte length (network order)][data bytes...]
*      Allocates memory for string - caller must free with omciMem_free().
*      String is null-terminated for convenience.
*****************************************************************************/
static UINT32 deserializeStringAttribute(OmciAttrType attrType,
  const UINT8 *bufP, UINT32 bufSize, char **stringPP, UINT16 *lengthP)
{
    UINT16 strLen;
    UINT32 bytesConsumed;
    char *strP = NULL;

    if ((bufP == NULL) || (stringPP == NULL))
    {
        omciLog_error("NULL parameter");
        return 0;
    }

    /* Verify we have at least the length prefix. */
    if (bufSize < 2)
    {
        omciLog_error("Buffer too small for length");
        return 0;
    }

    /* Read length prefix (network byte order). */
    bytesConsumed = deserializeUint16(bufP, bufSize, &strLen);
    if (bytesConsumed == 0)
    {
        omciLog_error("Failed to read length");
        return 0;
    }

    /* Verify we have enough data for the string. */
    if (bufSize < (UINT32)(2 + strLen))
    {
        omciLog_error("Buffer too small for data "
          "(need %u, have %u)", 2 + strLen, bufSize);
        return 0;
    }

    /* Allocate memory for string (+1 for null terminator). */
    strP = (char*)omciMem_alloc(strLen + 1);
    if (strP == NULL)
    {
        omciLog_error("Memory allocation failed");
        return 0;
    }

    /* Copy string data. */
    if (strLen > 0)
    {
        (void)memcpy_s(strP, strLen + 1, bufP + 2, strLen);
    }

    /* Null-terminate. */
    strP[strLen] = '\0';

    /* Return results. */
    *stringPP = strP;
    if (lengthP != NULL)
    {
        *lengthP = strLen;
    }

    omciLog_debug("Deserialized %s of length %u",
      (attrType == OMCI_ATTR_TYPE_STRING) ? "STRING" : "HEXBINARY", strLen);

    return (2 + strLen);  /* Length prefix + data. */
}

/*****************************************************************************
*  FUNCTION:  deserializeAttribute
*  PURPOSE:   Deserialize a single attribute from buffer (dispatcher).
*  PARAMETERS:
*      attrType - Attribute type (OMCI_ATTR_TYPE_*).
*      attrSize - Size of attribute in bytes (for basic types).
*      bufP - Input buffer.
*      bufSize - Size of input buffer.
*      valueP - Output: Pointer to store deserialized value.
*  RETURNS:
*      Number of bytes consumed, or 0 on error.
*  NOTES:
*      This is a dispatcher that calls the appropriate deserialization
*      function based on attribute type.
*      For string types, valueP should be char** (pointer to string pointer).
*      For basic types, valueP should be pointer to the value type.
*****************************************************************************/
static UINT32 deserializeAttribute(OmciAttrType attrType, UINT16 attrSize,
  const UINT8 *bufP, UINT32 bufSize, void *valueP)
{
    UINT32 bytesConsumed = 0;

    if ((bufP == NULL) || (valueP == NULL))
    {
        omciLog_error("NULL parameter");
        return 0;
    }

    /* Dispatch based on attribute type. */
    switch (attrType)
    {
        case OMCI_ATTR_TYPE_BOOLEAN:
        case OMCI_ATTR_TYPE_UINT:
        case OMCI_ATTR_TYPE_SINT:
        case OMCI_ATTR_TYPE_UINT64:
            /* Basic types. */
            bytesConsumed = deserializeBasicAttribute(attrType, attrSize,
              bufP, bufSize, valueP);
            break;

        case OMCI_ATTR_TYPE_STRING:
        case OMCI_ATTR_TYPE_HEXBINARY:
            /* String types. */
            bytesConsumed = deserializeStringAttribute(attrType, bufP,
              bufSize, (char **)valueP, NULL);
            break;

        default:
            omciLog_error("Unsupported type: %d", attrType);
            return 0;
    }

    return bytesConsumed;
}

/*****************************************************************************
*  FUNCTION:  deserializeAndApplyAttributes
*  PURPOSE:   Deserialize and apply attributes to an ME object.
*  PARAMETERS:
*      objP - Pointer to ME object (from MIB).
*      oid - ME oid.
*      meId - ME instance ID.
*      attrMask - Bitmask of attributes to deserialize.
*      dataP - Input buffer containing serialized attributes.
*      dataLen - Length of input buffer.
*  RETURNS:
*      BCMRET_SUCCESS on success, error code otherwise.
*  NOTES:
*      This function deserializes attributes from the persist file buffer
*      and applies them to the ME object using the OMCI schema APIs.
*
*      For each attribute bit set in attrMask:
*      1. Get attribute schema info (type, size)
*      2. Deserialize the attribute value from buffer
*      3. Set the attribute value in the ME object
*****************************************************************************/
static BcmRet deserializeAndApplyAttributes(void *objP, UINT16 oid,
  UINT16 meId, UINT16 attrMask, const UINT8 *dataP, UINT32 dataLen)
{
    UINT32 attrIdx;
    UINT32 totalBytesConsumed = 0;
    const UINT8 *currentDataP = dataP;
    UINT32 remainingBytes = dataLen;
    BcmRet ret = BCMRET_SUCCESS;
    UBOOL8 hadFailure = FALSE;

    /* Validate parameters. */
    if ((objP == NULL) || (dataP == NULL))
    {
        omciLog_error("NULL parameter");
        return BCMRET_INVALID_ARGUMENTS;
    }

    if (attrMask == 0)
    {
        omciLog_debug("No attributes to restore oidMeId(%u,%u)", oid, meId);
        return BCMRET_SUCCESS;
    }

    omciLog_debug("Restoring attributes for ME "
      "oidMeId(%u,%u), mask=0x%04X, dataLen=%u",
      oid, meId, attrMask, dataLen);

    /*
     * Iterate through attribute bits (MSB first: bit 15 = attr 1).
     * IMPORTANT: Skip attrIdx 0 (ManagedEntityId) as it's already in
     * the OmciMePersistEntry_t header (meId field). Per G.988,
     * ManagedEntityId has no corresponding bit in the attribute mask.
     *
     * Mapping: bit 15 -> attrIdx 1 (first real attribute)
     *          bit 14 -> attrIdx 2 (second real attribute)
     *          etc.
     */
    for (attrIdx = 1; attrIdx <= 16; attrIdx++)
    {
        UINT16 attrBit = OMCI_ATTR_BIT(attrIdx - 1);
        OmciParamInfo_t paramInfo;
        UINT32 bytesConsumed = 0;
        void *attrValueP = NULL;
        char *strValueP = NULL;
        UINT8 valueBuf[8];  /* Max size for basic types (UINT64). */

        if ((attrMask & attrBit) == 0)
        {
            continue;  /* Attribute not present. */
        }

        /* Get attribute schema info. */
        ret = omciUtl_getOmciSchemaAttrInfo(oid, attrIdx, &paramInfo);
        if (ret != BCMRET_SUCCESS)
        {
            omciLog_error("Failed to get schema info "
              "(oid=%u, attr=%u), ret=%d",
              oid, attrIdx + 1, ret);
            return ret;
        }

        omciLog_debug("Deserializing attr %u "
          "(%s, type=%u, size=%u)",
          attrIdx + 1, paramInfo.paramName,
          paramInfo.type, paramInfo.attrSize);

        /* Check buffer bounds. */
        if (remainingBytes == 0)
        {
            omciLog_error("Buffer underflow "
              "(oid=%u, attr=%u)", oid, attrIdx + 1);
            return BCMRET_INTERNAL_ERROR;
        }

        /* Deserialize attribute value based on type. */
        if ((paramInfo.type == OMCI_ATTR_TYPE_STRING) ||
            (paramInfo.type == OMCI_ATTR_TYPE_HEXBINARY))
        {
            /* String types: deserialize into allocated string. */
            bytesConsumed = deserializeStringAttribute(paramInfo.type,
              currentDataP, remainingBytes, &strValueP, NULL);
            if ((bytesConsumed == 0) || (strValueP == NULL))
            {
                omciLog_error("Failed to "
                  "deserialize string attr (oid=%u, attr=%u)",
                  oid, attrIdx + 1);
                return BCMRET_INTERNAL_ERROR;
            }
            attrValueP = strValueP;
        }
        else
        {
            /* Basic types: deserialize and convert to proper format.
             * omciObj_setNthParamVal expects UINT/SINT types to be
             * passed as UINT32*, not as raw bytes. */
            if ((paramInfo.type == OMCI_ATTR_TYPE_UINT) ||
                (paramInfo.type == OMCI_ATTR_TYPE_SINT))
            {
                UINT32 *val32P = (UINT32*)omciMem_alloc(sizeof(UINT32));
                if (val32P == NULL)
                {
                    omciLog_error("Failed to allocate memory for attr value");
                    return BCMRET_RESOURCE_EXCEEDED;
                }

                /* Deserialize into UINT32. */
                bytesConsumed = deserializeAttribute(paramInfo.type,
                  paramInfo.attrSize, currentDataP, remainingBytes, val32P);
                if (bytesConsumed == 0)
                {
                    omciLog_error("Failed to "
                      "deserialize attr (oid=%u, attr=%u)", oid, attrIdx + 1);
                    omciMem_free(val32P);
                    return BCMRET_INTERNAL_ERROR;
                }
                attrValueP = val32P;
            }
            else
            {
                /* Other basic types (BOOLEAN, UINT64, etc.). */
                memset(valueBuf, 0, sizeof(valueBuf));

                bytesConsumed = deserializeAttribute(paramInfo.type,
                  paramInfo.attrSize, currentDataP, remainingBytes, valueBuf);
                if (bytesConsumed == 0)
                {
                    omciLog_error("Failed to "
                      "deserialize attr (oid=%u, attr=%u)", oid, attrIdx + 1);
                    return BCMRET_INTERNAL_ERROR;
                }
                attrValueP = valueBuf;
            }
        }

        /* Set attribute value in ME object. */
        ret = omciObj_setNthParamVal(objP, attrIdx, attrValueP);
        if (ret != BCMRET_SUCCESS)
        {
            omciLog_error("Failed to set attr value (oid=%u, attr=%u), ret=%d",
              oid, attrIdx + 1, ret);

            /* Free allocated memory. */
            if (strValueP != NULL)
            {
                omciMem_free(strValueP);
            }
            else if ((paramInfo.type == OMCI_ATTR_TYPE_UINT ||
              paramInfo.type == OMCI_ATTR_TYPE_SINT) &&
              attrValueP != NULL)
            {
                omciMem_free(attrValueP);
            }

            /* Continue with next attribute instead of failing completely. */
            currentDataP += bytesConsumed;
            remainingBytes -= bytesConsumed;
            totalBytesConsumed += bytesConsumed;
            hadFailure = TRUE;
            continue;
        }

        omciLog_debug("Set attr %u (%s), consumed %u bytes",
          attrIdx + 1, paramInfo.paramName, bytesConsumed);

        /* Free allocated memory. */
        if (strValueP != NULL)
        {
            omciMem_free(strValueP);
            strValueP = NULL;
        }
        else if ((paramInfo.type == OMCI_ATTR_TYPE_UINT ||
          paramInfo.type == OMCI_ATTR_TYPE_SINT) &&
          attrValueP != NULL)
        {
            omciMem_free(attrValueP);
        }

        /* Advance buffer pointer. */
        currentDataP += bytesConsumed;
        remainingBytes -= bytesConsumed;
        totalBytesConsumed += bytesConsumed;
    }

    /* Verify we consumed all the data. */
    if (totalBytesConsumed != dataLen)
    {
        omciLog_error("Data length mismatch (expected=%u, consumed=%u) "
          "for ME oidMeId(%u,%u)", dataLen, totalBytesConsumed, oid, meId);
        hadFailure = TRUE;
    }

    omciLog_debug("Successfully restored %u bytes for ME oidMeId(%u,%u)",
      totalBytesConsumed, oid, meId);

    /* For debugging. */
    /* omciObj_dumpObj(objP); */

    return (hadFailure == TRUE) ? BCMRET_INTERNAL_ERROR : BCMRET_SUCCESS;
}

/*****************************************************************************
*  FUNCTION:  injectTableAttrOpcode
*  PURPOSE:   Inject OPCODE_SET into the table entry hex string at the
*             appropriate location based on table attribute OID.
*             This is needed during restoration because the OMCI MIB (also
*             the persist file) contains data with opcode cleared
*             (as per G.988).
*  PARAMETERS:
*      taOid - table attribute OID.
*      hexStrP - hex string of the table entry (will be modified in place).
*      hexStrLen - length of hex string.
*  RETURNS:
*      BCMRET_SUCCESS or error code.
*  NOTES:
*      The opcode location is table-specific.
*****************************************************************************/
static BcmRet injectTableAttrOpcode(UINT16 taOid, char *hexStrP,
  UINT32 hexStrLen)
{
    UINT32 byteOffset = 0;
    UINT8 bitShift = 0;
    UINT8 opcodeMask = 0;
    UINT8 opcodeValue = OPCODE_SET;
    UINT8 *binBufP = NULL;
    char *newHexStrP = NULL;
    UINT32 binLen;
    SINT32 ret;
    UINT32 i;
    UBOOL8 found = FALSE;

    /*
     * Look up opcode location from table defined in omcime_defs.h.
     * This keeps omcid_persist.c agnostic to specific ME definitions.
     */
    for (i = 0; i < gTableAttrOpcodeInfoCount; i++)
    {
        if (gTableAttrOpcodeInfo[i].tableAttrOid == taOid)
        {
            byteOffset = gTableAttrOpcodeInfo[i].byteOffset;
            bitShift = gTableAttrOpcodeInfo[i].bitShift;
            opcodeMask = gTableAttrOpcodeInfo[i].opcodeMask;
            found = TRUE;
            break;
        }
    }

    if (!found)
    {
        /*
         * Other tables use pattern matching (e.g., all-zeros = delete)
         * and do not need opcode injection.
         */
        omciLog_debug("taOid=%u does not require opcode injection", taOid);
        return BCMRET_SUCCESS;
    }

    omciLog_debug("Injecting OPCODE_SET for taOid=%u at byte %u, "
      "shift=%u, mask=0x%02x",
      taOid, byteOffset, bitShift, opcodeMask);

    /* Convert hex string to binary. */
    binBufP = NULL;
    ret = omciUtl_hexStringToBinaryBuf(hexStrP, &binBufP, &binLen);
    if (ret != CMSRET_SUCCESS)
    {
        omciLog_error("omciUtl_hexStringToBinaryBuf() failed, ret=%d", ret);
        if (binBufP != NULL)
        {
            omciMem_free(binBufP);
        }
        return BCMRET_INTERNAL_ERROR;
    }

    if ((binBufP == NULL) || (binLen == 0))
    {
        omciLog_error("omciUtl_hexStringToBinaryBuf() returned NULL or "
          "zero length");
        if (binBufP != NULL)
        {
            omciMem_free(binBufP);
        }
        return BCMRET_INTERNAL_ERROR;
    }

    /* Inject opcode: clear the opcode bits, then set them. */
    binBufP[byteOffset] &= ~opcodeMask;  /* Clear opcode bits. */
    binBufP[byteOffset] |= (opcodeValue << bitShift) & opcodeMask;

    omciLog_debug("Byte[%u]: after opcode injection=0x%02x",
      byteOffset, binBufP[byteOffset]);

    /*
     * Convert binary back to hex string.
     * Note: omciUtl_binaryBufToHexString expects a char** for output,
     * but we're reusing the input hexStrP buffer, so we need a temp pointer.
     */
    ret = omciUtl_binaryBufToHexString(binBufP, binLen, &newHexStrP);
    if (ret != CMSRET_SUCCESS)
    {
        omciLog_error("omciUtl_binaryBufToHexString failed, ret=%d", ret);
        omciMem_free(binBufP);
        if (newHexStrP != NULL)
        {
            omciMem_free(newHexStrP);
        }
        return BCMRET_INTERNAL_ERROR;
    }

    /* Copy the new hex string back to the original buffer. */
    if (newHexStrP != NULL)
    {
        snprintf(hexStrP, hexStrLen + 1, "%s", newHexStrP);
        omciMem_free(newHexStrP);
    }

    omciMem_free(binBufP);
    return BCMRET_SUCCESS;
}

/*****************************************************************************
*  FUNCTION:  readTableAttrEntryHeader
*  PURPOSE:   Read table attribute entry header from file.
*  PARAMETERS:
*      fpP - File pointer.
*      tableEntryP - Output: Table attribute entry header.
*  RETURNS:
*      BCMRET_SUCCESS on success, error code otherwise.
*  NOTES:
*      Reads header and converts from network byte order.
*****************************************************************************/
static BcmRet readTableAttrEntryHeader(FILE *fpP,
  OmciTableAttrPersistEntry_t *tableEntryP)
{
    size_t bytesRead;
    UINT32 tableDataLen;

    if ((fpP == NULL) || (tableEntryP == NULL))
    {
        omciLog_error("NULL parameter");
        return BCMRET_INVALID_ARGUMENTS;
    }

    /* Read table attribute entry header. */
    bytesRead = fread(tableEntryP, 1,
      sizeof(OmciTableAttrPersistEntry_t), fpP);
    if (bytesRead != sizeof(OmciTableAttrPersistEntry_t))
    {
        omciLog_error("Failed to read table attr entry header "
          "(read %zu bytes)", bytesRead);
        return BCMRET_INTERNAL_ERROR;
    }

    /* Convert from network byte order. */
    tableEntryP->tableAttrOid = ntohs(tableEntryP->tableAttrOid);
    tableDataLen = ntohl(tableEntryP->tableSize);
    tableEntryP->tableSize = tableDataLen;

    return BCMRET_SUCCESS;
}

/*****************************************************************************
*  FUNCTION:  findTableAttrIndexAndBit
*  PURPOSE:   Find attribute index and bit for a table attribute OID.
*  PARAMETERS:
*      meOid - ME oid.
*      taOid - Table attribute OID.
*      attrIndexP - Output: Attribute parameter index.
*      attrBitP - Output: Attribute bit mask.
*  RETURNS:
*      BCMRET_SUCCESS on success, error code otherwise.
*  NOTES:
*      Get the attribute mask by taOid, then convert the bit mask to
*      parameter index using bit arithmetic.
*****************************************************************************/
static BcmRet findTableAttrIndexAndBit(UINT16 meOid, UINT16 taOid,
  UINT16 *attrIndexP, UINT16 *attrBitP)
{
    OmciTableAttrInfo_t tableAttrInfo = {0};
    BcmRet ret = BCMRET_SUCCESS;

    if ((attrIndexP == NULL) || (attrBitP == NULL))
    {
        omciLog_error("NULL parameter");
        return BCMRET_INVALID_ARGUMENTS;
    }

    *attrIndexP = 0;
    *attrBitP = 0;

    /* Look up table attribute info by OID. */
    ret = omciUtl_getTableAttrInfoByOid(meOid, taOid, &tableAttrInfo);
    if (ret != BCMRET_SUCCESS)
    {
        omciLog_error("Table attr OID not found: meOid=%u, taOid=%u",
          meOid, taOid);
        return ret;
    }

    /* Get the attribute bit from the table info. */
    *attrBitP = tableAttrInfo.attrMask;

    /* Convert bit mask to parameter index. */
    *attrIndexP = omciUtl_bitPosToAttrPos(*attrBitP);
    if (*attrIndexP == 0)
    {
        omciLog_error("Invalid attrBit=0x%04X for meOid=%u, taOid=%u",
          *attrBitP, meOid, taOid);
        return BCMRET_INTERNAL_ERROR;
    }

    return BCMRET_SUCCESS;
}

/*****************************************************************************
*  FUNCTION:  convertBinaryToHexString
*  PURPOSE:   Convert binary data to hex string.
*  PARAMETERS:
*      binaryP - Binary data buffer.
*      binaryLen - Length of binary data.
*      hexStrPP - Output: Allocated hex string (caller must free).
*  RETURNS:
*      BCMRET_SUCCESS on success, error code otherwise.
*  NOTES:
*      Allocates memory for hex string (2 chars per byte + null terminator).
*      Caller must free with omciMem_free().
*****************************************************************************/
static BcmRet convertBinaryToHexString(const UINT8 *binaryP, UINT32 binaryLen,
  char **hexStrPP)
{
    UINT32 hexLen;
    char *hexStrP = NULL;
    UINT32 i;

    if ((binaryP == NULL) || (hexStrPP == NULL))
    {
        omciLog_error("NULL parameter");
        return BCMRET_INVALID_ARGUMENTS;
    }

    /* Calculate hex string length (2 chars per byte + null terminator). */
    hexLen = binaryLen * 2;
    hexStrP = (char*)omciMem_alloc(hexLen + 1);
    if (hexStrP == NULL)
    {
        omciLog_error("Failed to allocate %u bytes for hex string",
          hexLen + 1);
        return BCMRET_RESOURCE_EXCEEDED;
    }

    /* Convert each byte to 2 hex chars. */
    for (i = 0; i < binaryLen; i++)
    {
        snprintf(hexStrP + (i * 2), 3, "%02x", binaryP[i]);
    }

    hexStrP[hexLen] = '\0';

    *hexStrPP = hexStrP;
    return BCMRET_SUCCESS;
}

/*****************************************************************************
*  FUNCTION:  restoreSingleTableEntry
*  PURPOSE:   Restore a single table entry to the MIB.
*  PARAMETERS:
*      meObjP - ME object pointer.
*      oidMeIdP - OID/MEID structure.
*      attrIndex - Attribute parameter index.
*      taOid - Table attribute OID.
*      entryBinaryP - Binary entry data.
*      schemaSize - Entry size in bytes.
*      entryIdx - Entry index (for logging).
*  RETURNS:
*      BCMRET_SUCCESS on success, error code otherwise.
*  NOTES:
*      Converts binary entry to hex string, injects opcode, sets in ME object,
*      and calls osapi_setMeTableAttrLocked().
*****************************************************************************/
static BcmRet restoreSingleTableEntry(void *meObjP, OmciOidMeId *oidMeIdP,
  UINT16 attrIndex, UINT16 taOid, const UINT8 *entryBinaryP,
  UINT16 schemaSize, UINT16 entryIdx)
{
    char *entryHexStrP = NULL;
    UINT32 entryHexLen;
    BcmRet ret = BCMRET_SUCCESS;

    if ((meObjP == NULL) || (oidMeIdP == NULL) || (entryBinaryP == NULL))
    {
        omciLog_error("NULL parameter");
        return BCMRET_INVALID_ARGUMENTS;
    }

    /* Convert binary entry to hex string. */
    ret = convertBinaryToHexString(entryBinaryP, schemaSize, &entryHexStrP);
    if (ret != BCMRET_SUCCESS)
    {
        omciLog_error("Failed to convert entry %u to hex string, ret=%d",
          entryIdx, ret);
        return ret;
    }

    entryHexLen = schemaSize * 2;

    omciLog_debug("Restore table attr: entry %u: hexLen=%u, hex=%.48s%s",
      entryIdx, entryHexLen, entryHexStrP,
      (entryHexLen > 48) ? "..." : "");

    /* Inject OPCODE_SET into the entry before restoration. */
    ret = injectTableAttrOpcode(taOid, entryHexStrP, entryHexLen);
    if (ret != BCMRET_SUCCESS)
    {
        omciLog_error("Failed to inject opcode for entry %u, taOid=%u, ret=%d",
          entryIdx, taOid, ret);
        omciMem_free(entryHexStrP);
        return ret;
    }

    omciLog_debug("Restore table attr: entry %u after opcode "
      "injection: %.48s%s",
      entryIdx, entryHexStrP, (entryHexLen > 48) ? "..." : "");

    /* Set this entry in the ME object. */
    ret = omciObj_setNthParamVal(meObjP, attrIndex, entryHexStrP);
    if (ret != BCMRET_SUCCESS)
    {
        omciLog_error("omciObj_setNthParamVal() failed for entry %u, "
          "taOid=%u, ret=%d", entryIdx, taOid, ret);
        omciMem_free(entryHexStrP);
        return ret;
    }

    /* Call osapi_setMeTableAttrLocked() to apply this single entry. */
    omciLog_debug("Restore table attr: entry %u, taOid=%u",
      entryIdx, taOid);

    ret = (BcmRet)osapi_setMeTableAttrLocked(oidMeIdP, taOid, meObjP);
    if (ret != BCMRET_SUCCESS)
    {
        omciLog_error("osapi_setMeTableAttrLocked() failed for entry %u, "
          "taOid=%u, ret=%d", entryIdx, taOid, ret);
        omciMem_free(entryHexStrP);
        return ret;
    }

    omciLog_debug("Restore table attr: entry %u SUCCESS", entryIdx);

    omciMem_free(entryHexStrP);
    return BCMRET_SUCCESS;
}

/*****************************************************************************
*  FUNCTION:  restoreTableEntries
*  PURPOSE:   Restore all entries for a single table attribute.
*  PARAMETERS:
*      meObjP - ME object pointer.
*      oidMeIdP - OID/MEID structure.
*      attrIndex - Attribute parameter index.
*      taOid - Table attribute OID.
*      tableDataP - Binary table data read from persist file.
*      tableDataLen - Length of binary table data in bytes.
*      schemaSize - Entry size in bytes (binary format).
*  RETURNS:
*      BCMRET_SUCCESS on success, error code otherwise.
*  NOTES:
*      Iterates through all entries in the table data and restores each one.
*      Table data is in binary format (not hex string).
*****************************************************************************/
static BcmRet restoreTableEntries(void *meObjP, OmciOidMeId *oidMeIdP,
  UINT16 attrIndex, UINT16 taOid, const UINT8 *tableDataP,
  UINT32 tableDataLen, UINT16 schemaSize)
{
    UINT16 numEntries;
    UINT16 entryIdx;
    BcmRet ret = BCMRET_SUCCESS;

    if ((meObjP == NULL) || (oidMeIdP == NULL) || (tableDataP == NULL))
    {
        omciLog_error("NULL parameter");
        return BCMRET_INVALID_ARGUMENTS;
    }

    /* Check if data length matches schema expectations. */
    if (tableDataLen % schemaSize != 0)
    {
        omciLog_error("Data length %u not multiple of schema entry size %u",
          tableDataLen, schemaSize);
        return BCMRET_INVALID_ARGUMENTS;
    }

    numEntries = tableDataLen / schemaSize;
    omciLog_debug("Restore table attr: "
      "Schema entry size=%u bytes, numEntries=%u",
      schemaSize, numEntries);

    /* Restore each entry individually. */
    for (entryIdx = 0; entryIdx < numEntries; entryIdx++)
    {
        UINT32 entryOffset = entryIdx * schemaSize;
        const UINT8 *entryBinaryP = tableDataP + entryOffset;

        ret = restoreSingleTableEntry(meObjP, oidMeIdP, attrIndex, taOid,
          entryBinaryP, schemaSize, entryIdx);
        if (ret != BCMRET_SUCCESS)
        {
            omciLog_error("Failed to restore entry %u/%u, ret=%d",
              entryIdx, numEntries, ret);
            return ret;
        }
    }

    omciLog_debug("Restore table attr: success "
      "taOid=%u, %u entries restored", taOid, numEntries);

    return BCMRET_SUCCESS;
}

/*****************************************************************************
*  FUNCTION:  restoreSingleTableAttribute
*  PURPOSE:   Restore a single table attribute from file.
*  PARAMETERS:
*      fpP - File pointer.
*      entryP - ME entry header.
*      tableIdx - Table attribute index (for logging).
*      tableAttrOidP - Output: Table attribute OID (can be NULL if not needed).
*  RETURNS:
*      BCMRET_SUCCESS on success, error code otherwise.
*  NOTES:
*      Reads table attribute header and data from file, finds ME object,
*      and restores all table entries.
*      If tableAttrOidP is not NULL, stores the table attribute OID.
*****************************************************************************/
static BcmRet restoreSingleTableAttribute(FILE *fpP,
  const OmciMePersistEntry_t *entryP, UINT16 tableIdx, UINT16 *tableAttrOidP)
{
    OmciTableAttrPersistEntry_t tableEntry = {0};
    UINT8 *tableDataP = NULL;
    UINT32 tableDataLen;
    OmciOidMeId oidMeId = {0};
    OmciTableAttrInfo_t tableAttrInfo = {0};
    void *meObjP = NULL;
    UBOOL8 found = FALSE;
    UINT16 attrIndex = 0;
    UINT16 attrBit = 0;
    size_t bytesRead;
    BcmRet ret = BCMRET_SUCCESS;

    if ((fpP == NULL) || (entryP == NULL))
    {
        omciLog_error("NULL parameter");
        return BCMRET_INVALID_ARGUMENTS;
    }

    /* Read table attribute entry header. */
    ret = readTableAttrEntryHeader(fpP, &tableEntry);
    if (ret != BCMRET_SUCCESS)
    {
        omciLog_error("Failed to read table attr entry header, ret=%d", ret);
        return ret;
    }

    /* Sanity check to prevent excessive memory allocation from corrupted files. */
    if (tableEntry.tableSize > MAX_TABLE_DATA_SIZE_BYTES)
    {
        omciLog_error("Table size %u exceeds reasonable maximum (%u bytes), "
          "possible file corruption",
          tableEntry.tableSize, MAX_TABLE_DATA_SIZE_BYTES);
        return BCMRET_INVALID_ARGUMENTS;
    }

    tableDataLen = tableEntry.tableSize;

    omciLog_debug("Restore table attr: oidMeId(%u,%u), "
      "table %u: taOid=%u, dataLen=%u",
      entryP->oid, entryP->meId, tableIdx, tableEntry.tableAttrOid,
      tableDataLen);

    /* Return table attribute OID if requested. */
    if (tableAttrOidP != NULL)
    {
        *tableAttrOidP = tableEntry.tableAttrOid;
    }

    /* Skip empty tables. */
    if (tableDataLen == 0)
    {
        return BCMRET_SUCCESS;
    }

    /* Allocate buffer for table data. */
    tableDataP = (UINT8*)omciMem_alloc(tableDataLen + 1);
    if (tableDataP == NULL)
    {
        omciLog_error("Failed to allocate %u bytes for table data",
          tableDataLen + 1);
        return BCMRET_RESOURCE_EXCEEDED;
    }

    /* Read table data from file. */
    bytesRead = fread(tableDataP, 1, tableDataLen, fpP);
    if (bytesRead != tableDataLen)
    {
        omciLog_error("Failed to read table data (expected %u, read %zu)",
          tableDataLen, bytesRead);
        omciMem_free(tableDataP);
        return BCMRET_INTERNAL_ERROR;
    }

    /* Get ME object from MIB. */
    setOidMeId(oidMeId, entryP->oid, entryP->meId);
    found = mibWrapper_getObjByOidMeId(entryP->oid, entryP->meId,
      &meObjP, NULL);
    if ((!found) || (meObjP == NULL))
    {
        omciLog_error("ME not found for table restore oidMeId(%u,%u), "
          "skipping table attr", entryP->oid, entryP->meId);
        omciMem_free(tableDataP);
        return BCMRET_OBJECT_NOT_FOUND;
    }

    /* Find attribute index and bit for this table attribute. */
    ret = findTableAttrIndexAndBit(entryP->oid, tableEntry.tableAttrOid,
      &attrIndex, &attrBit);
    if ((ret != BCMRET_SUCCESS) || (attrBit == 0))
    {
        omciLog_error("Cannot find attr bit for table OID "
          "oidMeId(%u,%u), taOid=%u",
          entryP->oid, entryP->meId, tableEntry.tableAttrOid);
        mibWrapper_checkAndFreeObj(meObjP);
        omciMem_free(tableDataP);
        return BCMRET_OBJECT_NOT_FOUND;
    }

    /* Get table attribute info for schema size. */
    ret = omciUtl_getTableAttrInfo(entryP->oid, attrBit, &tableAttrInfo);
    if (ret != BCMRET_SUCCESS)
    {
        omciLog_error("Failed to get table attr info, ret=%d", ret);
        mibWrapper_checkAndFreeObj(meObjP);
        omciMem_free(tableDataP);
        return ret;
    }

    /* Validate that attrSize is non-zero to prevent division by zero. */
    if (tableAttrInfo.attrSize == 0)
    {
        omciLog_error("Table attr has zero entry size, "
          "oidMeId(%u,%u), taOid=%u, attrBit=0x%x",
          entryP->oid, entryP->meId, tableEntry.tableAttrOid, attrBit);
        mibWrapper_checkAndFreeObj(meObjP);
        omciMem_free(tableDataP);
        return BCMRET_INVALID_ARGUMENTS;
    }

    omciLog_debug("Restore table attr: read binary table data from file: "
      "oidMeId(%u,%u), taOid=%u, attrIndex=%u, dataLen=%u bytes",
      entryP->oid, entryP->meId, tableEntry.tableAttrOid,
      attrIndex, tableDataLen);

    /* Restore all table entries. */
    ret = restoreTableEntries(meObjP, &oidMeId, attrIndex,
      tableEntry.tableAttrOid, tableDataP, tableDataLen,
      tableAttrInfo.attrSize);

    /* Cleanup. */
    mibWrapper_checkAndFreeObj(meObjP);
    omciMem_free(tableDataP);

    if (ret != BCMRET_SUCCESS)
    {
        omciLog_error("Restore table attr: failed, "
          "oidMeId(%u,%u), taOid=%u, ret=%d",
          entryP->oid, entryP->meId, tableEntry.tableAttrOid, ret);
        return ret;
    }

    return BCMRET_SUCCESS;
}

/*****************************************************************************
*  FUNCTION:  restoreTableAttributesFromFile
*  PURPOSE:   Read and restore table attributes from persist file.
*  PARAMETERS:
*      fpP - File pointer (positioned at start of table attribute data).
*      entryP - ME entry header containing table attribute count.
*      tableAttrOidsPP - Output: Array of table attribute OIDs (allocated
*        by this function, caller must free). Can be NULL if not needed.
*      numRestoredP - Output: Number of table attributes successfully
*        restored. Can be NULL if not needed.
*  RETURNS:
*      BCMRET_SUCCESS on success, error code otherwise.
*  NOTES:
*      This function reads table attribute entries from the persist file
*      and restores them directly to the MIB. It's called by
*      restoreMeInstance() AFTER the ME has been committed to the MIB.
*
*      This function MUST be called after the ME is committed to the MIB
*      because osapi_setMeTableAttrLocked() requires the ME to exist.
*
*      For each table attribute:
*      1. Read table attribute entry header (OID, size) from file.
*      2. Read table data from file.
*      3. Get the ME object from MIB (must exist at this point).
*      4. Populate table data into ME object using omciObj_setNthParamVal().
*      5. Call osapi_setMeTableAttrLocked() to apply it to MIB.
*
*      If tableAttrOidsPP is not NULL, this function allocates an array and
*      populates it with the OIDs of successfully restored table attributes.
*      The caller is responsible for freeing this array.
*
*      Any error restoring an individual table attribute logs an error and
*      aborts restoration of the remaining table attributes, so a single
*      corrupted/mismatched table entry rejects the whole ME (matching
*      restoreMeInstance()'s all-or-nothing behavior).
*****************************************************************************/
static BcmRet restoreTableAttributesFromFile(FILE *fpP,
  const OmciMePersistEntry_t *entryP, UINT16 **tableAttrOidsPP,
  UINT16 *numRestoredP)
{
    UINT16 i;
    UINT16 *tableAttrOids = NULL;
    UINT16 numRestored = 0;
    BcmRet ret = BCMRET_SUCCESS;

    if ((fpP == NULL) || (entryP == NULL))
    {
        omciLog_error("NULL parameter");
        return BCMRET_INVALID_ARGUMENTS;
    }

    if (entryP->numTableAttrs == 0)
    {
        if (tableAttrOidsPP != NULL)
        {
            *tableAttrOidsPP = NULL;
        }
        if (numRestoredP != NULL)
        {
            *numRestoredP = 0;
        }
        return BCMRET_SUCCESS;  /* No table attributes to restore. */
    }

    /* Validate numTableAttrs to prevent excessive loop iterations. */
    if (entryP->numTableAttrs > OMCI_ME_ATTR_COUNT_MAX)
    {
        omciLog_error("Invalid numTableAttrs value: %u (exceeds maximum %u)",
          entryP->numTableAttrs, OMCI_ME_ATTR_COUNT_MAX);
        return BCMRET_INTERNAL_ERROR;
    }

    omciLog_debug("Restore table attrs: oidMeId(%u,%u), numTableAttrs=%u",
      entryP->oid, entryP->meId, entryP->numTableAttrs);

    /* Allocate array for table attribute OIDs if requested. */
    if (tableAttrOidsPP != NULL)
    {
        tableAttrOids = (UINT16*)omciMem_alloc(sizeof(UINT16) *
          entryP->numTableAttrs);
        if (tableAttrOids == NULL)
        {
            omciLog_error("Failed to allocate memory for table attr OIDs");
            return BCMRET_RESOURCE_EXCEEDED;
        }
    }

    /* Restore each table attribute. */
    for (i = 0; i < entryP->numTableAttrs; i++)
    {
        UINT16 tableAttrOid = 0;

        ret = restoreSingleTableAttribute(fpP, entryP, i,
          (tableAttrOids != NULL) ? &tableAttrOid : NULL);
        if (ret != BCMRET_SUCCESS)
        {
            omciLog_error("Failed to restore table attribute %u, ret=%d"
              " - aborting restore", i, ret);
            if (tableAttrOids != NULL)
            {
                omciMem_free(tableAttrOids);
            }
            return ret;
        }

        /* Store OID if array was allocated. */
        if (tableAttrOids != NULL)
        {
            tableAttrOids[numRestored] = tableAttrOid;
        }
        numRestored++;
    }

    /* Return results. */
    if (tableAttrOidsPP != NULL)
    {
        *tableAttrOidsPP = tableAttrOids;
    }
    if (numRestoredP != NULL)
    {
        *numRestoredP = numRestored;
    }

    return BCMRET_SUCCESS;
}

/*****************************************************************************
*  FUNCTION:  readPersistHeader
*  PURPOSE:   Read and parse persist file header.
*  PARAMETERS:
*      fpP - File pointer (opened for reading).
*      headerP - Output: Parsed header structure.
*  RETURNS:
*      BCMRET_SUCCESS on success, error code otherwise.
*  NOTES:
*      Reads header from current file position.
*      Converts all fields from network byte order to host byte order.
*      Does NOT validate header (use validatePersistFile() for that).
*****************************************************************************/
static BcmRet readPersistHeader(FILE *fpP, OmciMibPersistHeader_t *headerP)
{
    size_t bytesRead;

    if ((fpP == NULL) || (headerP == NULL))
    {
        omciLog_error("NULL parameter");
        return BCMRET_INVALID_ARGUMENTS;
    }

    /* Read header from file. */
    bytesRead = fread(headerP, 1, sizeof(OmciMibPersistHeader_t), fpP);
    if (bytesRead != sizeof(OmciMibPersistHeader_t))
    {
        omciLog_error("Failed to read header (read %zu bytes)",
          bytesRead);
        return BCMRET_INTERNAL_ERROR;
    }

    /* Convert from network byte order to host byte order. */
    headerP->magic = ntohl(headerP->magic);
    headerP->version = ntohl(headerP->version);
    headerP->crc32 = ntohl(headerP->crc32);
    /* mibDataSync is now UINT8, no byte order conversion needed. */
    headerP->numEntries = ntohl(headerP->numEntries);
    headerP->reserved[0] = ntohl(headerP->reserved[0]);
    headerP->reserved[1] = ntohl(headerP->reserved[1]);
    headerP->reserved[2] = ntohl(headerP->reserved[2]);

    omciLog_debug("Read header (magic=0x%08X, version=%u, "
      "entries=%u, mibDataSync=%u)",
      headerP->magic, headerP->version, headerP->numEntries,
      headerP->mibDataSync);

    return BCMRET_SUCCESS;
}

/*****************************************************************************
*  FUNCTION:  readPersistEntry
*  PURPOSE:   Read and parse a single ME entry from persist file.
*  PARAMETERS:
*      fpP - File pointer (opened for reading).
*      entryP - Output: Parsed entry header.
*      serializedDataPP - Output: Allocated buffer with serialized data
*                         (caller must free with omciMem_free()).
*  RETURNS:
*      BCMRET_SUCCESS on success, error code otherwise.
*  NOTES:
*      Reads entry header and serialized attribute data from current file
*      position. Converts all header fields from network byte order to host
*      byte order. Allocates memory for serialized data - caller must free.
*
*      IMPORTANT: Table attributes are NOT read here. The file pointer is
*      left positioned at the start of table attribute data (if any).
*      Table attributes are read and restored by restoreMeInstance() AFTER
*      the ME is committed to the MIB.
*****************************************************************************/
static BcmRet readPersistEntry(FILE *fpP, OmciMePersistEntry_t *entryP,
  UINT8 **serializedDataPP)
{
    size_t bytesRead;
    UINT8 *dataP = NULL;
    UINT16 dataLen;

    if ((fpP == NULL) || (entryP == NULL) || (serializedDataPP == NULL))
    {
        omciLog_error("NULL parameter");
        return BCMRET_INVALID_ARGUMENTS;
    }

    /* Read entry header. */
    bytesRead = fread(entryP, 1, sizeof(OmciMePersistEntry_t), fpP);
    if (bytesRead != sizeof(OmciMePersistEntry_t))
    {
        omciLog_error("Failed to read entry header "
          "(read %zu bytes)", bytesRead);
        return BCMRET_INTERNAL_ERROR;
    }

    /* Convert from network byte order to host byte order. */
    entryP->oid = ntohs(entryP->oid);
    entryP->meId = ntohs(entryP->meId);
    /* creator is UINT8, no conversion needed. */
    entryP->createAttrMask = ntohs(entryP->createAttrMask);
    entryP->setAttrMask = ntohs(entryP->setAttrMask);
    dataLen = ntohs(entryP->dataLen);
    entryP->dataLen = dataLen;
    entryP->numTableAttrs = ntohs(entryP->numTableAttrs);
    entryP->reserved = ntohs(entryP->reserved);

    omciLog_debug("Read entry oidMeId(%u,%u), creator=%u, "
      "createMask=0x%04X, setMask=0x%04X, dataLen=%u, numTableAttrs=%u",
      entryP->oid, entryP->meId, entryP->creator, entryP->createAttrMask,
      entryP->setAttrMask, entryP->dataLen, entryP->numTableAttrs);

    /* Allocate buffer for serialized data. */
    if (dataLen > 0)
    {
        dataP = (UINT8*)omciMem_alloc(dataLen);
        if (dataP == NULL)
        {
            omciLog_error("Failed to allocate %u bytes", dataLen);
            return BCMRET_RESOURCE_EXCEEDED;
        }

        /* Read serialized data. */
        bytesRead = fread(dataP, 1, dataLen, fpP);
        if (bytesRead != dataLen)
        {
            omciLog_error("Failed to read data (expected %u, read %zu)",
              dataLen, bytesRead);
            omciMem_free(dataP);
            return BCMRET_INTERNAL_ERROR;
        }
    }

    /*
     * NOTE: Table attributes are NOT read here. The file pointer is left
     * positioned at the start of table attribute data (if any). The table
     * attributes will be read and restored by restoreMeInstance() AFTER
     * the ME is committed to the MIB.
     */

    *serializedDataPP = dataP;
    return BCMRET_SUCCESS;
}

/*****************************************************************************
*  FUNCTION:  restoreMeInstance
*  PURPOSE:   Restore a single ME instance from persist file entry.
*  PARAMETERS:
*      fpP - File pointer (for reading table attributes).
*      entryP - ME entry header from persist file.
*      serializedDataP - Serialized attribute data.
*      callbackFn - Callback to invoke after ME is fully restored (optional).
*  RETURNS:
*      BCMRET_SUCCESS on success, error code otherwise.
*  NOTES:
*      This function handles both OLT-created and ONU-modified MEs:
*
*      For CREATOR_OLT:
*        1. Create ME using omciObj_initObj().
*        2. Deserialize and apply attributes.
*        3. Commit to MIB using mibWrapper_addObjCb().
*        4. Restore table attributes (if any) AFTER ME is committed.
*
*      For CREATOR_ONU_MODIFIED:
*        1. Get existing ME using mibWrapper_getObjByOidMeId().
*        2. Skip if ME doesn't exist (ONU may have changed).
*        3. Deserialize and apply only OLT-modified attributes.
*        4. Commit changes.
*        5. Restore table attributes (if any) AFTER ME is committed.
*
*      Failures or schema mask mismatches log an error and abort restoration.
*****************************************************************************/
static BcmRet restoreMeInstance(FILE *fpP, const OmciMePersistEntry_t *entryP,
  const UINT8 *serializedDataP, MeRestoredCallback_t callbackFn)
{
    InstanceInfo iiMe;
    void *objP = NULL;
    BcmRet ret = BCMRET_SUCCESS;
    UINT16 *tableAttrOids = NULL;
    UINT16 numTableAttrsRestored = 0;
    UINT16 combinedMask = 0, storedMask = 0;
    OmciMdmOidClassId_t info = {0};
    omciMeInfo_t *meInfoP = NULL;

    if (entryP == NULL)
    {
        omciLog_error("NULL entry");
        return BCMRET_INVALID_ARGUMENTS;
    }

    /*
     * Validate OID against current schema. The persist file may contain
     * OIDs from a previous schema version where the OID to ME Class mapping
     * was different. Abort restore rather than crashing.
     */
    if (omciUtl_getObjSize(entryP->oid) == 0)
    {
        omciLog_error("Unknown OID %u meId %u (not in schema) "
          "- aborting restore", entryP->oid, entryP->meId);
        return BCMRET_INVALID_ARGUMENTS;
    }

    /* Calculate combined mask for logging and restoration. */
    storedMask = entryP->createAttrMask | entryP->setAttrMask;

    /* Re-derive combinedMask and validate against storedMask. */
    info.mdmOid = entryP->oid;
    omciUtl_oidToClassId(&info);
    meInfoP = omciUtl_getOmciMeInfo(info.classId);
    if (meInfoP == NULL)
    {
        omciLog_error("Failed to get ME info for oid=%u, class=%u, meId=%u "
          "- aborting restore", entryP->oid, info.classId, entryP->meId);
        return BCMRET_INVALID_ARGUMENTS;
    }

    combinedMask =
      (UINT16)((entryP->createAttrMask & meInfoP->setByCreateMask) |
      (entryP->setAttrMask & ~meInfoP->roAttrMask));

    if (combinedMask != storedMask)
    {
        omciLog_error("Unexpected attr mask for ME oidMeId(%u,%u), "
          "creator=%u, createMask=0x%04X, setMask=0x%04X, "
          "storedMask=0x%04X, combinedMask=0x%04X - aborting restore",
          entryP->oid, entryP->meId, entryP->creator, entryP->createAttrMask,
          entryP->setAttrMask, storedMask, combinedMask);
        return BCMRET_INVALID_ARGUMENTS;
    }

    omciLog_debug("Restoring ME oidMeId(%u,%u), "
      "creator=%u, createMask=0x%04X, setMask=0x%04X, "
      "combinedMask=0x%04X, dataLen=%u",
      entryP->oid, entryP->meId, entryP->creator, entryP->createAttrMask,
      entryP->setAttrMask, combinedMask, entryP->dataLen);

    if (entryP->creator == CREATOR_OLT)
    {
        ret = omciObj_initObj(entryP->oid, (void**)&objP);
        if ((ret != BCMRET_SUCCESS) || (objP == NULL))
        {
            omciLog_error("Failed to create ME oidMeId(%u,%u), ret=%d",
              entryP->oid, entryP->meId, ret);
            return ret;
        }

        /* Set MEID and attribute values. */
        setObjMeId(objP, entryP->meId);

        omciLog_debug("Created OLT ME oidMeId(%u,%u)",
          entryP->oid, entryP->meId);
    }
    else if (entryP->creator == CREATOR_ONU_MODIFIED)
    {
        /* ONU-created ME with OLT modifications: Get existing ME. */
        UBOOL8 found = FALSE;

        found = mibWrapper_getObjByOidMeId(entryP->oid, entryP->meId,
          (void**)&objP, &iiMe);
        if ((!found) || (objP == NULL))
        {
            omciLog_debug("ONU ME not found oidMeId(%u,%u), skipping",
              entryP->oid, entryP->meId);
            return BCMRET_SUCCESS;  /* Not an error, ONU may have changed. */
        }

        omciLog_debug("Found ONU ME oidMeId(%u,%u)",
          entryP->oid, entryP->meId);
    }
    else
    {
        omciLog_error("Invalid creator type: %u", entryP->creator);
        return BCMRET_INVALID_ARGUMENTS;
    }

    /* Deserialize and apply attributes. */
    if ((entryP->dataLen > 0) && (serializedDataP != NULL))
    {
        ret = deserializeAndApplyAttributes(objP, entryP->oid, entryP->meId,
          combinedMask, serializedDataP, entryP->dataLen);
        if (ret != BCMRET_SUCCESS)
        {
            omciLog_error("Failed to apply attributes oidMeId(%u,%u), "
              "ret=%d - aborting restore", entryP->oid, entryP->meId, ret);
            if (objP != NULL)
            {
                mibWrapper_checkAndFreeObj(objP);
            }
            return ret;
        }
    }

    /* Commit changes (for OLT-created MEs). */
    if (entryP->creator == CREATOR_OLT)
    {
        /* Add object to the OMCI MIB. */
        ret = (BcmRet)mibWrapper_addObjCb(entryP->oid, (void*)objP);
        if (ret != BCMRET_SUCCESS)
        {
            omciLog_error("Failed to add ME oidMeId(%u,%u), ret=%d "
              "- aborting restore", entryP->oid, entryP->meId, ret);
            mibWrapper_checkAndFreeObj(objP);
            return ret;
        }
        else
        {
            omciLog_debug("Added OLT ME oidMeId(%u,%u)",
              entryP->oid, entryP->meId);
        }

        mibWrapper_checkAndFreeObj(objP);
    }
    else if (entryP->creator == CREATOR_ONU_MODIFIED)
    {
        ret = (BcmRet)mibWrapper_setObj(&iiMe, objP);
        if (ret != BCMRET_SUCCESS)
        {
            omciLog_error("Failed to set ME oidMeId(%u,%u), ret=%d "
              "- aborting restore", entryP->oid, entryP->meId, ret);
            mibWrapper_checkAndFreeObj(objP);
            return ret;
        }
        mibWrapper_checkAndFreeObj(objP);
    }

    /*
     * Restore table attributes AFTER ME is committed to MIB, because
     * table restoration requires the ME to exist in the MIB so that
     * osapi_setMeTableAttrLocked() can find it.
     *
     * The function also collects table attribute OIDs for the callback.
     */
    if ((entryP->numTableAttrs > 0) && (fpP != NULL))
    {
        ret = restoreTableAttributesFromFile(fpP, entryP, &tableAttrOids,
          &numTableAttrsRestored);
        if (ret != BCMRET_SUCCESS)
        {
            omciLog_error("Failed to restore table attributes "
              "for ME oidMeId(%u,%u), ret=%d - aborting restore",
              entryP->oid, entryP->meId, ret);
            if (tableAttrOids != NULL)
            {
                omciMem_free(tableAttrOids);
            }
            return ret;
        }
    }

    omciLog_debug("Successfully restored ME oidMeId(%u,%u)",
      entryP->oid, entryP->meId);

    /*
     * Invoke callback after ME and all table attributes are restored.
     * This allows track tree repopulation with complete information.
     */
    if (callbackFn != NULL)
    {
        callbackFn(entryP, tableAttrOids, numTableAttrsRestored);
    }

    /* Free table attribute OID array. */
    if (tableAttrOids != NULL)
    {
        omciMem_free(tableAttrOids);
    }

    return BCMRET_SUCCESS;
}

