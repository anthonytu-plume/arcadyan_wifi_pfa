/***********************************************************************
 *
 *  Copyright (c) 2026 Broadcom
 *  All Rights Reserved
 *
<:label-BRCM:2026:proprietary:omcid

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
*      OMCI MIB Wrapper for the Data-Tree (DT) backend implementation.
*
*      This file implements the unified mibWrapper_* API (declared in
*      omcimib_wrap.h) on top of the DT-based mibLL_* lower layer.
*      It is compiled in place of omci_mib_wrap.c when CONFIG_OMCI_MIB_DT
*      is set.
*
*      Portions of this code may have been modified by generative ai.
*
* ---------------------------------------------------------------------------
* Memory-Copy Cost Reference (DT backend only)
* ---------------------------------------------------------------------------
*
* Ranked by heap allocations (omciObj_dupObj / omciObj_initObj) per call.
* See each function's NOTES block for the exact allocation sequence.
*
*  API                                    Allocs   Notes
*  -------------------------------------  -------- --------------------------
*  traverseObjEx / traverseObj            0        actFunc must not free objP
*  traverseTableAttrEntryByOidMeId        0        entry ptr aliases live tree
*  deleteInstancesByOid                   0        callback ptr is live node
*  traverseOids                           0
*  getObjByOidMeId                        1        caller-owned copy
*  getObjByOidMeIdFlags                   1        caller-owned copy
*    (NOCALLBACK)
*  getNextObjByOidMeId                    1        caller-owned copy
*    (NOCALLBACK)
*  getObjByTravComp                       1        caller-owned copy
*  addObjEx                               1        tree copy; caller keeps original
*  setObjNoRclCb /                        1        tree copy; no callback
*    setObjNoRclCbByOidMeId
*  deleteObjByOidMeId                     1 (temp) freed after delete callback
*  getTableAttrEntryByOidMeIdTravComp     2 raw    struct + strdup; caller-owned
*  getObjByOidMeIdFlags                   2        both survive: tree + caller
*    (GET handler present)
*  getNextObjByOidMeId                    2        both survive: tree + caller
*    (GET handler present)
*  setObj                                 2        1 survives (new tree node)
*  addObjByOidMeId                        2        both survive  NOTE: legacy API
*  addObjDataByOidMeId                    0 or 1   0 on ALREADY_EXISTS; 1 on insert
*  setObjDataByOidMeId (single instance)  2-3      see NOTES
*  setObjDataByOidMeId (OMCI_MEID_ALL)    2-4      avoidable GET writeback; see NOTES
*
* ---------------------------------------------------------------------------
* Key invariants of setObjInternalDt (private; used by all set paths)
* ---------------------------------------------------------------------------
*
*   Every write to the MIB always dups the caller's object into a fresh
*   tree node. This guarantees:
*     - The caller can modify or free their object after any set call.
*     - The tree is never aliased to a caller-supplied pointer.
*   The cost is one malloc+memcpy per write, unavoidable without changing
*   the ownership model (e.g., adding a transfer-ownership "consume" variant
*   that accepts the caller's pointer directly and NULLs the caller's handle).
*
*****************************************************************************/

/* ---- Include Files ----------------------------------------------------- */

#include <pthread.h>
#include "owsvc_api.h"
#include "omcimib_wrap.h"
#include "omciobj_defs.h"
#include "omciobj_ops.h"
#include "omcicmn_defs.h"
#include "omcimib_dt.h"
#include "omciutl_cmn.h"
#include "omci_cbk_util.h"


/* ---- Private Constants and Types --------------------------------------- */

typedef struct
{
    UBOOL8 initialized;
    pthread_t self;
    int count;
    pthread_mutex_t m;
} omciMibMutexDt_t;

/*
 * Private InstanceInfo layout for the DT backend.
 * The public InstanceInfo is an opaque block whose size is fixed by the
 * header. The DT backend encodes (meOid, meId) into it.
 */
typedef union
{
    struct
    {
        UINT16 meOid;
        UINT32 meId;
    } dt;
    InstanceInfo opaqueData;
} InstanceInfoPrivDt;

/* Context passed to deleteCbAction for mibWrapper_deleteInstancesByOid. */
typedef struct
{
    UINT16 oid;
} DeleteCbCtx;

/*
 * Context used to adapt mibLL_traverseTaEntries (passes OmciTaEntryRef *)
 * to the mibWrapper_* callbacks that expect a CommonTableObject *.
 */
typedef struct
{
    UINT16 taOid;
    UINT32 meId;
    TravCmpFunc userCmpFunc;
    TravActFunc userActFunc;
    void *userCtxP;
} TaAdapterCtx;

/*
 * Context for mibWrapper_traverseOids bridging mibLL_traverseUniqueOids
 * (MeOidActFunc) to TravOidActFunc.
 */
typedef struct
{
    TravOidActFunc actFunc;
    void *ctxP;
} TravOidsCtx;

/* Module-level context for the taFindActFn helper. */
typedef struct
{
    UINT16 taOid;
    UINT32 meId;
    TravCmpFunc userCmpFunc;
    void *userCtxP;
    char *matchHexStr;    /* Set to entry pointer when match found. */
    UINT32 matchEntryId;  /* entryId of the matched node. */
} TaFindState;

/*
 * Traversal Live-Node Guard wrapper.
 * guardedActFunc sets OmciDtOwnedObjP to the live DT pointer before calling
 * usrActFunc and clears it afterwards so that mibWrapper_checkAndFreeObj can
 * detect an illegal free of the live DT node.
 * guardedCmpFunc unpacks usrCmpFunc so that cmpFunc always receives usrCtxP
 * (the original caller context), not &gCtx, even when both cmpFunc and
 * actFunc are non-NULL.
 */
typedef struct
{
    TravCmpFunc usrCmpFunc;
    TravActFunc usrActFunc;
    void *usrCtxP;
} GuardedTravCtx;


/* ---- Macro API definitions --------------------------------------------- */

/*
 * DT_LCKCHECK(): assert that the MIB lock is held at the outermost public
 * entry point. Uses OmciDtApiDepth to suppress duplicate log messages when one
 * public mibWrapper_* function calls another internally (e.g.
 * addObjDataByOidMeId -> getObjByOidMeId -> addObjEx). The check fires only
 * at depth 0; nested calls increment depth but do not re-log.
 *
 * The __attribute__((cleanup(dtApiDepthLeave))) local variable ensures the
 * depth is decremented when the enclosing function returns, regardless of
 * which return path is taken.
 */
#define DT_LCKCHECK() \
    const int _dt_depth_guard \
      __attribute__((cleanup(dtApiDepthLeave))) = 0; \
    if (OmciDtApiDepth++ == 0) { dtLckCheck(__func__); }

/*
 * Apply the Traversal Live-Node Guard around a single call whose callback
 * accepts only one argument (e.g. OmciCrudDeleteFunc).
 *
 * Saves OmciDtOwnedObjP, sets it to _ptr, runs _call, then restores it.
 * The save/restore (rather than a hard NULL-clear on exit) keeps the guard
 * correct across nested traversals: if _call itself triggers a nested
 * mibWrapper_traverseObjEx, the inner guardedActFunc saves and restores
 * OmciDtOwnedObjP around its own node, leaving the outer node protected for
 * the full duration of _call.
 */
#define GUARDED_CALL1(_sentinel, _ptr, _call) \
    do { \
        const void *_prev = (_sentinel); \
        (_sentinel) = (_ptr); \
        (_call); \
        (_sentinel) = _prev; \
    } while (0)

/*
 * Compile-time invariant: the mibLL TA entry size limit must equal the
 * schema-level maximum entry size so that no valid entry is rejected.
 */
_Static_assert(MIBLL_MAX_ENTRY_HEXSTR_LEN == OMCI_ENTRY_SIZE_64,
  "MIBLL_MAX_ENTRY_HEXSTR_LEN out of sync with OMCI_ENTRY_SIZE_64");

/*
 * Compile-time invariant: the DT backend's private InstanceInfo encoding
 * must fit inside the opaque InstanceInfo block declared in omcimib_wrap.h.
 */
_Static_assert(sizeof(InstanceInfoPrivDt) <= sizeof(InstanceInfo),
  "InstanceInfoPrivDt does not fit inside InstanceInfo");


/* ---- Private Function Prototypes --------------------------------------- */

extern void omciSchemaInitFromGeneratedData(void);
static CmsRet bcmRetToCmsRet(BcmRet bret);
static void encodeInstanceInfo(InstanceInfo *iiP, UINT16 meOid, UINT32 meId);
static void decodeInstanceInfo(const InstanceInfo *iiP, UINT16 *meOidP,
  UINT32 *meIdP);
static CmsRet setObjInternalDt(UINT16 meOid, UINT32 meId, void *objP,
  UBOOL8 fireCallback);
static CmsRet deleteObjInternalDt(UINT16 meOid, UINT16 meId,
  UBOOL8 fireCallback);
static UBOOL8 deleteCbAction(void *objP, void *ctxP);
static UBOOL8 taCmpAdapter(void *refP, void *ctxP);
static UBOOL8 taActAdapter(void *refP, void *ctxP);
static UBOOL8 oidActAdapter(UINT16 oid, void *ctxP);
static UBOOL8 dumpObjAct(void *objP, void *ctxP);
static UBOOL8 guardedActFunc(void *objP, void *ctxP);
static UBOOL8 guardedCmpFunc(void *objP, void *ctxP);
static void dtApiDepthLeave(const int *unused);


/* ---- Private Variables ------------------------------------------------- */

static omciMibMutexDt_t OmciMibMutex;

/*
 * Traversal Live-Node Guard sentinel: pointer to the live DT node currently
 * in flight to an actFunc callback. Set immediately before calling actFunc;
 * cleared immediately after. mibWrapper_checkAndFreeObj() catches callbacks
 * that illegally free objP. NULL when no traversal is active.
 */
static const void *OmciDtOwnedObjP = NULL;

