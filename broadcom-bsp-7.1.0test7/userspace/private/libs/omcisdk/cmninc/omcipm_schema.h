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
*      OMCI_PM schema definition.
*
*****************************************************************************/

#ifndef _OMCIPM_SCHEMA_H_
#define _OMCIPM_SCHEMA_H_

/* ---- Include Files ----------------------------------------------------- */

#include "omcisdk_dts.h"


/* ---- Constants and Types ----------------------------------------------- */

typedef struct BCM_OMCI_PM_SCHEMA
{
    char *name;
    UINT32 size;
    UINT32 offset;
    UINT32 tcaNum; /* TCA alarm number (0-based). */
    UINT32 thrNo;  /* Threshold value attr number (1-based). */
} BCM_OMCI_PM_SCHEMA;

/* OMCI PM Counter ID values. */
typedef enum
{
    BCM_OMCI_PM_CLASS_GEM_PORT = 0,
    BCM_OMCI_PM_CLASS_FEC,
    BCM_OMCI_PM_CLASS_ENET,
    BCM_OMCI_PM_CLASS_ENET2,
    BCM_OMCI_PM_CLASS_ENET3,
    BCM_OMCI_PM_CLASS_ENETDN,           /* 5 */
    BCM_OMCI_PM_CLASS_ENETUP,
    BCM_OMCI_PM_CLASS_MOCA_ENET,
    BCM_OMCI_PM_CLASS_MOCA_INTF,
    BCM_OMCI_PM_CLASS_GAL_ENET,
    BCM_OMCI_PM_CLASS_BRIDGE,           /* 10 */
    BCM_OMCI_PM_CLASS_BRIDGE_PORT,
    BCM_OMCI_PM_CLASS_RTP,
    BCM_OMCI_PM_CLASS_IPHOST,
    BCM_OMCI_PM_CLASS_XGTC,
    BCM_OMCI_PM_CLASS_XGDS,             /* 15 */
    BCM_OMCI_PM_CLASS_XGUS,
    BCM_OMCI_PM_CLASS_EFEC,
    BCM_OMCI_PM_CLASS_ETC,
    BCM_OMCI_PM_CLASS_ETHEXTPM,
    BCM_OMCI_PM_CLASS_ETHEXTPM64,       /* 20 */
    BCM_OMCI_PM_CLASS_ENERGY,
    BCM_OMCI_PM_CLASS_MAX
} BCM_OMCI_PM_CLASS_ID;

/* X(T, A, R, M): Type, TCA Alarm, thReshold, Member. */

/* Use UINT32 in case the OMCI counter size < 4 bytes (ex. fecSeconds). */

/* 9.2.9 FEC PMHD, monitored entity: ANI-G. */
#define PM_FEC \
    X(UINT32, 0,    1, correctedBytes) \
    X(UINT32, 1,    2, correctedCodeWords) \
    X(UINT32, 2,    3, uncorrectedCodeWords) \
    X(UINT32, 0xFF, 0, totalCodeWords) \
    X(UINT32, 4,    4, fecSeconds)

typedef struct
{
#define X(T, A, R, M) T M;
    PM_FEC
#undef X
} BCM_OMCI_PM_FEC_COUNTER, *PBCM_OMCI_PM_FEC_COUNTER;

/* 9.2.22 EFEC PMHD, monitored entity: ANI-G. */
#define PM_EFEC \
    X(UINT64, 0,    1, correctedBytes) \
    X(UINT64, 1,    2, correctedCodeWords) \
    X(UINT64, 2,    3, uncorrectedCodeWords) \
    X(UINT64, 0xFF, 0, totalCodeWords) \
    X(UINT32, 4,    4, fecSeconds)

typedef struct
{
#define X(T, A, R, M) T M;
    PM_EFEC
#undef X
} BCM_OMCI_PM_EFEC_COUNTER, *PBCM_OMCI_PM_EFEC_COUNTER;

/* 9.2.15 XG-PON TC PMHD, monitored entity: ANI-G. */
#define PM_XGTC \
    X(UINT32, 1,    1, psbdHecErrCnt) \
    X(UINT32, 2,    2, xgtcHecErrCnt) \
    X(UINT32, 3,    3, unknownProfileCnt) \
    X(UINT32, 0xFF, 0, txXgemFrames) \
    X(UINT32, 0xFF, 0, fragmentXgemFrames) \
    X(UINT32, 4,    4, xgemHecLostWordsCnt) \
    X(UINT32, 5,    5, xgemKeyErr) \
    X(UINT32, 6,    6, xgemHecErrCnt) \
    X(UINT32, 0xFF, 0, txBytesInNonIdleXgemFrames) \
    X(UINT32, 0xFF, 0, rxBytesInNonIdleXgemFrames) \
    X(UINT32, 0xFF, 0, lodsEventCnt) \
    X(UINT32, 0xFF, 0, lodsEventRestoredCnt) \
    X(UINT32, 0xFF, 0, onuReactivationbyLodsEvents)

