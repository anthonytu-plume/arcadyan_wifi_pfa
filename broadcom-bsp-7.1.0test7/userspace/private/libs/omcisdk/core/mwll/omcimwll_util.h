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

#ifndef _OMCIMWLL_UTIL_H
#define _OMCIMWLL_UTIL_H


/* ---- Include Files ----------------------------------------------------- */

#include "owsvc_api.h"
#include "owrut_api.h"
#include "omcipal_api.h"
#include "omci_pm_api.h"
#include "omcimwll_pmutil.h"
#include "omcimwll_gponif.h"
#include "omci_cfg_lkup.h"
#include "omci_mib_init.h"
#include "omci_dm_util.h"
#include "omcimwll_api.h"


/* ---- Constants and Types ----------------------------------------------- */


/* ---- Macro API definitions --------------------------------------------- */

#define omciGetTcontIdxFromMeId omciInv_getTcontIdxFromMeId

#define setEthUniTmEndPtInfo(_portIdx, _endPtInfoP) \
do { \
    OmciInvEthPortInfo portInfo = {0}; \
 \
    memset((_endPtInfoP), 0x0, sizeof(OwPalTmEndPtInfo)); \
    (_endPtInfoP)->endPtType = OWPAL_TM_ENDPT_TYPE_UNI; \
    if (omciInv_getEthPortInfo((_portIdx), &portInfo) == TRUE) \
    { \
        (_endPtInfoP)->phyPort.phyType = OMCI_PHY_ETHERNET; \
        (_endPtInfoP)->phyPort.phyId = (_portIdx); \
    } \
    else \
    { \
        omciLog_error("No matching OMCI UNI port for port=%d", \
          (_portIdx)); \
    } \
} while (0)

/*
 * Get OMCI queue priority from a TM endpoint queue index.
 * maxQNum is the Maximum number of queues in the endpt.
 */
#define mapPQIdxToOmciPrio(_idx, _maxQNum, _omciPrio) \
do { \
    OwPalGetTmParams pgtParams = {0}; \
 \
    (_omciPrio) = (_idx); \
 \
    if (_owpal_getTm(OWPAL_GETTM_QUEUEMAP, NULL, &pgtParams) !=  \
      BCMRET_SUCCESS) \
    { \
        omciLog_error("_owpal_getTm(QUEUEMAP) failed"); \
    } \
    else \
    { \
        (_omciPrio) = (pgtParams.qidPrioMapScheme == QID_PRIO_MAP_Q0P7) ? \
          (_idx) : ((_maxQNum) - 1 - (_idx)); \
    } \
} while (0)

/*
 * The object deletion during OMCI MIB reset may trigger this function
 * multiple times. Update the IGMP/MLD configuration only once in the
 * end of OMCI MIB reset.
 */
#define mwLL_reloadMcastCtrl() \
do { \
    if (mibUtil_getOmciMibResetState() != TRUE) \
    { \
        (void)_owsal_action(OWSAL_ACTION_RESTARTMCAST, NULL); \
    } \
} while (0)

/*
 * [MIB_RESET_PERF] Flush TC and IP commands batched during a MIB
 * reset teardown phase via OWPAL_FLOWACTION_FLUSHTC. The underlying
 * owpal_tcrule_flushAllCmds() drains the TC batch (no-op on the
 * reset path) then the ip -force -batch file, and calls
 * owpal_tcrule_restoreEthUniBridgeMembership() while MIB reset is
 * in progress. Called twice per reset: after the GEM/UNI traversal
 * in mwLL_deleteAllRules() and after deleteOmciMib() in
 * mwLL_mibreset().
 */
#define mwLL_flushDeferredCmds() \
do { \
    OwPalUpdateFlowParams _pufParams = {0}; \
 \
    _pufParams.action = OWPAL_FLOWACTION_FLUSHTC; \
    (void)_owpal_updateFlow(OWPAL_UPDTFLOW_ACTION, NULL, &_pufParams); \
} while (0)

/* Publish the VEIP operational status. */
#define mwLL_publishVeipOperStatus(_v) \
do { \
    OwSalUpdateParams salParams = {0}; \
    salParams.omciProv.operStatus = (_v); \
    (void)_owsal_updateGen(OWSAL_UPDT_OMCIPROV, NULL, &salParams); \
    omciDm_setVeipOperStatusToPublishFlag(FALSE); \
} while (0)

/* Update the PM module about the VEIP interface status. */
#define mwLL_setPmVeipCreatedFlag() \
do { \
    UINT16 oid = 0; \
    UINT16 meId = 0; \
 \
    if (mibUtil_getVirtIntfMeId(&oid, &meId) == CMSRET_SUCCESS) \
    { \
        pmapi_intf_setVeipCreatedFlag(oid, meId, TRUE); \
    } \
} while (0)

#define mwLL_setIfUp(_ifName) \
do { \
    OwPalResourceId rcId = {0}; \
    OwPalUpdateIfParams puiParams = {0}; \
  \
    rcId.ifNameP = (char*)(_ifName); \
    puiParams.adminMode = TRUE; \
    (void)_owpal_updateIf(OWPAL_UPDTIF_ADMINMODE, &rcId, &puiParams); \
} while (0)

#define mwLL_setIfDown(_ifName) \
do { \
    OwPalResourceId rcId = {0}; \
    OwPalUpdateIfParams puiParams = {0}; \
  \
    rcId.ifNameP = (char*)(_ifName); \
    puiParams.adminMode = FALSE; \
    (void)_owpal_updateIf(OWPAL_UPDTIF_ADMINMODE, &rcId, &puiParams); \
} while (0)


/* ---- Variable Externs -------------------------------------------------- */


/* ---- Function Prototypes ----------------------------------------------- */

int mwLL_initRemoteDebugCb(void);
void mwLL_initRg(void);
void mwLL_salUpdateEthUni(void *objP);


#endif /* _OMCIMWLL_UTIL_H */