/*
 * Public-API call-chain depth counter for DT_LCKCHECK().
 * Incremented on entry to each public mibWrapper_* function, decremented on
 * exit via __attribute__((cleanup)). The lock check fires only at depth 0
 * (the outermost public entry point), suppressing redundant re-logs when one
 * public function calls another internally.
 */
static int OmciDtApiDepth = 0;


/* ---- Functions --------------------------------------------------------- */

/*****************************************************************************
*  FUNCTION:  dtLckCheck
*  PURPOSE:   Assert that the caller holds the MIB lock.
*  PARAMETERS:
*      funcName - name of the calling function, used in the error message.
*  RETURNS:
*      None.
*  NOTES:
*      Why log-only, not abort():
*      All mibWrapper_* callers acquire the MIB lock via OMCIMIB_LOCK()
*      before entering, so a missing lock is a programming error that will
*      be caught during development when this log fires. A hard abort()
*      would crash a production daemon over a recoverable protocol violation.
*****************************************************************************/
static void dtLckCheck(const char *funcName)
{
    if (OmciMibMutex.count == 0)
    {
        omciLog_error("DT MIB lock required for %s", funcName);
    }
}

/*****************************************************************************
*  FUNCTION:  dtApiDepthLeave
*  PURPOSE:   __attribute__((cleanup)) handler for DT_LCKCHECK().
*             Decrements OmciDtApiDepth when the enclosing function returns.
*  PARAMETERS:
*      unused - pointer to the DT_LCKCHECK local guard variable (not used).
*  RETURNS:
*      None.
*  NOTES:
*      Never call directly. Invoked automatically by the compiler on every
*      return path of a function that expanded DT_LCKCHECK().
*****************************************************************************/
static void dtApiDepthLeave(const int *unused __attribute__((unused)))
{
    if (OmciDtApiDepth > 0)
    {
        OmciDtApiDepth--;
    }
}

/*****************************************************************************
*  FUNCTION:  omcimib_dt_initLock
*  PURPOSE:   Initialize the recursive mutex for MIB access serialization.
*  PARAMETERS:
*      None.
*  RETURNS:
*      None.
*  NOTES:
*      None.
*****************************************************************************/
static void omcimib_dt_initLock(void)
{
    pthread_mutexattr_t attr;

    OmciMibMutex.count = 0;
    (void)pthread_mutexattr_init(&attr);
    (void)pthread_mutexattr_settype(&attr, PTHREAD_MUTEX_RECURSIVE);
    (void)pthread_mutex_init(&OmciMibMutex.m, &attr);
    (void)pthread_mutexattr_destroy(&attr);
    OmciMibMutex.initialized = 1;
}

/*****************************************************************************
*  FUNCTION:  omcimib_dt_deleteLock
*  PURPOSE:   Destroy the MIB access mutex.
*  PARAMETERS:
*      None.
*  RETURNS:
*      None.
*  NOTES:
*      None.
*****************************************************************************/
static void omcimib_dt_deleteLock(void)
{
    if (OmciMibMutex.initialized)
    {
        pthread_mutex_destroy(&OmciMibMutex.m);
        OmciMibMutex.initialized = 0;
    }
}

/*****************************************************************************
*  FUNCTION:  bcmRetToCmsRet
*  PURPOSE:   Map a BcmRet (lower-layer) return code to the corresponding
*             CmsRet.
*  PARAMETERS:
*      bret - BcmRet code from the mibLL layer.
*  RETURNS:
*      Equivalent CmsRet; CMSRET_INTERNAL_ERROR for unrecognized codes.
*  NOTES:
*      None.
*****************************************************************************/
static CmsRet bcmRetToCmsRet(BcmRet bret)
{
    switch (bret)
    {
        case BCMRET_SUCCESS:
            return CMSRET_SUCCESS;
        case BCMRET_OBJECT_NOT_FOUND:
            return CMSRET_OBJECT_NOT_FOUND;
        case BCMRET_OBJECT_ALREADY_EXISTS:
            return CMSRET_OBJECT_ALREADY_EXISTS;
        case BCMRET_INVALID_ARGUMENTS:
            return CMSRET_INVALID_ARGUMENTS;
        case BCMRET_RESOURCE_EXCEEDED:
            return CMSRET_RESOURCE_EXCEEDED;
        default:
            return CMSRET_INTERNAL_ERROR;
    }
}

/*****************************************************************************
*  FUNCTION:  encodeInstanceInfo
*  PURPOSE:   Encode (meOid, meId) into an opaque InstanceInfo for the DT
*             backend.
*  PARAMETERS:
*      iiP - pointer to the InstanceInfo to encode into.
*      meOid - ME object id.
*      meId - ME instance id.
*  RETURNS:
*      None.
*  NOTES:
*      None.
*****************************************************************************/
static void encodeInstanceInfo(InstanceInfo *iiP, UINT16 meOid, UINT32 meId)
{
    InstanceInfoPrivDt *privP = (InstanceInfoPrivDt*)iiP;

    memset(privP, 0, sizeof(InstanceInfo));
    privP->dt.meOid = meOid;
    privP->dt.meId = meId;
}

/*****************************************************************************
*  FUNCTION:  decodeInstanceInfo
*  PURPOSE:   Decode a DT backend InstanceInfo back into (meOid, meId).
*  PARAMETERS:
*      iiP - pointer to the InstanceInfo to decode.
*      meOidP - pointer to the returned ME object id; may be NULL.
*      meIdP - pointer to the returned ME instance id; may be NULL.
*  RETURNS:
*      None.
*  NOTES:
*      None.
*****************************************************************************/
static void decodeInstanceInfo(const InstanceInfo *iiP,
  UINT16 *meOidP, UINT32 *meIdP)
{
    const InstanceInfoPrivDt *privP = (const InstanceInfoPrivDt*)iiP;

    if (meOidP != NULL)
    {
        *meOidP = privP->dt.meOid;
    }
    if (meIdP != NULL)
    {
        *meIdP = privP->dt.meId;
    }
}

/*****************************************************************************
*  FUNCTION:  setObjInternalDt
*  PURPOSE:   Duplicate objP into the DT. If fireCallback is TRUE,
*             retrieve the previously stored object, replace it, then invoke
*             the registered CRUD update handler (newObj, oldObj).
*  PARAMETERS:
*      meOid - ME object id.
*      meId - ME instance id.
*      objP - pointer to the new ME object.
*      fireCallback - if TRUE, invoke the CRUD update handler after replacing.
*  RETURNS:
*      CmsRet.
*  NOTES:
*      None.
*****************************************************************************/
static CmsRet setObjInternalDt(UINT16 meOid, UINT32 meId,
  void *objP, UBOOL8 fireCallback)
{
    void *storedOld = NULL;
    void *oldCopyP = NULL;
    void *treeCopyP = NULL;
    OmciCrudUpdateFunc fn = NULL;
    BcmRet bret = BCMRET_SUCCESS;

    if (fireCallback)
    {
        if (mibLL_getMeObj(meOid, (UINT16)meId, &storedOld) == BCMRET_SUCCESS
            && storedOld != NULL)
        {
            oldCopyP = omciObj_dupObj(storedOld);
            if (oldCopyP == NULL)
            {
                omciLog_error("omciObj_dupObj(old) failed, oidMeId(%u,%u)",
                  meOid, meId);
                return CMSRET_INTERNAL_ERROR;
            }
        }
    }

    treeCopyP = omciObj_dupObj(objP);
    if (treeCopyP == NULL)
    {
        omciLog_error("omciObj_dupObj() failed, oidMeId(%u,%u)", meOid, meId);
        if (oldCopyP != NULL)
        {
            omciObj_freeObj(&oldCopyP);
        }
        return CMSRET_INTERNAL_ERROR;
    }

    bret = mibLL_setMeObj(meOid, (UINT16)meId, treeCopyP);
    if (bret != BCMRET_SUCCESS)
    {
        omciLog_error("mibLL_setMeObj() failed, oidMeId(%u,%u), bret=%d",
          meOid, meId, bret);
        omciObj_freeObj(&treeCopyP);
        if (oldCopyP != NULL)
        {
            omciObj_freeObj(&oldCopyP);
        }
        return bcmRetToCmsRet(bret);
    }

    if (fireCallback && oldCopyP != NULL)
    {
        fn = (OmciCrudUpdateFunc)omciUtl_getCrudHandler(
          meOid, OMCI_ACTION_EDIT);
        if (fn != NULL)
        {
            (void)fn(objP, oldCopyP);
        }
        omciObj_freeObj(&oldCopyP);
    }

    return CMSRET_SUCCESS;
}

/*****************************************************************************
*  FUNCTION:  deleteObjInternalDt
*  PURPOSE:   Remove instance (meOid, meId) from the DT. If fireCallback
*             is TRUE, duplicate the stored object and invoke the registered
*             CRUD delete handler before freeing.
*  PARAMETERS:
*      meOid - ME object id.
*      meId - ME instance id.
*      fireCallback - if TRUE, invoke the CRUD delete handler before removal.
*  RETURNS:
*      CmsRet.
*  NOTES:
*      None.
*****************************************************************************/
static CmsRet deleteObjInternalDt(UINT16 meOid, UINT16 meId,
  UBOOL8 fireCallback)
{
    void *storedObjP = NULL;
    void *objCopy = NULL;
    OmciCrudDeleteFunc fn = NULL;
    BcmRet bret = BCMRET_SUCCESS;

    if (fireCallback)
    {
        if ((mibLL_getMeObj(meOid, meId, &storedObjP) == BCMRET_SUCCESS)
          && (storedObjP != NULL))
        {
            objCopy = omciObj_dupObj(storedObjP);
        }
    }

    bret = mibLL_deleteMeObj(meOid, meId);

    if (objCopy != NULL)
    {
        if (fireCallback && (bret == BCMRET_SUCCESS))
        {
            fn = (OmciCrudDeleteFunc)omciUtl_getCrudHandler(
              meOid, OMCI_ACTION_DELETE);
            if (fn != NULL)
            {
                (void)fn(objCopy);
            }
        }
        omciObj_freeObj(&objCopy);
    }

    return bcmRetToCmsRet(bret);
}

