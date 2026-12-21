/***********************************************************************
 *
 *  Copyright (c) 2021 Broadcom
 *  All Rights Reserved
 *
<:label-BRCM:2021:proprietary:omcid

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
#ifndef _OMCIPAL_TCRULES_H_
#define _OMCIPAL_TCRULES_H_

/* ---- Include Files ----------------------------------------------------- */

#include "omcicmn_defs.h"
#include "omci_dm_res.h"


/* ---- Constants and Types ----------------------------------------------- */


/* ---- Variable Externs -------------------------------------------------- */


/* ---- Macro API definitions --------------------------------------------- */

#define setPathFlowDenyActionOnNbrOfTags(_pathFlow, _nbrOfTags, _flowDenied) \
{ \
    _pathFlow.filter.vlan.nbrOfTags = _nbrOfTags; \
    _pathFlow.flowDenied = _flowDenied; \
}


/* ---- Function Prototypes ----------------------------------------------- */

void owpal_tcrule_initModule(void);
void owpal_tcrule_reset(void);
void owpal_tcrule_reinit(void);
void owpal_tcrule_exit(void);

void owpal_tcrule_setDropPrecedence(OwPalTmEndPtInfo *endPtInfoP,
  int qid, OmciColourMarkType dpcmKey);

void owpal_tcrule_addDsAniRuleWithPbitQueue(OmciPhyInfo_t *aniPortP,
  OmciAniInfo_t *aniInfoP, UINT16 ruleIdx, OmciPathFlow_t *pathFlowP,
  OmciUniTp_t *uniPortP, OmciUniInfo_t *uniInfoP, UBOOL8 isDefaultRule);

BcmRet owpal_tcrule_createAniTagRules(OmciPhyInfo_t *aniPortP,
  OmciAniInfo_t *aniInfo, OmciUniTp_t *uniPortP, OmciUniInfo_t *uniInfoP);
BcmRet owpal_tcrule_deleteAniTagRules(OmciPhyInfo_t *aniPortP,
  OmciDmVlanIfNames *aniIfNamesP);
BcmRet owpal_tcrule_deleteAniTagRulesByGem(OmciPhyInfo_t *aniPortP);
void owpal_tcrule_teardownAniIf(OmciDmVlanIfNames *ifNamesP);

BcmRet owpal_tcrule_createUniTagRules(OmciUniTp_t *uniPortP,
  OmciUniInfo_t *uniInfoP);
void owpal_tcrule_setUniDsIgmpMcastTag(OmciUniTp_t *uniPortP,
  OmciUniInfo_t *uniInfoP, OmciPhyInfo_t *aniPortP);
BcmRet owpal_tcrule_deleteUniTagRulesAndIf(OmciUniTp_t *uniPortP,
  OmciDmVlanIfNames *uniIfNamesP);

void owpal_tcrule_createVlanFlowsAction(const OmciAniUniIfPair *infoP);
void owpal_tcrule_deleteAllRules(void);
void owpal_tcrule_flushAllCmds(void);
void owpal_tcrule_restoreEthUniBridgeMembership(void);

/* Debugging. */
void owpal_tcrule_printSummary(void);
void owpal_tcrule_printDetails(void);


#endif /* _OMCIPAL_TCRULES_H_ */
