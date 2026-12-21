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
*      OMCI PM functions internal header file.
*
*****************************************************************************/

#ifndef OMCI_PM_PRIV_H
#define OMCI_PM_PRIV_H

/* ---- Include Files ----------------------------------------------------- */

#include "owsvc_api.h"
#include "omciutl_cmn.h"

#include "omci_pm_defs.h"
#include "omcipm_schema.h"

#include "omci_arc_llist.h"
#include "omci_alarm_llist.h"
#include "omci_pm_alarm.h"
#include "omci_pm_llist.h"
#include "omci_pm_poll.h"
#include "omci_pm_sync.h"
#include "omci_pm_test.h"
#include "omci_pm_util.h"
#include "omci_th_check.h"
#include "omci_th_llist.h"


/* ---- Constants and Types ----------------------------------------------- */


/* ---- Macro API definitions --------------------------------------------- */

#define omci_pm_isEnetPortOmciMae(portIndex) \
  omci_pm_getOmciMaeEnetPortMeId(portIndex, NULL)


/* ---- Variable Externs -------------------------------------------------- */


/* ---- Function Prototypes ----------------------------------------------- */

void omci_pm_sendAlarm(UINT16 oid, UINT16 meId, UINT8 alarmBitmap[]);
void omci_pm_sendAvc(UINT16 oid, UINT16 meId, UINT8 attrNum, ...);
void omci_pm_sendTestResult(UINT16 oid, UINT16 meId, UINT16 tcId,
  OmciTestResultType type, void *testResultP);
void omci_pm_sendIpcMsg(UINT32 msgId);
CmsRet omci_pm_getPhyPortIndexFromMeId(UINT16 oid, UINT16 meId,
  UINT32 *portIdxP, UINT8 *tpTypeP);
UINT32 omci_pm_getEthLanNum(void);

UINT16 omci_pm_findEnetPort(UINT16 meId);
UBOOL8 omci_pm_getOmciMaeEnetPortMeId(UINT32 portIndex, UINT32 *pptpMeIdP);
void omci_pm_getPptpUniIfName(UINT32 portIndex, char *ifName,
  UINT32 ifNameLen);
UINT32 omci_pm_getAniGMeId(void);
UBOOL8 omci_pm_isEnetPortVeipMae(UINT32 portIndex);
UBOOL8 omci_pm_getVeipCreatedFlag(UINT32 portIndex);

#ifdef DMP_X_ITU_ORG_VOICE_1
UINT16 omci_pm_findVoipPort(UINT16 objID);
UINT32 omci_pm_getVoipPptpMeIds(UINT32 portIndex);
#endif // DMP_X_ITU_ORG_VOICE_1


#endif /* OMCI_PM_PRIV_H */
