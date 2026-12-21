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

#ifndef _OMCIPAL_GPON_H
#define _OMCIPAL_GPON_H

/* ---- Include Files ----------------------------------------------------- */

#include "omcisdk_dts.h"
#include "omcicmn_defs.h"
#include "omcipal_defs.h"


/* ---- Constants and Types ----------------------------------------------- */

#define OWPAL_INIT_GEMDRV_IDX            0xffff
#define OWPAL_GPON_ENCRYPTION_KEY_SIZE   16
#define OWPAL_GPON_ONU_ID_UNASSIGNED     0xffff

/* ONU state, which 1:1 mapped to BCM_Ploam_OperState. */
typedef enum
{
    OWPAL_GPON_OSTATE_INIT_O1 = 1,
    OWPAL_GPON_OSTATE_STANDBY_O2,
    OWPAL_GPON_OSTATE_SERIALNUM_O3,
    OWPAL_GPON_OSTATE_RANGING_O4,
    OWPAL_GPON_OSTATE_OPERATION_O5,
    OWPAL_GPON_OSTATE_POPUP_O6,
    OWPAL_GPON_OSTATE_EMERGENCY_STOP_O7,
    OWPAL_GPON_OSTATE_DS_TUNING_O8,
    OWPAL_GPON_OSTATE_US_TUNING_O9,
    OWPAL_GPON_OSTATE_MAX
} OwPalOnuOperState;

/* SF/SD configuration. */
typedef struct
{
    UINT8 sfThr;
    UINT8 sdThr;
} OwPalSfSdCfg;

/* T-CONT. */
typedef struct
{
  UINT16 tcontIdx;
  UINT16 allocId;
} OwPalTcontCfg;

/* GEM port Configuration from OMCI. */
typedef struct
{
    UINT16 portId;
    UINT16 allocId;
    UINT8 dir;
    UINT8 isMcast;
    UINT8 encRing;
} OwPalGemPortCfg;

/* GEM port status from driver. */
typedef struct
{
  UINT16 index;
  UINT16 portId;
  UINT16 allocId;
  UINT8 isMcast;
  UINT8 encryptionState;
} OwPalGemPortInfo;

typedef struct
{
    OwPalGemPortCfg cfg;
    OwPalGemPortInfo info;  /* Result from driver. */
    UBOOL8 dupFlag;         /* Result from driver. */
} OwPalGemPortCfgData;

typedef OmciPowerMgmt OwPalGponPowerMgmtParams;

/* Related to Broadcast key table in Clause 9.13.11. */
typedef struct
{
    UINT8 key[OWPAL_GPON_ENCRYPTION_KEY_SIZE];
    UINT8 keyIdx;
    UBOOL8 isEncrypted;
} OwPalMcastEncryptKeys;

/* Related to Master session key in Clause 9.13.11. */
typedef struct
{
    UINT16  isValid;
    UINT8   msk[OWPAL_GPON_ENCRYPTION_KEY_SIZE];
} OwPalGponOmciCtrlMsk;

typedef enum
{
    OWPAL_UPDTGPON_MIN,
    OWPAL_UPDTGPON_SFSDTHR,
    OWPAL_UPDTGPON_TCONTCFG,
    OWPAL_UPDTGPON_TCONTDECFG,
    OWPAL_UPDTGPON_TCONTDELETE,
    OWPAL_UPDTGPON_TCONTDELETECONF,
    OWPAL_UPDTGPON_TCONTADMINMODE,
    OWPAL_UPDTGPON_GEMADMINMODE,
    OWPAL_UPDTGPON_GEMCFG,
    OWPAL_UPDTGPON_GEMDECFG,
    OWPAL_UPDTGPON_MCASTGEMRECFG,
    OWPAL_UPDTGPON_MCASTENCRYPTKEY,
    OWPAL_UPDTGPON_MSK,
    OWPAL_UPDTGPON_POWERMGMT,
    OWPAL_UPDTGPON_TOD,
    OWPAL_UPDTGPON_MAX
} eOwPalUpdateGponType;

