/*****************************************************************************
 *
 *  Copyright (c) 2022  Broadcom Corporation
 *  All Rights Reserved
 *
<:label-BRCM:2022:proprietary:standard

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
*********************************************************************/

#ifndef __GPON_UBM_H__
#define __GPON_UBM_H__

#define MAX_UBM_MON_ALLOC_ID_NUM   16
#define MAX_UBM_DATA_DIST_NUM 11           /* max distribution number */


typedef enum
{
    UBM_ALM_MIN,
    UBM_ALM_ALLOC_LESS  = UBM_ALM_MIN,
    UBM_ALM_ALLOC_LATENCY,
    UBM_ALM_ALLOC_BURSTY,
    UBM_ALM_PKT_DROP,
    UBM_ALM_Q_OVER_THRESH,
    UBM_ALM_MAX
} ubmAlarm_t;

typedef struct ubmEvtStats
{
    const char *name;
    uint32_t num;           /* active number */
    uint32_t duration;      /* sec, active duration */
} ubmEvtStats_t;

typedef struct ubmSample
{
    struct timeval tsToday; /* time of today rather than from 1970 */
    uint64_t reqUsRate;     /* bps */
    uint64_t allocUsRate;   /* bps */
    uint64_t allocSize;     /* byte */
    uint32_t allocLatency;  /* us */
    uint32_t allocNum;      /* num_of_allocs */
    uint64_t aboveThreshByte;
    uint64_t queueOcc;      /* byte */
    uint64_t queuePassPkt;  /* packet */
    uint64_t queuePassByte; /* byte */
    uint64_t queueDropPkt;  /* packet */
    uint64_t queueDropByte; /* byte */
    double   queueDropRate; /* packet drop rate*/
    uint32_t maxAllocLatency;  /* us */
} ubmSample_t;

typedef struct allocId_mon
{
    uint16_t allocId; /* allocId to be monitored */
    uint16_t tcontId;
    uint64_t lastTs;   /* the last record timestamp */
    bool isExisted;   /* is the allocId existed in driver? */
    uint64_t slaMin;  /* bps */
    uint64_t slaMax;  /* bps */
} allocId_mon_t;

typedef struct ubmDataDist
{
    uint32_t numDist[MAX_UBM_DATA_DIST_NUM]; /* sample number per range */
    uint32_t numTotal; /* the total sample number */
} ubmDataDist_t;

typedef struct ubmRtAllocLatencyDist
{
    ubmDataDist_t data[2]; /* one completed against a given period(recordSec), i.e. sample cache, one un-completed */
    ubmDataDist_t *last;   /* point to completed one */
    ubmDataDist_t *curr;   /* point to un-completed one */
} ubmRtAllocLatencyDist_t;

/* Ubm real-time stats */
typedef struct ubmRtStats
{
    ubmRtAllocLatencyDist_t allocLatencyDist;
    uint16_t smp_maxNum; /* sample max number */
    ubmSample_t *sample; /* sample cache */
    ubmSample_t *pWr;    /* write pointer */
} ubmRtStats_t;

/*
** Ubm history stats.
** xxx_avg = xxx_sum / sample_num.  Need to be careful if it overflows
*/
typedef struct ubmHistStats
{
    struct timeval tvStart;     /* start time */
    uint32_t sample_num;
    uint64_t reqUsRate_min;     /* bps */
    uint64_t reqUsRate_max;
    uint64_t reqUsRate_sum;     /* KB(Byte)ps, to avoid overflow */
    uint32_t reqUsRate_dist[MAX_UBM_DATA_DIST_NUM];
    uint64_t allocUsRate_min;   /* bps */
    uint64_t allocUsRate_max;
    uint64_t allocUsRate_sum;   /* KB(Byte)ps, to avoid overflow */
    uint32_t allocUsRate_dist[MAX_UBM_DATA_DIST_NUM];
    uint64_t allocSize_min;     /* byte */
    uint64_t allocSize_max;
    uint64_t allocSize_sum;
    uint32_t allocSize_dist[MAX_UBM_DATA_DIST_NUM];
    uint32_t allocLatency_min;  /* us */
    uint32_t allocLatency_max;
    uint32_t allocLatency_sum;
    uint32_t allocLatency_dist[MAX_UBM_DATA_DIST_NUM];
    uint64_t aboveThreshByte_min;
    uint64_t aboveThreshByte_max;
    uint64_t aboveThreshByte_sum;
    uint32_t aboveThreshByte_dist[MAX_UBM_DATA_DIST_NUM];
    uint32_t allocNum_sum;      /* num_of_allocs */
    uint64_t queueOcc_sum;      /* byte */
    uint64_t queuePassPkt_sum;  /* packet */
    uint64_t queuePassByte_sum; /* byte */
    uint64_t queueDropPkt_sum;     /* packet */
    uint64_t queueDropByte_sum; /* byte */
    double   queueDropRate_sum; /* packet drop rate*/
    ubmEvtStats_t evtStats[UBM_ALM_MAX];
} ubmHistStats_t;

/*
** allocBursty stats.
** for allocBursty detection
*/
typedef struct allocBtStats
{
    uint16_t cnt;
    uint32_t totalRate;
} allocBtStats_t;

typedef struct ubmStats
{
    allocId_mon_t *allocId_mon;
    ubmRtStats_t rtSts;   /* real-time stats */
    ubmHistStats_t htSts; /* history stats */
    allocBtStats_t abSts; /* allocBursty stats */
} ubmStats_t;


void start_evtProc_gponUbm(BAS_EventLoop loop);
void stop_evtProc_gponUbm(BAS_EventLoop loop);
int  get_ubmActiveEvts(int index, char *activeEvents, int size);
void get_ubmEvtStats(int index, ubmEvtStats_t *evtStats);
bool gpon_isUbmStarted(void);
void gpon_ubmStats_lock(void);
void gpon_ubmStats_unlock(void);
ubmStats_t *gpon_ubmStats_get(int index);
void gpon_ubmHistStats_clear(ubmHistStats_t *ubmHtSts, ubmEvtStats_t *evtStats);
void gpon_csHandler_ubmGet(BAS_MessageHandle req, BAS_MessageHandle resp, void *context);
void gpon_csHandler_ubmSet(BAS_MessageHandle req, BAS_MessageHandle resp, void *context);
void gpon_ubmInit(void);
void gpon_ubmUnInit(void);

#endif // __GPON_UBM_H__
