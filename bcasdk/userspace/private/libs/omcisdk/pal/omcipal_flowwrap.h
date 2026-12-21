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
#ifndef _OMCIPAL_FLOWWRAP_H_
#define _OMCIPAL_FLOWWRAP_H_

/* ---- Include Files ----------------------------------------------------- */

#include "omcipal_tcrules.h"


/* ---- Constants and Types ----------------------------------------------- */


/* ---- Variable Externs -------------------------------------------------- */


/* ---- Macro API definitions --------------------------------------------- */

/*
 * For the multicast uplink interface names connected with a Linux bridge -
 * SFU, or non-VEIP UNI (OMCI_ETH_PORT_TYPE_ONT) in HGU (connected with
 *   an OMCI-managed Linux bridge):                                     gponx
 * VEIP UNI in HGU (connected with a CWMP/USP-managed Linux bridge):    veip0
 */
#ifndef DMP_X_BROADCOM_COM_GPONRG_OMCI_FULL_1
#define getUsMcastCtlIfName(_a, _u)         getAniDevInterface(_a)
#else
#define getUsMcastCtlIfName(_a, _u) ((isUniVeipUni((_u)) == TRUE) ? \
  getUniDevInterface(_u) : getAniDevInterface(_a))
#endif /* DMP_X_BROADCOM_COM_GPONRG_OMCI_FULL_1 */


/* ---- Function Prototypes ----------------------------------------------- */

#define owpal_rule_initModule               owpal_tcrule_initModule
#define owpal_rule_reset                    owpal_tcrule_reset
#define owpal_rule_reinit                   owpal_tcrule_reinit
#define owpal_rule_exit                     owpal_tcrule_exit
#define owpal_rule_setDropPrecedence        owpal_tcrule_setDropPrecedence
#define owpal_rule_createAniTagRules        owpal_tcrule_createAniTagRules
#define owpal_rule_deleteAniTagRules        owpal_tcrule_deleteAniTagRules
#define owpal_rule_deleteAniTagRulesByGem   owpal_tcrule_deleteAniTagRulesByGem
#define owpal_rule_teardownAniIf            owpal_tcrule_teardownAniIf
#define owpal_rule_createUniTagRules        owpal_tcrule_createUniTagRules
#define owpal_rule_setUniDsIgmpMcastTag     owpal_tcrule_setUniDsIgmpMcastTag
#define owpal_rule_deleteUniTagRulesAndIf   owpal_tcrule_deleteUniTagRulesAndIf
#define owpal_rule_createVlanFlowsAction    owpal_tcrule_createVlanFlowsAction
#define owpal_rule_deleteAllRules           owpal_tcrule_deleteAllRules
#define owpal_rule_printSummary             owpal_tcrule_printSummary


#endif /* _OMCIPAL_FLOWWRAP_H_ */
