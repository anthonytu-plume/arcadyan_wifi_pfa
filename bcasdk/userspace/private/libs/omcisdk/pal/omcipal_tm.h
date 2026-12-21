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

#ifndef _OMCIPAL_TM_H
#define _OMCIPAL_TM_H

/* ---- Include Files ----------------------------------------------------- */

#include "omcisdk_dts.h"
#include "omcicmn_defs.h"
#include "omcipal_defs.h"
#include "tmctl_api.h"


/* ---- Constants and Types ----------------------------------------------- */

#define OWPAL_MAX_QUEUES_PER_CONFIG \
  MAX(OMCI_PHY_US_PQ_MAX, OMCI_ETH_DS_PQ_MAX)

typedef struct
{
    OmciSchedulePolicy tmPolicy;
    /* Complex scheduling (such as SP+WRR, WFQ). */
    UBOOL8 isComplexTs;
    int numQueues;
} OwPalTmEndPtCfg;

typedef enum
{
    OWPAL_SETPQ_MASK_MIN,
    OWPAL_SETPQ_MASK_BASIC      = 0x01,
    OWPAL_SETPQ_MASK_SCH        = 0x02,
    OWPAL_SETPQ_MASK_DROP       = 0x04,
    OWPAL_SETPQ_MASK_SHAPER     = 0x08,
    OWPAL_SETPQ_MASK_ALL        = 0xFF
} eOwPalCfgPQMask;

typedef struct
{
    /* Green. */
    UINT16 pktDQThrGMin;
    UINT16 pktDQThrGMax;
    /* Yellow. */
    UINT16 pktDQThrYMin;
    UINT16 pktDQThrYMax;
} PktDropQThr_t;

typedef struct
{
    UINT16 allocQueueSize;
    UINT16 priority;
    UINT8 weight;
    PktDropQThr_t pktDropQThr;
    /* Drop precedence color marking key. */
    UINT16 dpcmKey;
} OwPalTmPQCfg;

/* Traffic descriptor. */
typedef struct
{
    UINT32 cir;
    UINT32 pir;
    UINT32 cbs;
    UINT32 pbs;
    UBOOL8 reset;
} OwPalTdCfg;

typedef struct
{
    UINT16 qid;
    /* eOwPalCfgPQMask. */
    UINT16 cfgMask;
    UINT16 maxQueueSize;
    /* Queue scheduling policy. Can be different from the endpt policy. */
    OmciSchedulePolicy tmPolicyQ;
    /* Queue configurable params. */
    OwPalTmPQCfg pqCfg;
    /* TRUE: traffic descriptor associated with queue, FALSE: otherwise. */
    UBOOL8 tdExist;
    OwPalTdCfg tdCfg;
} OwPalTmPQInfo;

typedef struct
{
    OmciFLowDirection dir;
    OwPalTdCfg tdCfg;
} OwPalShapingCfg;

typedef enum
{
    OWPAL_UPDTTM_MIN,
    OWPAL_UPDTTM_ENDPTINIT,
    OWPAL_UPDTTM_ENDPTUNINIT,
    OWPAL_UPDTTM_QUEUESET,
    OWPAL_UPDTTM_QUEUEDEL,
    OWPAL_UPDTTM_QUEUEDP,
    OWPAL_UPDTTM_QUEUEDROPTHR,
    OWPAL_UPDTTM_MCASTQUEUE,
    OWPAL_UPDTTM_PORTSHAPING,
    OWPAL_UPDTTM_QUEUECHANGEPRE,
    OWPAL_UPDTTM_QUEUECHANGEPOST,
    OWPAL_UPDTTM_MAX
} eOwPalUpdateTmType;

typedef struct
{
    UINT8 numQueues;
    /* Array of queue configurations. */
    OwPalTmPQInfo pqInfo[OWPAL_MAX_QUEUES_PER_CONFIG];
    /* Result: number of successfully configured queues. */
    UINT8 successCount;
} OwPalTmMultiPQInfo;

typedef union
{
    OwPalTmEndPtCfg endPt;
    UBOOL8 adminMode;
    int qid;    /* Use signed int for OWPAL_UPDTTM_MCASTQUEUE. */
    OwPalTmMultiPQInfo multiPqInfo;
    OwPalShapingCfg shaping;
    UINT32 anyData;
} OwPalUpdateTmParams;

typedef enum
{
    OWPAL_GETTM_MIN,
    OWPAL_GETTM_QUEUE,
    OWPAL_GETTM_QUEUEMAP,
    OWPAL_GETTM_MAX
} eOwPalGetTmType;

typedef struct
{
    UINT16 qid;         /* Input. */
    UBOOL8 isQCreated;
} OwPalTmPQStatus;

typedef struct
{
    UINT32 qidPrioMapScheme;
    OwPalTmPQStatus pQStatus;
} OwPalGetTmParams;


/* ---- Macro API definitions --------------------------------------------- */

/* Check n value to avoid overflow. For small values, multiply then divide. */
#define convertBpsToKbps(_n) \
  ((UINT32)(_n) > 1000000) ? \
  ((UINT32)(_n) / 1000) * 8 : ((UINT32)(_n) * 8) / 1000;


/* ---- Variable Externs -------------------------------------------------- */


/* ---- Function Prototypes ----------------------------------------------- */

void owpal_tm_initModule(void);
void owpal_tm_reset(void);
void owpal_tm_exit(void);

UBOOL8 owpal_tm_applyTmCfg(OwPalTmEndPtInfo *endPtInfoP);
UINT32 owpal_tm_getQueueMap(void);
UINT32 owpal_tm_getQueueDefaultSize(OmciCircuitPackType linkType);
BcmRet owpal_tm_initTmEndPt(OwPalTmEndPtInfo *endPtInfoP,
  OwPalTmEndPtCfg *cfgP);
BcmRet owpal_tm_unInitTmEndPt(OwPalTmEndPtInfo *endPtInfoP);
BcmRet owpal_tm_setQueue(OwPalTmEndPtInfo *endPtInfoP, OwPalTmPQInfo *pqInfoP);
BcmRet owpal_tm_setMultiQueues(OwPalTmEndPtInfo *endPtInfoP,
  OwPalTmMultiPQInfo *multiPqInfoP);
BcmRet owpal_tm_delQueue(OwPalTmEndPtInfo *endPtInfoP, UINT16 qid);
BcmRet owpal_tm_setPortShaping(OwPalTmEndPtInfo *endPtInfoP,
  OmciFLowDirection dir, OwPalTdCfg *tdCfgP);
UBOOL8 owpal_tm_isQueueCreated(OwPalTmEndPtInfo *endPtInfoP, UINT16 qid);
BcmRet owpal_tm_setQueueDropPrecedence(OwPalTmEndPtInfo *endPtInfoP,
  UINT16 qid, UINT8 dpcmKey);
BcmRet owpal_tm_setQueueDropQThr(OwPalTmEndPtInfo *endPtInfoP,
  OwPalTmPQInfo *pqInfoP);
BcmRet owpal_tm_setMultiQueueDropQThr(OwPalTmEndPtInfo *endPtInfoP,
  OwPalTmMultiPQInfo *multiPqInfoP);
BcmRet owpal_tm_queueConfigPre(OwPalTmEndPtInfo *endPtInfoP);
BcmRet owpal_tm_queueConfigPost(OwPalTmEndPtInfo *endPtInfoP);
BcmRet owpal_tm_setMcastQueue(UINT32 portId, SINT16 qid);


#endif /* _OMCIPAL_TM_H */
