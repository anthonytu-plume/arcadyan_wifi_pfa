/***********************************************************************
 *
 *  Copyright (c) 2019 Broadcom
 *  All Rights Reserved
 *
<:label-BRCM:2019:proprietary:omcid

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

#ifndef _OMCIPAL_L2DATA_H
#define _OMCIPAL_L2DATA_H

/* ---- Include Files ----------------------------------------------------- */

#include "omcisdk_dts.h"
#include "omcicmn_defs.h"
#include "omcipal_defs.h"
#include "omci_dm_defs.h"
#include "omciattr_defs.h"


/* ---- Constants and Types ----------------------------------------------- */

typedef struct
{
    OmciEntryAction action;
    UINT16 grpVid;
    UINT32 grpIp;
    UINT32 srcIp;
    UINT32 clientIp;
} OwPalMcastGrpEntryV4;

typedef struct
{
    UBOOL8 learningMode;
    UINT32 ageingTime;
    UINT32 depth;
    UBOOL8 unknownMacDiscardMode;
} OwPalBrgCfg;

typedef struct
{
    UBOOL8 learningMode;
    UINT32 depth;
} OwPalBrgPortCfg;

typedef struct
{
    UBOOL8 isMld;
    UINT32 snoopingEnable;
} OwPalMcastSnoopCfg;

typedef struct
{
    UBOOL8 dot1xEnable;
    OmciDot1XPortAction actionRegister;
    OmciDot1XCtrlDir adminControlledDirs;
    UINT16 quietPeriod;
    UINT16 serverTimeoutPeriod;
    UBOOL8 keyTransmissionEnabled;
} OwPalDot1XPortExtPkgCfg;

typedef struct
{
    OmciDot1XPaeState authenticatorPaeState;
    OmciDot1XBackendAuthState backendAuthState;
    OmciDot1XCtrlDir operationalControlledDirs;
    OmciDot1XPortStatus authControlledPortStatus;
    UINT16 reauthenticationPeriod;
    UBOOL8 reauthenticationEnabled;
} OwPalDot1XPortExtPkgStatus;

typedef enum
{
    OWPAL_UPDTL2_MIN,
    OWPAL_UPDTL2_BRGLEARNMODE,
    OWPAL_UPDTL2_BRGLEARNDEPTH,
    OWPAL_UPDTL2_BRGUNKNOWNMACMODE,
    OWPAL_UPDTL2_UNILEARNMODE,
    OWPAL_UPDTL2_UNILEARNDEPTH,
    OWPAL_UPDTL2_FLUSHFLOWS,
    OWPAL_UPDTL2_MCASTHOSTCTRLMODE,
    OWPAL_UPDTL2_MCASTSNOOPMODE,
    OWPAL_UPDTL2_MCASTSTATICENTRY,
    OWPAL_UPDTL2_UNIIGMPRL,
    OWPAL_UPDTL2_DOT1XPORTEXTPKG,
    OWPAL_UPDTL2_MAX
} eOwPalUpdateL2dataType;

typedef union
{
    UBOOL8 sfuL2Fc;
    UBOOL8 hostCtrl;
    OwPalBrgCfg brg;
    OwPalBrgPortCfg brgPort;
    OwPalMcastGrpEntryV4 grpEntry;
    OwPalMcastSnoopCfg mcastSnoop;
    UINT32 igmpRateLimit;
    OwPalDot1XPortExtPkgCfg dot1xPortExtPkg;
} OwPalUpdateL2dataParams;

typedef enum
{
    OWPAL_GETL2_MIN,
    OWPAL_GETL2_BRIDGETABLE,
    OWPAL_GETL2_DOT1XPORTEXTPKG,
    OWPAL_GETL2_MAX
} eOwPalGetL2dataType;

typedef struct
{
    UINT8 *bufP;
    UINT32 bufLen;
    UINT32 maxBufLen;
} OwPalGetL2BridgeTableParams;

typedef union
{
    OwPalGetL2BridgeTableParams bridgeTable;
    OwPalDot1XPortExtPkgStatus dot1xPortExtPkg;
} OwPalGetL2dataParams;


/* ---- Macro API definitions --------------------------------------------- */

/* The l2ProvMode value:
 *   ONU/RG mode - always disabled.
 *   ONU/L2 mode - the opposite of SfuL2FcMode.
 */
#if !defined(DMP_X_BROADCOM_COM_GPONRG_OMCI_FULL_1)
#define owpal_l2data_getL2ProvMode() \
  ((owpal_l2data_getSfuL2FcMode() == TRUE) ? FALSE : TRUE)
#else
#define owpal_l2data_getL2ProvMode() FALSE
#endif /* !DMP_X_BROADCOM_COM_GPONRG_OMCI_FULL_1 */


/* ---- Variable Externs -------------------------------------------------- */


/* ---- Function Prototypes ----------------------------------------------- */

void owpal_l2data_initModule(void);
void owpal_l2data_reset(void);
void owpal_l2data_reinit(void);
void owpal_l2data_exit(void);

BcmRet owpal_l2data_setBrgLearning(OwPalBrgId brgId, UBOOL8 learningEnable,
  UINT32 ageingTime);
BcmRet owpal_l2data_setBrgLearningDepth(OwPalBrgId brgId, UINT32 depth);
BcmRet owpal_l2data_setBrgUnknownMacDiscard(OwPalBrgId brgId, UBOOL8 discard);
BcmRet owpal_l2data_setUniPortLearningDepth(OwPalBrgId brgId,
  const OmciUniTp_t *uniPortP, UINT32 depth);
BcmRet owpal_l2data_setUniPortLearningMode(const OmciUniTp_t *uniPortP,
  UBOOL8 mode);
void owpal_l2data_setSfuL2FcMode(UBOOL8 sfuL2Fc);
UBOOL8 owpal_l2data_getSfuL2FcMode(void);
BcmRet owpal_l2data_flushFlows(const OmciPhyInfo_t *phyPortP,
  const char *devIfName);
BcmRet owpal_l2data_flushFlowsByUniPort(const OmciUniTp_t *uniPortP);

void owpal_l2data_setMcastHostCtrlMode(UBOOL8 hostCtrlEnable);
void owpal_l2data_setMcastSnoopingMode(const char *brNameP, UBOOL8 isMld,
  UBOOL8 snoopingEnable);
BcmRet owpal_l2data_setStaticMcastGrpEntry(OwPalBrgId brgId,
  const OmciUniTp_t *uniPortP, const OwPalMcastGrpEntryV4 *grpEntryP);
BcmRet owpal_l2data_setUniPortIgmpRateLimit(OwPalBrgId brgId,
  const OmciUniTp_t *uniPortP, UINT32 rate);

BcmRet owpal_l2data_setDot1XPortExtPkg(const OmciUniTp_t *uniPortP,
  const OwPalDot1XPortExtPkgCfg *cfgP);
BcmRet owpal_l2data_getDot1XPortExtPkg(const OmciUniTp_t *uniPortP,
  OwPalDot1XPortExtPkgStatus *statusP);


#endif /* _OMCIPAL_L2DATA_H */
