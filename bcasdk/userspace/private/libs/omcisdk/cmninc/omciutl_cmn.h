/***********************************************************************
 *
 *  Copyright (c) 2017 Broadcom
 *  All Rights Reserved
 *
<:label-BRCM:2017:proprietary:omcid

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
*      OMCI common utility APIs.
*      APIs in this file may be used by an external process.
*
*****************************************************************************/

#ifndef _OMCIUTL_CMN_H_
#define _OMCIUTL_CMN_H_

/* ---- Include Files ----------------------------------------------------- */

#include "omcisdk_dts.h"
#include "omcimib_dts.h"
#include "omciobj_defs.h"
#include "omciutl_misc.h"
#include "omcime_defs.h"


/* ---- Constants and Types ----------------------------------------------- */

#define OMCI_CRC32_POLYNOMIAL 0x04c11db7L /* Standard CRC-32 ppolynomial */

#define omciUint32Delta(start, end, delta) \
  delta = ((UINT32)start > (UINT32)end) ? \
  (~(UINT32)start + (UINT32)end + 1) : ((UINT32)end - (UINT32)start);

typedef struct
{
   UINT16 mdmOid;
   UINT16 classId;
} OmciMdmOidClassId_t;

typedef struct
{
   char *name;
   UINT16 oid;
   UINT16 parentOid;
   UINT16 classId;
   UINT16 setByCreateMask;
} omciCreateObject_t;

typedef SINT32 (*OMCIMEINFO_CB)(UINT32 meClass, omciMeInfo_t *meInfoP,
  void *contextP);


/* ---- Macro API definitions --------------------------------------------- */

#define omciUtl_getOmciMsgName(mt) omciMsgName[mt]
#define omciUtl_freeMem(_b)  omciMem_free((_b))


/* ---- Variable Externs -------------------------------------------------- */

extern const char *omciMsgName[OMCI_PACKET_MT_MAX];


/* ---- Function Prototypes ----------------------------------------------- */

/* OMCI CRC related APIs. */
void omciUtl_initCrc32Table(void);
UINT32 omciUtl_getCrc32(UINT32 crcAccum, char *pBuf, UINT32 size);
void omciUtl_getCrc32Staged(UINT32 stage, UINT32 *crcAccumP, char *pBuf,
  UINT32 size);

/* OMCI schema related APIs. */
void omciUtl_initOmciSchema(void);
void omciUtl_exitOmciSchema(void);
void omciUtl_insertOmciSchema(OmciObjectInfo_t *objInfoP,
  OmciParamInfo_t *paramInfoP);
BcmRet omciUtl_getOmciSchemaParamsInfo(UINT16 oid,
  OmciParamInfo_t **paramInfoListPP, SINT32 *entryNumP);
char *omciUtl_getObjName(UINT16 oid);
UINT32 omciUtl_getObjSize(UINT16 oid);
BcmRet omciUtl_strToBool(char *strValP, UBOOL8 *valP);
BcmRet omciUtl_validateParamValStr(OmciParamInfo_t *paramInfoP, char *strValP);
BcmRet omciUtl_validateParamVal(OmciParamInfo_t *paramInfoP, void *inValP);
BcmRet omciUtl_getOmciSchemaAttrInfo(UINT16 oid, UINT32 paramIdx,
  OmciParamInfo_t *attrInfoP);
BcmRet omciUtl_getOmciSchemaAttrInfoByName(UINT16 oid, char *paramNameP,
  OmciParamInfo_t *attrInfoP);
BcmRet omciUtl_setOmciSchemaParamDefaultValue(UINT16 oid, char *paramNameP,
  char *defaultValueP);

void omciUtl_initMeInfoArrays(void);
omciCreateObject_t *omciUtl_getOmciMeCreateObj(UINT32 idx);
UINT32 omciUtl_getOmciMeCreateObjNum(void);
void omciUtl_dumpSupportedMes(void);
SINT8 omciUtl_getOmciMsgTypeByName(char *msgTypeP);
void omciUtl_dumpSupportedMsgTypes(void);
SINT32 omciUtl_getOmciMeClassByName(char *meNameP);
void omciUtl_classIdToOid(OmciMdmOidClassId_t *infoP);
void omciUtl_oidToClassId(OmciMdmOidClassId_t *infoP);
omciMeInfo_t *omciUtl_getOmciMeInfo(UINT16 meClass);
SINT32 omciUtl_traverseSupportedMeInfo(OMCIMEINFO_CB cbFunc, void *contextP);
char *omciUtl_getMeGroupName(UINT16 groupOid);
BcmRet omciUtl_getTableAttrInfo(UINT16 oid, UINT16 attrMask,
  OmciTableAttrInfo_t *tableInfoP);
BcmRet omciUtl_getTableAttrInfoByOid(UINT16 meOid, UINT16 taOid,
  OmciTableAttrInfo_t *tableInfoP);
BcmRet omciUtl_getTableAttrInfoByTaOid(UINT16 taOid,
  OmciTableAttrInfo_t *tableInfoP);
BcmRet omciUtl_bitPosToAttrPos(UINT16 bitPos);
BcmRet omciUtl_getMeFullPathByOidMeId(UINT16 oid, UINT32 meId,
  char **fullpathPP);
BcmRet omciUtl_getMeKeyByFullPath(char *fullpathP, UINT16 *oidP, UINT32 *meIdP);

/* OMCI IPC GET ME related APIs. */
UINT32 omciUtl_getObjExtSize(UINT8 *objP, OmciParamInfo_t *paramInfoListP,
  UINT32 paramNum);
void omciUtl_updateObjExtParam(OmciParamExtInfo_t *extInfoP, UINT8 *objP,
  UINT8 *extP, UINT32 paramNum);
void omciUtl_updateObjExt(OmciParamInfo_t *paramInfoListP,
  OmciParamExtInfo_t *extInfoListP, UINT8 *objP,
  UINT8 *extP, UINT32 paramNum);


#endif /* _OMCIUTL_CMN_H_ */