/*****************************************************************************
*  FUNCTION:  deleteCbAction
*  PURPOSE:   usrAction callback for mibWrapper_deleteInstancesByOid. Called
*             by mibLL_deleteMeObjsByOid for each instance before it is
*             deleted.
*  PARAMETERS:
*      objP - pointer to the ME object (read-only; do not modify or free).
*      ctxP - pointer to the DeleteCbCtx holding the ME oid.
*  RETURNS:
*      TRUE to continue deletion.
*  NOTES:
*      objP is the live tree-owned pointer; it remains valid for the duration
*      of this callback because mibLL_deleteMeObjsByOid fires the action
*      before calling mibLL_deleteMeObj. GUARDED_CALL1 applies the Traversal
*      Live-Node Guard around fn (see GUARDED_CALL1 macro comment for the
*      save/restore rationale).
*****************************************************************************/
static UBOOL8 deleteCbAction(void *objP, void *ctxP)
{
    const DeleteCbCtx *dcP = (const DeleteCbCtx*)ctxP;
    OmciCrudDeleteFunc fn = (OmciCrudDeleteFunc)
      omciUtl_getCrudHandler(dcP->oid, OMCI_ACTION_DELETE);

    if (fn != NULL)
    {
        GUARDED_CALL1(OmciDtOwnedObjP, objP, (void)fn(objP));
    }
    return TRUE;
}

/*****************************************************************************
*  FUNCTION:  taCmpAdapter
*  PURPOSE:   MeCmpFunc adapter: unpack OmciTaEntryRef and present a
*             CommonTableObject to the caller's TravCmpFunc.
*  PARAMETERS:
*      refP - pointer to OmciTaEntryRef from mibLL_traverseTaEntries.
*      ctxP - pointer to TaAdapterCtx.
*  RETURNS:
*      Return value of the caller's TravCmpFunc, or TRUE if cmpFunc is NULL.
*  NOTES:
*      entryId in CommonTableObject is the insertion-order counter from
*      OmciTaNode.
*****************************************************************************/
static UBOOL8 taCmpAdapter(void *refP, void *ctxP)
{
    TaAdapterCtx *bxP = (TaAdapterCtx*)ctxP;
    OmciTaEntryRef *entryRefP = (OmciTaEntryRef*)refP;
    CommonTableObject obj = {0};

    if (bxP->userCmpFunc == NULL)
    {
        return TRUE;
    }

    obj._oid = bxP->taOid;
    obj.managedEntityId = bxP->meId;
    obj.entry = entryRefP->entry;
    obj.entryId = entryRefP->entryId;

    return bxP->userCmpFunc(&obj, bxP->userCtxP);
}

/*****************************************************************************
*  FUNCTION:  taActAdapter
*  PURPOSE:   MeActFunc adapter: unpack OmciTaEntryRef and present a
*             CommonTableObject to the caller's TravActFunc.
*  PARAMETERS:
*      refP - pointer to OmciTaEntryRef from mibLL_traverseTaEntries.
*      ctxP - pointer to TaAdapterCtx.
*  RETURNS:
*      Return value of the caller's TravActFunc, or TRUE if actFunc is NULL.
*  NOTES:
*      None.
*****************************************************************************/
static UBOOL8 taActAdapter(void *refP, void *ctxP)
{
    TaAdapterCtx *bxP = (TaAdapterCtx*)ctxP;
    OmciTaEntryRef *entryRefP = (OmciTaEntryRef*)refP;
    CommonTableObject obj = {0};

    if (bxP->userActFunc == NULL)
    {
        return TRUE;
    }

    obj._oid = bxP->taOid;
    obj.managedEntityId = bxP->meId;
    obj.entry = entryRefP->entry;
    obj.entryId = entryRefP->entryId;

    return bxP->userActFunc(&obj, bxP->userCtxP);
}

/*****************************************************************************
*  FUNCTION:  oidActAdapter
*  PURPOSE:   MeOidActFunc adapter: forward unique OID traversal to the
*             caller's TravOidActFunc.
*  PARAMETERS:
*      oid - unique OID from mibLL_traverseUniqueOids.
*      ctxP - pointer to TravOidsCtx.
*  RETURNS:
*      Return value of the caller's TravOidActFunc, or TRUE if actFunc is NULL.
*  NOTES:
*      None.
*****************************************************************************/
static UBOOL8 oidActAdapter(UINT16 oid, void *ctxP)
{
    TravOidsCtx *x = (TravOidsCtx*)ctxP;

    if (x->actFunc == NULL)
    {
        return TRUE;
    }
    return x->actFunc(oid, x->ctxP);
}

/*****************************************************************************
*  FUNCTION:  mibWrapper_lockMib
*  PURPOSE:   Acquire the recursive MIB lock.
*  PARAMETERS:
*      None.
*  RETURNS:
*      None.
*  NOTES:
*      None.
*****************************************************************************/
void mibWrapper_lockMib(void)
{
    pthread_mutex_lock(&OmciMibMutex.m);
    OmciMibMutex.self = pthread_self();
    OmciMibMutex.count++;
}

/*****************************************************************************
*  FUNCTION:  mibWrapper_unlockMib
*  PURPOSE:   Release the recursive MIB lock.
*  PARAMETERS:
*      None.
*  RETURNS:
*      None.
*  NOTES:
*      When OMCI_PROFILING_ENABLE is defined the function is renamed
*      mibWrapper_unlockMibTrace and accepts a funcName argument for
*      profiling purposes.
*****************************************************************************/
#ifdef OMCI_PROFILING_ENABLE
void mibWrapper_unlockMibTrace(const char *funcName __attribute__((unused)))
#else
void mibWrapper_unlockMib(void)
#endif
{
    OmciMibMutex.count--;
    pthread_mutex_unlock(&OmciMibMutex.m);
}

/*****************************************************************************
*  FUNCTION:  mibWrapper_initMib
*  PURPOSE:   Initialize the OMCI MIB: set up the DT backend and register
*             user callbacks.
*  PARAMETERS:
*      None.
*  RETURNS:
*      CmsRet.
*  NOTES:
*      None.
*****************************************************************************/
CmsRet mibWrapper_initMib(void)
{
    MibUsrCtx usrCtx = {0};

    omcimib_dt_initLock();

    /*
     * Populate omciSchemaNodePtrTable[] from the generated
     * omciObjectInfoTable[]. omciUtl_initOmciSchema() (called earlier in
     * omciUtl_initMeInfoArrays) only zeroes the table;
     * omciSchemaInitFromGeneratedData() fills in every entry so that
     * omciUtl_getObjSize() and omciObj_initObj() work correctly.
     */
    omciSchemaInitFromGeneratedData();

    usrCtx.dumpObjFunc = omciObj_dumpObj;
    usrCtx.dumpTaFunc = omciObj_dumpTaBuf;
    usrCtx.freeObjFunc = omciObj_freeObj;
    usrCtx.getTaNameFunc = NULL;

    mibLL_init(&usrCtx);

    omciLog_notice("DT backend: mibWrapper_initMib done");
    return CMSRET_SUCCESS;
}

/*****************************************************************************
*  FUNCTION:  mibWrapper_cleanUpMib
*  PURPOSE:   Clean up the OMCI MIB by removing all stored ME objects and TA
*             entries, then destroy the DT and the MIB mutex.
*  PARAMETERS:
*      None.
*  RETURNS:
*      None.
*  NOTES:
*      None.
*****************************************************************************/
void mibWrapper_cleanUpMib(void)
{
    if (OmciDtApiDepth != 0)
    {
        omciLog_error("cleanUpMib called while API depth=%d; "
          "tree may be in use", OmciDtApiDepth);
    }
    mibLL_clean();
    mibLL_exit();
    omcimib_dt_deleteLock();
}

/*****************************************************************************
*  FUNCTION:  mibWrapper_dumpMib
*  PURPOSE:   Dump the entire OMCI MIB contents to the log. Sensitive
*             attributes are redacted unless OMCI_SECDATA_DEBUG is defined.
*  PARAMETERS:
*      None.
*  RETURNS:
*      None.
*  NOTES:
*      None.
*****************************************************************************/
void mibWrapper_dumpMib(void)
{
    DT_LCKCHECK();

    mibLL_dumpMib();
}

/*****************************************************************************
*  FUNCTION:  mibWrapper_dumpObject
*  PURPOSE:   Dump a single ME object to the log.
*  PARAMETERS:
*      objP - pointer to the ME object to dump.
*  RETURNS:
*      None.
*  NOTES:
*      None.
*****************************************************************************/
void mibWrapper_dumpObject(const void *objP)
{
    DT_LCKCHECK();

    if (objP != NULL)
    {
        omciObj_dumpObj((void*)objP);
    }
}

/*****************************************************************************
*  FUNCTION:  dumpObjAct
*  PURPOSE:   MeActFunc callback: dump a single ME object during OID traversal.
*  PARAMETERS:
*      objP - pointer to the ME object.
*      ctxP - unused context pointer.
*  RETURNS:
*      TRUE to continue traversal.
*  NOTES:
*      None.
*****************************************************************************/
static UBOOL8 dumpObjAct(void *objP, void *ctxP __attribute__((unused)))
{
    omciObj_dumpObj(objP);
    return TRUE;
}

/*****************************************************************************
*  FUNCTION:  mibWrapper_dumpObjectId
*  PURPOSE:   Dump all instances of the given OID to the log.
*  PARAMETERS:
*      oid - ME object id.
*  RETURNS:
*      None.
*  NOTES:
*      None.
*****************************************************************************/
void mibWrapper_dumpObjectId(UINT16 oid)
{
    GuardedTravCtx gCtx = {NULL, dumpObjAct, NULL};
    DT_LCKCHECK();

    /*
     * dumpObjAct is wrapped in guardedActFunc to maintain OmciDtOwnedObjP.
     * See the comment in mibWrapper_traverseObjEx for the contract.
     */
    mibLL_traverseMeObjsByOid((UINT16)oid, NULL, guardedActFunc, &gCtx);
}

