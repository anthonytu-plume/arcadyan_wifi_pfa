/***********************************************************************
 *
 *  Copyright (c) 2022 Broadcom
 *  All Rights Reserved
 *
<:label-BRCM:2022:proprietary:omcid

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
*      OMCI MiddleWare Lower Layer API (MWLL) header file.
*
*      An OMCI MWLL API performs the mapping from OMCI-oriented objects and
*      operations (as input from OMCI MWHL) to the OMCI PAL/SAL API. Note
*      it does not update an OMCI object (except itself in a Get Service
*      function), nor look up the OMCI MIB.
*
*      A typical MWLL API function includes the following steps:
*      - Construct resource id/parameters required by OMCI PAL/SAL/PM API.
*      - Invoke OMCI PAL/SAL/PM API to configure underlying resources.
*
*      There are two types of OMCI MWLL API - service API and utility API.
*      - A service API for an object is triggered by the OMCI CRUD operations
*        on that object itself. The API format is:
*
*        mwLL_{Obj}_{Action}(iObjInfoP, contextP);

*      - A utility API for an object (say Object A) can be triggered by the
*        OMCI CRUD operations for attributes (say attr #1, #2, ...) on an
*        associated/linked object (say Object B), but has impact to
*        underlying resources owned by Object A. Note those attributes #1,
*        #2, ... are defined in Object B in G.988.
*        A utility API uses Object A just as a reference identifier,
*        the API format is:
*
*        mwLL_{Action}{Obj}{Param}(rObjKeyP, contextP);
*
*     APIs in this file are organized according to G.988 Clause 9.
*
*****************************************************************************/

#ifndef _OMCIMWLL_API_H
#define _OMCIMWLL_API_H


/* ---- Include Files ----------------------------------------------------- */

#include "omcimw_defs.h"
#include "omcimwll_flow.h"
#include "omcimwll_pmapi.h"
#include "omcimwll_voiceapi.h"


/* ---- Constants and Types ----------------------------------------------- */


/* ---- Macro API definitions --------------------------------------------- */

#define setTcontAdminState(_tcontId, _adminState) \
{ \
    OwPalResourceId _rcId = {0}; \
    OwPalUpdateGponParams _params = {0}; \
  \
    setTcontRcId(_rcId, (_tcontId)); \
    _params.adminMode = (_adminState); \
    (void)_owpal_updateGpon(OWPAL_UPDTGPON_TCONTADMINMODE, &_rcId, &_params); \
}

#define setGemPortAdminState(_portId, _adminState) \
{ \
    OwPalResourceId _rcId = {0}; \
    OwPalUpdateGponParams _params = {0}; \
  \
    setGemRcId(_rcId, (_portId)); \
    _params.adminMode = (_adminState); \
    (void)_owpal_updateGpon(OWPAL_UPDTGPON_GEMADMINMODE, &_rcId, &_params); \
}


/* ---- Variable Externs -------------------------------------------------- */


/* ---- Function Prototypes ----------------------------------------------- */

/* Equipment utility. */

BcmRet mwLL_getOnuInitSysCfg(OmciObjKey *rObjKeyP,
  OmciOnuInitSysCfgContext *ctxP);

/* Equipment service. */

BcmRet mwLL_dynamicPowerMgmtObj_set(OmciMwObjInfo *iObjInfoP,
  OmciGenUpdateContext *ctxP);

/* ANI & TM utility. */

BcmRet mwLL_handleAniGLinkStatusUpdate(OmciObjKey *rObjKeyP,
  OmciAniGLinkStatusContext *ctxP);

BcmRet mwLL_configGemPortNetworkCtpTcont(OmciObjKey *rObjKeyP,
  OmciTcontUpdateContext *ctxP);

BcmRet mwLL_configPriorityQueueUs(OmciObjKey *rObjKeyP,
  OmciPQUpdateContext *ctxP);
BcmRet mwLL_configMultiPriorityQueuesUs(OmciObjKey *rObjKeyArrayP,
  OmciPQUpdateContext *ctxArrayP, UINT8 numQueues);
BcmRet mwLL_deletePriorityQueueUs(OmciObjKey *rObjKeyP,
  OmciUsPQDeleteContext *ctxP);

BcmRet mwLL_resetEthUniTm(OmciObjKey *rObjKeyP);
BcmRet mwLL_deconfigTcontAllocId(OmciObjKey *rObjKeyP);

/* ANI & TM service. */

BcmRet mwLL_aniGObj_set(OmciMwObjInfo *iObjInfoP,
  OmciGenUpdateContext *ctxP);
BcmRet mwLL_aniGObj_get(OmciMwObjInfo *iObjInfoP,
  OmciGenGetContext *ctxP);

BcmRet mwLL_gemPortNetworkCtpObj_create(OmciMwObjInfo *iObjInfoP,
  OmciGemPortUpdateContext *ctxP);