typedef union
{
    OwPalSfSdCfg sfsdCfg;
    OwPalTcontCfg tcontCfg;
    OwPalGemPortCfgData gemCfg;
    UBOOL8 adminMode;
    UINT8 encryptionKeyRing;
    OwPalGponPowerMgmtParams powerMgmt;
    OwPalMcastEncryptKeys mcastKey;
    OwPalGponOmciCtrlMsk msk;
    OmciGponTimeOfDay tod;
} OwPalUpdateGponParams;

typedef enum
{
    OWPAL_GETGPON_MIN,
    OWPAL_GETGPON_ONUID,
    OWPAL_GETGPON_OPERSTATE,
    OWPAL_GETGPON_SN,
    OWPAL_GETGPON_SRIND,
    OWPAL_GETGPON_GEMINFO,
    OWPAL_GETGPON_POWERMGMT,
    OWPAL_GETGPON_MAX
} eOwPalGetGponType;

typedef union
{
    UINT16 onuId;
    UINT8 opState;
    UBOOL8 srInd;
    OmciOnuSerialNum onuSn;
    OwPalGemPortInfo gemPortInfo;
    OwPalGponPowerMgmtParams powerMgmt;
} OwPalGetGponParams;


/* ---- Macro API definitions --------------------------------------------- */

/* To account for the management T-CONT (always 0 at RDPA layer. */
#define tcontIdx2Rdpa(_t) ((_t) + 1)


/* ---- Variable Externs -------------------------------------------------- */


/* ---- Function Prototypes ----------------------------------------------- */

void owpal_gpon_initModule(void);
void owpal_gpon_reset(void);
void owpal_gpon_exit(void);

void owpal_gpon_start(OmciXponCfgParams *paramP);

BcmRet owpal_gpon_getOnuId(UINT16 *onuIdP);
BcmRet owpal_gpon_getOnuOperState(UINT8 *stateP);
BcmRet owpal_gpon_getSerialNum(OmciOnuSerialNum *serialNumP);
BcmRet owpal_gpon_setSfSdThr(OwPalSfSdCfg *sfsdThrP);
BcmRet owpal_gpon_getDbaSrInd(UBOOL8 *srIndP);

BcmRet owpal_gpon_configTcont(UINT16 tcontIdx, UINT16 allocId);
BcmRet owpal_gpon_deconfigTcont(UINT16 tcontIdx);
BcmRet owpal_gpon_deleteTcont(UINT16 tcontIdx);
BcmRet owpal_gpon_deleteTcontConf(UINT16 tcontIdx);
BcmRet owpal_gpon_setTcontAdminState(UINT16 tcontIdx, UBOOL8 enable);

BcmRet owpal_gpon_setGemPortAdminState(UINT32 portId, UBOOL8 enable);
BcmRet owpal_gpon_getGemPortInfo(OwPalGemPortInfo *palGemInfoP);
BcmRet owpal_gpon_configGemPort(OwPalGemPortCfg *palGemCfgP,
  OwPalGemPortInfo *palGemInfoP, UBOOL8 *dupFlagP);
BcmRet owpal_gpon_decfgGemPort(UINT32 portId);
BcmRet owpal_gpon_reconfigMcastGemPort(UINT32 portId, UINT8 encryptionKeyRing);

BcmRet owpal_gpon_setMcastEncryptionKeys(OwPalMcastEncryptKeys *keyDataP);
BcmRet owpal_gpon_setMasterSessionKey(OwPalGponOmciCtrlMsk *keyDataP);

BcmRet owpal_gpon_getPowerMgmtParams(OwPalGponPowerMgmtParams *paramP);
BcmRet owpal_gpon_setPowerMgmtParams(OwPalGponPowerMgmtParams *paramP);

BcmRet owpal_gpon_setTodInfo(OmciGponTimeOfDay *paramP);


#endif /* _OMCIPAL_GPON_H */