/*****************************************************************************
*  FUNCTION:  mibWrapper_checkAndFreeObj
*  PURPOSE:   Free a caller-owned ME object if non-NULL.
*  PARAMETERS:
*      objP - pointer to the object to free.
*  RETURNS:
*      None.
*  NOTES:
*      Traversal Live-Node Guard: error if objP is the live DT pointer
*      currently in flight to an actFunc callback. Callbacks must not
*      free objP.
*****************************************************************************/
void mibWrapper_checkAndFreeObj(void *objP)
{
    DT_LCKCHECK();

    if (objP != NULL)
    {
        if (objP == OmciDtOwnedObjP)
        {
            omciLog_error("BUG: illegal free of live DT traversal object "
              "@%p (oidMeId %u/%u) - actFunc must not free objP",
              objP, OID(objP), MEID(objP));
        }
        else
        {
            omciObj_freeObj(&objP);
        }
    }
}

/*****************************************************************************
*  FUNCTION:  guardedActFunc
*  PURPOSE:   Wraps a user actFunc to set/clear the Traversal Live-Node Guard
*             sentinel (OmciDtOwnedObjP) around each invocation.
*  PARAMETERS:
*      objP - live DT node pointer passed through to the user callback.
*      ctxP - pointer to GuardedTravCtx carrying the real actFunc and ctxP.
*  RETURNS:
*      Return value of the wrapped actFunc.
*  NOTES:
*      Guard applied via GUARDED_CALL1; see that macro's comment for the
*      save/restore rationale.
*****************************************************************************/
static UBOOL8 guardedActFunc(void *objP, void *ctxP)
{
    GuardedTravCtx *gCtxP = (GuardedTravCtx *)ctxP;
    UBOOL8 cont;

    GUARDED_CALL1(OmciDtOwnedObjP, objP,
      (cont = gCtxP->usrActFunc(objP, gCtxP->usrCtxP)));

    return cont;
}

/*****************************************************************************
*  FUNCTION:  guardedCmpFunc
*  PURPOSE:   Wraps a user cmpFunc so it receives usrCtxP (the original caller
*             context) instead of &gCtx, even when both cmpFunc and actFunc
*             are non-NULL.
*  PARAMETERS:
*      objP - live DT node pointer passed through to the user callback.
*      ctxP - pointer to GuardedTravCtx carrying the real cmpFunc and ctxP.
*  RETURNS:
*      TRUE if no cmpFunc is set (match all), otherwise the return value of
*      the wrapped cmpFunc.
*  NOTES:
*      mibLL_traverseMeObjsByOid uses a single ctxP for both cmpFunc and
*      actFunc. When guardedActFunc packs the real ctxP into &gCtx,
*      cmpFunc must also be unwrapped here so it sees usrCtxP, not &gCtx.
*****************************************************************************/
static UBOOL8 guardedCmpFunc(void *objP, void *ctxP)
{
    GuardedTravCtx *gCtxP = (GuardedTravCtx *)ctxP;

    return (gCtxP->usrCmpFunc == NULL) ? TRUE :
      gCtxP->usrCmpFunc(objP, gCtxP->usrCtxP);
}

/*****************************************************************************
*  FUNCTION:  mibWrapper_addObjByOidMeId
*  PURPOSE:   Add a new ME instance with default attributes.
*  PARAMETERS:
*      oid - ME object id.
*      meInst - OMCI ME id.
*      addFlags - reserved; ignored in the DT backend.
*      iiMeP - pointer to the returned ME instance info; may be NULL.
*      objPP - pointer to the returned caller-owned object.
*  RETURNS:
*      CmsRet.
*  NOTES:
*      Legacy "add-then-populate" API. Do not use in new code.
*      Prefer mibWrapper_addObjDataByOidMeId() which builds the final object
*      off-tree and inserts once with the correct CREATE callback.
*      Heap cost: 2 allocations, both survive the call:
*        alloc 1 - omciObj_initObj; inserted directly into the tree
*          (tree owns it).
*        alloc 2 - omciObj_dupObj of the tree node; returned via *objPP
*          (caller owns it).
*      Caller must write the modified copy back with mibWrapper_setObjNoRclCb()
*      and free it with mibWrapper_checkAndFreeObj().
*****************************************************************************/
CmsRet mibWrapper_addObjByOidMeId(UINT16 oid, UINT32 meInst,
  UINT32 addFlags __attribute__((unused)),
  InstanceInfo *iiMeP, void **objPP)
{
    void *meObjP = NULL;
    void *retObjP = NULL;
    BcmRet bret = BCMRET_SUCCESS;
    CmsRet ret = CMSRET_SUCCESS;
    DT_LCKCHECK();

    if (objPP == NULL)
    {
        omciLog_error("objPP is NULL");
        return CMSRET_INVALID_ARGUMENTS;
    }

    /* Allocate a new object with schema-defined defaults. */
    if (omciObj_initObj((UINT16)oid, &meObjP) != BCMRET_SUCCESS)
    {
        omciLog_error("omciObj_initObj() failed, oid=%u", oid);
        return CMSRET_INTERNAL_ERROR;
    }

    /* Stamp OID and ME-ID into the object header. */
    OID(meObjP) = (UINT16)oid;
    MEID(meObjP) = meInst;

    /* Insert into tree (tree now owns meObjP). */
    bret = mibLL_insertMeObj((UINT16)oid, (UINT16)meInst, meObjP);
    if (bret != BCMRET_SUCCESS)
    {
        omciLog_error("mibLL_insertMeObj() failed, oidMeId(%u,%u), bret=%d",
          oid, meInst, bret);
        omciObj_freeObj(&meObjP);
        return bcmRetToCmsRet(bret);
    }

    /* Return a caller-owned copy. */
    retObjP = omciObj_dupObj(meObjP);
    if (retObjP == NULL)
    {
        omciLog_error("omciObj_dupObj() failed, oidMeId(%u,%u)", oid, meInst);
        (void)mibLL_deleteMeObj((UINT16)oid, (UINT16)meInst);
        return CMSRET_INTERNAL_ERROR;
    }

    *objPP = retObjP;
    ret = CMSRET_SUCCESS;

    if (iiMeP != NULL)
    {
        encodeInstanceInfo(iiMeP, (UINT16)oid, meInst);
    }

    return ret;
}

/*****************************************************************************
*  FUNCTION:  mibWrapper_addObjEx
*  PURPOSE:   Insert a fully-initialized ME object into the MIB.
*  PARAMETERS:
*      oid - ME object id.
*      objP - pointer to the object to insert; the MIB stores an internal
*        copy and the caller retains ownership.
*      addFlags - access flags (e.g. MIBACCESS_NOCALLBACK).
*      iiMeP - pointer to the returned ME instance info; may be NULL.
*  RETURNS:
*      CmsRet.
*  NOTES:
*      Heap cost: 1 allocation.
*        alloc 1 - omciObj_dupObj(objP); stored as the new tree node.
*      The caller's objP is not consumed; the caller must free it separately.
*      When addFlags allows callbacks, the CREATE handler is invoked with
*      the caller's original objP (not the tree copy).
*****************************************************************************/
CmsRet mibWrapper_addObjEx(MdmObjectId oid, void *objP, UINT32 addFlags,
  InstanceInfo *iiMeP)
{
    void *treeCopyP = NULL;
    OmciCrudCreateFunc fn = NULL;
    UINT32 meInst;
    BcmRet bret = BCMRET_SUCCESS;
    DT_LCKCHECK();

    if (objP == NULL)
    {
        omciLog_error("objP is NULL");
        return CMSRET_INVALID_ARGUMENTS;
    }

    meInst = MEID(objP);

    /* Duplicate so the tree owns its own copy. */
    treeCopyP = omciObj_dupObj(objP);
    if (treeCopyP == NULL)
    {
        omciLog_error("omciObj_dupObj() failed, oidMeId(%u,%u)", oid, meInst);
        return CMSRET_INTERNAL_ERROR;
    }

    bret = mibLL_insertMeObj((UINT16)oid, (UINT16)meInst, treeCopyP);
    if (bret != BCMRET_SUCCESS)
    {
        omciLog_error("mibLL_insertMeObj() failed, oidMeId(%u,%u), bret=%d",
          oid, meInst, bret);
        omciObj_freeObj(&treeCopyP);
        return bcmRetToCmsRet(bret);
    }

    if (iiMeP != NULL)
    {
        encodeInstanceInfo(iiMeP, (UINT16)oid, meInst);
    }

    if ((addFlags & MIBACCESS_NOCALLBACK) == 0)
    {
        fn = (OmciCrudCreateFunc)omciUtl_getCrudHandler(
          (UINT16)oid, OMCI_ACTION_CREATE);
        if (fn != NULL)
        {
            (void)fn(objP);
        }
    }

    return CMSRET_SUCCESS;
}