BcmRet mwLL_gemPortNetworkCtpObj_set(OmciMwObjInfo *iObjInfoP,
  OmciGemPortUpdateContext *ctxP);
BcmRet mwLL_gemPortNetworkCtpObj_delete(OmciMwObjInfo *iObjInfoP,
  OmciGemPortDeleteContext *ctxP);
BcmRet mwLL_gemPortNetworkCtpObj_get(OmciMwObjInfo *iObjInfoP,
  OmciGenGetContext *ctxP);

BcmRet mwLL_mcastGemIwtpObj_create(OmciMwObjInfo *iObjInfoP,
  OmciMBcastGemPortUpdateContext *ctxP);
BcmRet mwLL_mcastGemIwtpObj_set(OmciMwObjInfo *iObjInfoP,
  OmciMBcastGemPortUpdateContext *ctxP);
BcmRet mwLL_mcastGemIwtpObj_delete(OmciMwObjInfo *iObjInfoP,
  OmciMBcastGemPortUpdateContext *ctxP);

BcmRet mwLL_tContObj_set(OmciMwObjInfo *iObjInfoP,
  OmciGenUpdateContext *ctxP);

BcmRet mwLL_priorityQueueObj_set(OmciMwObjInfo *iObjInfoP,
  OmciPQUpdateContext *ctxP);

/* L2 Data utility. */

/* L2 Data service. */

BcmRet mwLL_macBridgeServiceProfileObj_create(OmciMwObjInfo *iObjInfoP,
  OmciGenUpdateContext *ctxP);
BcmRet mwLL_macBridgeServiceProfileObj_set(OmciMwObjInfo *iObjInfoP,
  OmciGenUpdateContext *ctxP);
BcmRet mwLL_macBridgeServiceProfileObj_delete(OmciMwObjInfo *iObjInfoP,
  OmciGenUpdateContext *ctxP);

BcmRet mwLL_macBridgePortConfigDataObj_create(OmciMwObjInfo *iObjInfoP,
  OmciMacBrgUpdateContext *ctxP);
BcmRet mwLL_macBridgePortConfigDataObj_set(OmciMwObjInfo *iObjInfoP,
  OmciMacBrgUpdateContext *ctxP);
BcmRet mwLL_macBridgePortConfigDataObj_delete(OmciMwObjInfo *iObjInfoP,
  OmciMacBrgUpdateContext *ctxP);

BcmRet mwLL_mapperServiceProfileObj_create(OmciMwObjInfo *iObjInfoP,
  OmciGenUpdateContext *ctxP);
BcmRet mwLL_mapperServiceProfileObj_delete(OmciMwObjInfo *iObjInfoP,
  OmciGenUpdateContext *ctxP);

BcmRet mwLL_dot1XPortExtPkgObj_set(OmciMwObjInfo *iObjInfoP,
  OmciGenUpdateContext *ctxP);
BcmRet mwLL_dot1XPortExtPkgObj_get(OmciMwObjInfo *iObjInfoP,
  OmciGenGetContext *ctxP);

/* L3 Data utility. */

BcmRet mwLL_startStopIpHostConfigDataDhcpClient(OmciObjKey *rObjKeyP,
  OmciIpv4HostUpdateContext *ctxP);
BcmRet mwLL_startStopIpv6HostConfigDataDhcpClient(OmciObjKey *rObjKeyP,
  OmciIpv6HostUpdateContext *ctxP);
BcmRet mwLL_configIpHostConfigDataTcpUdpTosRules(OmciObjKey *rObjKeyP,
  OmciTcpUdpUpdateContext *ctxP);
BcmRet mwLL_configTr069MgmtServerAcsNetAddr(OmciObjKey *rObjKeyP,
  OmciAcsNetAddrUpdateContext *ctxP);

/* L3 Data service. */

BcmRet mwLL_ipHostConfigDataObj_create(OmciMwObjInfo *iObjInfoP,
  OmciIpv4HostUpdateContext *ctxP);
BcmRet mwLL_ipHostConfigDataObj_set(OmciMwObjInfo *iObjInfoP,
  OmciIpv4HostUpdateContext *ctxP);
BcmRet mwLL_ipHostConfigDataObj_delete(OmciMwObjInfo *iObjInfoP,
  OmciIpv4HostUpdateContext *ctxP);
BcmRet mwLL_ipv6HostConfigDataObj_create(OmciMwObjInfo *iObjInfoP,
  OmciIpv6HostUpdateContext *ctxP);
BcmRet mwLL_ipv6HostConfigDataObj_set(OmciMwObjInfo *iObjInfoP,
  OmciIpv6HostUpdateContext *ctxP);
BcmRet mwLL_ipv6HostConfigDataObj_delete(OmciMwObjInfo *iObjInfoP,
  OmciIpv6HostUpdateContext *ctxP);

