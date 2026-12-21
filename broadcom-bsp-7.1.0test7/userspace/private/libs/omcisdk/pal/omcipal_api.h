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

/*****************************************************************************
*    Description:
*
*      Device Configuration/Platform Adaptation Layer (PAL) API.
*
*****************************************************************************/

#ifndef _OMCIPAL_API_H
#define _OMCIPAL_API_H

/* ---- Include Files ----------------------------------------------------- */

#include "omcipal_sys.h"
#include "omcipal_tm.h"
#include "omcipal_eth.h"
#include "omcipal_l2data.h"
#include "omcipal_eqpt.h"
#include "omcipal_gpon.h"
#include "omcipal_if.h"
#include "omcipal_flow.h"
#include "omcipal_conf.h"
#include "omcipal_perf.h"


/* ---- Constants and Types ----------------------------------------------- */


/* ---- Macro API definitions --------------------------------------------- */


/* ---- Variable Externs -------------------------------------------------- */


/* ---- Function Prototypes ----------------------------------------------- */

/* APIs for OMCISDK Core components. */

/* System. */
void _owpal_init(void);
void _owpal_reset(void);
void _owpal_reinit(const OwPalSysInitCfg *sysInitCfgP);
void _owpal_start(void);

void _owpal_exit(void);
BcmRet _owpal_updateSys(eOwPalUpdateSysType updateType,
  OwPalResourceId *rcIdP, OwPalUpdateSysParams *updateParamsP);
BcmRet _owpal_getSys(eOwPalGetSysType getType,
  OwPalResourceId *rcIdP, OwPalGetSysParams *getParamsP);

/* GPON. */
BcmRet _owpal_updateGpon(eOwPalUpdateGponType updateType,
  OwPalResourceId *rcIdP, OwPalUpdateGponParams *updateParamsP);
BcmRet _owpal_getGpon(eOwPalGetGponType getType,
  OwPalResourceId *rcIdP, OwPalGetGponParams *getParamsP);

/* ETH. */
BcmRet _owpal_updateEth(eOwPalUpdateEthType updateType,
  OwPalResourceId *rcIdP, OwPalUpdateEthParams *updateParamsP);
BcmRet _owpal_getEth(eOwPalGetEthType getType,
  OwPalResourceId *rcIdP, OwPalGetEthParams *getParamsP);

/* TM. */
BcmRet _owpal_updateTm(eOwPalUpdateTmType updateType,
  OwPalResourceId *rcIdP, OwPalUpdateTmParams *updateParamsP);
BcmRet _owpal_getTm(eOwPalGetTmType getType,
  OwPalResourceId *rcIdP, OwPalGetTmParams *getParamsP);

/* IF. */
BcmRet _owpal_updateIf(eOwPalUpdateIfType updateType,
  OwPalResourceId *rcIdP, OwPalUpdateIfParams *paramsP);
BcmRet _owpal_getIf(eOwPalGetIfType getType,
  OwPalResourceId *rcIdP, OwPalGetIfParams *paramsP);

/* L2 data. */
BcmRet _owpal_updateL2data(eOwPalUpdateL2dataType updateType,
  OwPalResourceId *rcIdP, OwPalUpdateL2dataParams *updateParamsP);
BcmRet _owpal_getL2data(eOwPalGetL2dataType getType,
  OwPalResourceId *rcIdP, OwPalGetL2dataParams *getParamsP);

/* Flow. */
BcmRet _owpal_updateFlow(eOwPalUpdateFlowType updateType,
  OwPalResourceId *rcIdP, OwPalUpdateFlowParams *updateParamsP);
BcmRet _owpal_getFlow(eOwPalGetFlowType getType,
  OwPalResourceId *rcIdP, OwPalGetFlowParams *getParamsP);


#endif /* _OMCIPAL_API_H */