/*****************************************************************************
*  FUNCTION:  mibWrapper_addObjDataByOidMeId
*  PURPOSE:   Add a new ME instance, optionally update its fields, and write
*             it back to the MIB in one call.
*  PARAMETERS:
*      oid - ME object id.
*      meInst - OMCI ME id.
*      setFlags - access flags (e.g. MIBACCESS_NOCALLBACK).
*      updateObjFunc - user supplied update function; may be NULL.
*      updateDataP - pointer to the user supplied data for updateObjFunc.
*  RETURNS:
*      CmsRet.
*  NOTES:
*      Heap cost (success path, object did not pre-exist): 2 allocations.
*        alloc 1 - omciObj_initObj; the pre-insertion object (not in tree yet).
*        alloc 2 - omciObj_dupObj inside mibWrapper_addObjEx; stored as the tree
*                  node. alloc 1 is freed immediately after addObjEx returns.
*****************************************************************************/
CmsRet mibWrapper_addObjDataByOidMeId(UINT16 oid, UINT32 meInst,
  UINT32 setFlags, UpdateOmciObjFunc updateObjFunc, void *updateDataP)
{
    void *objP = NULL;
    CmsRet ret = CMSRET_SUCCESS;
    DT_LCKCHECK();

    /* Existence check - no dup needed; we only need the boolean result. */
    if (mibWrapper_getObjByOidMeId(oid, meInst, NULL, NULL) == TRUE)
    {
        omciLog_debug("oidMeId(%u,%u) already exists", oid, meInst);
        return CMSRET_OBJECT_ALREADY_EXISTS;
    }

    /* [alloc 1] Allocate with schema defaults; NOT yet in the tree. */
    if (omciObj_initObj((UINT16)oid, &objP) != BCMRET_SUCCESS)
    {
        omciLog_error("omciObj_initObj() failed, oid=%u", oid);
        return CMSRET_INTERNAL_ERROR;
    }

    OID(objP) = (UINT16)oid;
    MEID(objP) = meInst;

    /*
     * updateObjFunc MUST be purely local (modifies only fields inside objP).
     * If mibWrapper_addObjEx fails below, updateObjFunc has already run and
     * its side-effects are NOT rolled back. Any external state mutations
     * (hardware writes, counter increments, resource reservations) done here
     * will be orphaned if insertion fails.
     */
    if (updateObjFunc != NULL)
    {
        (void)updateObjFunc(objP, updateDataP);
    }

    /*
     * [alloc 2 -> tree] Single insertion: mibWrapper_addObjEx dups objP into
     * the tree and, when setFlags allows callbacks, fires the CREATE handler.
     */
    ret = mibWrapper_addObjEx(oid, objP, setFlags, NULL);
    if (ret != CMSRET_SUCCESS)
    {
        omciLog_error("addObjEx failed oidMeId(%u,%u) ret=%d; "
          "updateObjFunc side-effects (if any) were not rolled back",
          oid, meInst, ret);
    }

    omciObj_freeObj(&objP);
    return ret;
}

/*****************************************************************************
*  FUNCTION:  mibWrapper_getObjByOidMeId
*  PURPOSE:   Get a caller-owned copy of an ME object by (oid, meInst).
*  PARAMETERS:
*      oid - ME object id.
*      meInst - OMCI ME id.
*      objPP - pointer to the returned caller-owned object; may be NULL.
*      iiP - pointer to the returned ME instance info; may be NULL.
*  RETURNS:
*      TRUE on match, FALSE otherwise.
*  NOTES:
*      Heap cost: 1 allocation when found and objPP != NULL; 0 otherwise.
*        alloc 1 - omciObj_dupObj of the stored tree node; returned via *objPP.
*      Caller must free with mibWrapper_checkAndFreeObj().
*****************************************************************************/
UBOOL8 mibWrapper_getObjByOidMeId(UINT16 oid, UINT32 meInst,
  void **objPP, InstanceInfo *iiP)
{
    void *storedObjP = NULL;
    BcmRet bret = BCMRET_SUCCESS;
    DT_LCKCHECK();

    /*
     * OMCI_MEID_ALL (0x10000) is an iteration-only sentinel and must
     * never be used as a real ME instance ID in a single-instance lookup.
     */
    if (meInst == OMCI_MEID_ALL)
    {
        omciLog_error("Invalid meInst (OMCI_MEID_ALL) for single-instance "
          "get, oid=%u", oid);
        if (objPP != NULL)
        {
            *objPP = NULL;
        }
        return FALSE;
    }
#ifndef OMCIWA_ALLOW_MEID_FFFF
    if (meInst == INVALID_MEID)
    {
        omciLog_notice("Invalid oidMeId(%u,%u)", oid, meInst);
        if (objPP != NULL)
        {
            *objPP = NULL;
        }
        return FALSE;
    }
#endif

    bret = mibLL_getMeObj((UINT16)oid, (UINT16)meInst, &storedObjP);
    if (bret != BCMRET_SUCCESS)
    {
        if (objPP != NULL)
        {
            *objPP = NULL;
        }
        return FALSE;
    }

    if (objPP != NULL)
    {
        *objPP = omciObj_dupObj(storedObjP);
        if (*objPP == NULL)
        {
            omciLog_error("omciObj_dupObj() failed, oidMeId(%u,%u)",
              oid, meInst);
            return FALSE;
        }
    }

    if (iiP != NULL)
    {
        encodeInstanceInfo(iiP, (UINT16)oid, meInst);
    }

    return TRUE;
}

/*****************************************************************************
*  FUNCTION:  mibWrapper_getObjByOidMeIdFlags
*  PURPOSE:   Get a caller-owned copy of an ME object by (oid, meInst),
*             optionally invoking the registered CRUD GET (read) handler.
*  PARAMETERS:
*      oid - ME object id.
*      meInst - OMCI ME id.
*      getFlags - access flags; MIBACCESS_NOCALLBACK suppresses the GET
*        handler.
*      objPP - pointer to the returned caller-owned object; may be NULL.
*      iiP - pointer to the returned ME instance info; may be NULL.
*  RETURNS:
*      TRUE on match, FALSE otherwise.
*  NOTES:
*      Heap cost:
*        MIBACCESS_NOCALLBACK or no GET handler registered: 1 allocation.
*          alloc 1 - omciObj_dupObj via mibWrapper_getObjByOidMeId; returned
*                    to caller.
*        GET handler present and returns CMSRET_SUCCESS: 2 allocations, both
*          survive.
*          alloc 1 - omciObj_dupObj; returned to caller (the refreshed copy).
*          alloc 2 - omciObj_dupObj inside setObjInternalDt(fireCallback=FALSE);
*                    replaces the tree node with the refreshed value.
*        GET handler returns CMSRET_SUCCESS_OBJECT_UNCHANGED: 1 allocation;
*          no writeback performed, tree node unchanged.
*      Caller must free the returned object with mibWrapper_checkAndFreeObj().
*****************************************************************************/
UBOOL8 mibWrapper_getObjByOidMeIdFlags(UINT16 oid, UINT32 meInst,
  UINT32 getFlags, void **objPP, InstanceInfo *iiP)
{
    OmciCrudReadFunc fn = NULL;
    UBOOL8 found = FALSE;
    CmsRet cret = CMSRET_SUCCESS;
    DT_LCKCHECK();

    found = mibWrapper_getObjByOidMeId(oid, meInst, objPP, iiP);

    if (found && ((getFlags & MIBACCESS_NOCALLBACK) == 0)
      && (objPP != NULL) && (*objPP != NULL))
    {
        fn = (OmciCrudReadFunc)omciUtl_getCrudHandler(
          (UINT16)oid, OMCI_ACTION_GET);
        if (fn != NULL)
        {
            cret = fn(*objPP);

            if (cret == CMSRET_SUCCESS)
            {
                if (setObjInternalDt((UINT16)oid, MEID(*objPP), *objPP,
                  FALSE) != CMSRET_SUCCESS)
                {
                    omciLog_notice("setObjInternalDt() failed, oidMeId(%u,%u)",
                      oid, MEID(*objPP));
                }
            }
            else if (cret != CMSRET_SUCCESS_OBJECT_UNCHANGED)
            {
                omciLog_error("GET handler failed, oidMeId(%u,%u), cret=%d",
                  oid, MEID(*objPP), cret);
            }
        }
    }

    return found;
}

/*****************************************************************************
*  FUNCTION:  mibWrapper_getNextObjByOidMeId
*  PURPOSE:   Get the next ME instance after (oid, meInst) in sorted order,
*             optionally invoking the registered CRUD GET (read) handler.
*  PARAMETERS:
*      oid - ME object id.
*      meInst - current ME instance id; pass OMCI_MEID_ALL to get the first.
*      getFlags - access flags; MIBACCESS_NOCALLBACK suppresses the GET
*        handler.
*      objPP - pointer to the returned caller-owned object; may be NULL.
*      iiP - pointer to the returned ME instance info; may be NULL.
*  RETURNS:
*      TRUE on match, FALSE otherwise.
*  NOTES:
*      Heap cost: same rules as mibWrapper_getObjByOidMeIdFlags().
*        MIBACCESS_NOCALLBACK or no GET handler: 1 allocation (caller copy).
*        GET handler returns CMSRET_SUCCESS: 2 allocations, both survive -
*          1 caller copy + 1 refreshed tree node written back silently.
*        GET handler returns CMSRET_SUCCESS_OBJECT_UNCHANGED: 1 allocation.
*      Caller must free the returned object with mibWrapper_checkAndFreeObj().
*****************************************************************************/
UBOOL8 mibWrapper_getNextObjByOidMeId(UINT16 oid, UINT32 meInst,
  UINT32 getFlags, void **objPP, InstanceInfo *iiP)
{
    void *storedObjP = NULL;
    OmciCrudReadFunc fn = NULL;
    UINT16 nextMeInst = 0;
    UBOOL8 found = FALSE;
    CmsRet cret = CMSRET_SUCCESS;
    DT_LCKCHECK();

    found = mibLL_getNextMeObj((UINT16)oid, meInst,
      &storedObjP, &nextMeInst);
    if (!found)
    {
        if (objPP != NULL)
        {
            *objPP = NULL;
        }
        return FALSE;
    }

    if (objPP != NULL)
    {
        *objPP = omciObj_dupObj(storedObjP);
        if (*objPP == NULL)
        {
            omciLog_error("omciObj_dupObj() failed, oidMeId(%u,%u)",
              oid, nextMeInst);
            return FALSE;
        }

        if ((getFlags & MIBACCESS_NOCALLBACK) == 0)
        {
            fn = (OmciCrudReadFunc)omciUtl_getCrudHandler(
              (UINT16)oid, OMCI_ACTION_GET);

            if (fn != NULL)
            {
                cret = fn(*objPP);

                if (cret == CMSRET_SUCCESS)
                {
                    if (setObjInternalDt((UINT16)oid, nextMeInst, *objPP,
                      FALSE) != CMSRET_SUCCESS)
                    {
                        omciLog_notice("setObjInternalDt() failed, oidMeId(%u,%u)",
                          oid, nextMeInst);
                    }
                }
                else if (cret != CMSRET_SUCCESS_OBJECT_UNCHANGED)
                {
                    omciLog_error(
                      "GET handler failed, oidMeId(%u,%u), cret=%d",
                      oid, nextMeInst, cret);
                }
            }
        }
    }

    if (iiP != NULL)
    {
        encodeInstanceInfo(iiP, (UINT16)oid, nextMeInst);
    }

    return TRUE;
}

