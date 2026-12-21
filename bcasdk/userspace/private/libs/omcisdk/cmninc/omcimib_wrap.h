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

#ifndef _OMCIMIB_WRAP_H_
#define _OMCIMIB_WRAP_H_

/* ---- Include Files ----------------------------------------------------- */

#include "omcimib_dts.h"
#include "omciobj_ops.h"


/* ---- Constants and Types ----------------------------------------------- */

#define MIBACCESS_CALLBACK           0x0000
#define MIBACCESS_NOCALLBACK         0x0002

/*
 * This definition will be removed when InstanceIdStack is removed from
 * the OMCISDK implementation.
 */
#define MAX_OMCIMIB_INSTANCE_DEPTH   (MAX_MDM_INSTANCE_DEPTH + 2)

/*
 * The instance info content is opaque to the caller. The structure size
 * needs to be sufficient to contain InstanceInfoPriv.
 */
typedef struct
{
    UINT32 opaque[MAX_OMCIMIB_INSTANCE_DEPTH];
} InstanceInfo, *InstanceInfoP;

typedef struct
{
    UINT32 len;
    UINT8 *bufP;
} OmciTravBuf;

/* Table row key info. */
typedef struct
{
    UINT16 offset;
    UINT16 hexStrkeyLen;
    UINT8 *hexStrKeyP;
} OmciTableRowkeyInfo;

typedef UBOOL8 (*TravCmpFunc)(void *objP, void *ctxP);
typedef UBOOL8 (*TravActFunc)(void *objP, void *ctxP);

typedef UBOOL8 (*TravOidActFunc)(UINT16 oid, void *ctxP);

typedef UBOOL8 (*CmpOmciObjFunc)(void *objP, void *dataP);
typedef UBOOL8 (*UpdateOmciObjFunc)(void *objP, void *dataP);


/* ---- Macro API definitions --------------------------------------------- */

#define initInstanceInfo(a)  memset(a, 0x0, sizeof(InstanceInfo))

#define mibWrapper_setAndFreeObj(iiP, objP) \
{ \
    (void)mibWrapper_setObj(iiP, objP); \
    mibWrapper_checkAndFreeObj(objP); \
}

#define mibWrapper_setNoRclCbAndFreeObj(iiP, objP) \
{ \
    mibWrapper_setObjNoRclCb(iiP, objP); \
    mibWrapper_checkAndFreeObj(objP); \
}

#define mibWrapper_traverseObj(_oid, _cmpFunc, _actFunc, _ctxP) \
  mibWrapper_traverseObjEx((_oid), MIBACCESS_NOCALLBACK, (_cmpFunc), \
  (_actFunc), (_ctxP))

#define mibWrapper_copyInstanceInfo(dstP, srcP) \
  memcpy((dstP), (srcP), sizeof(InstanceInfo))

#define mibWrapper_addObjCb(_oid, _objP) \
  mibWrapper_addObjEx((_oid), (_objP), 0, NULL)
#define mibWrapper_addObjNoCb(_oid, _objP) \
  mibWrapper_addObjEx((_oid), (_objP), MIBACCESS_NOCALLBACK, NULL)

#define OMCIMIB_LOCK()   mibWrapper_lockMib()
#define OMCIMIB_UNLOCK() mibWrapper_unlockMib()

#define omcimib_lock()   mibWrapper_lockMib()
#define omcimib_unlock() mibWrapper_unlockMib()


/* ---- Variable Externs -------------------------------------------------- */


/* ---- Function Prototypes ----------------------------------------------- */

/*
 * ---------------------------------------------------------------------------
 * OMCI MIB initialization and lock/unlock.
 *
 * Threading & Concurrency Architecture:
 * All OMCISDK CRUD handlers, MIB operations, PAL, and SAL calls are
 * serialized at the top level by the global OMCI MIB lock
 * (omcimib_lock / omcimib_unlock).
 *
 * Subsystem modules, including PAL functions and their internal static/global
 * data structures, execute sequentially under this lock and do not require
 * internal mutex synchronization.
 * ---------------------------------------------------------------------------
 */

