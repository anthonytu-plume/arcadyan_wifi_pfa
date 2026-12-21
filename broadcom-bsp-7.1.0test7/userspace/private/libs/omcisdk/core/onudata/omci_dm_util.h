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

#ifndef _RUT_DM_UTIL_H_
#define _RUT_DM_UTIL_H_

/* ---- Include Files ----------------------------------------------------- */

#include "omcisdk_dts.h"
#include "omci_objectid.h"
#include "omci_object.h"
#include "omciobj_defs.h"
#include "omcicmn_defs.h"
#include "omcicust_defs.h"
#include "omci_dm_res.h"
#include "rut_mib_vlan.h"
#include "omcisdk_api.h"


/* ---- Constants and Types ----------------------------------------------- */

typedef CmsRet (*OMCI_GET_VIFNAMES_CALLBACK)(OmciIfEndPt *endPtP,
  OmciAniUniVifNames *ifNamesP);

typedef struct
{
    OMCI_GET_VIFNAMES_CALLBACK getVifNamesCb;
} OmciMibUtilInitCfg;


/* ---- Macro API definitions --------------------------------------------- */

#define mibUtil_getCurServiceInfo(gemMeId, uniOid, uniMeId, svcInfoP) \
  mibUtil_getGemUniPairInfo(gemMeId, uniOid, uniMeId, \
  (OmciDmGemUniPairInfo*)svcInfoP)

#define getGemPortType(b, m) (broadcast ? OMCI_SERVICE_BROADCAST : \
  (multicast ? OMCI_SERVICE_MULTICAST : OMCI_SERVICE_UNICAST))

#define initPbitsArray(pbits) \
{ \
    UINT32 p; \
    for (p = OMCI_FILTER_PRIO_MIN; p <= OMCI_FILTER_PRIO_MAX; p++) \
    { \
        pbits[p] = OMCI_FILTER_PRIO_NONE; \
    }\
}


/* ---- Variable Externs -------------------------------------------------- */


/* ---- Function Prototypes ----------------------------------------------- */

void mibUtil_init(OmciMibUtilInitCfg *initCfgP);
void mibUtil_reset(void);

/* Linker/linked APIs. */
CmsRet mibUtil_findLinkedMe(const OmciObjKey *linkerObjKeyP,
  OmciObjKey *linkedObjKeyP);

/* MIB reset state. */
void mibUtil_setOmciMibResetState(UBOOL8 state);
UBOOL8 mibUtil_getOmciMibResetState(void);

/* UNI related APIs. */
void mibUtil_macBpCfgDataSetUniConfigState(UINT8 type, UINT32 mePointer);
void mibUtil_extVlanSetUniConfigState(UINT8 tpType, UINT32 tpPointer);
UBOOL8 mibUtil_getUniEntryNewOmciConfigState(UINT16 uniOid, UINT16 uniMeId);
void mibUtil_clearConfigState(void);

CmsRet mibUtil_getBridgeOidMeIdFromUniMeId(UINT16 uniOid, UINT32 uniMeId,
  UINT32 *brgMapperOidP, UINT32 *brgMapperMeIdP);
CmsRet mibUtil_getBridgePortMeIdFromUniMeId(UINT16 uniOid, UINT32 uniMeId,
  UINT32 *bpcdMeIdP);
CmsRet mibUtil_getExtVlanOperMeIdFromUniMeId(UINT16 uniOid, UINT32 uniMeId,
  UINT32 *extVlanMeIdP);
CmsRet mibUtil_getVlanOperMeIdFromUniMeId(UINT16 uniOid, UINT32 uniMeId,
  UINT32 *vlanMeIdP);
CmsRet mibUtil_getDscpToPbitFromUniMeId(UINT16 uniOid, UINT32 uniMeId,
  OmciDscpPbitMappingInfo_t *dscpToPbit);

CmsRet mibUtil_getEnetIndex(UINT16 meId, UINT32 *portIdxP);
CmsRet mibUtil_getVirtIntfMeId(UINT16 *uniOidP, UINT16 *uniMeIdP);
CmsRet mibUtil_getUniPhyInfo(UINT16 uniOid, UINT32 uniMeId,
  OmciPhyInfo_t *phyInfoP);
CmsRet mibUtil_getUniDsMcastTciInfo(UINT16 uniOid, UINT32 uniMeId,
  UINT16 bridgeOid, UINT32 bridgeMeId, OmciDsMcastTciInfo_t *dsMcastTciP);
void mibUtil_removeAllUniEntries(void);