/*****************************************************************************
*  FUNCTION:  mibWrapper_setObj
*  PURPOSE:   Write a caller-owned object back to the MIB and invoke the
*             registered CRUD update handler (newObj, prevObj) if one exists.
*  PARAMETERS:
*      iiMeP - pointer to the ME instance info.
*      objP - pointer to the ME object to write.
*  RETURNS:
*      CmsRet.
*  NOTES:
*      Heap cost: 2 allocations, 1 survives the call.
*        alloc 1 - omciObj_dupObj of the existing tree node; passed as the
*                  old-object argument to the CRUD EDIT callback. Freed
*                  immediately after the callback returns.
*        alloc 2 - omciObj_dupObj of caller's objP; becomes the new tree node
*                  (survives).
*****************************************************************************/
CmsRet mibWrapper_setObj(InstanceInfo *iiMeP, void *objP)
{
    UINT16 meOid = 0;
    UINT32 meId = 0;
    DT_LCKCHECK();

    if ((iiMeP == NULL) || (objP == NULL))
    {
        omciLog_error("Invalid argument, iiMeP=%p, objP=%p", iiMeP, objP);
        return CMSRET_INVALID_ARGUMENTS;
    }

    decodeInstanceInfo(iiMeP, &meOid, &meId);

    return setObjInternalDt(meOid, meId, objP, TRUE);
}

/*****************************************************************************
*  FUNCTION:  mibWrapper_setObjNoRclCb
*  PURPOSE:   Write a caller-owned object back to the MIB without firing any
*             CRUD callback.
*  PARAMETERS:
*      iiMeP - pointer to the ME instance info.
*      objP - pointer to the ME object to write.
*  RETURNS:
*      None.
*  NOTES:
*      Heap cost: 1 allocation (new tree node via setObjInternalDt). No
*      callback is fired; used for MIB load and internal updates.
*****************************************************************************/
void mibWrapper_setObjNoRclCb(InstanceInfo *iiMeP, void *objP)
{
    UINT16 meOid = 0;
    UINT32 meId = 0;
    DT_LCKCHECK();

    if ((iiMeP == NULL) || (objP == NULL))
    {
        omciLog_error("Invalid argument, iiMeP=%p, objP=%p", iiMeP, objP);
        return;
    }

    decodeInstanceInfo(iiMeP, &meOid, &meId);

    (void)setObjInternalDt(meOid, meId, objP, FALSE);
}

/*****************************************************************************
*  FUNCTION:  mibWrapper_setObjNoRclCbByOidMeId
*  PURPOSE:   Write a caller-owned object back to the MIB by (oid, meInst)
*             without firing any CRUD callback.
*  PARAMETERS:
*      oid - ME object id.
*      meInst - OMCI ME id.
*      objP - pointer to the ME object to write.
*  RETURNS:
*      None.
*  NOTES:
*      Heap cost: 1 allocation (new tree node via setObjInternalDt). No
*      callback is fired. Convenience form of mibWrapper_setObjNoRclCb()
*      that accepts (oid, meInst) directly instead of InstanceInfo.
*****************************************************************************/
void mibWrapper_setObjNoRclCbByOidMeId(UINT16 oid, UINT32 meInst, void *objP)
{
    DT_LCKCHECK();

    if (objP == NULL)
    {
        omciLog_error("objP is NULL, oidMeId(%u,%u)", oid, meInst);
        return;
    }

    (void)setObjInternalDt(oid, (UINT16)meInst, objP, FALSE);
}

/*****************************************************************************
*  FUNCTION:  mibWrapper_setObjDataByOidMeId
*  PURPOSE:   Apply an update function to an existing ME instance.
*  PARAMETERS:
*      oid - ME object id.
*      meInst - OMCI ME id; OMCI_MEID_ALL applies to all instances.
*      setFlags - access flags (e.g. MIBACCESS_NOCALLBACK).
*      updateObjFunc - user supplied update function.
*      updateDataP - pointer to the user supplied data.
*  RETURNS:
*      CmsRet.
*  NOTES:
*      On updateObjFunc TRUE: the write-back fires (setObj or setObjNoRclCb).
*      On updateObjFunc FALSE: the write-back for that instance is skipped and
*        iteration continues to the next instance. No error is returned.
*
*      Return values (single-instance path, meInst != OMCI_MEID_ALL):
*        CMSRET_SUCCESS - object found and update applied (or skipped because
*          updateObjFunc returned FALSE), OR object not found
*          (silent no-op, matching MDM-lite backend behavior).
*          When meInst != OMCI_MEID_ALL and the target instance
*          does not exist, this function returns CMSRET_SUCCESS (not
*          CMSRET_OBJECT_NOT_FOUND).
*      All-instances path (meInst == OMCI_MEID_ALL): always returns
*        CMSRET_SUCCESS unless one or more setObj calls fail, in which case
*        the first failure code is returned after all instances are visited.
*****************************************************************************/
CmsRet mibWrapper_setObjDataByOidMeId(UINT16 oid, UINT32 meInst,
  UINT32 setFlags, UpdateOmciObjFunc updateObjFunc, void *updateDataP)
{
    void *objP = NULL;
    InstanceInfo ii = {0};
    UINT32 curMeInst = OMCI_MEID_ALL;
    UBOOL8 found = FALSE;
    CmsRet ret = CMSRET_SUCCESS;
    DT_LCKCHECK();

    if (updateObjFunc == NULL)
    {
        return CMSRET_SUCCESS;
    }

    if (meInst != OMCI_MEID_ALL)
    {
        /* Update a single instance. */
        found = mibWrapper_getObjByOidMeId(oid, meInst, &objP, &ii);
        if (found != TRUE)
        {
            /*
             * Return CMSRET_SUCCESS when the target instance does not exist
             * (silent no-op). The notice log preserves observability without
             * breaking callers.
             */
            omciLog_notice("oidMeId(%u,%u) not found, update skipped",
              oid, meInst);
        }
        else
        {
            if (updateObjFunc(objP, updateDataP) == TRUE)
            {
                if ((setFlags & MIBACCESS_NOCALLBACK) == 0)
                {
                    ret = mibWrapper_setObj(&ii, objP);
                }
                else
                {
                    mibWrapper_setObjNoRclCb(&ii, objP);
                }
            }
            mibWrapper_checkAndFreeObj(objP);
        }
    }
    else
    {
        /* Update all instances of oid. */
        while (TRUE)
        {
            /* Use MIBACCESS_NOCALLBACK here, no need to invoke Get handler. */
            found = mibWrapper_getNextObjByOidMeId(oid, curMeInst,
              MIBACCESS_NOCALLBACK, &objP, &ii);
            if (!found)
            {
                break;
            }

            curMeInst = MEID(objP);

            if (updateObjFunc(objP, updateDataP) == TRUE)
            {
                if ((setFlags & MIBACCESS_NOCALLBACK) == 0)
                {
                    CmsRet setRet = mibWrapper_setObj(&ii, objP);
                    if ((setRet != CMSRET_SUCCESS) && (ret == CMSRET_SUCCESS))
                    {
                        ret = setRet;
                    }
                }
                else
                {
                    mibWrapper_setObjNoRclCb(&ii, objP);
                }
            }
            mibWrapper_checkAndFreeObj(objP);
        }
    }

    return ret;
}

/*****************************************************************************
*  FUNCTION:  mibWrapper_deleteObjByOidMeId
*  PURPOSE:   Delete a specific ME instance and invoke the CRUD delete handler.
*  PARAMETERS:
*      oid - ME object id.
*      meInst - OMCI ME id.
*  RETURNS:
*      CmsRet.
*  NOTES:
*      Heap cost: 1 temporary allocation.
*        alloc 1 - omciObj_dupObj of the tree node inside deleteObjInternalDt;
*                  passed as the argument to the CRUD delete callback, then
*                  freed immediately after the callback returns.
*****************************************************************************/
CmsRet mibWrapper_deleteObjByOidMeId(UINT16 oid, UINT32 meInst)
{
    DT_LCKCHECK();

#ifndef OMCIWA_ALLOW_MEID_FFFF
    if (meInst == INVALID_MEID)
    {
        omciLog_error("Invalid meInst (INVALID_MEID), oid=%u", oid);
        return CMSRET_INVALID_ARGUMENTS;
    }
#endif

    return deleteObjInternalDt((UINT16)oid, (UINT16)meInst, TRUE);
}

/*****************************************************************************
*  FUNCTION:  mibWrapper_deleteInstancesByOid
*  PURPOSE:   Delete all instances of the given oid, invoking the CRUD delete
*             handler for each instance before removal.
*  PARAMETERS:
*      oid - ME object id.
*  RETURNS:
*      None.
*  NOTES:
*      Heap cost: 0 allocations per iteration.
*      The delete callback (deleteCbAction) receives the live node pointer
*      directly, immediately before the node is unlinked from the tree. No
*      dup is made.
*      NOTE: The callback MUST NOT retain the pointer; the node is freed by
*      mibLL_deleteMeObjsByOid after the callback returns.
*****************************************************************************/
void mibWrapper_deleteInstancesByOid(UINT16 oid)
{
    MeObjUsrCtx ctx = {0};
    DeleteCbCtx dcCtx = {0};
    DT_LCKCHECK();

    if (omciUtl_isCrudHandlerExisted(oid))
    {
        dcCtx.oid = oid;
        ctx.usrAction = deleteCbAction;
        ctx.usrDataP = &dcCtx;
    }

    (void)mibLL_deleteMeObjsByOid((UINT16)oid, &ctx);
}