typedef struct
{
#define X(T, A, R, M) T M;
    PM_XGTC
#undef X
} BCM_OMCI_PM_XGTC_COUNTER, *PBCM_OMCI_PM_XGTC_COUNTER;

/* 9.2.23 Enhanced TC PMHD, monitored entity: ANI-G. */
#define PM_ETC \
    X(UINT32, 1,    1, psbdHecErrCnt) \
    X(UINT32, 2,    2, xgtcHecErrCnt) \
    X(UINT32, 3,    3, unknownProfileCnt) \
    X(UINT64, 0xFF, 0, txXgemFrames) \
    X(UINT64, 0xFF, 0, fragmentXgemFrames) \
    X(UINT64, 4,    4, xgemHecLostWordsCnt) \
    X(UINT64, 5,    5, xgemKeyErr) \
    X(UINT64, 6,    6, xgemHecErrCnt) \
    X(UINT64, 0xFF, 0, txBytesInNonIdleXgemFrames) \
    X(UINT64, 0xFF, 0, rxBytesInNonIdleXgemFrames) \
    X(UINT32, 0xFF, 0, lodsEventCnt) \
    X(UINT32, 0xFF, 0, lodsEventRestoredCnt) \
    X(UINT32, 0xFF, 0, onuReactivationbyLodsEvents)

typedef struct
{
#define X(T, A, R, M) T M;
    PM_ETC
#undef X
} BCM_OMCI_PM_ETC_COUNTER, *PBCM_OMCI_PM_ETC_COUNTER;

/* 9.2.16 XG-PON downstream management PMHD, monitored entity: ANI-G. */
#define PM_XG_DSMGMT \
    X(UINT32, 1,    1, ploamMicErrCnt) \
    X(UINT32, 0xFF, 0, dsPloamMsgCnt) \
    X(UINT32, 0xFF, 0, profileMsgRx) \
    X(UINT32, 0xFF, 0, rangingTimeMsgRx) \
    X(UINT32, 0xFF, 0, deactOnuIdMsgRx) \
    X(UINT32, 0xFF, 0, disableOnuIdMsgRx) \
    X(UINT32, 0xFF, 0, reqRegMsgRx) \
    X(UINT32, 0xFF, 0, assignAllocIdMsgRx) \
    X(UINT32, 0xFF, 0, keyCtrlMsgRx) \
    X(UINT32, 0xFF, 0, sleepAllowMsgRx) \
    X(UINT32, 0xFF, 0, baseOmciMsgRx) \
    X(UINT32, 0xFF, 0, extOmciMsgRx) \
    X(UINT32, 0xFF, 0, assignOnuIdMsgRx) \
    X(UINT32, 2,    2, omciMicErrCnt)

typedef struct
{
#define X(T, A, R, M) T M;
    PM_XG_DSMGMT
#undef X
} BCM_OMCI_PM_XG_DSMGMT_COUNTER, *PBCM_OMCI_PM_XG_DSMGMT_COUNTER;

/* 9.2.17 XG-PON US MGMT PMHD, monitored entity: ANI-G. */
#define PM_XG_USMGMT \
    X(UINT32, 0xFF, 0, usPloamMsgCnt) \
    X(UINT32, 0xFF, 0, snOnuMsgCnt) \
    X(UINT32, 0xFF, 0, regMsgCnt) \
    X(UINT32, 0xFF, 0, keyReportMsgCnt) \
    X(UINT32, 0xFF, 0, ackMsgCnt) \
    X(UINT32, 0xFF, 0, sleepReqMsgCnt)

typedef struct
{
#define X(T, A, R, M) T M;
    PM_XG_USMGMT
#undef X
} BCM_OMCI_PM_XG_USMGMT_COUNTER, *PBCM_OMCI_PM_XG_USMGMT_COUNTER;

/* 9.2.14 ENERGY CONSUMPTION PMHD, monitored entity: ONU-G. */
#define PM_ENERGY \
    X(UINT32, 0xFF, 0, dozeTime) \
    X(UINT32, 0xFF, 0, cyclicSleepTime) \
    X(UINT32, 0xFF, 0, watchfulSleepTime) \
    X(UINT32, 0xFF, 0, energyConsumed)

typedef struct
{
#define X(T, A, R, M) T M;
    PM_ENERGY
#undef X
} BCM_OMCI_PM_ENERGY_COUNTER, *PBCM_OMCI_PM_ENERGY_COUNTER;

/* 9.3.32 Ethernet frame extended PM. */
#define PM_ETHFRAME_EXTPM \
    X(UINT32, 1,    1, dropEvents) \
    X(UINT32, 0xFF, 0, octets) \
    X(UINT32, 0xFF, 0, frames) \
    X(UINT32, 0xFF, 0, broadcastFrames) \
    X(UINT32, 0xFF, 0, multicastFrames) \
    X(UINT32, 2,    2, crcErroredFrames) \
    X(UINT32, 3,    3, undersizeFrames) \
    X(UINT32, 4,    4, oversizeFrames) \
    X(UINT32, 0xFF, 0, frames64Octets) \
    X(UINT32, 0xFF, 0, frames127Octets) \
    X(UINT32, 0xFF, 0, frames255Octets) \
    X(UINT32, 0xFF, 0, frames511Octets) \
    X(UINT32, 0xFF, 0, frames1023Octets) \
    X(UINT32, 0xFF, 0, frames1518Octets)