void mibWrapper_lockMib(void);
#ifdef OMCI_PROFILING_ENABLE
#define mibWrapper_unlockMib() mibWrapper_unlockMibTrace(__FUNCTION__)
void mibWrapper_unlockMibTrace(const char *funcName);
#else /* OMCI_PROFILING_ENABLE */
void mibWrapper_unlockMib(void);
#endif /* OMCI_PROFILING_ENABLE */

CmsRet mibWrapper_initMib(void);
void mibWrapper_cleanUpMib(void);

/* Dump entire OMCI MIB or a specific object. */
void mibWrapper_dumpMib(void);
void mibWrapper_dumpObject(const void *objP);
void mibWrapper_dumpObjectId(UINT16 oid);

void mibWrapper_checkAndFreeObj(void *objP);

/*
 * ---------------------------------------------------------------------------
 * The following are the APIs that may trigger callback handlers. They are
 * mainly used by the omci message handler. When a callback handler gets or
 * sets another object, in many cases, there is no need to invoke the callback
 * handler of that object.
 * ---------------------------------------------------------------------------
 */

CmsRet mibWrapper_addObjByOidMeId(UINT16 oid, UINT32 meInst,
  UINT32 addFlags, InstanceInfo *iiMeP, void **objPP);
CmsRet mibWrapper_addObjEx(MdmObjectId oid, void *objP, UINT32 addFlags,
  InstanceInfo *iiMeP);

UBOOL8 mibWrapper_getObjByOidMeIdFlags(UINT16 oid, UINT32 meInst,
  UINT32 getFlags, void **objPP, InstanceInfo *iiP);
UBOOL8 mibWrapper_getNextObjByOidMeId(UINT16 oid, UINT32 meInst,
  UINT32 getFlags, void **objPP, InstanceInfo *iiP);

CmsRet mibWrapper_setObj(InstanceInfo *iiMeP, void *objP);

CmsRet mibWrapper_deleteObjByOidMeId(UINT16 oid, UINT32 meInst);
void mibWrapper_deleteInstancesByOid(UINT16 oid);

void mibWrapper_traverseObjEx(MdmObjectId oid, UINT32 getFlags,
  TravCmpFunc cmpFunc, TravActFunc actFunc, void *ctxP);

/* Extended APIs based on other wrapper APIs.  */

CmsRet mibWrapper_setObjDataByOidMeId(UINT16 oid, UINT32 meInst,
  UINT32 setFlags, UpdateOmciObjFunc updateObjFunc, void *updateDataP);

void mibWrapper_setSingleTableEntryByOidMeId(UINT16 oid, UINT32 meInst,
  UINT16 taOid, OmciEntryAction action, char *singleHexStrP,
  UINT32 hexStrLen, UINT32 keyOffset, UINT16 keyLen);
void mibWrapper_clearAllTableAttrEntriesByOidMeId(UINT16 oid,
  UINT32 meInst, UINT16 oidTa);

/*
 * ---------------------------------------------------------------------------
 * The following are the APIs that do not trigger callback handlers. They
 * can be used by the omcid process or a callback handler.
 * ---------------------------------------------------------------------------
 */

UBOOL8 mibWrapper_getObjByOidMeId(UINT16 oid, UINT32 meInst,
  void **objPP, InstanceInfo *iiP);

void mibWrapper_setObjNoRclCb(InstanceInfo *iiMeP, void *objP);
void mibWrapper_setObjNoRclCbByOidMeId(UINT16 oid, UINT32 meInst, void *objP);

UBOOL8 mibWrapper_getObjByTravComp(UINT16 oid, TravCmpFunc cmpFunc,
  void *ctxP, void **objPP, InstanceInfo *iiP);
void mibWrapper_traverseOids(TravOidActFunc actFunc, void *ctxP);

