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
*      OMCI header file for the OMCI MIB Data-Tree (DT) backend
*      lower-level implementation.
*
*****************************************************************************/

#ifndef _OMCIMIB_DT_H_
#define _OMCIMIB_DT_H_


/* ---- Include Files ----------------------------------------------------- */

#include "os_defs.h"
#include "bcm_retcodes.h"


/* ---- Constants and Types ----------------------------------------------- */

/*
 * Maximum allowed hex-string length for a single table attribute entry.
 * Exposed here so that omci_mib_wrap_dt.c can assert it equals
 * OMCI_ENTRY_SIZE_64 from omciattr_defs.h at compile time.
 * The DT backend implementation avoids including omciattr_defs.h
 * directly; the equivalence is enforced by the _Static_assert in
 * omci_mib_wrap_dt.c instead.
 */
#define MIBLL_MAX_ENTRY_HEXSTR_LEN  64

typedef UBOOL8 (*MeCmpFunc)(void *objP, void *ctxP);
typedef UBOOL8 (*MeActFunc)(void *objP, void *ctxP);
typedef UBOOL8 (*MeOidActFunc)(UINT16 oid, void *ctxP);
typedef void (*MeObjFreeFunc)(void **objPP);
typedef void (*MeObjDumpFunc)(void *objP);
typedef void (*MeTaDumpFunc)(UINT16 taOid, void *bufP, UINT32 bufSize,
  UINT16 count, UINT16 hexStrLen);
typedef char *(*MeGetTaNameFunc)(UINT16 meOid, UINT16 taOid);

typedef struct
{
    MeObjDumpFunc dumpObjFunc;
    MeTaDumpFunc dumpTaFunc;
    MeObjFreeFunc freeObjFunc;
    MeGetTaNameFunc getTaNameFunc;
} MibUsrCtx;

typedef struct
{
    MeActFunc usrAction;
    UINT32 accessFlags;
    UBOOL8 isMibReset;
    void *usrDataP;
} MeObjUsrCtx;

typedef UBOOL8 (*TaCmpFunc)(void *objP, void *ctxP);
typedef UBOOL8 (*TaActFunc)(void *objP, void *ctxP);
typedef int (*TaKeyCmpFunc)(const void *s1, const void *s2);

typedef struct
{
    UINT16 taOid;
    UINT16 hexStrLen;
    UINT16 keyOffset;
    UINT16 keyLen;
    TaKeyCmpFunc cmpFunc;
} OmciTaKeyInfo;

/*
 * Thin wrapper passed by mibLL_traverseTaEntries to each MeCmpFunc /
 * MeActFunc callback. Carries the raw hex-string pointer together with
 * entryId so that callers can recover insertion (write) order when needed.
 */
typedef struct
{
    HEXBINARY entry;
    UINT32 entryId;
} OmciTaEntryRef;


/* ---- Macro API definitions --------------------------------------------- */

/*
 * Sentinel ME instance value for mibLL_getNextMeObj() meaning
 * "no current instance — return the first instance of meOid".
 * 0x10000 is intentionally out of the UINT16 ME ID range (0-0xffff)
 * so that it cannot collide with any valid ME ID, including 0xffff
 * which some OLTs legitimately use (ALLOW_MEID_FFFF workaround).
 * Same value as OMCI_MEID_ALL in omcicmn_defs.h; kept as a literal
 * so omcimib_dt.h remains self-contained for binary distribution.
 */
#define MIBLL_INVALID_MEID  0x10000U


/* ---- Function Prototypes ----------------------------------------------- */

/* OMCI MIB related functions. */

void mibLL_init(MibUsrCtx *ctxP);
void mibLL_clean(void);
void mibLL_exit(void);

/* OMCI ME related functions. */

BcmRet mibLL_insertMeObj(UINT16 meOid, UINT16 meInst, void *meObjP);
BcmRet mibLL_deleteMeObj(UINT16 meOid, UINT16 meInst);
BcmRet mibLL_setMeObj(UINT16 meOid, UINT16 meInst, void *meObjP);
BcmRet mibLL_getMeObj(UINT16 meOid, UINT16 meInst, void **meObjPP);
UBOOL8 mibLL_getMeObjByTravCmp(UINT16 meOid, MeCmpFunc cmpFunc,
  void *ctxP, void **meObjPP);
void mibLL_traverseMeObjs(MeCmpFunc cmpFunc, MeActFunc actFunc,
  void *ctxP);
void mibLL_traverseMeObjsByOid(UINT16 meOid, MeCmpFunc cmpFunc,
  MeActFunc actFunc, void *ctxP);
void mibLL_dumpMib(void);

/* Extended OMCI ME functions. */

BcmRet mibLL_deleteMeObjsByOid(UINT16 meOid, MeObjUsrCtx *ctxP);

/*
 * Get the next ME object after (meOid, meInst) in ascending key order.
 * Pass meInst == MIBLL_INVALID_MEID (0x10000) to get the first instance.
 * On success (TRUE): *meObjPP is set to the stored object pointer (no copy),
 * and *nextMeInstP is set to the found instance's meId.
 * Caller must NOT free *meObjPP; it points into the MIB tree.
 */
UBOOL8 mibLL_getNextMeObj(UINT16 meOid, UINT32 meInst,
  void **meObjPP, UINT16 *nextMeInstP);

/*
 * Traverse unique OIDs present in the MIB. actFunc is called once per OID.
 * Traversal stops if actFunc returns FALSE.
 */
void mibLL_traverseUniqueOids(MeOidActFunc actFunc, void *ctxP);

/* OMCI table attribute related functions. */

BcmRet mibLL_setTaEntry(UINT16 meOid, UINT16 meInst, UINT16 taOid,
  char *hexStrP, UINT16 hexStrLen, UINT16 keyStrOffset, UINT16 keyStrLen);
BcmRet mibLL_removeTaEntry(UINT16 meOid, UINT16 meInst, UINT16 taOid,
  char *hexStrP, UINT16 hexStrLen, UINT16 keyStrOffset, UINT16 keyStrLen);
void mibLL_traverseTaEntries(UINT16 meOid, UINT16 meInst, UINT16 taOid,
  MeCmpFunc cmpFunc, void *cmpCtxP, MeActFunc actFunc, void *actCtxP);
void mibLL_clearAllTaEntries(UINT16 meOid, UINT16 meInst, UINT16 taOid);

/* Debug. */
void mibLL_dumpTaEntries(UINT16 meOid, UINT16 meInst, UINT16 taOid);


#endif /* _OMCIMIB_DT_H_ */
