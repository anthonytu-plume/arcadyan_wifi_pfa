/***********************************************************************
 *
 *  Copyright (c) 2012 Broadcom
 *  All Rights Reserved
 *
<:label-BRCM:2012:proprietary:omcid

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
#ifndef _OMCIMWLL_FLOW_H_
#define _OMCIMWLL_FLOW_H_

/* ---- Include Files ----------------------------------------------------- */

#include "omcicmn_defs.h"
#include "omciobj_defs.h"
#include "omci_dm_res.h"


/* ---- Constants and Types ----------------------------------------------- */

typedef struct
{
    OmciFLowDirection dir;
    OmciObjectAction action;
    UINT16 uniOid;
    UINT16 uniMeId;
    UINT16 checkOid;
    UINT16 checkMeId;
    UBOOL8 isNewUni;
} OmciL2SvcCtlData;

typedef struct
{
   char ifName[OMCI_IFNAME_LEN];
   UBOOL8 isLinkUp;
   UBOOL8 isCreated;
} OmciInterfaceStatus;

typedef void (*OMCI_VIF_STATUS_CALLBACK)(OmciInterfaceStatus *ifStatusP);


/* ---- Variable Externs -------------------------------------------------- */


/* ---- Function Prototypes ----------------------------------------------- */

CmsRet mwLL_configRules(OmciL2SvcCtlData *ctrlDataP,
  GemPortNetworkCtpObject *gemObjP, OmciPhyInfo_t *aniPortP,
  OmciAniInfo_t *aniInfoP, OmciUniTp_t *uniPortP, OmciUniInfo_t *uniInfoP);
CmsRet mwLL_deleteRules(const GemPortNetworkCtpObject *ctp,
  UINT32 checkOid, UINT32 checkMeId, UINT32 uniOid, UINT32 uniMeId,
  OmciMapFilterModelType type, OmciDmServiceInfo *curServiceInfoP);

UBOOL8 mwLL_deleteRulesByGemObj(const GemPortNetworkCtpObject *gemCtpObjP);
void mwLL_deleteAllRules(void);

void mwLL_configEthServiceModelPathPostActions(void);

void mwLL_registerVifStatusCallback(OMCI_VIF_STATUS_CALLBACK cbFuncP);


#endif /* _OMCIMWLL_FLOW_H_ */
