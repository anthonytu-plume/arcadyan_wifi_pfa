/***********************************************************************
 *
 *  Copyright (c) 2018 Broadcom
 *  All Rights Reserved
 *
<:label-BRCM:2018:proprietary:omcid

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
*      OMCI header file for OMCI SDK (OS) API.
*
*****************************************************************************/

#ifndef _OMCISDK_API_H_
#define _OMCISDK_API_H_

/* ---- Include Files ----------------------------------------------------- */

#include "omcisdk_dts.h"
#include "omcicmn_defs.h"
#include "omcimib_dts.h"
#include "omci_dm_defs.h"
#include "omciobj_defs.h"
#include "omcime_defs.h"


/* ---- Constants and Types ----------------------------------------------- */

typedef struct
{
    UINT32 promiscMode;
    UINT32 debugFlags;
    UINT32 omccVersion;
    UINT8 mibDataSync;
} ProtoHandlerCfg;

typedef void (*OMCI_CRYPTO_HASH_CALLBACK)(UINT32 algo, UINT8 *key,
  UINT8 *dataIn, UINT32 lenIn, UINT8 *dataOut, UINT32 lenOut);
typedef void (*OMCI_SEND_AVC_CALLBACK)(UINT16 oid, UINT16 meId,
  UINT8 attrNum, va_list ap);

typedef struct
{
    OMCI_CRYPTO_HASH_CALLBACK hashFunc;
    OMCI_SEND_AVC_CALLBACK sendAvcFunc;
} OmciMeCbFuncs;

typedef struct
{
    UINT32 paramNum;
    UINT32 objSize;
    UINT32 extSize;
    OmciParamExtInfo_t paramInfo[OMCI_ME_ATTR_COUNT_MAX + 1];
    void *objP;
    void *extP;
} OmciMeObjData;


/* ---- Macro API definitions --------------------------------------------- */


/* ---- Variable Externs -------------------------------------------------- */


/* ---- Function Prototypes ----------------------------------------------- */

/* APIs for common operations. */
CmsRet osapi_initSdk(ProtoHandlerCfg *omciHandlerCfgP);
CmsRet osapi_terminateSdk(void);
CmsRet osapi_start(void);
CmsRet osapi_mibreset(void);
void osapi_handleModelPath(void);
CmsRet osapi_handleIgmpReq(OmciIgmpMsgBody *msgP, UINT32 *mcastVlanP);
void osapi_registerOmciMeCallbacks(OmciMeCbFuncs *cbFuncsP);
void osapi_setOmciDebugInfo(UINT32 info);
CmsRet osapi_handleWanServiceStatusUpdate(OmciServiceMsgBody *serviceP);
CmsRet osapi_handlePonLinkStatusUpdate(UBOOL8 curPonLinkUp,
  UBOOL8 *newPonLinkUpP);

#ifdef DMP_X_BROADCOM_COM_GPON_ETHFLOW_1
/* APIs for EthFlows. */
UINT32 osapi_getOmciL2EthFlows(OmciEthFlows *ethFlowsP);
#endif /* DMP_X_BROADCOM_COM_GPON_ETHFLOW_1 */

/* APIs for table attribute operations. */
/* Caller is responsible for freeing the buffer via osapi_freeMeTableAttr(). */
CmsRet osapi_getMeTableAttrWholeLocked(OmciOidMeId *oidMeIdP, UINT16 oidTa,
  OmciTableAttrInfo_t *tableInfoP, void **tablePP, UINT32 *tableSizeP);
void osapi_freeMeTableAttr(void *tableP);
CmsRet osapi_setMeTableAttrLocked(OmciOidMeId *oidMeIdP, UINT16 oidTa,
  void *meObjP);
CmsRet osapi_updateMeTableAttrLocked(UINT16 oid, UINT32 meId,
  UINT16 oidTa, OmciEntryAction action, UINT8 *entryP, UINT32 entryLen,
  UINT32 keyOffset, UINT16 keyLen);
void osapi_setPmModeLocked(OmciPmGetType pmMode);

/* APIs for IPC-based OMCI MIB schema retrieval. */
CmsRet osapi_getMeList(OmciObjKey **objectInfoListPP, SINT32 *entryNumP);
CmsRet osapi_getParamInfo(UINT16 oid, OmciParamInfo_t
  **paramInfoListPP, SINT32 *entryNumP);

/* APIs for IPC-based OMCI MIB object retrieval. */
UBOOL8 osapi_getOmciMe(OmciObjOpCode opCode, MdmObjectId oid, UINT32 meId,
  OmciMeObjData *objDataP);

/* Debug API. */
void osapi_debugDumpInfo(UINT32 flag);
void osapi_debugDumpMeSchema(UINT16 meClass);
CmsRet osapi_debugSetAttrValueBool(UINT16 meClass, UINT16 meInst,
  char *attrNameP, UBOOL8 value);
CmsRet osapi_debugSetAttrValueInt(UINT16 meClass,  UINT16 meInst,
  char *attrNameP, UINT32 value);
CmsRet osapi_debugSetAttrValueOctetStr(UINT16 meClass, UINT16 meInst,
  char *attrNameP, char *valueP, UINT32 len);
CmsRet osapi_debugSetSchemaAttrDefaultValue(UINT16 meClass, char *attrNameP,
  char *strValP);
CmsRet osapi_debugProcReq(OmciDebugData *debugDataP);
CmsRet osapi_debugGetPsk(UINT8 *pskBufP);
void osapi_debugRunUnitTest(char *testNameP);

/* APIs used by Performance Monitoring module. */
void osapi_getOnuInvData(OnuInvData *onuInvDataP);
UBOOL8 osapi_setArcByOidMeId(UINT16 oid, UINT16 meId, UBOOL8 arcMode);
CmsRet osapi_setGemEncryptionState(UINT32 gemPortId, UINT32 state);
CmsRet osapi_updateOmciObjStatus(void *objP);
UBOOL8 osapi_getOmciObj(UINT16 oid, UINT16 meId, void **objPP);
CmsRet osapi_getPhyPortIndexFromMeId(UINT16 oid, UINT16 meId,
  UINT32 *portIdxP, UINT8 *tpTypeP);

/* APIs for Insights. */
/* Caller is responsible for freeing the buffer via osapi_freeInsights(). */
CmsRet osapi_getInsights(char **bufPP, UINT32 *lenP);
void osapi_freeInsights(char *bufP);

/* APIs for PAL performance measurement. */
void osapi_perfReset(void);
void osapi_perfLog(void);


#endif /* _OMCISDK_API_H_ */