typedef struct
{
#define X(T, A, R, M) T M;
    PM_ETHFRAME_EXTPM
#undef X
} BCM_OMCI_PM_EXTPM_COUNTER, *PBCM_OMCI_PM_EXTPM_COUNTER;

/* 9.3.34 Ethernet frame extended PM 64bit. */
#define PM_ETHFRAME_EXTPM64 \
    X(UINT64, 1,    1, dropEvents) \
    X(UINT64, 0xFF, 0, octets) \
    X(UINT64, 0xFF, 0, frames) \
    X(UINT64, 0xFF, 0, broadcastFrames) \
    X(UINT64, 0xFF, 0, multicastFrames) \
    X(UINT64, 2,    2, crcErroredFrames) \
    X(UINT64, 3,    3, undersizeFrames) \
    X(UINT64, 4,    4, oversizeFrames) \
    X(UINT64, 0xFF, 0, frames64Octets) \
    X(UINT64, 0xFF, 0, frames127Octets) \
    X(UINT64, 0xFF, 0, frames255Octets) \
    X(UINT64, 0xFF, 0, frames511Octets) \
    X(UINT64, 0xFF, 0, frames1023Octets) \
    X(UINT64, 0xFF, 0, frames1518Octets)

typedef struct
{
#define X(T, A, R, M) T M;
    PM_ETHFRAME_EXTPM64
#undef X
} BCM_OMCI_PM_EXTPM_COUNTER64, *PBCM_OMCI_PM_EXTPM_COUNTER64;

/* The following counter is used by OMCI stack only, not pm_drv. */
typedef struct
{
    UINT32 dropEvents;
    UINT32 octets;
    UINT32 packets;
    UINT32 broadcastPackets;
    UINT32 multicastPackets;
    UINT32 crcErroredPackets;
    UINT32 undersizePackets;
    UINT32 oversizePackets;
    UINT32 packets64Octets;
    UINT32 packets127Octets;
    UINT32 packets255Octets;
    UINT32 packets511Octets;
    UINT32 packets1023Octets;
    UINT32 packets1518Octets;
} BCM_OMCI_PM_ETHERNET_UPDN_COUNTER, *PBCM_OMCI_PM_ETHERNET_UPDN_COUNTER;


/* ---- Macro API definitions --------------------------------------------- */

#define getCounterVal32bit(statP, offset) (UINT32*)(&((UINT8*)statP)[offset])
#define getCounterVal64bit(statP, offset) (UINT64*)(&((UINT8*)statP)[offset])
#define isTcaAlarmDefined(a) (a != 0xFF)

#define getOmciPmStatSize(_pmClassId) \
  ((_pmClassId < BCM_OMCI_PM_CLASS_MAX) ? omciPmStatSize[_pmClassId] : 0)
#define getOmciPmSchema(_pmClassId) \
  ((_pmClassId < BCM_OMCI_PM_CLASS_MAX) ? omciPmSchema[_pmClassId] : NULL)

#define getLower32(_v64)        ((UINT32)_v64)
#define getHigher32(_v64)       ((UINT32)((_v64) >> 32))
#define setLower32(_v64, _v32)  \
  ((_v64) = ((UINT64)(_v64) & 0xffffffff00000000) + (_v32))
#define setHigher32(_v64, _v32) \
  ((_v64) = (((UINT64)(_v64) & 0x00000000ffffffff) + (((UINT64)(_v32)) << 32)))


/* ---- Variable Externs -------------------------------------------------- */

extern BCM_OMCI_PM_SCHEMA omciPmFecSchema[];
extern BCM_OMCI_PM_SCHEMA omciPmEFecSchema[];
extern BCM_OMCI_PM_SCHEMA omciPmXgtcSchema[];
extern BCM_OMCI_PM_SCHEMA omciPmETcSchema[];
extern BCM_OMCI_PM_SCHEMA omciPmXgDsMgmtSchema[];
extern BCM_OMCI_PM_SCHEMA omciPmXgUsMgmtSchema[];
extern BCM_OMCI_PM_SCHEMA omciPmEthExtPmSchema[];
extern BCM_OMCI_PM_SCHEMA omciPmEthExtPm64Schema[];
extern BCM_OMCI_PM_SCHEMA omciPmEnergySchema[];
extern UINT32 omciPmStatSize[];
extern void *omciPmSchema[];


/* ---- Function Prototypes ----------------------------------------------- */

UINT16 omci_pm_oidToPmClass(UINT16 meOid);


#endif /* _OMCIPM_SCHEMA_H_ */