/*****************************************************************************
*  FUNCTION:  mibWrapper_getObjByTravComp
*  PURPOSE:   Find the first ME instance of oid that satisfies cmpFunc.
*  PARAMETERS:
*      oid - ME object id.
*      cmpFunc - user supplied compare function.
*      ctxP - pointer to the user supplied data.
*      objPP - pointer to the returned caller-owned object.
*      iiP - pointer to the returned ME instance info.
*  RETURNS:
*      TRUE on match, FALSE otherwise.
*  NOTES:
*      Heap cost: 1 allocation when found and objPP != NULL; 0 otherwise.
*        alloc 1 - omciObj_dupObj of the matched tree node; returned via
*        *objPP.
*      Caller must free with mibWrapper_checkAndFreeObj().
*****************************************************************************/
UBOOL8 mibWrapper_getObjByTravComp(UINT16 oid, TravCmpFunc cmpFunc,
  void *ctxP, void **objPP, InstanceInfo *iiP)
{
    void *foundObj = NULL;
    UBOOL8 found = FALSE;
    DT_LCKCHECK();

    found = mibLL_getMeObjByTravCmp((UINT16)oid,
      (MeCmpFunc)cmpFunc, ctxP, &foundObj);

    if (!found)
    {
        if (objPP != NULL)
        {
            *objPP = NULL;
        }
        return FALSE;
    }

    if (objPP != NULL)
    {
        *objPP = omciObj_dupObj(foundObj);
        if (*objPP == NULL)
        {
            omciLog_error("omciObj_dupObj() failed, oid=%u meId=%u",
              oid, MEID(foundObj));
            return FALSE;
        }
    }

    if (iiP != NULL)
    {
        encodeInstanceInfo(iiP, (UINT16)oid, MEID(foundObj));
    }

    return TRUE;
}

/*****************************************************************************
*  FUNCTION:  mibWrapper_traverseObjEx
*  PURPOSE:   Traverse all instances of oid, optionally filtered by cmpFunc.
*  PARAMETERS:
*      oid - ME object id.
*      getFlags - ignored in the DT backend.
*      cmpFunc - user supplied compare function; NULL to match all.
*      actFunc - user supplied action function called for each match.
*      ctxP - pointer to the user supplied data.
*  RETURNS:
*      None.
*  NOTES:
*      Heap cost: 0 allocations per iteration. actFunc receives a direct
*      pointer into the live DT tree node; no copy is made.
*
*      NOTE: IMMUTABILITY CONTRACT: unlike the MDM-lite backend (which
*      delivered a heap-allocated copy freed automatically after each call
*      via _cmsObj_free), actFunc here receives a direct pointer into the
*      live DT node. The callback MUST NOT modify or free the object:
*      under MDM-lite a write through objP only affected the throwaway copy,
*      but under DT it silently corrupts the live MIB tree.
*      Any callback ported from MDM-lite must be audited to confirm it only
*      reads from objP. If it must modify the object, use the get-modify-set
*      pattern: obtain an owned copy via mibWrapper_getObjByOidMeId(), modify
*      that copy, then write it back with mibWrapper_setObj().
*
*      Traversal Live-Node Defensive Guard (OmciDtOwnedObjP sentinel):
*      OmciDtOwnedObjP is set to the live node pointer before each actFunc
*      call and cleared after. mibWrapper_checkAndFreeObj detects callbacks
*      that illegally free objP.
*****************************************************************************/
void mibWrapper_traverseObjEx(MdmObjectId oid,
  UINT32 getFlags __attribute__((unused)),
  TravCmpFunc cmpFunc, TravActFunc actFunc, void *ctxP)
{
    DT_LCKCHECK();

    if (actFunc != NULL)
    {
        GuardedTravCtx gCtx = {cmpFunc, actFunc, ctxP};
        /*
         * Both cmpFunc and actFunc receive &gCtx so that usrCtxP reaches
         * both callbacks unchanged.  guardedCmpFunc unpacks usrCmpFunc +
         * usrCtxP; guardedActFunc maintains OmciDtOwnedObjP and unpacks
         * usrActFunc + usrCtxP.
         * Any future direct call to mibLL_traverseMeObjsByOid with a
         * non-NULL actFunc MUST use guardedActFunc as the adapter;
         * bypassing it silently disables the live-node guard in
         * mibWrapper_checkAndFreeObj().
         */
        mibLL_traverseMeObjsByOid((UINT16)oid,
          (cmpFunc != NULL) ? (MeCmpFunc)guardedCmpFunc : NULL,
          guardedActFunc,
          &gCtx);
    }
    else
    {
        /*
         * NULL actFunc: no object pointer is delivered to user code, so the
         * live-node guard is not required.  Pass ctxP directly so cmpFunc
         * receives the original caller context.
         */
        mibLL_traverseMeObjsByOid((UINT16)oid,
          (MeCmpFunc)cmpFunc, NULL, ctxP);
    }
}

/*****************************************************************************
*  FUNCTION:  mibWrapper_traverseOids
*  PURPOSE:   Invoke actFunc for each unique OID present in the MIB.
*  PARAMETERS:
*      actFunc - user supplied action function; receives (oid, ctxP).
*      ctxP - pointer to the user supplied data.
*  RETURNS:
*      None.
*  NOTES:
*      Heap cost: 0 allocations. Iterates OID integers only; no object data
*      is read or copied. Traversal stops if actFunc returns FALSE.
*****************************************************************************/
void mibWrapper_traverseOids(TravOidActFunc actFunc, void *ctxP)
{
    TravOidsCtx x = {actFunc, ctxP};
    DT_LCKCHECK();

    mibLL_traverseUniqueOids(oidActAdapter, &x);
}

/*****************************************************************************
*  FUNCTION:  mibWrapper_setSingleTableEntryByOidMeId
*  PURPOSE:   Add or remove a single TA entry identified by
*             (oidMe, meInst, taOid).
*  PARAMETERS:
*      oidMe - ME object id.
*      meInst - OMCI ME id.
*      taOid - table attribute oid.
*      action - OMCI_ENTRY_ACTION_ADD or OMCI_ENTRY_ACTION_REMOVE.
*      singleHexStrP - pointer to the entry in hex string format.
*      hexStrLen - hex string length.
*      keyStrOffset - key starting offset in the hex string.
*      keyStrLen - key length in hex string format.
*  RETURNS:
*      None.
*  NOTES:
*      taOid must be a valid table attribute of oidMe; an error is logged
*      and the call returns early if the pair is not found in the schema.
*****************************************************************************/
void mibWrapper_setSingleTableEntryByOidMeId(UINT16 oidMe, UINT32 meInst,
  UINT16 taOid, OmciEntryAction action, char *singleHexStrP,
  UINT32 hexStrLen, UINT32 keyStrOffset, UINT16 keyStrLen)
{
    BcmRet bret = BCMRET_SUCCESS;
    OmciTableAttrInfo_t tableInfo = {0};
    DT_LCKCHECK();

    if (omciUtl_getTableAttrInfoByOid(oidMe, taOid, &tableInfo)
      != BCMRET_SUCCESS)
    {
        omciLog_error("taOid=%u is not a TA of meOid=%u", taOid, oidMe);
        return;
    }

    if ((singleHexStrP == NULL) || (hexStrLen == 0))
    {
        omciLog_notice("Empty hexstr, oidTa=%u, action=%d", taOid, action);
        return;
    }

    omciLog_debug("oidMeId(%u,%u), taOid=%u, action=%d, hexStrP=%s, "
      "hexStrLen=%u, keyOffset=%u, keyLen=%u",
      oidMe, meInst, taOid, action,
      singleHexStrP, hexStrLen, keyStrOffset, keyStrLen);

    if (action == OMCI_ENTRY_ACTION_ADD)
    {
        bret = mibLL_setTaEntry((UINT16)oidMe, (UINT16)meInst, taOid,
          singleHexStrP, (UINT16)hexStrLen,
          (UINT16)keyStrOffset, keyStrLen);

        if (bret != BCMRET_SUCCESS)
        {
            omciLog_error("TA set failed, oidMeId(%u,%u), "
              "taOid=%u, bret=%d", oidMe, meInst, taOid, bret);
        }
    }
    else if (action == OMCI_ENTRY_ACTION_REMOVE)
    {
        bret = mibLL_removeTaEntry((UINT16)oidMe, (UINT16)meInst, taOid,
          singleHexStrP, (UINT16)hexStrLen,
          (UINT16)keyStrOffset, keyStrLen);
        if (bret != BCMRET_SUCCESS)
        {
            omciLog_notice("TA remove not found, oidMeId(%u,%u), "
              "taOid=%u, bret=%d", oidMe, meInst, taOid, bret);
        }
    }
    else
    {
        omciLog_error("Unknown action=%d, oidMeId(%u,%u), taOid=%u",
          action, oidMe, meInst, taOid);
    }
}

/*****************************************************************************
*  FUNCTION:  mibWrapper_clearAllTableAttrEntriesByOidMeId
*  PURPOSE:   Remove all TA entries for (oid, meInst, oidTa).
*  PARAMETERS:
*      oid - ME object id.
*      meInst - OMCI ME id.
*      oidTa - table attribute oid.
*  RETURNS:
*      None.
*  NOTES:
*      None.
*****************************************************************************/
void mibWrapper_clearAllTableAttrEntriesByOidMeId(UINT16 oid,
  UINT32 meInst, UINT16 oidTa)
{
    DT_LCKCHECK();

    mibLL_clearAllTaEntries((UINT16)oid, (UINT16)meInst, oidTa);
}

/*****************************************************************************
*  FUNCTION:  taFindCmpFn
*  PURPOSE:   MeCmpFunc adapter for taFind: unpack OmciTaEntryRef and present
*             a CommonTableObject to the caller's TravCmpFunc.
*  PARAMETERS:
*      refP - pointer to OmciTaEntryRef from mibLL_traverseTaEntries.
*      ctxP - pointer to TaFindState.
*  RETURNS:
*      TRUE if the entry satisfies the user's cmpFunc, FALSE otherwise.
*  NOTES:
*      None.
*****************************************************************************/
static UBOOL8 taFindCmpFn(void *refP, void *ctxP)
{
    TaFindState *st = (TaFindState*)ctxP;
    OmciTaEntryRef *entryRefP = (OmciTaEntryRef*)refP;
    CommonTableObject obj = {0};

    if (st->userCmpFunc == NULL)
    {
        return TRUE;
    }

    obj._oid = st->taOid;
    obj.managedEntityId = st->meId;
    obj.entry = entryRefP->entry;
    obj.entryId = entryRefP->entryId;

    return st->userCmpFunc(&obj, st->userCtxP);
}