/* Ethernet utility. */

BcmRet mwLL_configPptpEthUniAdminState(OmciObjKey *rObjKeyP,
  OmciPptpEthUniUpdateContext *ctxP);
BcmRet mwLL_configPptpEthUniShaping(OmciObjKey *rObjKeyP,
  OmciTdUpdateContext *ctxP);
BcmRet mwLL_handleVeipAniGLinkStatusUpdate(OmciObjKey *rObjKeyP,
  OmciAniGLinkStatusContext *ctxP);
BcmRet mwLL_handleVeipWanServiceStatusUpdate(OmciObjKey *rObjKeyP,
  OmciServiceMsgBody *ctxP);
BcmRet mwLL_configVeipRgService(OmciObjKey *rObjKeyP,
  OmciVeipRgUpdateContext *ctxP);
BcmRet mwLL_deleteVeipRgSvcByGemObj(OmciObjKey *rObjKeyP,
  OmciVeipRgUpdateContext *ctxP);

/* Ethernet service. */

BcmRet mwLL_pptpEthernetUniObj_set(OmciMwObjInfo *iObjInfoP,
  OmciPptpEthUniUpdateContext *ctxP);
BcmRet mwLL_pptpEthernetUniObj_get(OmciMwObjInfo *iObjInfoP,
  OmciGenGetContext *ctxP);
BcmRet mwLL_pptpEthernetUniObj_delete(OmciMwObjInfo *iObjInfoP,
  OmciGenUpdateContext *ctxP);

BcmRet mwLL_veipObj_create(OmciMwObjInfo *iObjInfoP,
  OmciGenUpdateContext *ctxP);
BcmRet mwLL_veipObj_set(OmciMwObjInfo *iObjInfoP,
  OmciGenUpdateContext *ctxP);
BcmRet mwLL_veipObj_delete(OmciMwObjInfo *iObjInfoP,
  OmciGenUpdateContext *ctxP);

/* General utility. */

BcmRet mwLL_configUniMacLearning(OmciObjKey *rObjKeyP,
  OmciMacBrgUpdateContext *ctxP);
BcmRet mwLL_getUniBridgeTable(OmciObjKey *rObjKeyP,
  OmciMacBrgGetContext *ctxP);
BcmRet mwLL_configUniMcastCfg(OmciObjKey *rObjKeyP,
  OmciMcastCfgUpdateContext *ctxP);
BcmRet mwLL_getUniCurMcastBw(OmciObjKey *rObjKeyP,
  OmciGenGetContext *ctxP);
BcmRet mwLL_addUniMcastAclEntry(OmciObjKey *rObjKeyP,
  OmciMcastAclEntryUpdateContext *ctxP);
BcmRet mwLL_deleteUniMcastAclEntry(OmciObjKey *rObjKeyP,
  OmciMcastAclEntryUpdateContext *ctxP);

/* General service. */

BcmRet mwLL_oltGObj_set(OmciMwObjInfo *iObjInfoP,
  OmciGenUpdateContext *ctxP);
BcmRet mwLL_onuRemoteDebugObj_set(OmciMwObjInfo *iObjInfoP,
  OmciGenUpdateContext *ctxP);

BcmRet mwLL_tr069MgmtServerObj_create(OmciMwObjInfo *iObjInfoP,
  OmciGenUpdateContext *ctxP);
BcmRet mwLL_tr069MgmtServerObj_set(OmciMwObjInfo *iObjInfoP,
  OmciGenUpdateContext *ctxP);
BcmRet mwLL_tr069MgmtServerObj_delete(OmciMwObjInfo *iObjInfoP,
  OmciGenUpdateContext *ctxP);

/* Misc. utility. */

/* Misc. service. */

BcmRet mwLL_escObj_set(OmciMwObjInfo *iObjInfoP,
  OmciEscUpdateContext *ctxP);

/*
 * Utility functions that do not belong to the above. They may not
 * exactly follow the mwLL utility/service API naming convention.
 */

BcmRet mwLL_preinit(OmicMwInitCfg *initCfgP);
BcmRet mwLL_init(OmciMwInitPhase initPhase);
BcmRet mwLL_start(void);
BcmRet mwLL_exit(void);
BcmRet mwLL_mibreset(void);
BcmRet mwLL_getOnuRunTimeSysCfg(OmciInitSysCfg *sysCfgP);
BcmRet mwLL_populateDfltMibData(OmciDfltMibDataContext *ctxP);

BcmRet mwLL_getAniUniVifNames(OmciIfEndPt *endPtP,
  OmciAniUniVifNames *ctxP);
void mwLL_doSystemAction(char *taskP, char *cmdP);

void mwLL_execDebugCmds(void);


#endif /* _OMCIMWLL_API_H */