UBOOL8 mibUtil_getUniLinkedMes(UINT16 uniOid, UINT16 uniMeId, UINT16 *mapperMeIdP,
  UINT16 *bpcdMeIdP, UINT16 *mbspMeIdP, UINT16 *extVlanMeIdP, UINT16 *vlanMeIdP);
UBOOL8 mibUtil_getGemLinkedMes(UINT16 gemMeId, UINT16 *inMbspMeIdP,
  UINT16 *iwtpMeIdP, UINT16 *miwtpMeIdP, UINT16 *mapperMeIdP,
  UINT16 *bpcdMeIdP, UINT16 *mbspMeIdP);

/* Data model updating APIs. */
void mibUtil_updateMacBridgePortConfigData(const MacBridgePortConfigDataObject
  *obj, OmciObjectAction action, UBOOL8 postPathFlag);
void mibUtil_updateVlanTaggingFilterData(const VlanTaggingFilterDataObject
  *obj, OmciObjectAction action, UBOOL8 postPathFlag);

/* ANI related APIs. */
UBOOL8 mibUtil_isGemPortMulticast(UINT16 gemMeId);
UBOOL8 mibUtil_isGemPortBroadcast(UINT16 gemMeId);
CmsRet mibUtil_getGemIndexFromGemPort(UINT16 gemMeId, UINT32 *gemIdxP);
CmsRet mibUtil_getGemIndexFromGemIwtp(UINT16 oid, UINT16 meId, UINT32 *gemIdxP);
CmsRet mibUtil_getGemIndexFromMapper(UINT16 mapperMeId, UINT32 *gemIdxP);
CmsRet mibUtil_getPbitsFromGemPort(UINT16 gemMeId, UINT8 *pbits,
  UINT32 *mapperMeIdP);
CmsRet mibUtil_getVlanFilterFromGem(UINT16 gemMeId, UINT16 bridgeMeId,
  void **objP);
CmsRet mibUtil_getDscpToPbitFromGemPort(UINT16 gemMeId,
  OmciDscpPbitMappingInfo_t *dscpToPbitP);

CmsRet mibUtil_getQidFromGemPortIndex(UINT32 gemIdx, OmciFLowDirection dir,
  UINT16 *pQIdP);
CmsRet mibUtil_getUsQidFromGemPort(UINT16 gemMeId, UINT32 *usQIdP);

UINT32 mibUtil_getGemBrgList(UINT32 gemMeId, OmciBrgInfoList *brgListP);
UBOOL8 mibUtil_getGemUniPairInfo(UINT32 gemMeId, UINT16 uniOid,
  UINT32 uniMeId, OmciDmGemUniPairInfo *gemUniPairInfoP);
UBOOL8 mibUtil_isBrgLinkedWithAnyGem(OmciObjKey *brgObKeyP);

/* MAC bridge port related APIs. */
CmsRet mibUtil_getPhyPortIndexFromMacBpcd(UINT16 bpcdMeId, UINT8 *tpType,
  OmciPhyType *phyTypeP, UINT32 *portIdxP);
CmsRet mibUtil_getBridgeNameFromBrgMapperMeId(UINT16 brgMapperOid,
  UINT32 brgMapperMeId, char bridgeNameP[], int *bridgeIdxP);

/* QoS related APIs. */
CmsRet mibUtil_getQidFromPriorityQueue(UINT16 pQMeId, UINT16 *pQIdP,
  PriorityQueueObject **pqObjPP);

/* Ethernet service related APIs. */
CmsRet mibUtil_buildEthServiceModelUniInfo(UINT16 uniOid, UINT32 uniMeId,
  OmciUniInfo_t *uniInfoP);
CmsRet mibUtil_buildEthServiceModelAniInfo(const GemPortNetworkCtpObject *gemObjP,
  UINT16 uniOid, UINT32 uniMeId, OmciGemRelatedMeIdList_t *gemMeIdListP,
  OmciUniRelatedMeIdList_t *uniMeIdListP, OmciPhyInfo_t *aniPortP,
  OmciAniInfo_t *aniInfoP);

/* Misc. */
UBOOL8 mibUtil_isAllocIdInitValue(UINT16 allocId);
UINT16 mibUtil_getMapperIwtpEntry(const MapperServiceProfileObject *objP,
  UINT32 idx);
void mibUtil_setMapperIwtpEntry(const MapperServiceProfileObject *objP,
  UINT32 idx, UINT16 val);


#endif /* _RUT_DM_UTIL_H_ */