/*****************************************************************************
*  FUNCTION:  taFindActFn
*  PURPOSE:   MeActFunc adapter for taFind: record the matched entry and
*             entryId from OmciTaEntryRef, then stop traversal.
*  PARAMETERS:
*      refP - pointer to OmciTaEntryRef from mibLL_traverseTaEntries.
*      ctxP - pointer to TaFindState.
*  RETURNS:
*      FALSE to stop traversal after the first match.
*  NOTES:
*      None.
*****************************************************************************/
static UBOOL8 taFindActFn(void *refP, void *ctxP)
{
    TaFindState *stP = (TaFindState*)ctxP;
    OmciTaEntryRef *entryRefP = (OmciTaEntryRef*)refP;

    stP->matchHexStr = entryRefP->entry;
    stP->matchEntryId = entryRefP->entryId;

    return FALSE;   /* Stop traversal after first match. */
}

/*****************************************************************************
*  FUNCTION:  mibWrapper_getTableAttrEntryByOidMeIdTravComp
*  PURPOSE:   Find the first TA entry of (oidMe, meInst, oidTa) satisfying
*             cmpFunc. Returns a caller-owned CommonTableObject wrapper.
*  PARAMETERS:
*      oidMe - ME object id.
*      meInst - OMCI ME id.
*      oidTa - table attribute oid.
*      cmpFunc - user supplied compare function; NULL matches the first entry.
*      ctxP - pointer to the user supplied data.
*      objTaPP - pointer to the returned caller-owned CommonTableObject.
*      iiTaP - pointer to the returned TA instance info.
*  RETURNS:
*      TRUE on match, FALSE otherwise.
*  NOTES:
*      Heap cost: 2 raw allocations per successful match (not omciObj_dupObj).
*        alloc 1 - omciMem_alloc(sizeof(CommonTableObject)); the wrapper struct
*                  returned via *objTaPP.
*        alloc 2 - omciMem_strdup of the matched hex-string entry; stored in
*                  wrapper->entry. The string is copied (not aliased) so the
*                  tree is untouched when the caller frees the wrapper.
*      Both allocations are freed together by mibWrapper_checkAndFreeObj().
*      mibLL_traverseTaEntries calls actFunc only when cmpFunc returns TRUE,
*      and stops when actFunc returns FALSE. taFindCmpFn unpacks
*      OmciTaEntryRef into CommonTableObject; taFindActFn records the
*      hex-string pointer and entryId, then returns FALSE to stop traversal.
*****************************************************************************/
UBOOL8 mibWrapper_getTableAttrEntryByOidMeIdTravComp(UINT16 oidMe,
  UINT32 meInst, UINT16 oidTa, TravCmpFunc cmpFunc, void *ctxP,
  void **objTaPP, InstanceInfo *iiTaP)
{
    TaFindState st = {0};
    CommonTableObject *retObjP = NULL;
    DT_LCKCHECK();

    st.taOid = oidTa;
    st.meId = meInst;
    st.userCmpFunc = cmpFunc;
    st.userCtxP = ctxP;
    st.matchHexStr = NULL;
    st.matchEntryId = 0;

    mibLL_traverseTaEntries((UINT16)oidMe, (UINT16)meInst, oidTa,
      taFindCmpFn, &st,
      taFindActFn, &st);

    if (st.matchHexStr == NULL)
    {
        if (objTaPP != NULL)
        {
            *objTaPP = NULL;
        }
        if (iiTaP != NULL)
        {
            memset(iiTaP, 0, sizeof(InstanceInfo));
        }
        return FALSE;
    }

    /*
     * Wrap the matched hex string in a heap-allocated CommonTableObject.
     * entry is strdup'd so that mibWrapper_checkAndFreeObj() ->
     * omciObj_freeObj() can safely free it without touching the DT tree.
     */
    if (objTaPP != NULL)
    {
        retObjP = (CommonTableObject*)omciMem_alloc(sizeof(CommonTableObject));
        if (retObjP == NULL)
        {
            omciLog_error("omciMem_alloc failed for CommonTableObject");
            if (iiTaP != NULL)
            {
                memset(iiTaP, 0, sizeof(InstanceInfo));
            }
            *objTaPP = NULL;
            return FALSE;
        }
        retObjP->_oid = oidTa;
        retObjP->managedEntityId = (UINT32)meInst;
        retObjP->entry = omciMem_strdup(st.matchHexStr);
        if (retObjP->entry == NULL)
        {
            omciLog_error("omciMem_strdup failed for TA entry");
            omciMem_free(retObjP);
            if (iiTaP != NULL)
            {
                memset(iiTaP, 0, sizeof(InstanceInfo));
            }
            *objTaPP = NULL;
            return FALSE;
        }
        retObjP->entryId = st.matchEntryId;
        *objTaPP = retObjP;
    }

    if (iiTaP != NULL)
    {
        /*
         * Encode parent ME coordinates; there is no per-entry InstanceInfo
         * in the DT backend. iiTaP is set to the parent ME's info.
         */
        encodeInstanceInfo(iiTaP, (UINT16)oidMe, meInst);
    }

    return TRUE;
}

/*****************************************************************************
*  FUNCTION:  mibWrapper_traverseTableAttrEntryByOidMeId
*  PURPOSE:   Traverse all TA entries of (oidMe, meInst, oidTa).
*  PARAMETERS:
*      oidMe - ME object id.
*      meInst - OMCI ME id.
*      oidTa - table attribute oid.
*      cmpFunc - user supplied compare function; NULL to match all.
*      actFunc - user supplied action function called for each match.
*      ctxP - pointer to the user supplied data.
*  RETURNS:
*      None.
*  NOTES:
*      Heap cost: 0 allocations per iteration.
*      taActAdapter builds a stack-allocated CommonTableObject wrapper per
*      entry; no heap memory is allocated. Lifetime of the wrapper ends when
*      actFunc returns.
*      NOTE: wrapper.entry aliases the hex-string stored directly in the live DT
*      tree. Retaining that pointer beyond the callback is a dangling-pointer
*      hazard if any subsequent MIB write removes or replaces the entry. Use
*      mibWrapper_getTableAttrEntryByOidMeIdTravComp() when you need a
*      caller-owned copy that outlives the callback.
*****************************************************************************/
void mibWrapper_traverseTableAttrEntryByOidMeId(UINT16 oidMe, UINT32 meInst,
  UINT16 oidTa, TravCmpFunc cmpFunc, TravActFunc actFunc, void *ctxP)
{
    TaAdapterCtx bx = {0};
    DT_LCKCHECK();

    bx.taOid = oidTa;
    bx.meId = meInst;
    bx.userCmpFunc = cmpFunc;
    bx.userActFunc = actFunc;
    bx.userCtxP = ctxP;

    mibLL_traverseTaEntries((UINT16)oidMe, (UINT16)meInst, oidTa,
      (cmpFunc != NULL) ? taCmpAdapter : NULL, &bx,
      (actFunc != NULL) ? taActAdapter : NULL, &bx);
}

/*****************************************************************************
*  FUNCTION:  mibWrapper_debugGetReadAccessCounter
*  PURPOSE:   Return the read access counter for debug purposes.
*  PARAMETERS:
*      None.
*  RETURNS:
*      Always 0; read access tracking is not implemented in the DT backend.
*  NOTES:
*      None.
*****************************************************************************/
UINT32 mibWrapper_debugGetReadAccessCounter(void)
{
    return 0;
}

/*
 * The following two functions have no valid implementation in the DT backend.
 * They log an error if unexpectedly called, and will be removed when the
 * MDM-lite backend is retired.
 */

/*****************************************************************************
*  FUNCTION:  mibWrapper_copyInstanceInfoStack
*  PURPOSE:   Deprecated: copy an InstanceIdStack into InstanceInfo.
*  PARAMETERS:
*      iiP - pointer to the InstanceInfo target.
*      iidStackP - pointer to the InstanceIdStack source.
*  RETURNS:
*      None.
*  NOTES:
*      Not applicable to the DT backend (no InstanceIdStack). Logs an error
*      if called. Will be removed when the MDM-lite backend is retired.
*****************************************************************************/
void mibWrapper_copyInstanceInfoStack(InstanceInfo *iiP,
  const InstanceIdStack *iidStackP)
{
    /*
     * The DT backend does not use InstanceIdStack. The only caller of
     * this deprecated API is legacy MDM-lite code. Log an error so that
     * any unexpected call is visible.
     */
    omciLog_error("%s: InstanceIdStack not used in DT backend "
      "(iiP=%p, iidStackP=%p)", __FUNCTION__, iiP, iidStackP);
}

/*****************************************************************************
*  FUNCTION:  mibWrapper_getMeIdByTableAttr
*  PURPOSE:   Deprecated: resolve parent ME-ID from a TA InstanceIdStack.
*  PARAMETERS:
*      oidTa - table attribute oid.
*      iidTaP - pointer to the TA InstanceIdStack.
*      oidMe - parent ME object id.
*      meInstP - pointer to the returned parent ME instance id.
*  RETURNS:
*      CmsRet; always CMSRET_INTERNAL_ERROR in the DT backend.
*  NOTES:
*      Not applicable to the DT backend. Logs an error if called. Will be
*      removed when the MDM-lite backend is retired.
*****************************************************************************/
CmsRet mibWrapper_getMeIdByTableAttr(UINT16 oidTa __attribute__((unused)),
  InstanceIdStack *iidTaP __attribute__((unused)),
  UINT16 oidMe __attribute__((unused)),
  UINT32 *meInstP __attribute__((unused)))
{
    omciLog_error("%s: not implemented in DT backend", __FUNCTION__);
    return CMSRET_INTERNAL_ERROR;
}

