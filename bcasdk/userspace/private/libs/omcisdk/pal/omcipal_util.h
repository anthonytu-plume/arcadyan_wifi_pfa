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

#ifndef _OMCIPAL_UTIL_H
#define _OMCIPAL_UTIL_H

/* ---- Include Files ----------------------------------------------------- */

#include "omcisdk_dts.h"
#include "omcicmn_defs.h"
#include "omcipal_defs.h"
#include "omcipal_ifutil.h"


/* ---- Constants and Types ----------------------------------------------- */


/* ---- Macro API definitions --------------------------------------------- */

#define palGetBrgFwdMask() (palInitCfg.brgFwdMask)
#define palGetMcastHostCtrlMode() (palInitCfg.mcastHostCtrlMode)
#define palGetLanBrgName() (palInitCfg.lanBrgName)

#define palGetQueueOwner() palInitCfg.qosTmOwner
#define palGetQueueIdMap() palInitCfg.qosQueueMap
#define applyTmCfg() ((palGetQueueOwner() == TMCTL_OWNER_FE) ? FALSE : TRUE)

#if (defined(DMP_X_BROADCOM_COM_GPONRG_OMCI_FULL_1) && \
  defined(SKIP_TM_ON_HGU_UNI))
#define skipTmCfgOnUni() TRUE
#else
#define skipTmCfgOnUni() FALSE
#endif /* DMP_X_BROADCOM_COM_GPONRG_OMCI_FULL_1 && SKIP_TM_ON_HGU_UNI */

#define palIsOmciQueueOwner() \
  ((palGetQueueOwner() == TMCTL_OWNER_FE) ? FALSE : TRUE)

#define palGetUniQNum() (palInitCfg.numberOfDSQueuesPerUni)

#define palGetEthUniNum() (palInitCfg.ethUniNumHw)
#define palGetEthUniPortInfo() (&palInitCfg.ethPortInfo[0])

#define palSystemAction(_task, _cmd) \
{ \
    if (palInitCfg.systemActionCb != NULL) \
    { \
        palInitCfg.systemActionCb(_task, _cmd); \
    } \
}

/* Check OMCI set queue conditions. */
#if !defined(FORCE_OMCI_QUEUE_MAPPING)
#define palIsOmciSetQueue() (palIsOmciQueueOwner() == TRUE)
#else
#define palIsOmciSetQQueue() (TRUE)
#endif /* FORCE_OMCI_QUEUE_MAPPING */

#define palExtractPathFlows(...) \
  ((palInitCfg.extractPathFlows != NULL) ? \
    palInitCfg.extractPathFlows(__VA_ARGS__) : BCMRET_METHOD_NOT_SUPPORTED);

#define omciPalTrace(...) \
{ \
    if (palInitCfg.traceCb != NULL) \
    { \
        palInitCfg.traceCb(__VA_ARGS__); \
    } \
}

#define macNumToStr(_macNum, _macStr) \
  snprintf((_macStr), sizeof((_macStr)), "%2.2x:%2.2x:%2.2x:%2.2x:%2.2x:%2.2x", \
  (UINT8)(_macNum)[0], (UINT8)(_macNum)[1], (UINT8)(_macNum)[2], \
  (UINT8)(_macNum)[3], (UINT8)(_macNum)[4], (UINT8)(_macNum)[5]);

#define retOnInvalidArg(_arg) \
  if ((_arg) == NULL) \
  { \
        omciLog_error("Invalid input, %s is NULL", (#_arg)); \
        return BCMRET_INVALID_ARGUMENTS; \
  }


/* ---- Variable Externs -------------------------------------------------- */

extern OwPalSysInitCfg palInitCfg;


/* ---- Function Prototypes ----------------------------------------------- */


#endif /* _OMCIPAL_UTIL_H */