UBOOL8 mibWrapper_getTableAttrEntryByOidMeIdTravComp(UINT16 oidMe,
  UINT32 meInst, UINT16 oidTa, TravCmpFunc cmpFunc, void *ctxP,
  void **objTaPP, InstanceInfo *iiTaP);

void mibWrapper_traverseTableAttrEntryByOidMeId(UINT16 oidMe, UINT32 meInst,
  UINT16 oidTa, TravCmpFunc cmpFunc, TravActFunc actFunc, void *ctxP);

/*
 * ---------------------------------------------------------------------------
 * Extended APIs based on other wrapper APIs.
 * ---------------------------------------------------------------------------
 */

CmsRet mibWrapper_getMeInstNumbyOid(UINT16 oid, UINT32 *instNumP);
UINT16 mibWrapper_getTableEntryNumByOidMeId(UINT16 oidMe, UINT32 meInst,
  UINT16 taOid);

CmsRet mibWrapper_getAttrValueBool(UINT16 oidMe, UINT32 meInst,
  char *attrNameP, UBOOL8 *valueP);
CmsRet mibWrapper_getAttrValueInt(UINT16 oidMe, UINT32 meInst,
  char *attrNameP, UINT32 *valueP);
CmsRet mibWrapper_getAttrValueOctetStr(UINT16 oidMe, UINT32 meInst,
  char *attrNameP, char **valuePP, UINT32 *lenP);

CmsRet mibWrapper_setAttrValueBool(UINT16 oidMe, UINT32 meInst,
  char *attrNameP, UBOOL8 value);
CmsRet mibWrapper_setAttrValueInt(UINT16 oidMe, UINT32 meInst,
  char *attrNameP, UINT32 value);
CmsRet mibWrapper_setAttrValueOctetStr(UINT16 oidMe, UINT32 meInst,
  char *attrNameP, char *valueP, UINT32 len);

CmsRet mibWrapper_addObjDataByOidMeId(UINT16 oid, UINT32 meInst,
  UINT32 setFlags, UpdateOmciObjFunc updateObjFunc, void *updateDataP);

UINT32 mibWrapper_getTaEntryWriteSeq(const void *objP, UINT32 fallbackIdx);

/* Do not use the following APIs in the new code. */

CmsRet mibWrapper_addObj(UINT16 oid, InstanceInfo *iiMeP, void **objPP);
CmsRet mibWrapper_getObj(UINT16 oid, InstanceInfo *iiMeP, void **objPP);
CmsRet mibWrapper_deleteObj(UINT16 oid, InstanceInfo *iiMeP);
CmsRet mibWrapper_deleteObjNoRclCb(UINT16 oid, InstanceInfo *iiMeP);
void mibWrapper_copyInstanceInfoStack(InstanceInfo *iiP,
  const InstanceIdStack *iidStackP);
CmsRet mibWrapper_getMeIdByTableAttr(UINT16 oidTa, InstanceIdStack *iidTaP,
  UINT16 oidMe, UINT32 *meInstP);

void mibWrapper_setSingleTableEntry(UINT16 taOid, UINT16 meInst,
  InstanceInfo *iiMeP, OmciEntryAction action, char *singleHexStrP,
  UINT32 hexStrLen, UINT32 keyOffset, UINT16 keyLen);
void mibWrapper_traverseTableAttrEntry(UINT16 oidTa, InstanceInfo *iiMeP,
  TravCmpFunc cmpFunc, TravActFunc actFunc, void *ctxP);
UBOOL8 mibWrapper_getTableAttrEntryByTravComp(UINT16 oidTa,
  InstanceInfo *iiMeP, TravCmpFunc cmpFunc, void *ctxP,
  void **objTaPP, InstanceInfo *iiTaP);
void mibWrapper_clearAllTableAttrEntries(UINT16 oidTa, InstanceInfo *iiMeP);

/* Debug functions. */

UINT32 mibWrapper_debugGetReadAccessCounter(void);


#endif /* _OMCIMIB_WRAP_H_ */
